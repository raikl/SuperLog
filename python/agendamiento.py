# -*- coding: utf-8 -*-
####################################################################################################
# Agendamiento con ventanas prioritarias por material y destino.
#
# Sin reglas en la hoja "Ventanas Material-Destino" corre el agendamiento del profesor tal cual.
# Con reglas se agregan estos bloques:
#   BLOQUE 1  Reglas de la hoja "Ventanas Material-Destino".
#   BLOQUE 2  Datos de la jornada: viajes, materiales, pallets e itinerarios.
#   BLOQUE 3  Carga fisica de un tramo (la usan DIM y el SWAP).
#   BLOQUE 4  Dimensionamiento (DIM): camiones minimos por regla.
#   BLOQUE 5  Seleccion de camiones e intervalo prioritario.
#   BLOQUE 6  Cobertura geografica: red de flujo.
#   BLOQUE 7  Funcion objetivo nueva.
#   BLOQUE 8  Enganche con el agendamiento: Ventanas y ModeloConVentanas.
#   BLOQUE 9  Resultados para agendamiento_swap.py.
#
# Para integrarlo en otra version del agendamiento: se agregan los imports y las lineas de
# ejecutar() marcadas "# NUEVO" o "# CAMBIO", y se pegan los bloques 1 a 9 debajo. Del
# agendamiento se usa Agenda.trip, pred, beforewindow, delaywindow, service y nAnden (todo en
# leerJornada), las variables tf_, alp_ y gamma_PlP029_, y el itinerario que devuelve agendar.
####################################################################################################
import contenedor
import lectura
import agendamiento_modelador as modAg
from dateutil.relativedelta import relativedelta
from gurobipy import Model
import agendamiento_swap  # NUEVO
from gurobipy import GRB  # NUEVO
from gurobipy import quicksum  # NUEVO


####################################################################################################
# Codigo del profesor (agendamiento_.py): actualizarProgreso y ejecutar(), sin cambios salvo
# las 4 lineas "# NUEVO" y las 2 "# CAMBIO".
####################################################################################################

def actualizarProgreso(valor):
    pass


def ejecutar():
    contenedor.imprimirTitulo(" Ejecutando Agendamiento...")

    textPath = contenedor.Contenedor().datosEstandarizados.pathTmpHeuristica
    catalogoDFS = {}
    catalogoDFS["venta-traslado"] = lectura.leerCSV(
        textPath + "/venta-traslado.txt", 
        actualizarProgreso, 
        True
        )
    catalogoDFS["capacidades"] = lectura.leerCSV(
        textPath + "/capacidades.txt", 
        actualizarProgreso, 
        True
        )
    catalogoDFS["transportes-cabecera"] = lectura.leerCSV(
        textPath + "/transportes-cabecera.txt", 
        actualizarProgreso, 
        True
        )
    catalogoDFS["transportes-detalle"] = lectura.leerCSV(
        textPath + "/transportes-detalle.txt", 
        actualizarProgreso, 
        True
        )
    rutas = lectura.leerCSV(
        textPath + "/Rutas.txt", 
        actualizarProgreso, 
        False
        )


    hoy = contenedor.Contenedor().datosEstandarizados.fecha + relativedelta(days=-1)
    modAgenda = modAg.Agenda(contenedor.Contenedor().datosEstandarizados.pathLog)
    modAgenda.preparativos(
        rutas, 
        hoy
        )
    modVentanas = Ventanas()  # NUEVO (bloque 8)
    modVentanas.preparativos(catalogoDFS, modAgenda)  # NUEVO (bloque 8): sin reglas no hace nada


    if contenedor.Contenedor().datosEstandarizados.env == None:
        tm = ModeloConVentanas('ppl', modVentanas)  # CAMBIO (bloque 8): era Model('ppl')
    else:
        tm = ModeloConVentanas('ppl', modVentanas, env=contenedor.Contenedor().datosEstandarizados.env)  # CAMBIO (bloque 8)
    tm.setParam('LogFile', contenedor.Contenedor().datosEstandarizados.pathLog + '/Log-gurobi-agendamiento.log')
    tm.setParam('TimeLimit', contenedor.Contenedor().datosEstandarizados.tiempoLimite)
    itinerario = modAgenda.agendar(tm)


    mat1 = []
    mat2 = []

    for e in catalogoDFS["transportes-detalle"]:
        try:
            e[2] = itinerario[e[0], e[1]][0]
            e[3] = itinerario[e[0], e[1]][1]
            mat1.append(e)
        except:
            pass
        
        
    for e in catalogoDFS["capacidades"]:
        try:
            e[5] = itinerario[e[0], e[3]][0]
            e[6] = itinerario[e[0], e[3]][1]
            mat2.append(e)
        except:
            pass

    catalogoDFS["transportes-detalle"] = mat1
    catalogoDFS["capacidades"] = mat2

    contenedor.Contenedor().datosEstandarizados.catalogoDFS = catalogoDFS
    guardarSeleccion(modVentanas, tm, itinerario)  # NUEVO (bloque 9): camiones elegidos y esperas, para el SWAP
    agendamiento_swap.ejecutar()  # NUEVO: SWAP de pallets con el calendario fijo; sin reglas no hace nada


####################################################################################################
# Constantes y textos comunes
####################################################################################################

