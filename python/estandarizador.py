# -*- coding: utf-8 -*-
import os
import sys
from gurobipy import Env
import exportCPP as expCPP
import contenedor
from interfaz import ItemsCatalogo
import gestor


class Tee:
    def __init__(self, filename):
        self.terminal = sys.stdout
        self.log = open(filename, "w", encoding="utf-8")

    def write(self, message):
        self.terminal.write(message)
        self.log.write(message)
        self.log.flush()  # Asegura que se escriba inmediatamente

    def flush(self):
        self.terminal.flush()
        self.log.flush()


class Material:
    def __init__(self, idMaterial, descripcion, sector, duracion, pesoCaja, estado, envgranel, labor):
        self.idMaterial = idMaterial
        self.descripcion = descripcion
        self.sector = sector
        self.duracion = duracion
        self.sinPesoCaja = False
        self.sinCajasPallet = True
        self.estaEnDemanda = False
        self.tienePrecio = False
        self.cajasPallet = 0
        self.tiendas = set()
        self.envgranel = envgranel
        self.labor = labor
        if pesoCaja == '(en blanco)':
            self.pesoCaja = 100.0
            self.sinPesoCaja = True
        else:
            self.pesoCaja = pesoCaja
        self.estado = estado
    def __str__(self):
        rtn = "ID: " + str(self.idMaterial) + "; "
        rtn += "DESC: " + self.descripcion + "; "
        rtn += "SECT: " + self.sector + "; "
        rtn += "DUR: " + str(self.duracion) + "; "
        rtn += "PESO: " + str(self.pesoCaja) + "; "
        rtn += "CAJxPAL: " + str(self.cajasPallet) + "; "
        rtn += "EST: " + self.estado
        return rtn
    def estaEsnTienda(self):
        rtn = False
        for e in self.tiendas:
            if isinstance(e, str) and e.startswith('T'):
                rtn = True
                break
        return rtn



class Familia:
    def __init__(self, idFamilia, estado, sector):
        self.idFamilia = idFamilia
        self.estadoSectores = {}
        self.agragar(estado, sector)
    def agragar(self, estado, sector):
        if estado not in self.estadoSectores.keys():
            self.estadoSectores[estado] = []
        self.estadoSectores[estado].append(sector)
    def __str__(self):
        rtn = "ID: " + str(self.idFamilia) + "; "
        rtn += "EST-SECT: " + str(self.estadoSectores)
        return rtn

# CAMBIO: compara Sector y Estado sin mayusculas, tildes ni espacios repetidos.
def normalizarTexto(texto):
    import unicodedata
    texto = unicodedata.normalize("NFKD", str(texto))
    texto = "".join(c for c in texto if not unicodedata.combining(c))
    return " ".join(texto.lower().split())


def borrarContenido(folder):
    pass
    for the_file in os.listdir(folder):
        file_path = os.path.join(folder, the_file)
        try:
            if os.path.isfile(file_path):
                os.unlink(file_path)
            #elif os.path.isdir(file_path): 
            #    shutil.rmtree(file_path)
        except Exception as e:
            print(e)    
               