# Minutos: f = 0 son las 18:00 de D-1, como tf del agendamiento.
MINUTOS_DESDE_INICIO_HORIZONTE_A_D0 = 360
MINUTOS_POR_DIA = 1440

# Lo Miranda y los andenes de sus tres edificios, como en Agenda.
NODO_LO_MIRANDA = "PlP029"
ANDENES_POR_EDIFICIO = {"CERDO_FRESCO": "PlP029C", "POLLO_FRESCO": "PlP029A", "CONGELADO": "PlP029F"}
EDIFICIOS_LO_MIRANDA = tuple(ANDENES_POR_EDIFICIO)

CONGELADO = "CONGELADO"
REFRIGERADO = "REFRIGERADO"
INTERPLANTA = "interplanta"
PRIMARIO = "primario"

# Columnas de los archivos del DFS.
SD_CAMION, SD_PALLET, SD_MATERIAL, SD_ORIGEN, SD_DESTINO = 0, 2, 3, 4, 5
SD_SUPER, SD_CAJAS, SD_ID_NODO, SD_CUADRATURA = 6, 7, 8, 9

RUTAS_NODO, RUTAS_CAMION, RUTAS_SECTOR, RUTAS_ESTADO = 1, 3, 4, 5
RUTAS_CARGA, RUTAS_SEPARADOR, RUTAS_COLUMNA_8, RUTAS_PROVEEDORES = 6, 7, 8, 10

CAB_CAMION, CAB_TIPO, CAB_CLASIFICACION = 0, 1, 3


# Texto del estado de Gurobi para la consola.
def estadoGurobi(estado):
    if estado == GRB.OPTIMAL:
        return "optimo"
    if estado == GRB.TIME_LIMIT:
        return ("llego al Tiempo Limite de la ventana; la solucion puede no ser la optima "
                "(si falta, aumente el Tiempo Limite)")
    if estado == GRB.INTERRUPTED:
        return "Gurobi fue interrumpido"
    return "estado Gurobi " + str(estado)


# Minutos desde las 00:00 de D+0 como HH:MM.
def horaTexto(minutos):
    if minutos < 0:
        return "D-1 " + horaTexto(minutos + MINUTOS_POR_DIA)
    return "%02d:%02d" % (minutos // 60, minutos % 60)


####################################################################################################
# BLOQUE 1. Reglas de la hoja "Ventanas Material-Destino"
####################################################################################################
# reglas[idRegla] = [destino, desde, hasta, materiales], desde los datos que ya cargo el
# estandarizador.

# Una regla por destino y horario, con las horas en minutos.
def leerReglas():
    compartido = contenedor.Contenedor().datosEstandarizados
    reglas = {}
    for h in range(len(compartido.HVMDEST)):
        inicio = round(compartido.VENTANADESTINODESDE[h] * MINUTOS_POR_DIA)
        fin = round(compartido.VENTANADESTINOHASTA[h] * MINUTOS_POR_DIA)
        if fin < inicio:
            fin += MINUTOS_POR_DIA
        destino = compartido.JVMDEST[h]
        idRegla = destino + "_" + horaTexto(inicio).replace(":", "") + "_" + horaTexto(fin).replace(":", "")
        if idRegla not in reglas:
            reglas[idRegla] = [destino, inicio, fin, set()]
        reglas[idRegla][3].add(str(compartido.HVMDEST[h]))
    return reglas


# Avisa las filas de la hoja que no se usaron y las ventanas que cruzan la
# medianoche o duran 0 minutos.
def avisarHojaDeReglas(reglas):
    compartido = contenedor.Contenedor().datosEstandarizados
    filasHoja = len(contenedor.Contenedor().catalogo["Familia de Productos"]["Ventanas Material-Destino"])
    sinUso = compartido.VENTANADESTINOFILASSINUSO  # CAMBIO: una fila de Sector y Estado puede dar varios SKU
    if sinUso > 0:
        print(" AVISO: la hoja Ventanas Material-Destino tiene " + str(filasHoja) + " filas y " + str(sinUso)
              + " no generan regla. Tienen un material sin demanda, un destino que no es sucursal o venta "
              "directa con demanda, un Sector y Estado sin SKU con demanda en ese destino, o todos sus SKU "
              "quedaron en otra fila (una fila con SKU manda sobre una de grupo; entre iguales queda la ultima). "
              "El detalle esta en tmp/log/alertas-lectura.log.")
    for j in reglas:
        destino, desde, hasta, materiales = reglas[j]
        if hasta > MINUTOS_POR_DIA:
            print(" AVISO: la regla " + j + " cruza la medianoche (" + horaTexto(desde) + " a "
                  + horaTexto(hasta - MINUTOS_POR_DIA) + " del dia siguiente), porque 'Hasta las' es menor "
                  "que 'Desde las'.")
        if hasta == desde:
            print(" AVISO: la regla " + j + " dura 0 minutos: el camion debe llegar justo a las "
                  + horaTexto(desde) + ".")


# Detiene la corrida si un pallet queda en dos reglas.
def exigirUnaReglaPorPallet(palletsRegla, reglas):
    reglasDe = {}
    palletDe = {}
    for j in palletsRegla:
        for p in palletsRegla[j]:
            reglasDe.setdefault(p.clave, []).append(j)
            palletDe[p.clave] = p
    conflictos = [clave for clave in reglasDe if len(reglasDe[clave]) > 1]
    if len(conflictos) == 0:
        return
    detalle = []
    for clave in conflictos[:10]:
        materiales = sorted(set(m for m, cajas in palletDe[clave].lineas
                                for j in reglasDe[clave] if m in reglas[j][3]))
        detalle.append("pallet " + clave + " (materiales " + ", ".join(materiales) + ") en "
                       + " y ".join(reglasDe[clave]))
    raise ValueError(
        "Hoja Ventanas Material-Destino: " + str(len(conflictos)) + " pallet(s) del DFS llevan materiales de "
        "dos filas con el mismo destino y distinto horario, y un pallet no puede llegar en dos "
        "horarios. Use el mismo horario para esos materiales o deje solo una fila. "
        + "; ".join(detalle))


####################################################################################################
# BLOQUE 2. Datos de la jornada: viajes, materiales, pallets e itinerarios
####################################################################################################
# Reutiliza lo que ya esta en memoria: Agenda, catalogoDFS y el estandarizador. Solo los pallets
# se leen de SalidaDetalle.txt.

# Un pallet del plan DFS. itinerarioBase: como lo lleva el DFS ("D|camion" o
# "T|proveedor|nodo|receptor").
class Pallet:
    def __init__(self, clave, idPallet, camionBase, origen, destinoFinal, destinoComercial, lineas, filas,
                 itinerarioBase, bloqueado, kg, cajas, congelado, edificios):
        self.clave = clave
        self.idPallet = idPallet
        self.camionBase = camionBase
        self.origen = origen
        self.destinoFinal = destinoFinal
        self.destinoComercial = destinoComercial
        self.lineas = lineas
        self.filas = filas
        self.itinerarioBase = itinerarioBase
        self.bloqueado = bloqueado
        self.kg = kg
        self.cajas = cajas
        self.congelado = congelado
        self.edificios = edificios
        self.regla = None


# Una forma de llevar un pallet a su destino: directa o con un transbordo que Agenda ya
# conoce.
class Itinerario:
    def __init__(self, pallet, nombre, primerCamion, tramosPrimerCamion, segundoCamion, tramosSegundoCamion,
                 nodoTransbordo, llegada):
        self.pallet = pallet
        self.nombre = nombre
        self.id = pallet + "|" + nombre
        self.primerCamion = primerCamion
        self.tramosPrimerCamion = tramosPrimerCamion
        self.segundoCamion = segundoCamion
        self.tramosSegundoCamion = tramosSegundoCamion
        self.llegada = llegada
        self.camionFinal = segundoCamion or primerCamion
        self.tramos = (tuple((primerCamion, k) for k in tramosPrimerCamion)
                       + tuple((segundoCamion, k) for k in tramosSegundoCamion))
        self.transbordo = None
        if segundoCamion is not None:
            self.transbordo = (primerCamion, segundoCamion, nodoTransbordo)


# Edificios de Lo Miranda que usa una linea, con la clasificacion de Agenda.
def edificiosLoMiranda(sector, estado):
    sector = " ".join(sector.lower().split())
    if estado == CONGELADO:
        return {"CONGELADO"}
    if sector == "cerdo":
        return {"CERDO_FRESCO"}
    if sector == "pollo":
        return {"POLLO_FRESCO"}
    return set()


# Nodo donde se carga y nodo donde se descarga un pallet en un camion.
def extremosCadena(filas):
    origenes = set(fila[SD_ORIGEN] for fila in filas)
    destinos = set(fila[SD_DESTINO] for fila in filas)
    return next(iter(origenes - destinos)), next(iter(destinos - origenes))


# Rutas de los camiones de un itinerario.
def nombreRutas(nombre, trip):
    partes = nombre.split("|")
    if partes[0] == "D":
        return (tuple(trip[partes[1]]),)
    return (tuple(trip[partes[1]]), tuple(trip[partes[3]]))


# --------------------------------------------------------------------------------------------------
# Viajes, tipos de camion, materiales, consolidacion y pallets
# --------------------------------------------------------------------------------------------------

# Arma viajes, tipos de camion, materiales y pallets. Todo lo que se toma de Agenda esta aqui.
def leerJornada(modVentanas, catalogoDFS, modAgenda):
    compartido = contenedor.Contenedor().datosEstandarizados

    # De Agenda.
    modVentanas.multaAntes = modAgenda.beforewindow
    modVentanas.multaDespues = modAgenda.delaywindow
    modVentanas.servicio = modAgenda.service
    modVentanas.nAnden = modAgenda.nAnden
    # CAMBIO: grilla del agendamiento (desde la fuente del 26-11-2026, periodos de deltap minutos).
    modVentanas.minutosBloque = getattr(modAgenda, "deltap", 30)
    modVentanas.bloquesHorizonte = getattr(modAgenda, "n_periodos", 216)

    # Viajes: ruta y proveedores de Agenda; clasificacion y tipo de camion de la cabecera.
    modVentanas.trip = {}
    modVentanas.clasificacion = {}
    modVentanas.tipoCamion = {}
    modVentanas.pred = {}
    for fila in catalogoDFS["transportes-cabecera"]:
        v = fila[CAB_CAMION]
        modVentanas.trip[v] = modAgenda.trip[int(v)]
        modVentanas.clasificacion[v] = fila[CAB_CLASIFICACION]
        modVentanas.tipoCamion[v] = fila[CAB_TIPO]
        modVentanas.pred[v] = modAgenda.pred[int(v)][1:]

    # Tipos de camion, como logistica_modelo.py.
    modVentanas.cap = {}
    modVentanas.kg = {}
    modVentanas.mincap = {}
    modVentanas.maxcap = {}
    for k in range(len(compartido.K)):
        modVentanas.cap[compartido.K[k]] = compartido.CAP[k]
        modVentanas.kg[compartido.K[k]] = compartido.KG[k]
        modVentanas.mincap[compartido.K[k]] = compartido.MinPallets[k]
        modVentanas.maxcap[compartido.K[k]] = compartido.MaxPallets[k]

    # Materiales, como logistica_modelo.py. El congelado va por familia, como en el DFS.
    modVentanas.pesocaja = {}
    modVentanas.cajaspallet = {}
    for h in range(len(compartido.HPESO)):
        modVentanas.pesocaja[compartido.HPESO[h]] = compartido.PESOCAJA[h]
        modVentanas.cajaspallet[compartido.HPESO[h]] = compartido.CAJASPALLET[h]
    familiaDe = {}
    for f in compartido.w:
        for h in compartido.w[f]:
            familiaDe[h] = f
    primero = {}
    for h in sorted(compartido.materiales, key=str):
        if compartido.materiales[h].estaEnDemanda and familiaDe.get(h) is not None:
            primero.setdefault(familiaDe[h], compartido.materiales[h])
    modVentanas.estado = {}
    for h in compartido.materiales:
        referencia = primero.get(familiaDe.get(h), compartido.materiales[h])
        if str(referencia.estado).strip().lower() == "congelado":
            modVentanas.estado[h] = CONGELADO
        else:
            modVentanas.estado[h] = REFRIGERADO

    # Consolidacion: plantas Hub y Calzado.
    modVentanas.hubs = set(compartido.tipoNodoVar.get("Hub", {}).values())
    modVentanas.calzados = set((str(h), j) for h, j in compartido.calzados if j is not None)
    modVentanas.calzados2 = set(str(h) for h in compartido.calzados2)

    # Pallets.
    detalle = lectura.leerCSV(compartido.pathTmpHeuristica + "/SalidaDetalle.txt", actualizarProgreso, True)
    modVentanas.pallets = reconstruirPallets(modVentanas, list(detalle))


# --------------------------------------------------------------------------------------------------
# Pallets fisicos desde SalidaDetalle.txt
# --------------------------------------------------------------------------------------------------

# Pallets de SalidaDetalle.txt. Un pallet transbordado une la etapa del proveedor con la del
# receptor que lo declara en pred.
def reconstruirPallets(modVentanas, filas):
    grupos = {}
    for indice in range(len(filas)):
        fila = filas[indice]
        grupos.setdefault((fila[SD_CAMION], fila[SD_PALLET]), []).append((indice + 1, fila))
    etapas = []
    for (v, idPallet) in grupos:
        filasEtapa = grupos[v, idPallet]
        campos = [fila for indice, fila in filasEtapa]
        origen, destino = extremosCadena(campos)
        lineas = [(fila[SD_MATERIAL], int(fila[SD_CAJAS])) for fila in campos if fila[SD_ORIGEN] == origen]
        comerciales = set(fila[SD_ID_NODO].strip() or destino for fila in campos)
        destinoComercial = destino
        if len(comerciales) == 1:
            destinoComercial = next(iter(comerciales))
        etapas.append([v, idPallet, origen, destino, destinoComercial, lineas, filasEtapa, idPallet == "-100"])

    def identidad(etapa):
        return (etapa[1], etapa[4], tuple(sorted(etapa[5])))

    porIdentidad = {}
    for etapa in etapas:
        porIdentidad.setdefault(identidad(etapa), []).append(etapa)
    pallets = []
    unidas = set()
    for proveedor in etapas:
        if modVentanas.clasificacion[proveedor[0]] != INTERPLANTA:
            continue
        receptores = [etapa for etapa in porIdentidad[identidad(proveedor)]
                      if etapa is not proveedor and modVentanas.clasificacion[etapa[0]] == PRIMARIO
                      and etapa[2] == proveedor[3] and proveedor[0] in modVentanas.pred[etapa[0]]]
        if len(receptores) == 0:
            continue
        receptor = receptores[0]
        unidas.add(id(proveedor))
        unidas.add(id(receptor))
        pallets.append(nuevoPallet(modVentanas, 
            proveedor[0] + "+" + receptor[0] + ":" + proveedor[1], proveedor[1], receptor[0], proveedor[2],
            receptor[3], receptor[4], proveedor[5], proveedor[6] + receptor[6],
            "T|" + proveedor[0] + "|" + proveedor[3] + "|" + receptor[0], proveedor[7] or receptor[7]))
    for etapa in etapas:
        if id(etapa) in unidas:
            continue
        pallets.append(nuevoPallet(modVentanas, 
            etapa[0] + ":" + etapa[1], etapa[1], etapa[0], etapa[2], etapa[3], etapa[4], etapa[5], etapa[6],
            "D|" + etapa[0], etapa[7]))
    return pallets


# Crea un Pallet con sus kilos, cajas, estado y edificios.
def nuevoPallet(modVentanas, clave, idPallet, camionBase, origen, destinoFinal, destinoComercial, lineas, filas,
                itinerarioBase, bloqueado):
    materiales = contenedor.Contenedor().datosEstandarizados.materiales
    kg = float(sum(c * modVentanas.pesocaja[int(m)] for m, c in lineas))
    cajas = sum(c for m, c in lineas)
    estados = set()
    edificios = set()
    for m, c in lineas:
        estados.add(modVentanas.estado[int(m)])
        edificios |= edificiosLoMiranda(materiales[int(m)].sector, modVentanas.estado[int(m)])
    return Pallet(clave, idPallet, camionBase, origen, destinoFinal, destinoComercial, lineas, filas,
                  itinerarioBase, bloqueado, kg, cajas, estados == {CONGELADO}, tuple(sorted(edificios)))


# --------------------------------------------------------------------------------------------------
# Itinerarios permitidos A_p
# --------------------------------------------------------------------------------------------------

# Tramos del viaje v entre origen y destino, o None.
def tramosEntre(modVentanas, v, origen, destino):
    ruta = modVentanas.trip[v]
    if origen not in ruta:
        return None
    inicio = ruta.index(origen)
    if destino not in ruta[inicio + 1:]:
        return None
    fin = ruta.index(destino, inicio + 1)
    return tuple(range(inicio, fin))


# Viajes que pasan por el origen y despues por el destino del pallet.
def itinerariosDirectos(modVentanas, p, conHorario):
    lista = []
    for v in modVentanas.trip:
        if p.bloqueado and v != p.camionBase:
            continue
        if modVentanas.clasificacion[v] == PRIMARIO and p.destinoFinal.startswith("Pl"):
            continue
        tramos = tramosEntre(modVentanas, v, p.origen, p.destinoFinal)
        if tramos is None:
            continue
        llegada = None
        if conHorario:
            llegada = modVentanas.horarios[v][p.destinoFinal][0]
        lista.append(Itinerario(p.clave, "D|" + v, v, tramos, None, (), None, llegada))
    return lista


# Transbordos que Agenda ya conoce (pred), en plantas Hub.
def itinerariosTransbordo(modVentanas, p, receptores, servicioMinimo, conHorario):
    lista = []
    if p.bloqueado and not p.itinerarioBase.startswith("T|"):
        return lista
    for m, cajas in p.lineas:
        if m in modVentanas.calzados2 or (m, p.destinoFinal) in modVentanas.calzados:
            return lista
    for v in modVentanas.trip:
        if modVentanas.clasificacion[v] != INTERPLANTA:
            continue
        if p.origen not in modVentanas.trip[v] or len(modVentanas.trip[v]) < 2:
            continue
        nodo = modVentanas.trip[v][1]
        if not nodo.startswith("Pl") or nodo == p.destinoFinal or nodo not in modVentanas.hubs:
            continue
        tramosProveedor = tramosEntre(modVentanas, v, p.origen, nodo)
        if tramosProveedor is None:
            continue
        for r in receptores.get(v, []):
            tramosReceptor = tramosEntre(modVentanas, r, nodo, p.destinoFinal)
            if tramosReceptor is None:
                continue
            nombre = "T|" + v + "|" + nodo + "|" + r
            if p.bloqueado and nombre != p.itinerarioBase:
                continue
            llegada = None
            if conHorario:
                llega, sale = modVentanas.horarios[v][nodo]
                if nodo in servicioMinimo:
                    sale = llega + servicioMinimo[nodo]
                if sale > modVentanas.horarios[r][nodo][0]:
                    continue
                llegada = modVentanas.horarios[r][p.destinoFinal][0]
            lista.append(Itinerario(p.clave, nombre, v, tramosProveedor, r, tramosReceptor, nodo, llegada))
    return lista


# Itinerarios de cada pallet, solo en camiones con las mismas rutas que le dio el DFS. Sin
# horario los usan DIM y la ventana; con horario, el SWAP.
def itinerariosPermitidos(modVentanas, pallets, servicioMinimo, conHorario):
    receptores = {}
    for v in modVentanas.trip:
        if modVentanas.clasificacion[v] == PRIMARIO:
            for proveedor in dict.fromkeys(modVentanas.pred[v]):
                receptores.setdefault(proveedor, []).append(v)
    A = {}
    for p in pallets:
        rutasDFS = nombreRutas(p.itinerarioBase, modVentanas.trip)
        A[p.clave] = [it for it in itinerariosDirectos(modVentanas, p, conHorario)
                      + itinerariosTransbordo(modVentanas, p, receptores, servicioMinimo, conHorario)
                      if nombreRutas(it.nombre, modVentanas.trip) == rutasDFS]
    return A


####################################################################################################
# BLOQUE 3. Carga fisica de un tramo (DIM y agendamiento_swap.py)
####################################################################################################
# Peso, posiciones, pares congelados y pared movil, con las variables de logistica_modelo.py.

# Restricciones de carga de un tramo. usado: B_v en DIM; None en el SWAP.
def agregarCargaTramo(m, carga, cap, kg, mincap, maxcap, etiqueta, usado=None):
    P = cap
    M = 3 * P
    on = 1 if usado is None else usado
    m.addConstr(quicksum(p.kg * x for p, x in carga) <= kg * on, name="peso[%s]" % etiqueta)
    congelados = quicksum(x for p, x in carga if p.congelado)
    refrigerados = quicksum(x for p, x in carga if not p.congelado)

    zc = m.addVar(vtype=GRB.INTEGER, ub=P // 2, name="zc[%s]" % etiqueta)  # pares congelados
    zM = m.addVar(vtype=GRB.INTEGER, ub=P // 2, name="zM[%s]" % etiqueta)  # pares tras pared movil
    zN = m.addVar(vtype=GRB.INTEGER, ub=P // 2, name="zN[%s]" % etiqueta)  # pares sin pared
    zI = m.addVar(vtype=GRB.BINARY, name="zI[%s]" % etiqueta)  # usa pared movil
    zF = m.addVar(vtype=GRB.BINARY, name="zF[%s]" % etiqueta)  # todo congelado
    if usado is not None:
        m.addConstr(zc <= P // 2 * usado)
    m.addConstr(congelados <= 2 * zc)
    m.addConstr(zc <= zM + zN)
    m.addConstr(zM <= M * zI)
    m.addConstr(zN <= M * (1 - zI))
    if mincap > 2 or maxcap < cap:
        m.addConstr(zN == 0)
        m.addConstr(2 * zM >= mincap * zI)
        m.addConstr(2 * zM >= P - M * (1 - zF))
        m.addConstr(2 * zM <= P - (P - maxcap) * (1 - zF))
        m.addConstr(zF <= zI)
        sinPared = 0
    else:
        m.addConstr(zM == 0)
        m.addConstr(zI == 0)
        m.addConstr(zF == 0)
        sinPared = P
    m.addConstr(2 * zN <= sinPared * on)
    m.addConstr(refrigerados + 2 * (zM + zN) <= P * on)


####################################################################################################
# BLOQUE 4. Dimensionamiento (DIM): camiones minimos de una regla
####################################################################################################

# Minimo de camiones que necesita la carga de una regla (N_j).
def camionesMinimos(idRegla, pallets, alcanzables, candidatos, modVentanas, env, tiempoLimite):
    if len(pallets) == 0:
        return 0, []
    m = Model("dim_" + idRegla, env=env)
    m.Params.OutputFlag = 0
    m.Params.TimeLimit = tiempoLimite
    B = {}
    for v in candidatos:
        B[v] = m.addVar(vtype=GRB.BINARY, name="B_%s" % v)
    carga = {}
    for v in candidatos:
        carga[v] = []
    E = []
    sinConexion = []
    for p in pallets:
        Ep = []
        for v in candidatos:
            if v in alcanzables.get(p.clave, ()):
                e = m.addVar(vtype=GRB.BINARY, name="E_%s_%s" % (p.clave, v))
                m.addConstr(e <= B[v])
                carga[v].append((p, e))
                Ep.append(e)
        if len(Ep) > 0:
            m.addConstr(quicksum(Ep) <= 1)
            E += Ep
        else:
            sinConexion.append(p.clave)
    m.addConstr(quicksum(E) == len(pallets) - len(sinConexion))
    for v in candidatos:
        k = modVentanas.tipoCamion[str(v)]
        agregarCargaTramo(m, carga[v], modVentanas.cap[k], modVentanas.kg[k], modVentanas.mincap[k],
                          modVentanas.maxcap[k], "dim_%s" % v, usado=B[v])
    m.setObjective(quicksum(B.values()), GRB.MINIMIZE)
    m.optimize()
    if m.SolCount == 0:
        raise RuntimeError("Regla " + idRegla + ": el calculo de camiones minimos termino sin solucion ("
                           + estadoGurobi(m.Status) + "). Aumente el Tiempo Limite.")
    if m.Status != GRB.OPTIMAL:
        print(" AVISO: regla " + idRegla + ": el calculo de camiones minimos llego al Tiempo Limite; "
              "se usa la mejor cantidad encontrada, que puede ser mayor que la minima.")
    return round(sum(b.X for b in B.values())), sinConexion


####################################################################################################
# BLOQUE 5. Seleccion de camiones e intervalo prioritario
####################################################################################################

# Elige N_j camiones por regla y les pide llegar en el horario, con las multas de la ventana
# normal de Agenda.
def agregarSeleccionEIntervalo(tm, modVentanas):
    H = {}
    multa = 0
    for j in modVentanas.reglas:
        destino, desde, hasta, materiales = modVentanas.reglas[j]
        for v in modVentanas.candidatos[j]:
            f = tm.getVarByName("tf_%s_%s" % (destino, v))
            H[j, v] = h = tm.addVar(vtype=GRB.BINARY, name="H_%s_%s" % (j, v))
            antes = tm.addVar(name="eps_menos_%s_%s" % (j, v))
            despues = tm.addVar(name="eps_mas_%s_%s" % (j, v))
            tm.addGenConstrIndicator(h, True, f >= desde + MINUTOS_DESDE_INICIO_HORIZONTE_A_D0 - antes)
            tm.addGenConstrIndicator(h, True, f <= hasta + MINUTOS_DESDE_INICIO_HORIZONTE_A_D0 + despues)
            tm.addGenConstrIndicator(h, False, antes == 0)
            tm.addGenConstrIndicator(h, False, despues == 0)
            multa += modVentanas.multaAntes[destino] * antes + modVentanas.multaDespues[destino] * despues
        tm.addConstr(quicksum(H[j, v] for v in modVentanas.candidatos[j]) == modVentanas.nCamiones[j],
                     name="N_%s" % j)
    return H, multa


####################################################################################################
# BLOQUE 6. Cobertura geografica: red de flujo de la carga prioritaria
####################################################################################################

# Agrupa los pallets de una regla por origen y caminos.
def gruposDeOrigen(pallets, itinerarios, cap, tipoCamion):
    grupos = {}
    capacidad = {}
    for p in pallets:
        caminos = set()
        for it in itinerarios[p.clave]:
            tramos = tuple((int(v), k) for v, k in it.tramos)
            caminos.add((int(it.camionFinal), tramos))
            for v, k in tramos:
                capacidad[v, k] = cap[tipoCamion[str(v)]]
        orden = tuple(sorted(caminos))
        grupos[p.origen, orden] = grupos.get((p.origen, orden), 0) + 1
    ordenados = sorted(grupos.items(), key=lambda g: (g[0][0], list(g[0][1])))
    return [(cantidad, caminos) for (origen, caminos), cantidad in ordenados], capacidad


# Flujo de cada origen a los camiones elegidos sin pasar la capacidad de los tramos; F_oS es la
# carga sin cupo.
def agregarRedDeFlujo(tm, modVentanas, H):
    sinCupo = []
    usoTramo = {}
    for j in modVentanas.reglas:
        for g in range(len(modVentanas.grupos[j])):
            pallets, caminos = modVentanas.grupos[j][g]
            F_oS = tm.addVar(ub=pallets, name="F_sumidero_%s_%s" % (j, g))
            sinCupo.append(F_oS)
            flujosGrupo = []
            for k in range(len(caminos)):
                viajeFinal, tramos = caminos[k]
                if (j, viajeFinal) not in H:
                    continue
                F = tm.addVar(ub=pallets, name="F_%s_%s_%s" % (j, g, k))
                tm.addConstr(F <= pallets * H[j, viajeFinal])
                for tramo in tramos:
                    usoTramo.setdefault(tramo, []).append(F)
                flujosGrupo.append(F)
            tm.addConstr(quicksum(flujosGrupo) + F_oS == pallets)
    for tramo in usoTramo:
        tm.addConstr(quicksum(usoTramo[tramo]) <= modVentanas.capacidadTramo[tramo],
                     name="cap_%s_%s" % (tramo[0], tramo[1]))
    return sinCupo


####################################################################################################
# BLOQUE 7. Funcion objetivo nueva (lexicografica)
####################################################################################################

# Primero minimiza la carga sin cupo; despues, el costo horario del agendamiento mas las multas.
def agregarObjetivoLexicografico(tm, costoHorario, multa, sinCupo):
    tm.ModelSense = GRB.MINIMIZE
    tm.setObjectiveN(quicksum(sinCupo), 0, priority=2, abstol=0, reltol=0, name="sin_cupo")
    tm.setObjectiveN(costoHorario + multa, 1, priority=1, abstol=0, reltol=0, name="costo_horario")
    nivel0 = tm.getMultiobjEnv(0)
    nivel0.setParam("MIPGap", 0)
    nivel0.setParam("MIPGapAbs", 0)


####################################################################################################
# BLOQUE 8. Enganche con el agendamiento del profesor
####################################################################################################

# Como Agenda: se crea y se llama a preparativos. Guarda los datos de las reglas para el
# modelo y el SWAP.
class Ventanas():
    def __init__(self):
        self.reglas = {}
        self.palletsRegla = {}
        self.nCamiones = {}
        self.candidatos = {}
        self.grupos = {}
        self.capacidadTramo = {}
        self.seleccion = {}
        self.itinerario = {}
        self.alp = {}
        self.gammaLoMiranda = {}
        self.H = None
        contenedor.Contenedor().datosEstandarizados.prioridadesAgendamiento = self


    # Lee las reglas y, si hay, la jornada, los grupos de origen y N_j de cada regla.
    def preparativos(self, catalogoDFS, modAgenda):
        compartido = contenedor.Contenedor().datosEstandarizados
        self.reglas = leerReglas()
        if len(self.reglas) > 0:
            leerJornada(self, catalogoDFS, modAgenda)
            for j in self.reglas:
                destino, desde, hasta, materiales = self.reglas[j]
                self.palletsRegla[j] = [p for p in self.pallets if p.destinoFinal == destino and
                                        any(m in materiales for m, cajas in p.lineas)]
            exigirUnaReglaPorPallet(self.palletsRegla, self.reglas)
            print(" Reglas prioritarias en la hoja Ventanas Material-Destino: " + str(len(self.reglas)))
        avisarHojaDeReglas(self.reglas)
        for j in self.reglas:
            destino, desde, hasta, materiales = self.reglas[j]
            pallets = self.palletsRegla[j]
            itinerarios = itinerariosPermitidos(self, pallets, {}, False)  # bloque 2
            self.grupos[j], capacidadRegla = gruposDeOrigen(pallets, itinerarios, self.cap, self.tipoCamion)  # bloque 6
            self.candidatos[j] = tuple(int(v) for v in self.trip if self.clasificacion[v] == PRIMARIO
                                       and destino in self.trip[v])
            alcanzables = {}
            for p in pallets:
                alcanzables[p.clave] = set(int(it.camionFinal) for it in itinerarios[p.clave])
            self.nCamiones[j], sinConexion = camionesMinimos(j, pallets, alcanzables, self.candidatos[j], self,
                                                             compartido.env, compartido.tiempoLimite)  # bloque 4
            self.capacidadTramo.update(capacidadRegla)
            aviso = ""
            if len(sinConexion) > 0:
                aviso = "; " + str(len(sinConexion)) + " pallets sin camion candidato"
            print("  " + j + ": destino " + destino + ", " + horaTexto(desde) + "-" + horaTexto(hasta)
                  + ", materiales " + ", ".join(sorted(materiales)) + ": " + str(len(pallets)) + " pallets, N = "
                  + str(self.nCamiones[j]) + " de " + str(len(self.candidatos[j])) + " camiones candidatos" + aviso)
            if len(pallets) == 0:
                print(" AVISO: la regla " + j + " no tiene pallets en el plan del DFS: ningun pallet lleva esos "
                      "materiales a ese destino. No cambia nada.")
            elif len(sinConexion) > 0:
                print(" AVISO: " + str(len(sinConexion)) + " pallets de la regla " + j + " no pueden llegar en "
                      "ningun camion primario que visite el destino; su resultado queda en reglas-prioritarias.xls.")


# Model('ppl') que agrega los bloques 5, 6 y 7 justo antes de resolver; sin reglas resuelve el
# modelo del profesor tal cual.
class ModeloConVentanas(Model):
    def __init__(self, nombre, modVentanas, env=None):
        super().__init__(nombre, env=env)
        self._ventanas = modVentanas

    def optimize(self):
        modVentanas = self._ventanas
        if len(modVentanas.reglas) == 0:
            super().optimize()
            return
        self.update()
        costoHorario = self.getObjective()
        modVentanas.H, multa = agregarSeleccionEIntervalo(self, modVentanas)  # bloque 5
        sinCupo = agregarRedDeFlujo(self, modVentanas, modVentanas.H)  # bloque 6
        agregarObjetivoLexicografico(self, costoHorario, multa, sinCupo)  # bloque 7
        super().optimize()
        if self.SolCount == 0 and self.Status not in (GRB.INFEASIBLE, GRB.INF_OR_UNBD):
            raise RuntimeError("Agendamiento sin solucion: " + estadoGurobi(self.Status) + ".")


####################################################################################################
# BLOQUE 9. Resultados para agendamiento_swap.py
####################################################################################################

# Guarda el itinerario, las esperas, gamma de Lo Miranda y los camiones elegidos.
def guardarSeleccion(modVentanas, tm, itinerario):
    if len(modVentanas.reglas) == 0:
        return
    modVentanas.itinerario = itinerario
    for v, nodo in itinerario:
        modVentanas.alp[v, nodo] = tm.getVarByName("alp_%s_%s" % (nodo, v)).X
    for bloque in range(modVentanas.bloquesHorizonte):  # CAMBIO: antes 216 (grilla de 30 min)
        variable = tm.getVarByName("gamma_%s_%s" % (NODO_LO_MIRANDA, bloque))
        if variable is not None:
            modVentanas.gammaLoMiranda[bloque] = round(variable.X)
    for j in modVentanas.reglas:
        modVentanas.seleccion[j] = set(str(v) for v in modVentanas.candidatos[j] if modVentanas.H[j, v].X > 0.5)
    informarSeleccion(modVentanas, tm)


# Imprime el resultado del agendamiento con reglas.
def informarSeleccion(modVentanas, tm):
    niveles = []
    for i in range(tm.NumObj):
        tm.Params.ObjNumber = i
        niveles.append(tm.ObjNVal)
    print(" Agendamiento con reglas: " + estadoGurobi(tm.Status) + "; carga sin cupo " + format(niveles[0], "g")
          + " pallets; costo horario " + format(niveles[1], ",.0f"))
    for j in modVentanas.reglas:
        destino = modVentanas.reglas[j][0]
        texto = ", ".join(v + " (" + horaTexto(int(modVentanas.itinerario[v, destino][0]) // 60) + ")"
                          for v in sorted(modVentanas.seleccion[j], key=int))
        print("  " + j + ": camiones elegidos " + (texto or "ninguno"))
    reglas = list(modVentanas.reglas)
    for i in range(len(reglas)):
        for b in reglas[i + 1:]:
            a = reglas[i]
            comunes = modVentanas.seleccion[a] & modVentanas.seleccion[b]
            destinoA, desdeA, hastaA, materialesA = modVentanas.reglas[a]
            destinoB, desdeB, hastaB, materialesB = modVentanas.reglas[b]
            if destinoA == destinoB and len(comunes) > 0 and (hastaA < desdeB or hastaB < desdeA):
                print(" AVISO: el camion " + ", ".join(sorted(comunes, key=int)) + " quedo elegido en " + a
                      + " y en " + b + ", cuyos horarios no se tocan: solo puede cumplir uno. Cada regla se "
                      "dimensiona por separado.")