class Estandarizador():
    def __formatearNodo(self, codigo):
        nodo = codigo
        if isinstance(nodo, float):
            nodo = int(nodo)
        nodo = str(nodo)
        return nodo
    
    def __generarVarNodo(self, tipo, codigo):
        nodo = self.__formatearNodo(codigo)
        if tipo == "Hub":
            rst = "Pl" + nodo
        else:
            rst = tipo[0:2] + nodo
            
        self.varNodo[rst] = nodo
        
        if tipo not in self.tipoNodoVar.keys():
            self.tipoNodoVar[tipo] = {}
        self.tipoNodoVar[tipo][nodo] = rst
        return rst

    def __obtenerVarNodo(self, nodo, tipos):
        for e in tipos:
            if nodo in self.tipoNodoVar[e].keys():
                return self.tipoNodoVar[e][nodo]

    def __obtenerTodosVarNodo(self, nodo, tipos):
        resultado = []
        for e in tipos:
            if nodo in self.tipoNodoVar[e].keys():
                resultado.append(self.tipoNodoVar[e][nodo])
        return resultado

    def __formatearNombre(self, nombre):
        nom = nombre.lower()
        return nom[0].upper() + nom[1:]


    def __inicializarCarpeta(self, carpeta):
        if os.path.isdir(carpeta):
            borrarContenido(carpeta)
        else:    
            os.mkdir(carpeta)


    def __crearCarpetasSalida(self, carpSalida):
        self.carpetaSalida = carpSalida
        self.pathTmp = carpSalida + "/tmp"
        self.pathLog = self.pathTmp + "/log"
        self.pathSap = carpSalida + "/SAP"
        self.pathResultados = carpSalida + "/Resultados"
        self.pathTmpHeuristica = self.pathTmp + "/SALIDA_FINAL"

        borrarContenido(carpSalida)
        self.__inicializarCarpeta(self.carpetaSalida)
        self.__inicializarCarpeta(self.pathTmp)
        self.__inicializarCarpeta(self.pathLog)
        self.__inicializarCarpeta(self.pathSap)
        self.__inicializarCarpeta(self.pathResultados)    
        self.__inicializarCarpeta(self.pathTmpHeuristica)


    def __procesarMaestrMateriales(self, logAlertas, data):
        print("[" + self.prefijoTitulo + ItemsCatalogo.MAESTRO_MATERIALES + "]")
        ###################################
        ## Archivo: Maestro Materiales
        ###################################
        # [
        #     "Material", 
        #     "Texto breve de material", 
        #     "Sector", 
        #     "Cod Estado", 
        #     "Vida Util", 
        #     "Kilos por Caja", 
        #     "Estado", 
        #     "Consumo",
        #     "Labor/Oficina"
        #     ],
        # [
        #     lectura.TipoDato.INT, 
        #     lectura.TipoDato.STRING, 
        #     lectura.TipoDato.STRING, 
        #     lectura.TipoDato.INT, 
        #     lectura.TipoDato.INT, 
        #     lectura.TipoDato.FLOAT, 
        #     lectura.TipoDato.STRING, 
        #     lectura.TipoDato.STRING,
        #     lectura.TipoDato.STRING
        #     ],
        # 1, (desde esta fila comienza a leer en el excel)
        # [0, 1, 3, 17, 18, 19, 20, 21, 24]   
        ##################################
        # [0,  , 3,   , 18, 19, 20]       
        # [0,    2,   ,  4,  5,  6]
        ##################################
        for numeroFila, fila in enumerate(data["TD"]): 
            if fila[0] in self.materiales.keys():
                alerta = "  Producto: " + str(fila[0]) + " repetido, en Maestro Materiales. Línea: " + str(numeroFila + 1)
                logAlertas.write(alerta + "\n")
                print(alerta)
                self.materialesDuplicados.add(fila[0])
            else:
                self.materiales[fila[0]] = Material(
                    fila[0], 
                    fila[1], 
                    fila[2], 
                    fila[4], 
                    fila[5], 
                    self.__formatearNombre(fila[6]), 
                    fila[7],
                    fila[8]
                )
                self.estadosMaterial[fila[6].lower()] = fila[3]
                self.exportCPP.agregarFila(
                    expCPP.ItemsExport.MATERIALES, 
                    fila, 
                    self.__formatearNombre, 
                    6
                    )


    def __procesarNodos(self, logAlertas, data, centrosNodos):
        print("[" + self.prefijoTitulo + ItemsCatalogo.NODOS + "]")
        ###################################
        ## Archivo: Nodos
        ###################################
        # [
        #     "Nodos",              
        #     0,                          
        #     [
        #           "Tipo Centro", 
        #           "Centro", 
        #           "Centro2", 
        #           "Nodo", 
        #           "ZDMO",
        #           "Longitud",
        #           "Latitud",
        #           "Ventana [A]",
        #           "Ventana [B]",
        #           "TCarga",
        #           "TDescarga",
        #           "Andenes",
        #           "Multa Mas 2Hr /por hr",
        #           "Multa Fuera Ventana / por hr",
        #           "Costo infactibilidad (en plantas)",
        #           "Costo Cambiar Ventana / por hora"
        #         ],
        #     [
        #           lectura.TipoDato.STRING, 
        #           lectura.TipoDato.STRING, 
        #           lectura.TipoDato.STRING, 
        #           lectura.TipoDato.STRING,
        #           lectura.TipoDato.STRING,
        #           lectura.TipoDato.STRING_VACIO,
        #           lectura.TipoDato.STRING_VACIO,
        #           lectura.TipoDato.TIME_VACIO,
        #           lectura.TipoDato.TIME_VACIO,
        #           lectura.TipoDato.INT,                                                 
        #           lectura.TipoDato.INT, 
        #           lectura.TipoDato.INT,
        #           lectura.TipoDato.FLOAT, 
        #           lectura.TipoDato.FLOAT, 
        #           lectura.TipoDato.FLOAT, 
        #           lectura.TipoDato.FLOAT,
        #           lectura.TipoDato.INT_VACIO,
        #           lectura.TipoDato.INT_VACIO,
        #           lectura.TipoDato.INT_VACIO,
        #           lectura.TipoDato.INT_VACIO,
        #           .....
        #           lectura.TipoDato.INT_VACIO,
        #         ],
        #     1,
        #     [0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40]     
        ######################################
        #     [0, 1,  ,  ,  , 6, 7, 8, 9, 10, 11, 12]  
        #     [0, 1,  ,  ,  , 5, 6, 7, 8, 9, 10, 11]  
        ######################################               
        # ],
        for numeroFila, fila in enumerate(data["Nodos"]): 
            var = self.__generarVarNodo(fila[0], fila[1])
            if fila[0] == "Hub":
                self.cons[var+".."] = var+".."
            abreviacion = ""
            for p in str(fila[4]).split():
                abreviacion += p[0]
            if self.nodos.get(var) is not None:
                logAlertas.write("  Nodo: " + str(fila[1]) + " duplicado, en Nodos. Línea: " + str(numeroFila + 1) + "\n")
                logAlertas.close() 
                raise ValueError("Error de validación. Nodo duplicado, en Nodos. El detalle se encuentra en el log \"alertas-lectura.log\".")
            else:
                self.nodos[var]=(
                    fila[0], 
                    fila[1], 
                    str(fila[4]), 
                    abreviacion, 
                    var, 
                    fila[3], 
                    fila[2]
                    )
                self.exportCPP.agregarFila(
                    expCPP.ItemsExport.NODOS, 
                    fila
                    )
                self.nodosVentanaA.append(fila[7])
                self.nodosVentanaB.append(fila[8])
                self.nodosTCarga.append(fila[9])
                self.nodosTDescarga.append(fila[10])
                self.nodosAndenesa.append(fila[11])
                self.nodosMultaMas2Hr.append(fila[12])
                self.nodosMultaFueraVentana.append(fila[13])
                self.nodosCostoInfactibilidadPlanta.append(fila[14])
                self.nodosCostoCambiarVentana.append(fila[15])
                self.horariosAndenesNodo[var] = data["Nodos"].extraerFilaDesde(numeroFila, 16)
                self.nodosZDMO[fila[4]] = var


        # [
        #     "Destinatarios",              
        #     0,                          
        #     [
        #         "Centro", 
        #         "Canal de Venta", 
        #         "Lead Time", 
        #         "Min VU"
        #         ],
        #     [
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.INT, 
        #         lectura.TipoDato.STRING #FLOAT
        #         ],
        #     1,
        #     [0, 2, 3, 4]                      
        # ],
        for numeroFila, fila in enumerate(data["Destinatarios"]): 
            try:
                var = self.__obtenerVarNodo(self.__formatearNodo(fila[0]), ["Sucursal", "Venta Directa"])
                
                if var not in centrosNodos.keys():
                    centrosNodos[var] = int(fila[2])
                if str(fila[0]).startswith("T") and fila[1].startswith("CCS"):
                    self.minSlNodos[var+"S"] = float(str(fila[3]).replace("*SL", "").replace(",", "."))
                else:
                    self.minSlNodos[var] = float(str(fila[3]).replace("*SL", "").replace(",", "."))
                if var not in self.destinatariosMercOperZDM.keys():
                    self.destinatariosMercOperZDM[var] = []
                self.destinatariosMercOperZDM[var].append(fila[1])
            except:
                alerta = "Destinatario no cargado: ", self.__formatearNodo(fila[0])
                logAlertas.write(alerta + ". Línea: " + str(numeroFila + 1) + "\n")
                print(alerta)

        # [
        #     "Transportes",              
        #     0,                          
        #     [
        #         "Tipo Transporte", 
        #         "Peso", 
        #         "Volumen", 
        #         "Min.Pallets", 
        #         "Max.Pallets"
        #         ],
        #     [
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.INT, 
        #         lectura.TipoDato.INT, 
        #         lectura.TipoDato.INT, 
        #         lectura.TipoDato.INT
        #         ],
        #     1,
        #     [0, 1, 2, 3, 4]                      
        # ],
        for fila in data["Transportes"]: 
            if len(fila[0]) > 0:
                self.exportCPP.agregarFila(
                    expCPP.ItemsExport.TRANSPORTES, 
                    fila
                    )
                self.CAP.append(int(fila[2]))
                self.KG.append(int(fila[1]))
                self.K.append(fila[0].replace(" ", ""))
                self.MinPallets.append(int(fila[3]))
                self.MaxPallets.append(int(fila[4]))

        # [
        #     "Sectores",              
        #     0,                          
        #     [
        #         "Sector", 
        #         "Zsector"
        #         ],
        #     [
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.STRING
        #         ],
        #     1,
        #     [0, 1]                      
        # ],
        for fila in data["Sectores"]: 
            if len(fila[0]) > 0:
                self.sectores[fila[0]] = fila[1]

        # [
        #     "SAP1",              
        #     0,                          
        #     [
        #         "Transportes", 
        #         "primario", 
        #         "interplanta"
        #         ],
        #     [
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.STRING
        #         ],
        #     1,
        #     [0, 1, 2]                      
        # ],
        # [
        #     "SAP2",              
        #     0,                          
        #     [
        #         "Pedido Traslado ", 
        #         "primario", 
        #         "interplanta"
        #         ],
        #     [
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.STRING
        #         ],
        #     1,
        #     [0, 1, 2]                      
        # ],
        # [
        #     "SAP3",              
        #     0,                          
        #     [
        #         "Pedido Venta", 
        #         "primario", 
        #         "interplanta"
        #         ],
        #     [
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.STRING
        #         ],
        #     1,
        #     [0, 1, 2]                      
        # ]
        for e in self.sap.keys():
            c1 = data[e].cabeceras[1].lower()
            c2 = data[e].cabeceras[2].lower()
            self.sap[e][c1] = {}
            self.sap[e][c2] = {}
            for fila in data[e]: 
                if len(fila[0]) > 0:
                    self.sap[e][c1][fila[0]] = fila[1]
                    self.sap[e][c2][fila[0]] = fila[2]


    def __procesarProductosNoConsolida(self, logAlertas, data):
        print("[" + self.prefijoTitulo + ItemsCatalogo.PROD_NO_CONSOLIDA + "]")
        ###################################
        ## Archivo: Productos que No Consolida
        ###################################
        # [
        #     "Calzado",              
        #     0,                          
        #     [
        #         "Material", 
        #         "Centro"
        #         ],
        #     [
        #         lectura.TipoDato.INT, 
        #         lectura.TipoDato.STRING
        #         ],
        #     1,
        #     [0, 2]                      
        # ],
        for fila in data["Calzado"]: 
            var = self.__obtenerVarNodo(self.__formatearNodo(fila[1]), ["Sucursal", "Venta Directa"])

            if not int(fila[0]) in self.materiales.keys():
                alerta = "Producto: " + str(fila[0]) + " está en Calzado, pero no existe en Maestro Materiales."
                logAlertas.write("  " + alerta + "\n")
                logAlertas.close() 
                raise ValueError("Error de validación. " + alerta + " El detalle se encuentra en el log \"alertas-lectura.log\".")

            self.calzados.append((int(fila[0]), var))

        # [
        #     "Calzado2",              
        #     0,                          
        #     [
        #         "Material"
        #         ],
        #     [
        #         lectura.TipoDato.INT
        #         ],
        #     1,
        #     [0]                      
        # ]
        for fila in data["Calzado2"]: 

            if not int(fila[0]) in self.materiales.keys():
                alerta = "Producto: " + str(fila[0]) + " está en Calzado, pero no existe en Maestro Materiales."
                logAlertas.write("  " + alerta + "\n")
                logAlertas.close() 
                raise ValueError("Error de validación. " + alerta + " El detalle se encuentra en el log \"alertas-lectura.log\".")

            self.calzados2.append(int(fila[0]))


    def __procesarCompartidos(self, logAlertas, data):
        print("[" + self.prefijoTitulo + ItemsCatalogo.COMPARTIDOS + "]")
        ###################################
        ## Archivo: Compartidos
        ###################################
        # [
        #     "Compartidos",              
        #     0,                          
        #     [
        #         "Nodo Origen", 
        #         "Nodo Destino"
        #         ],
        #     [
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.STRING
        #         ],
        #     1,
        #     [0, 2]                      
        # ],
        for fila in data["Compartidos"]: 
            self.compartidosOrigen.append(self.__obtenerVarNodo(self.__formatearNodo(fila[0]), ["Sucursal", "Venta Directa"]))
            self.compartidosDestino.append(self.__obtenerVarNodo(self.__formatearNodo(fila[1]), ["Sucursal", "Venta Directa"]))

        # [
        #     "Camiones",              
        #     0,                          
        #     [
        #         "Sucursal", 
        #         "Cant.Transportes",
        #         "Cap.Transporte"
        #         ],
        #     [
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.FLOAT_VACIO, 
        #         lectura.TipoDato.FLOAT_VACIO
        #         ],
        #     1,
        #     [0, 2, 3]                      
        # ]
        for fila in data["Camiones"]:
            nroTransportes = -1
            capCamion = -1
            try:
                nroTransportes = float(fila[1])
            except Exception as e:
                pass
            try:
                capCamion = float(fila[2])            
            except Exception as e:
                pass
            
            varO = self.__obtenerVarNodo(self.__formatearNodo(fila[0]), ["Sucursal"])
            self.compartidosCamiones[varO] = nroTransportes
            if nroTransportes > 0:
                if capCamion > 0 and capCamion < 27:
                    self.compartidosCapPal[varO] = capCamion
                else:
                    self.compartidosCapPal[varO] = 24


    def __procesarDemanda(self, logAlertas, data, centrosNodos):
        print("[" + self.prefijoTitulo + ItemsCatalogo.DEMANDA + "]")
        ###################################
        ## Archivo: Demanda Clientes
        ###################################        
        # [
        #     "Demanda",              
        #     0,                          
        #     [
        #         "Material", 
        #         "Sucursal",
        #         "Destino",
        #         "Cajas"
        #         ],
        #     [
        #         lectura.TipoDato.INT,
        #         lectura.TipoDato.STRING,
        #         lectura.TipoDato.STRING,
        #         lectura.TipoDato.INT
        #         ],
        #     1,
        #     [2, 4, 5, 6]                      
        # ]
        sucursalesDemanda = {}
        ddaDuplicada = {}
        for fila in data["Demanda"]:
            var = self.__obtenerVarNodo(self.__formatearNodo(fila[1]), ["Sucursal", "Venta Directa"])
            self.exportCPP.agregarFila(
                expCPP.ItemsExport.DEMANDA, 
                fila
                )

            sucursalesDemanda[var] = centrosNodos[var]                    
            if isinstance(fila[3], str):
                self.D.append(0)
            else:   
                self.D.append(fila[3])
            if fila[2].startswith("CCS"): 
                self.JD.append(var+"S")
                self.ddCajas[str(var)+"S", int(fila[0])] = fila[3]
            else:
                self.JD.append(var)
                self.ddCajas[str(var), int(fila[0])] = fila[3]
            self.HD.append(int(fila[0]))

            if not int(fila[0]) in self.materiales.keys():
                alerta = "Producto: " + str(fila[0]) + " está en Demanda, pero no existe en Maestro Materiales."
                logAlertas.write("  " + alerta + "\n")
                logAlertas.close() 
                raise ValueError("Error de validación. " + alerta + " El detalle se encuentra en el log \"alertas-lectura.log\".")

            if var is None:
                alerta = "Nodo: " + str(fila[1]) + " está en Demanda, pero no existe en Nodos."
                logAlertas.write("  " + alerta + "\n")
                logAlertas.close() 
                raise ValueError("Error de validación. " + alerta + " El detalle se encuentra en el log \"alertas-lectura.log\".")

            self.materiales[int(fila[0])].estaEnDemanda = True
            self.materiales[int(fila[0])].tiendas.add(var)
            if (fila[0], fila[2]) in ddaDuplicada.keys():
                ddaDuplicada[(fila[0], fila[2])] += 1
            else:
                ddaDuplicada[(fila[0], fila[2])] = 1
                
            if fila[0] in self.materialesDuplicados:
                alerta = "Producto con Demanda, duplicado en Maestro Materiales."
                logAlertas.write("  " + alerta + "\n")
                logAlertas.close() 
                raise ValueError("Error de validación. " + alerta + " El detalle se encuentra en el log \"alertas-lectura.log\".")
                
        self.JREAL = list(sucursalesDemanda.keys())
        self.JLT = list(sucursalesDemanda.values())
        self.H = list(set(self.HD))  
        for e in self.H:
            self.SLH.append(self.materiales[e].duracion)

        
        ######################################################################
        ## VALIDACION: Demanda duplicada
        ######################################################################
        ddadup = []
        for e in ddaDuplicada:
            if ddaDuplicada[e] > 1:
                ddadup.append(e)
        if len(ddadup) > 0:
            logAlertas.write("  Productos con demanda duplicada - validación: " + str(ddadup) + "\n")
            logAlertas.close() 
            raise ValueError("Error de validación. El detalle se encuentra en el log \"alertas-lectura.log\".")


    def __procesarStock(self, logAlertas, data):
        print("[" + self.prefijoTitulo + ItemsCatalogo.STOCK + "]")
        ###################################
        ## Archivo: Stock
        ###################################
        # [
        #     "Stock",              
        #     0,                          
        #     [
        #         "Material", 
        #         "Fecha de Etiquetado"
        #         ],
        #     [
        #         lectura.TipoDato.INT,
        #         lectura.TipoDato.DATE,
        #         lectura.TipoDato.FLOAT_COLUMNAS_SIGUIENTES  #Indica que todas la columna restantes, se van a cargar y son de tipo float
        #         ],
        #     1,
        #     [2, 4, 5]                                       #Indica la columna desde la cual, se van a cargar todas las columnas restantes
        # ]
        sinDda = set()        

        self.exportCPP.catalogo[expCPP.ItemsExport.STOCK].clear()
        for col_idx in range(2, len(data["Stock"].cabeceras)): 
            self.exportCPP.catalogo[expCPP.ItemsExport.STOCK].append(col_idx)
        self.exportCPP.agregarFila(
            expCPP.ItemsExport.STOCK, 
            data["Stock"].cabeceras
            )

        for col_idx in range(2, len(data["Stock"].cabeceras)): 
            val = self.__obtenerVarNodo(self.__formatearNodo(data["Stock"].cabeceras[col_idx]), ["Hub", "Planta"])

            self.IREAL.append(val)
            for fila in data["Stock"]:
                if val not in self.OPS.keys():
                    self.OPS[val] = []

                if not int(fila[0]) in self.materiales.keys():
                    alerta = "Producto: " + str(fila[0]) + " está en Stock, pero no existe en Maestro Materiales."
                    logAlertas.write("  " + alerta + "\n")
                    logAlertas.close() 
                    raise ValueError("Error de validación. " + alerta + " El detalle se encuentra en el log \"alertas-lectura.log\".")

                # Validacion de Productos en Demanda
                if self.materiales[int(fila[0])].estaEnDemanda:
                    self.OPS[val].append(fila[col_idx])

            # eliminar planta val (de IREAL y OPS) si max(OPS[val]=0)
            if max(self.OPS[val])==0:
               self.IREAL.pop(len(self.IREAL)-1)
               self.OPS.pop(val)
               print('saco a planta ', val)


        for fila in data["Stock"]:
            dtime = fila[1]
            
            # Validacion de Productos en Demanda
            if self.materiales[int(fila[0])].estaEnDemanda:
                if isinstance(dtime, float):
                    self.OETIQ.append(datetime.datetime.fromtimestamp(dtime*3600*24) - dateutil.relativedelta.relativedelta(years=70) - dateutil.relativedelta.relativedelta(days=1) - dateutil.relativedelta.relativedelta(hours=20))
                else:
                    self.OETIQ.append(dtime)
                self.HO.append(int(fila[0]))
            else:
                sinDda.add(str(int(fila[0])))
        if len(sinDda) > 0:
            logAlertas.write("  Productos, en stock, que no tienen Demanda: " + str(sinDda) + "\n")


    def __procesarCajasPallet(self, logAlertas, data):
        print("[" + self.prefijoTitulo + ItemsCatalogo.CAJAS_PALLET + "]")
        ###################################
        ## Archivo: Cajas-Pallet
        ################################### 
        # [
        #     [
        #         "Consolidado",                                          #Nombre Lengueta o hoja del excel
        #         0,                                                      #Línea con los nombres de las cabeceras
        #         [
        #             "Material", 
        #             "Cajas/Pallet"
        #             ],                           #Nombres de las cabeceras de las columnas seleccionadas
        #         [
        #             lectura.TipoDato.INT, 
        #             lectura.TipoDato.INT
        #             ],           #Tipos de datos de las columnas seleccionadas
        #         1,                                                      #Línea desde la que comienza a leer                                            
        #         [0, 2]                                                  #posiciones de las columnas que almacenará (Ej: 0 es la columna A, 1 es la columna B,...)
        #     ]
        # ]    
        materialCajasPallet = {}    
        sinDda = set()        

        for fila in data["Consolidado"]:
            self.exportCPP.agregarFila(
                expCPP.ItemsExport.CAJAS_PALLET, 
                fila
                )
            
            if not int(fila[0]) in self.materiales.keys():
                alerta = "Producto: " + str(fila[0]) + " está en Cajas-Pallet, pero no existe en Maestro Materiales."
                logAlertas.write("  " + alerta + "\n")
                logAlertas.close() 
                raise ValueError("Error de validación. " + alerta + " El detalle se encuentra en el log \"alertas-lectura.log\".")

            # Validacion de Productos en Demanda
            if self.materiales[int(fila[0])].estaEnDemanda:
                materialCajasPallet[int(fila[0])] = int(fila[1])
            else:
                sinDda.add(str(int(fila[0])))

        if len(sinDda) > 0:
            logAlertas.write("  Productos, en cajas-pallet, que no tienen Demanda: " + str(sinDda) + "\n")

        for e in self.materiales:
            # Validacion de Productos en Demanda
            if self.materiales[e].estaEnDemanda:
                if e in materialCajasPallet.keys():
                    self.CAJASPALLET.append(materialCajasPallet[e])
                    self.materiales[e].cajasPallet = materialCajasPallet[e]
                    self.materiales[e].sinCajasPallet = False
                else:
                    self.CAJASPALLET.append(50)
                    logAlertas.write("  El atributo cajas-pallet del material: " + str(e) + ", se le asignó el valor por defercto 50.\n")
                self.HPESO.append(e)
                self.PESOCAJA.append(self.materiales[e].pesoCaja)

        # [
        #     [
        #         "Cajaspalletdest",                                      #Nombre Lengueta o hoja del excel
        #         0,                                                      #Línea con los nombres de las cabeceras
        #         [
        #             "Material",
        #             "Destino", 
        #             "Cajas/Pallet"
        #             ],                           #Nombres de las cabeceras de las columnas seleccionadas
        #         [
        #             lectura.TipoDato.INT,
        #             lectura.TipoDato.STRING, 
        #             lectura.TipoDato.INT
        #             ],           #Tipos de datos de las columnas seleccionadas
        #         1,                                                      #Línea desde la que comienza a leer
        #         [0, 2, 3]                                                  #posiciones de las columnas que almacenará (Ej: 0 es la columna A, 1 es la columna B,...)
        #     ] 
        # ]       
        materialCajasPalletDest = {}    
        sinDdaDest = set()        

        for fila in data["Cajaspalletdest"]:
            self.exportCPP.agregarFila(
                expCPP.ItemsExport.CAJAS_PALLETDEST,                                          
                fila
                )

            var = self.__obtenerVarNodo(self.__formatearNodo(fila[1]), ["Sucursal", "Venta Directa"])

            if not int(fila[0]) in self.materiales.keys():
                alerta = "Producto: " + str(fila[0]) + " está en Cajas-PalletDest, pero no existe en Maestro Materiales."
                logAlertas.write("  " + alerta + "\n")
                logAlertas.close() 
                raise ValueError("Error de validación. " + alerta + " El detalle se encuentra en el log \"alertas-lectura.log\".")

            # Validacion de Productos en Demanda
            if self.materiales[int(fila[0])].estaEnDemanda and var in self.JREAL:              
                materialCajasPalletDest[int(fila[0]),var] = int(fila[2])
            else:
                sinDdaDest.add(str(int(fila[0]))+ "-" + str(var) + ", ")                            

        if len(sinDdaDest) > 0:
            logAlertas.write("  Productos, en Cajas-PalletDest, que no tienen Demanda o destinos que no tienen demanda: " + str(sinDdaDest) + "\n")


        for (e,j) in materialCajasPalletDest.keys():
            self.CAJASPALLETDEST.append(materialCajasPalletDest[e,j])
            if self.materiales[e].sinCajasPallet:                                    #  in case e does not have materiales[e].cajaspallet yet, 
                self.materiales[e].cajasPallet = materialCajasPallet[e,j]            
                self.materiales[e].sinCajasPallet = False
            self.HCPDEST.append(e)
            self.JCPDEST.append(j)                                                   #  define CAJASPALLETDEST, HCPDEST, JCPDEST in self.



    def __procesarPrecioVenta(self, logAlertas, data, precioventajh):
        print("[" + self.prefijoTitulo + ItemsCatalogo.PRECIO_VENTA + "]")        
        ###################################
        ## Archivo: Precio Venta
        ###################################
        # [
        #     [
        #         "Precios",              
        #         0,                          
        #         [
        #             "Material", 
        #             "Sucursal",
        #             "Destino",
        #             "PrecioFacturadoKG"
        #             ],
        #         [
        #             lectura.TipoDato.INT,
        #             lectura.TipoDato.STRING,
        #             lectura.TipoDato.STRING,
        #             lectura.TipoDato.FLOAT
        #             ],
        #         1,
        #         [1, 3, 4, 5]                      
        #     ]
        # ]        
        sinDda = set()         

        for fila in data["Precios"]:
            self.exportCPP.agregarFila(
                expCPP.ItemsExport.PRECIOS_VENTA, 
                fila
                )

            var = self.__obtenerVarNodo(self.__formatearNodo(fila[1]), ["Sucursal", "Venta Directa"])

            if not int(fila[0]) in self.materiales.keys():
                alerta = "Producto: " + str(fila[0]) + " está en Precios, pero no existe en Maestro Materiales."
                logAlertas.write("  " + alerta + "\n")
                logAlertas.close() 
                raise ValueError("Error de validación. " + alerta + " El detalle se encuentra en el log \"alertas-lectura.log\".")

            if var in self.materiales[int(fila[0])].tiendas:                        
                if fila[2].startswith("CCS"):
                    self.PJH.append(float(format(fila[3], '.2f')))
                    self.HPRECIOJH.append(int(fila[0]))
                    self.JPRECIOJH.append(var+"S")
                    precioventajh.append((var+"S", int(fila[0])))
                else:
                    self.PJH.append(float(format(fila[3], '.2f')))
                    self.HPRECIOJH.append(int(fila[0]))
                    self.JPRECIOJH.append(var)
                    precioventajh.append((var, int(fila[0])))
                
            else:
                sinDda.add("["+str(var)+";"+str(int(fila[0]))+"]")
            self.materiales[int(fila[0])].tienePrecio = True

        if len(sinDda) > 0:
            logAlertas.write("  Productos, en precio venta, que no tienen Demanda: " + str(sinDda) + "\n")


    def __procesarCostoProduccion(self, logAlertas, data):
        print("[" + self.prefijoTitulo + ItemsCatalogo.COSTO_PRODUCCION + "]")        
        ###################################
        ## Archivo: Costo Produccion
        ###################################
        # [
        #     [
        #         "Hoja1",              
        #         0,                          
        #         [
        #             "Material", 
        #             "Cto. de Vta."
        #             ],
        #         [
        #             lectura.TipoDato.INT,
        #             lectura.TipoDato.FLOAT_VACIO
        #             ],
        #         1,
        #         [1, 3]                      
        #     ]
        # ]
        sinDda = set()
        sinDdaSinCosto = set()
        conDdaSinCosto = set()
        noExisteMM = set()

        for fila in data["Hoja1"]:
            # Validacion de Productos en Demanda
            if int(fila[0]) in self.materiales.keys():
                if self.materiales[int(fila[0])].estaEnDemanda:        
                    var = fila[1]
                    if isinstance(var, str):
                        conDdaSinCosto.add(str(int(fila[0])))
                        var = 0
                    self.CH.append(var)
                    self.HCOSTOH.append(int(fila[0]))

                    self.exportCPP.agregarFila(
                        expCPP.ItemsExport.COSTO_PRODUCCION, 
                        fila
                        )

                else:
                    sinDda.add(str(int(fila[0])))
                    var = fila[1]
                    if isinstance(var, str):
                        sinDdaSinCosto.add(str(int(fila[0])))
            else:
                noExisteMM.add(str(int(fila[0])))

        if len(sinDda) > 0:
            logAlertas.write("  Productos, en costo producción,  que no tienen Demanda: " + str(sinDda) + "\n")
        if len(sinDdaSinCosto) > 0:
            logAlertas.write("  Productos, en costo producción, que no tienen Demanda, ni costo: " + str(sinDdaSinCosto) + "\n")
        if len(noExisteMM) > 0:
            logAlertas.write("  Productos, en costo producción, que no existen en Maestro Materiales: " + str(noExisteMM) + "\n")
        if len(conDdaSinCosto) > 0:
            print("  Productos con Demanda, pero sin costo producción: " + str(conDdaSinCosto) + "\n")
            logAlertas.write("  Productos con Demanda, pero sin costo producción: " + str(conDdaSinCosto) + "\n")
            logAlertas.close()
            raise ValueError("Error de validación. El detalle se encuentra en el log \"alertas-lectura.log\".")


    def __procesarFamiliaProductos(self, logAlertas, data):
        print("[" + self.prefijoTitulo + ItemsCatalogo.FAMILIA_DE_PRODUCTOS + "]")   
        ###################################
        ## Archivo: Familia de Productos
        ###################################
        # [
        #     [
        #         "Familias",              
        #         0,                          
        #         [
        #             "Familia", 
        #             "Estado", 
        #             "Sector", 
        #             "Pallet Congelado"
        #             ],
        #         [
        #             lectura.TipoDato.INT, 
        #             lectura.TipoDato.STRING, 
        #             lectura.TipoDato.STRING, 
        #             lectura.TipoDato.STRING
        #             ],
        #         1,
        #         [0, 1, 2, 3]                      
        #     ]
        # ]        
        familias = {}
        
        for fila in data["Familias"]:
            self.exportCPP.agregarFila(
                expCPP.ItemsExport.FAMILIAS, 
                fila
                )

            if int(fila[0]) not in familias.keys():
                familias[int(fila[0])] = Familia(
                    int(fila[0]), 
                    fila[1],
                    fila[2]
                    )
                self.w[int(fila[0])] = []
                if fila[3] == "si":
                    self.congelado.append(int(fila[0]))
                else:
                    self.fresco.append(int(fila[0]))
            else:
                familias[int(fila[0])].agragar(
                    fila[1], 
                    fila[2]
                    )
        self.F = list(familias.keys())
        for e in self.materiales:
            for f in familias.keys():
                if (
                    self.materiales[e].estado in familias[f].estadoSectores.keys() and 
                    self.materiales[e].sector in familias[f].estadoSectores[self.materiales[e].estado] and 
                    self.materiales[e].estaEnDemanda
                ): # Validacion de Productos en Demanda
                    self.w[f].append(self.materiales[e].idMaterial)


        # [
        #     "Ventanas Material-Destino",              
        #     0,                          
        #     [
        #         "ID Material", 
        #         "Nombre Material",
        #         "Sector", 
        #         "Estado",                                                 
        #         "ID Nodo destino",
        #         "Desde las",
        #         "Hasta las"
        #         ],
        #     [
        #         lectura.TipoDato.INT_VACIO,      (CAMBIO)
        #         lectura.TipoDato.STRING_VACIO,   (CAMBIO)
        #         lectura.TipoDato.STRING_VACIO,   (CAMBIO)
        #         lectura.TipoDato.STRING_VACIO,   (CAMBIO)
        #         lectura.TipoDato.STRING,                                                
        #         lectura.TipoDato.TIME,
        #         lectura.TipoDato.TIME
        #         ],
        #     1,
        #     [0, 1, 2, 3, 4, 5, 6]                      
        # ]
        # CAMBIO: una fila sin "ID Material" es una regla por grupo. Toma todos los SKU del Maestro
        # Materiales con ese Sector y ese Estado (si uno viene vacio, no filtra por el) que tienen
        # demanda en ese destino. Una fila con SKU manda sobre una fila de grupo para el mismo SKU y
        # destino; entre filas del mismo tipo queda la ultima, como antes.
        materialVentanaDest = {}
        filaDe = {}
        sinDdaDest = set()
        filasHoja = list(data["Ventanas Material-Destino"])
        filasSku = [(n, fila) for n, fila in enumerate(filasHoja) if fila[0] != '']
        filasGrupo = [(n, fila) for n, fila in enumerate(filasHoja) if fila[0] == '']

        sectoresMaestro = {}
        estadosMaestro = {}
        for e in self.materiales:
            sectoresMaestro.setdefault(normalizarTexto(self.materiales[e].sector), self.materiales[e].sector)
            estadosMaestro.setdefault(normalizarTexto(self.materiales[e].estado), self.materiales[e].estado)

        for n, fila in filasGrupo:
            numeroFila = n + 2
            var = self.__obtenerVarNodo(self.__formatearNodo(fila[4]), ["Sucursal", "Venta Directa"])
            sector = normalizarTexto(fila[2])
            estado = normalizarTexto(fila[3])
            if sector == '' and estado == '':
                alerta = ("Ventanas Material-Destino, fila " + str(numeroFila) + ": sin ID Material, Sector ni Estado. "
                          "Indique un SKU, o un Sector y/o un Estado.")
                logAlertas.write("  " + alerta + "\n")
                logAlertas.close()
                raise ValueError("Error de validación. " + alerta + " El detalle se encuentra en el log \"alertas-lectura.log\".")
            for texto, valor, validos in (("Sector", sector, sectoresMaestro), ("Estado", estado, estadosMaestro)):
                if valor != '' and valor not in validos:
                    alerta = ("Ventanas Material-Destino, fila " + str(numeroFila) + ": " + texto + " '" + str(fila[2 if texto == "Sector" else 3])
                              + "' no existe en Maestro Materiales. Valores posibles: " + ", ".join(sorted(validos.values())) + ".")
                    logAlertas.write("  " + alerta + "\n")
                    logAlertas.close()
                    raise ValueError("Error de validación. " + alerta + " El detalle se encuentra en el log \"alertas-lectura.log\".")
            skus = sorted(e for e in self.materiales
                          if (sector == '' or normalizarTexto(self.materiales[e].sector) == sector)
                          and (estado == '' or normalizarTexto(self.materiales[e].estado) == estado)
                          and self.materiales[e].estaEnDemanda and var in self.materiales[e].tiendas)
            descripcion = ("fila " + str(numeroFila) + " (Sector '" + str(fila[2]) + "', Estado '" + str(fila[3])
                           + "', destino " + str(fila[4]) + ")")
            print("  Ventanas Material-Destino, " + descripcion + ": " + str(len(skus)) + " SKU con demanda en ese destino.")
            logAlertas.write("  Ventanas Material-Destino, " + descripcion + ": " + str(len(skus)) + " SKU con demanda en ese destino: "
                             + ", ".join(str(e) for e in skus) + "\n")
            if len(skus) == 0:
                sinDdaDest.add(descripcion + ", ")
            for e in skus:
                if (e, var) in filaDe:
                    logAlertas.write("  Ventanas Material-Destino: " + str(e) + "-" + str(var) + " esta en las filas "
                                     + str(filaDe[e, var] + 2) + " y " + str(numeroFila) + "; queda la fila " + str(numeroFila) + ".\n")
                materialVentanaDest[e, var] = [self.materiales[e].sector, self.materiales[e].estado, fila[5], fila[6]]
                filaDe[e, var] = n

        for n, fila in filasSku:

            var = self.__obtenerVarNodo(self.__formatearNodo(fila[4]), ["Sucursal", "Venta Directa"])

            if not int(fila[0]) in self.materiales.keys():
                alerta = "Producto: " + str(fila[0]) + " está en Ventanas Material-Destino, pero no existe en Maestro Materiales."
                logAlertas.write("  " + alerta + "\n")
                logAlertas.close()
                raise ValueError("Error de validación. " + alerta + " El detalle se encuentra en el log \"alertas-lectura.log\".")

            # Validacion de Productos en Demanda
            if self.materiales[int(fila[0])].estaEnDemanda and var in self.JREAL:
                if (int(fila[0]), var) in filaDe:
                    logAlertas.write("  Ventanas Material-Destino: " + str(int(fila[0])) + "-" + str(var) + " esta en las filas "
                                     + str(filaDe[int(fila[0]), var] + 2) + " y " + str(n + 2) + "; queda la fila " + str(n + 2)
                                     + " (una fila con SKU manda sobre una de grupo).\n")
                materialVentanaDest[int(fila[0]),var] = [fila[2], fila[3], fila[5], fila[6]]
                filaDe[int(fila[0]), var] = n
            else:
                sinDdaDest.add(str(int(fila[0]))+ "-" + str(var) + ", ")

        if len(sinDdaDest) > 0:
            logAlertas.write("  Productos, en Ventanas Material-Destino, que no tienen Demanda o destinos que no tienen demanda: " + str(sinDdaDest) + "\n")
        self.VENTANADESTINOFILASSINUSO = len(filasHoja) - len(set(filaDe.values()))  # CAMBIO: para el aviso de agendamiento.py


        for (e,j) in materialVentanaDest.keys():        
            self.VENTANADESTINOSECTOR.append(materialVentanaDest[e,j][0])
            self.VENTANADESTINOESTADO.append(materialVentanaDest[e,j][1])
            self.VENTANADESTINODESDE.append(materialVentanaDest[e,j][2])
            self.VENTANADESTINOHASTA.append(materialVentanaDest[e,j][3])
            self.HVMDEST.append(e)
            self.JVMDEST.append(j)                                                   


    def __procesarTarifas(self, logAlertas, data):
        print("[" + self.prefijoTitulo + ItemsCatalogo.TARIFAS + "]")   
        ###################################
        ## Archivo: Tarifas
        ###################################
        # [
        #     "Tarifas",              
        #     0,                          
        #     [
        #         "Nodo Origen", 
        #         "Nodo Destino", 
        #         "Tipo Transporte", 
        #         "Tarifa"
        #         ],
        #     [
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.INT
        #         ],
        #     1,
        #     [0, 2, 4, 5]                      
        # ],
        for fila in data["Tarifas"]:
            self.exportCPP.agregarFila(
                expCPP.ItemsExport.CV, 
                fila
                )
            varI = self.__obtenerTodosVarNodo(self.__formatearNodo(fila[0]), ["Hub", "Planta", "Sucursal", "Venta Directa"])
            varJ = self.__obtenerTodosVarNodo(self.__formatearNodo(fila[1]), ["Hub", "Planta", "Sucursal", "Venta Directa"])

            for vi in varI:
                for vj in varJ:
                    if (
                        (
                            self.nodos[vi][0] in ["Hub", "Planta"] and 
                            self.nodos[vj][0] in ["Hub", "Planta", "Sucursal", "Venta Directa"]
                        ) or (
                            self.nodos[vi][0] in ["Sucursal", "Venta Directa"] and 
                            self.nodos[vj][0] in ["Sucursal", "Venta Directa"]
                             )
                    ):
                        self.ICV2.append(vi)
                        self.JCV2.append(vj)
                        self.KCV2.append(fila[2].replace(" ", ""))
                        self.CV2DATOS.append(int(fila[3]))          

        # [
        #     "Transportistas",              
        #     0,                          
        #     [
        #         "Cliente", 
        #         "Agente servicios"
        #         ],
        #     [
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.INT
        #         ],
        #     1,
        #     [0, 1]                      
        # ],
        for fila in data["Transportistas"]:
            var = self.__obtenerVarNodo(self.__formatearNodo(fila[0]), ["Hub", "Planta", "Sucursal", "Venta Directa"])
            self.nodoTransportista[var] = int(fila[1])
        
        # [
        #     "Tiempos de Viaje",              
        #     0,                          
        #     [
        #         "Origen", 
        #         "Destino",
        #         "Tiempo viaje (hr)"
        #         ],
        #     [
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.STRING, 
        #         lectura.TipoDato.FLOAT
        #         ],
        #     1,
        #     [0, 1, 2]                      
        # ]                    
        for fila in data["Tiempos de Viaje"]:
            if len(str(fila[0])) > 0:
                self.exportCPP.agregarFila(
                    expCPP.ItemsExport.TVIAJES, 
                    fila
                    )
                self.tarifasOrigen.append(fila[0])
                self.tarifasDestino.append(fila[1])
                self.tarifasTiempoViaje.append(fila[2])



    def __procesarSet(self, logAlertas, data, precioventajh):
        print("[" + self.prefijoTitulo + ItemsCatalogo.SET + "]")   
        ###################################
        ## Archivo: Set
        ###################################
        # [
        #     "Set",              
        #     3,                          
        #     [
        #         "Sucursal", 
        #         "Material",
        #         "SET CUADRATURA",
        #         "MAX CUADRATURA",
        #         "SET RECORTE",
        #         "MAX RECORTE",
        #         "PORC RECORTE"
        #         ],
        #     [
        #         lectura.TipoDato.STRING,
        #         lectura.TipoDato.INT,
        #         lectura.TipoDato.STRING,
        #         lectura.TipoDato.FLOAT,
        #         lectura.TipoDato.STRING,
        #         lectura.TipoDato.FLOAT
        #         lectura.TipoDato.INT_VACIO
        #         ],
        #     4,
        #     [0, 1, 6, 7, 8, 9, 10]                      
        # ]        
        sinDda = set()
        sinPVta = set()
        setDuplicados = {}

        for fila in data["Set"]:            
            varJ = self.__obtenerVarNodo(self.__formatearNodo(fila[0]), ["Sucursal", "Venta Directa"])
                
            if fila[4] == "TRUE":
                self.maxRecorte[varJ, int(fila[1])] = float(fila[5])
                try:
                    self.porcRecorte[varJ, int(fila[1])] = int(fila[6])
                except:
                    self.porcRecorte[varJ, int(fila[1])] = -1
                if self.porcRecorte[varJ, int(fila[1])] > 100 or self.porcRecorte[varJ, int(fila[1])] < -2:
                    self.porcRecorte[varJ, int(fila[1])] = -1

            if fila[2] == "TRUE":
                if not int(fila[1]) in self.materiales.keys():
                    alerta = "Producto: " + str(fila[0]) + " está en Set, pero no existe en Maestro Materiales."
                    logAlertas.write("  " + alerta + "\n")
                    logAlertas.close() 
                    raise ValueError("Error de validación. " + alerta + " El detalle se encuentra en el log \"alertas-lectura.log\".")

                if varJ in self.materiales[int(fila[1])].tiendas:
                    if (varJ, int(fila[1])) in self.ddCajas:
                        if (varJ, int(fila[1])) in precioventajh:
                            self.JHSET[varJ, int(fila[1])] = float(fila[3])
                        else:
                            sinPVta.add("["+str(varJ)+";"+str(int(fila[1]))+"]")                    
                    elif (varJ+"S",int(fila[1])) in self.ddCajas:
                        if (varJ+"S", int(fila[1])) in precioventajh:
                            self.JHSET[varJ+"S", int(fila[1])] = float(fila[3])
                        else:
                            sinPVta.add("["+str(varJ)+"S;"+str(int(fila[1]))+"]")                    
                else:
                    sinDda.add("["+str(varJ)+";"+str(int(fila[1]))+"]")
                    
            if (fila[0], fila[1]) in setDuplicados.keys():
                setDuplicados[(fila[0], fila[1])] += 1
            else:
                setDuplicados[(fila[0], fila[1])] = 1

        if len(sinDda) > 0:
            logAlertas.write("  Productos, en SET, que no tienen demanda - validación: " + str(sinDda) + "\n")
        if len(sinPVta) > 0:
            logAlertas.write("  Productos, en SET, que no tienen precio de venta - validación: " + str(sinPVta) + "\n")

        ######################################################################
        ## VALIDACION: SET duplicados
        ######################################################################
        setdup = []
        for e in setDuplicados:
            if setDuplicados[e] > 1:
                setdup.append(e)
        if len(setdup) > 0:
            logAlertas.write("  Productos duplicados en SET - validación: " + str(setdup) + "\n")
            logAlertas.close() 
            raise ValueError("Error de validación. El detalle se encuentra en el log \"alertas-lectura.log\".")


    def __procesarValidacionesAdicionales(self, logAlertas):
        ######################################################################
        ## VALIDACION: Todos los productos en demanda deben tener precio
        ######################################################################
        errorDdaPrecio = set()
        for e in self.materiales:
            if self.materiales[e].estaEnDemanda and not self.materiales[e].tienePrecio and self.materiales[e].estaEsnTienda():
                errorDdaPrecio.add(e)
        if len(errorDdaPrecio) > 0:
            logAlertas.write("  Productos con demanda y sin precio - validación: " + str(errorDdaPrecio) + "\n")
            logAlertas.close() 
            raise ValueError("Error de validación. El detalle se encuentra en el log \"alertas-lectura.log\".")

        ######################################################################
        ## VALIDACION: Todos los i y j esten en Tarifas
        ######################################################################
        erroresI = ""
        erroresJPv = ""
        erroresJDda = ""
        setICV = set(self.ICV2)
        setJCV = set(self.JCV2)
        setJPRECIOJH = set(self.JPRECIOJH)
        for i in self.IREAL:
            if i not in setICV:#tarifas
                if len(erroresI) > 0:
                    erroresI += ", "
                erroresI += str(i)
        for j in self.JREAL:
            if j not in setJCV:
                if len(erroresJDda) > 0:
                    erroresJDda += ", "
                erroresJDda += str(j)
        for j in self.JREAL: #Sólo en sucursales
            vr = j
            # if isinstance(vr, int) and vr == 60472:
            #         vr = "P" + str(vr) 
            if j not in setJPRECIOJH and str(j)+'S' not in setJPRECIOJH and self.nodos[vr][0] == "Sucursal":
                if len(erroresJPv) > 0:
                    erroresJPv += ", "
                erroresJPv += str(j)
        
        if len(erroresI) > 0 or len(erroresJPv) > 0 or len(erroresJDda) > 0:
            print("Error en los nodos I del archivo Stock:", erroresI)
            logAlertas.write("-----------------------------------------\n")
            logAlertas.write("\tError en los nodos I, del archivo Stock:" + erroresI + "\n")            
            print("Error en los nodos J del archivo Demanda Cliente:", erroresJDda)
            logAlertas.write("\tError en los nodos J(Cliente), del archivo Demanda:" + erroresJDda + "\n")            
            print("Error en los nodos J del archivo Precio Venta:", erroresJPv)
            logAlertas.write("\tError en los nodos J, del archivo Precio Venta:" + erroresJPv + "\n")      
            logAlertas.close()            
            raise ValueError("Error de validación. El detalle se encuentra en el log \"alertas-lectura.log\".")

        ######################################################################
        ## VALIDACION: Todos los materiales con demanda deben tener definidas
        ## cajaspallet y pesocaja. Además, cajaspallet x pesocaja <= 22000
        ## ---> slh se evalúa al contruir el diccionario self.materiales
        ######################################################################
        erroresCajasPallet = ""
        erroresPesoCaja = ""
        erroresLimitePeso = ""
        for e in self.H:
            if self.materiales[e].sinCajasPallet:
                if len(erroresCajasPallet) > 0:
                    erroresCajasPallet += ", "
                erroresCajasPallet += str(e)
            if self.materiales[e].sinPesoCaja:
                if len(erroresPesoCaja) > 0:
                    erroresPesoCaja += ", "
                erroresPesoCaja += str(e)
            if not self.materiales[e].sinCajasPallet and not self.materiales[e].sinPesoCaja and self.materiales[e].pesoCaja * self.materiales[e].cajasPallet > 22000: #5000:            
                if len(erroresLimitePeso) > 0:
                    erroresLimitePeso += ", "
                erroresLimitePeso += str(e)
        if len(erroresCajasPallet) > 0 or len(erroresPesoCaja) > 0 or len(erroresLimitePeso) > 0:
            print("Materiales con error en Cajas-Pallet:", erroresCajasPallet)
            logAlertas.write("-----------------------------------------\n")
            logAlertas.write("\tMateriales con error en Cajas-Pallet:" + erroresCajasPallet + "\n")
            print("Materiales con error en Peso x Caja:", erroresPesoCaja)
            logAlertas.write("\tMateriales con error en Peso x Caja:" + erroresPesoCaja + "\n")
            print("Materiales con error en Límite de Peso:", erroresLimitePeso)
            logAlertas.write("\tMateriales con error en Límite de Peso: " + erroresLimitePeso + "\n")
            logAlertas.close()
            raise ValueError("Error de validación. El detalle se encuentra en el log \"alertas-lectura.log\".")


    def __procesarArchivoLicencia(self, logAlertas, licencia):
        ###################################
        ## Archivo: Licencia
        ###################################
        if not licencia is None:
            print("[" + self.prefijoTitulo + " Archivo de Licencia]")   
            env = Env(empty=True)
            arch = open(licencia, "r") 
            for l in arch.readlines():
                spt = l.rstrip('\n').split("=")
                if len(spt) != 2:
                    raise ValueError("Error en el archivo de licencia.")
                #print(spt)
                env.setParam(spt[0], spt[1])
            env.start()
            self.env = env


    def __init__(self):
        centrosNodos = {}     
        precioventajh = []   
        compartido = contenedor.Contenedor()

        self.prefijoTitulo = "Procesando datos de "
        self.__crearCarpetasSalida(compartido.catalogo[ItemsCatalogo.CARPETA_DE_SALIDA])

        self.conCuadratura = compartido.catalogo[ItemsCatalogo.CON_CUADRATURA]
        self.archivoCuadratura = self.pathResultados + "/" + "cuadratura.xls"
        self.archivoRutas = self.pathResultados + "/" + compartido.catalogo[ItemsCatalogo.PLANILLA_DE_RUTAS] + ".xls"
        self.archivoIndicadores = self.pathResultados + "/" + compartido.catalogo[ItemsCatalogo.PLANILLA_DE_INDICADORES] + ".xls"
        self.archivoDetalle = self.pathResultados + "/" + compartido.catalogo[ItemsCatalogo.PLANILLA_DE_DETALLE_CARGA] + ".xls"
        self.fecha = compartido.catalogo[ItemsCatalogo.FECHA]
        self.tiempoLimite = compartido.catalogo[ItemsCatalogo.TIEMPO_LIMITE]
        self.tieneSolucion = False
        self.materiales = {}
        self.destinatariosMercOperZDM = {}  
        self.minSlNodos = {}
        self.nodos = {}
        self.IREAL = []
        self.JREAL = None
        self.JLT = None
        self.OPS = {}
        self.OETIQ = []
        self.HO = []
        self.D = []
        self.HD = []
        self.JD = []
        self.H = None
        self.SLH = []
        self.CAJASPALLET = []
        self.HPESO = []
        self.PESOCAJA = []
        self.CAP = []
        self.KG = []
        self.K = []
        self.PJH = []
        self.HPRECIOJH = []
        self.JPRECIOJH = []
        self.CH = []
        self.HCOSTOH = []        
        self.w = {}
        self.F = []
        self.congelado = []
        self.fresco = []
        self.CV2DATOS = []
        self.ICV2 = []
        self.JCV2 = []
        self.KCV2 = []
        self.JHSET = {}
        self.ddCajas = {}
        self.cons={}
        self.compartidosOrigen = []
        self.compartidosDestino = []
        self.compartidosCamiones = {}
        self.compartidosCapPal = {}
        self.maxRecorte = {}
        self.porcRecorte = {}
        self.MinPallets = []
        self.MaxPallets = []
        self.sap = {"SAP1":{}, "SAP2":{}, "SAP3":{}}
        self.calzados = []
        self.calzados2 = []
        self.varNodo = {}
        self.tipoNodoVar = {}
        self.nodoTransportista = {}
        self.sectores = {}
        self.estadosMaterial = {}
        self.exportCPP = expCPP.ExportCPP()
        self.materialesDuplicados = set()
        self.env = None
        self.nodosVentanaA = []
        self.nodosVentanaB = []
        self.nodosTCarga = []
        self.nodosTDescarga = []
        self.nodosAndenesa = []
        self.nodosMultaMas2Hr = []
        self.nodosMultaFueraVentana = []
        self.nodosCostoInfactibilidadPlanta = []
        self.nodosCostoCambiarVentana = []
        self.horariosAndenesNodo = {}
        self.tarifasOrigen = []
        self.tarifasDestino = []
        self.tarifasTiempoViaje = []
        self.nodosZDMO = {}
        self.catalogoDFS = None
        self.salidaReduccionDDA = [["Tipo", "Material", "Destino", "#Cajas"]]
        self.CAJASPALLETDEST = []
        self.HCPDEST = []
        self.JCPDEST = []
        self.VENTANADESTINOSECTOR = []
        self.VENTANADESTINOESTADO = []
        self.VENTANADESTINODESDE = []
        self.VENTANADESTINOHASTA = []
        self.VENTANADESTINOFILASSINUSO = 0  # CAMBIO
        self.HVMDEST = []
        self.JVMDEST = []



        sys.stdout = Tee(self.pathLog + "/ejecucion.log")

        logAlertas = open(self.pathLog + "/alertas-lectura.log","w")

        self.__procesarMaestrMateriales(logAlertas, compartido.catalogo[ItemsCatalogo.MAESTRO_MATERIALES])
        self.__procesarNodos(logAlertas, compartido.catalogo[ItemsCatalogo.NODOS], centrosNodos)
        self.__procesarProductosNoConsolida(logAlertas, compartido.catalogo[ItemsCatalogo.PROD_NO_CONSOLIDA])
        self.__procesarCompartidos(logAlertas, compartido.catalogo[ItemsCatalogo.COMPARTIDOS])
        self.__procesarDemanda(logAlertas, compartido.catalogo[ItemsCatalogo.DEMANDA], centrosNodos)
        self.__procesarStock(logAlertas, compartido.catalogo[ItemsCatalogo.STOCK])
        self.__procesarCajasPallet(logAlertas, compartido.catalogo[ItemsCatalogo.CAJAS_PALLET])
        self.__procesarPrecioVenta(logAlertas, compartido.catalogo[ItemsCatalogo.PRECIO_VENTA], precioventajh)
        self.__procesarCostoProduccion(logAlertas, compartido.catalogo[ItemsCatalogo.COSTO_PRODUCCION])
        self.__procesarFamiliaProductos(logAlertas, compartido.catalogo[ItemsCatalogo.FAMILIA_DE_PRODUCTOS])
        self.__procesarTarifas(logAlertas, compartido.catalogo[ItemsCatalogo.TARIFAS])
        self.__procesarSet(logAlertas, compartido.catalogo[ItemsCatalogo.SET], precioventajh)
        self.__procesarValidacionesAdicionales(logAlertas)
        self.__procesarArchivoLicencia(logAlertas, compartido.catalogo[ItemsCatalogo.LICENCIA])

        logAlertas.close()
        
        self.exportCPP.grabarAlmacen(self.pathTmp + "/exportCPP.txt")


def ejecutar():
    contenedor.imprimirTitulo(" Procesando Datos...")
    contenedor.Contenedor().datosEstandarizados = Estandarizador()