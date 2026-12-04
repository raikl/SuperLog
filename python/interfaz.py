# -*- coding: utf-8 -*-
from PyQt5.QtWidgets import QMainWindow, QApplication, QMessageBox, QVBoxLayout
from PyQt5.QtCore import QThread, QObject
from PyQt5.QtGui import QPixmap
from PyQt5 import QtCore
from PyQt5 import uic
from functools import partial
from enum import StrEnum
import PyQt5
import os
import sys
import version
import contenedor
import formulario
import lectura
import gestor



class ItemsCatalogo(StrEnum):
    CAJAS_PALLET = "Cajas Pallet"
    FAMILIA_DE_PRODUCTOS = "Familia de Productos"
    MAESTRO_MATERIALES = "Maestro Materiales"
    NODOS = "Nodos"
    TARIFAS = "Tarifas"
    COMPARTIDOS = "Compartidos"
    PROD_NO_CONSOLIDA = "Prod. No Consolida"
    COSTO_PRODUCCION = "Costo Producción"
    DEMANDA = "Demanda"
    PRECIO_VENTA = "Precio Venta"
    STOCK = "Stock"
    SET = "Set"
    PLANILLA_DE_RUTAS = "Planilla de Rutas"
    PLANILLA_DE_INDICADORES = "Planilla de Indicadores"
    PLANILLA_DE_DETALLE_CARGA = "Planilla de Detalle Carga"
    LICENCIA = "Licencia"
    CARPETA_DE_SALIDA = "Carpeta de Salida"
    TIEMPO_LIMITE = "Tiempo Límite"
    FECHA = "Fecha"
    CON_CUADRATURA = "Con Cuadratura"



class Consola(QObject):
        agregarTexto = QtCore.pyqtSignal(str)
        linea = ""

        def write(self, texto):
            self.linea += texto
            if texto.endswith('\n'):
                self.agregarTexto.emit(contenedor.Contenedor().colorActualLog + str(self.linea).replace(" ","&nbsp;") + contenedor.bcolors.ENDC)
                self.linea = ""

        def flush(self):
            pass


class InyectorPorArrantre():
    def __init__(self, elemento, activador, asociacionLineEdit):
        self.elemento = elemento
        #self.elemento.setDragEnabled(True)
        self.elemento.dragEnterEvent = self._dragEnterEvent
        self.elemento.dragMoveEvent = self._dragMoveEvent
        self.elemento.dropEvent = self._dropEvent
        self.activador = activador
        self.asociacionLineEdit = asociacionLineEdit

    def _dragEnterEvent( self, event ):
        data = event.mimeData()
        urls = data.urls()
        if ( urls and urls[0].scheme() == 'file' ):
            event.acceptProposedAction()

    def _dragMoveEvent( self, event ):
        data = event.mimeData()
        urls = data.urls()
        if ( urls and urls[0].scheme() == 'file' ):
            event.acceptProposedAction()

    def _dropEvent( self, event ):
        data = event.mimeData()
        urls = data.urls()
        if ( urls and urls[0].scheme() == 'file' ):
            # for some reason, this doubles up the intro slash
            for url in urls:
                filepath = str(url.path())[1:]
                filename = os.path.basename(os.path.normpath(filepath))
                for line in self.asociacionLineEdit:
                    if filename.startswith(line[0]):
                        line[1].setText(filepath)
                        self.activador(line[2], filepath)
 

# Carga UI
form_class = uic.loadUiType("interfaz.ui")[0]  

# Variable para activar funcionalidades de desarrollo
esDesarrollo = False#True


class Interfaz(QMainWindow, form_class):    
    def agregarTextoConsola(self, texto):
        self.textEdit.insertHtml(texto.replace("\n","<br>"))
        self.textEdit.verticalScrollBar().setValue(self.textEdit.verticalScrollBar().maximum()) # Auto-scroll


    def __init__(self, parent=None):
        QMainWindow.__init__(self, parent)
        self.esPrimeraVez = True
        self.setupUi(self)
        self.setWindowTitle(self.windowTitle() + " (VER." + version.val + ")")

        self.cout = Consola()
        self.cout.agregarTexto.connect(self.agregarTextoConsola)        
        originalStdout = sys.stdout
        sys.stdout = self.cout

        self.form = formulario.Formulario(self)
        asociacionLineEdit = [
            ["Cajas-pallet", self.lineEdit_12, ItemsCatalogo.CAJAS_PALLET],
            ["Familia de productos", self.lineEdit_11, ItemsCatalogo.FAMILIA_DE_PRODUCTOS],
            ["Maestro Materiales", self.lineEdit_10, ItemsCatalogo.MAESTRO_MATERIALES],
            ["Nodos", self.lineEdit_9, ItemsCatalogo.NODOS],
            ["Tarifas", self.lineEdit_8, ItemsCatalogo.TARIFAS],
            ["Compartidos", self.lineEdit_7, ItemsCatalogo.COMPARTIDOS],
            ["Calzado", self.lineEdit_6, ItemsCatalogo.PROD_NO_CONSOLIDA],
            ["Costo", self.lineEdit_5, ItemsCatalogo.COSTO_PRODUCCION],
            ["Abastecimiento", self.lineEdit_4, ItemsCatalogo.DEMANDA],
            ["Precio", self.lineEdit_3, ItemsCatalogo.PRECIO_VENTA],
            ["Stock", self.lineEdit_2, ItemsCatalogo.STOCK],
            ["Set", self.lineEdit, ItemsCatalogo.SET],
        ]
        InyectorPorArrantre(self.groupBox, self.form.leerArchivoXLSX, asociacionLineEdit)

        self.form.agregarSeleccionArchivoXLSX(
                                    ItemsCatalogo.CAJAS_PALLET, 
                                    self.lineEdit_12, 
                                    self.toolButton, 
                                    self.progressBar_2, 
                                    [
                                        [
                                            "Consolidado",                                          #Nombre Lengueta o hoja del excel
                                            0,                                                      #Línea con los nombres de las cabeceras
                                            [
                                                "Material", 
                                                "Cajas/Pallet"
                                                ],                           #Nombres de las cabeceras de las columnas seleccionadas
                                            [
                                                lectura.TipoDato.INT, 
                                                lectura.TipoDato.INT
                                                ],           #Tipos de datos de las columnas seleccionadas
                                            1,                                                      #Línea desde la que comienza a leer                                            
                                            [0, 2]                                                  #posiciones de las columnas que almacenará (Ej: 0 es la columna A, 1 es la columna B,...)
                                        ],
                                        [
                                            "Cajaspalletdest",                                      #Nombre Lengueta o hoja del excel
                                            0,                                                      #Línea con los nombres de las cabeceras
                                            [
                                                "Material",
                                                "Destino", 
                                                "Cajas/Pallet"
                                                ],                           #Nombres de las cabeceras de las columnas seleccionadas
                                            [
                                                lectura.TipoDato.INT,
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.INT
                                                ],           #Tipos de datos de las columnas seleccionadas
                                            1,                                                      #Línea desde la que comienza a leer
                                            [0, 2, 3]                                                  #posiciones de las columnas que almacenará (Ej: 0 es la columna A, 1 es la columna B,...)
                                        ]                                        
                                    ])

        self.form.agregarSeleccionArchivoXLSX(
                                    ItemsCatalogo.FAMILIA_DE_PRODUCTOS, 
                                    self.lineEdit_11, 
                                    self.toolButton_2, 
                                    self.progressBar_3, 

                                    [
                                        [
                                            "Familias",              
                                            0,                          
                                            [
                                                "Familia", 
                                                "Estado", 
                                                "Sector", 
                                                "Pallet Congelado"
                                                ],
                                            [
                                                lectura.TipoDato.INT, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING
                                                ],
                                            1,
                                            [0, 1, 2, 3]                      
                                        ],
                                        [
                                            "Ventanas Material-Destino",              
                                            0,                          
                                            [
                                                "ID Material", 
                                                "Nombre Material",
                                                "Sector", 
                                                "Estado",                                                 
                                                "ID Nodo destino",
                                                "Desde las",
                                                "Hasta las"
                                                ],
                                            [
                                                lectura.TipoDato.INT_VACIO,      # CAMBIO: vacio = regla por Sector y Estado
                                                lectura.TipoDato.STRING_VACIO,   # CAMBIO
                                                lectura.TipoDato.STRING_VACIO,   # CAMBIO
                                                lectura.TipoDato.STRING_VACIO,   # CAMBIO
                                                lectura.TipoDato.STRING,
                                                lectura.TipoDato.TIME,
                                                lectura.TipoDato.TIME
                                                ],
                                            1,
                                            [0, 1, 2, 3, 4, 5, 6]                      
                                        ]

                                    ])

        self.form.agregarSeleccionArchivoXLSX(
                                    ItemsCatalogo.MAESTRO_MATERIALES, 
                                    self.lineEdit_10, 
                                    self.toolButton_3, 
                                    self.progressBar_4, 

                                    [
                                        [
                                            "TD",              
                                            0,                          
                                            [
                                                "Material", 
                                                "Texto breve de material", 
                                                "Sector", 
                                                "Cod Estado", 
                                                "Vida Util", 
                                                "Kilos por Caja", 
                                                "Estado", 
                                                "Consumo",
                                                "Labor/Oficina"
                                                ],
                                            [
                                                lectura.TipoDato.INT, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.INT, 
                                                lectura.TipoDato.INT, 
                                                lectura.TipoDato.FLOAT, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING,
                                                lectura.TipoDato.STRING
                                                ],
                                            1,
                                            [0, 1, 3, 17, 18, 19, 20, 21, 24]                      
                                        ]
                                    ])


        self.form.agregarSeleccionArchivoXLSX(
                                    ItemsCatalogo.NODOS, 
                                    self.lineEdit_9, 
                                    self.toolButton_4, 
                                    self.progressBar_5, 

                                    [
                                        [
                                            "Nodos",              
                                            0,                          
                                            [
                                                "Tipo Centro", 
                                                "Centro", 
                                                "Centro2", 
                                                "Nodo", 
                                                "ZDMO",
                                                "Longitud",
                                                "Latitud",
                                                "Ventana [A]",
                                                "Ventana [B]",
                                                "TCarga",
                                                "TDescarga",
                                                "Andenes",
                                                "Multa Mas 2Hr /por hr",
                                                "Multa Fuera Ventana / por hr",
                                                "Costo infactibilidad (en plantas)",
                                                "Costo Cambiar Ventana / por hora",
                                                "0:00:00",
                                                "1:00:00",
                                                "2:00:00",
                                                "3:00:00",
                                                "4:00:00",
                                                "5:00:00",
                                                "6:00:00",
                                                "7:00:00",
                                                "8:00:00",
                                                "9:00:00",
                                                "10:00:00",
                                                "11:00:00",
                                                "12:00:00",
                                                "13:00:00",
                                                "14:00:00",
                                                "15:00:00",
                                                "16:00:00",
                                                "17:00:00",
                                                "18:00:00",
                                                "19:00:00",
                                                "20:00:00",
                                                "21:00:00",
                                                "22:00:00",
                                                "23:00:00"
                                                ],
                                            [
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING,
                                                lectura.TipoDato.STRING,
                                                lectura.TipoDato.STRING_VACIO,
                                                lectura.TipoDato.STRING_VACIO,
                                                lectura.TipoDato.TIME_VACIO,
                                                lectura.TipoDato.TIME_VACIO,
                                                lectura.TipoDato.INT,                                                 
                                                lectura.TipoDato.INT, 
                                                lectura.TipoDato.INT,
                                                lectura.TipoDato.FLOAT, 
                                                lectura.TipoDato.FLOAT, 
                                                lectura.TipoDato.FLOAT, 
                                                lectura.TipoDato.FLOAT,
                                                lectura.TipoDato.INT_VACIO,
                                                lectura.TipoDato.INT_VACIO,
                                                lectura.TipoDato.INT_VACIO, 
                                                lectura.TipoDato.INT_VACIO, 
                                                lectura.TipoDato.INT_VACIO, 
                                                lectura.TipoDato.INT_VACIO,
                                                lectura.TipoDato.INT_VACIO,
                                                lectura.TipoDato.INT_VACIO,
                                                lectura.TipoDato.INT_VACIO, 
                                                lectura.TipoDato.INT_VACIO, 
                                                lectura.TipoDato.INT_VACIO, 
                                                lectura.TipoDato.INT_VACIO,
                                                lectura.TipoDato.INT_VACIO,
                                                lectura.TipoDato.INT_VACIO,
                                                lectura.TipoDato.INT_VACIO, 
                                                lectura.TipoDato.INT_VACIO, 
                                                lectura.TipoDato.INT_VACIO, 
                                                lectura.TipoDato.INT_VACIO,
                                                lectura.TipoDato.INT_VACIO,
                                                lectura.TipoDato.INT_VACIO,
                                                lectura.TipoDato.INT_VACIO, 
                                                lectura.TipoDato.INT_VACIO,
                                                lectura.TipoDato.INT_VACIO,
                                                lectura.TipoDato.INT_VACIO
                                                ],
                                            1,
                                            [0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40]
                                        ],
                                        [
                                            "Destinatarios",              
                                            0,                          
                                            [
                                                "Centro", 
                                                "Canal de Venta", 
                                                "Lead Time", 
                                                "Min VU"
                                                ],
                                            [
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.INT, 
                                                lectura.TipoDato.STRING #FLOAT
                                                ],
                                            1,
                                            [0, 2, 3, 4]                      
                                        ],
                                        [
                                            "Transportes",              
                                            0,                          
                                            [
                                                "Tipo Transporte", 
                                                "Peso", 
                                                "Volumen", 
                                                "Min.Pallets", 
                                                "Max.Pallets"
                                                ],
                                            [
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.INT, 
                                                lectura.TipoDato.INT, 
                                                lectura.TipoDato.INT, 
                                                lectura.TipoDato.INT
                                                ],
                                            1,
                                            [0, 1, 2, 3, 4]                      
                                        ],
                                        [
                                            "Sectores",              
                                            0,                          
                                            [
                                                "Sector", 
                                                "Zsector"
                                                ],
                                            [
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING
                                                ],
                                            1,
                                            [0, 1]                      
                                        ],
                                        [
                                            "SAP1",              
                                            0,                          
                                            [
                                                "Transportes", 
                                                "primario", 
                                                "interplanta"
                                                ],
                                            [
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING
                                                ],
                                            1,
                                            [0, 1, 2]                      
                                        ],
                                        [
                                            "SAP2",              
                                            0,                          
                                            [
                                                "Pedido Traslado ", 
                                                "primario", 
                                                "interplanta"
                                                ],
                                            [
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING
                                                ],
                                            1,
                                            [0, 1, 2]                      
                                        ],
                                        [
                                            "SAP3",              
                                            0,                          
                                            [
                                                "Pedido Venta", 
                                                "primario", 
                                                "interplanta"
                                                ],
                                            [
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING
                                                ],
                                            1,
                                            [0, 1, 2]                      
                                        ]


                                    ])


        self.form.agregarSeleccionArchivoXLSX(
                                    ItemsCatalogo.TARIFAS, 
                                    self.lineEdit_8, 
                                    self.toolButton_5, 
                                    self.progressBar_6, 

                                    [
                                        [
                                            "Tarifas",              
                                            0,                          
                                            [
                                                "Nodo Origen", 
                                                "Nodo Destino", 
                                                "Tipo Transporte", 
                                                "Tarifa"
                                                ],
                                            [
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.INT
                                                ],
                                            1,
                                            [0, 2, 4, 5]                      
                                        ],
                                        [
                                            "Transportistas",              
                                            0,                          
                                            [
                                                "Cliente", 
                                                "Agente servicios"
                                                ],
                                            [
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.INT
                                                ],
                                            1,
                                            [0, 1]                      
                                        ],
                                        [
                                            "Tiempos de Viaje",              
                                            0,                          
                                            [
                                                "Origen", 
                                                "Destino",
                                                "Tiempo viaje (hr)"
                                                ],
                                            [
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.FLOAT
                                                ],
                                            1,
                                            [0, 1, 2]                      
                                        ]
                                    ])

        self.form.agregarSeleccionArchivoXLSX(
                                    ItemsCatalogo.COMPARTIDOS, 
                                    self.lineEdit_7, 
                                    self.toolButton_6, 
                                    self.progressBar_7, 

                                    [
                                        [
                                            "Compartidos",              
                                            0,                          
                                            [
                                                "Nodo Origen", 
                                                "Nodo Destino"
                                                ],
                                            [
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.STRING
                                                ],
                                            1,
                                            [0, 2]                      
                                        ],
                                        [
                                            "Camiones",              
                                            0,                          
                                            [
                                                "Sucursal", 
                                                "Cant.Transportes",
                                                "Cap.Transporte"
                                                ],
                                            [
                                                lectura.TipoDato.STRING, 
                                                lectura.TipoDato.FLOAT_VACIO, 
                                                lectura.TipoDato.FLOAT_VACIO
                                                ],
                                            1,
                                            [0, 2, 3]                      
                                        ]
                                    ])


        self.form.agregarSeleccionArchivoXLSX(
                                    ItemsCatalogo.PROD_NO_CONSOLIDA, 
                                    self.lineEdit_6, 
                                    self.toolButton_7, 
                                    self.progressBar_8, 

                                    [
                                        [
                                            "Calzado",              
                                            0,                          
                                            [
                                                "Material", 
                                                "Centro"
                                                ],
                                            [
                                                lectura.TipoDato.INT, 
                                                lectura.TipoDato.STRING
                                                ],
                                            1,
                                            [0, 2]                      
                                        ],
                                        [
                                            "Calzado2",              
                                            0,                          
                                            [
                                                "Material"
                                                ],
                                            [
                                                lectura.TipoDato.INT
                                                ],
                                            1,
                                            [0]                      
                                        ]
                                    ])

        self.form.agregarSeleccionArchivoXLSX(
                                    ItemsCatalogo.COSTO_PRODUCCION, 
                                    self.lineEdit_5, 
                                    self.toolButton_8, 
                                    self.progressBar_9, 

                                    [
                                        [
                                            "Hoja1",              
                                            0,                          
                                            [
                                                "Material", 
                                                "Cto. de Vta."
                                                ],
                                            [
                                                lectura.TipoDato.INT,
                                                lectura.TipoDato.FLOAT_VACIO
                                                ],
                                            1,
                                            [1, 3]                      
                                        ]
                                    ])

        self.form.agregarSeleccionArchivoXLSX(
                                    ItemsCatalogo.DEMANDA, 
                                    self.lineEdit_4, 
                                    self.toolButton_9, 
                                    self.progressBar_10, 

                                    [
                                        [
                                            "Demanda",              
                                            0,                          
                                            [
                                                "Material", 
                                                "Sucursal",
                                                "Destino",
                                                "Cajas"
                                                ],
                                            [
                                                lectura.TipoDato.INT,
                                                lectura.TipoDato.STRING,
                                                lectura.TipoDato.STRING,
                                                lectura.TipoDato.INT_POSITIVO
                                                ],
                                            1,
                                            [2, 4, 5, 6]                      
                                        ]
                                    ])

        self.form.agregarSeleccionArchivoXLSX(
                                    ItemsCatalogo.PRECIO_VENTA, 
                                    self.lineEdit_3, 
                                    self.toolButton_10, 
                                    self.progressBar_11, 

                                    [
                                        [
                                            "Precios",              
                                            0,                          
                                            [
                                                "Material", 
                                                "Sucursal",
                                                "Destino",
                                                "PrecioFacturadoKG"
                                                ],
                                            [
                                                lectura.TipoDato.INT,
                                                lectura.TipoDato.STRING,
                                                lectura.TipoDato.STRING,
                                                lectura.TipoDato.FLOAT
                                                ],
                                            1,
                                            [1, 3, 4, 5]                      
                                        ]
                                    ])

        self.form.agregarSeleccionArchivoXLSX(
                                    ItemsCatalogo.STOCK, 
                                    self.lineEdit_2, 
                                    self.toolButton_11, 
                                    self.progressBar_12, 

                                    [
                                        [
                                            "Stock",              
                                            0,                          
                                            [
                                                "Material", 
                                                "Fecha de Etiquetado"
                                                ],
                                            [
                                                lectura.TipoDato.INT,
                                                lectura.TipoDato.DATE,
                                                lectura.TipoDato.FLOAT_POSITIVO_COLUMNAS_SIGUIENTES  #Indica que todas la columna restantes, se van a cargar y son de tipo float
                                                ],
                                            1,
                                            [2, 4, 5]                                       #Indica la columna desde la cual, se van a cargar todas las columnas restantes
                                        ]
                                    ])

        self.form.agregarSeleccionArchivoXLSX(
                                    ItemsCatalogo.SET, 
                                    self.lineEdit, 
                                    self.toolButton_12, 
                                    self.progressBar_13, 

                                    [
                                        [
                                            "Set",              
                                            3,                          
                                            [
                                                "Sucursal", 
                                                "Material",
                                                "SET CUADRATURA",
                                                "MAX CUADRATURA",
                                                "SET RECORTE",
                                                "MAX RECORTE",
                                                "PORC RECORTE"
                                                ],
                                            [
                                                lectura.TipoDato.STRING,
                                                lectura.TipoDato.INT,
                                                lectura.TipoDato.STRING,
                                                lectura.TipoDato.FLOAT,
                                                lectura.TipoDato.STRING,
                                                lectura.TipoDato.FLOAT,
                                                lectura.TipoDato.INT_VACIO
                                                ],
                                            4,
                                            [0, 1, 6, 7, 8, 9, 10]                      
                                        ]
                                    ])


        self.form.agregarIngresoTexto(
                                    ItemsCatalogo.PLANILLA_DE_RUTAS,
                                    self.lineEdit_14
                                    )

        self.form.agregarIngresoTexto(
                                    ItemsCatalogo.PLANILLA_DE_INDICADORES,
                                    self.lineEdit_15
                                    )

        self.form.agregarIngresoTexto(
                                    ItemsCatalogo.PLANILLA_DE_DETALLE_CARGA,
                                    self.lineEdit_16
                                    )

        self.form.agregarSeleccionArchivoEnv(
                                    ItemsCatalogo.LICENCIA, 
                                    self.lineEdit_17, 
                                    self.toolButton_14, 
                                    True)

        self.dateEdit.setDateTime(QtCore.QDateTime.currentDateTime())
        self.frame.setHidden(True)
        self.frame_2.setHidden(True)
        self.frame_5.setHidden(True)
        self.closeLog.setHidden(True)
        self.pixmap = QPixmap("aceptar.png")
        self.pixmap = self.pixmap.scaled(12, 12, QtCore.Qt.KeepAspectRatio)

        self.form.agregarSeleccionCarpeta(
                                    ItemsCatalogo.CARPETA_DE_SALIDA, 
                                    self.lineEdit_13, 
                                    self.toolButton_13)
                                    

        if esDesarrollo:
            self.form.leerArchivoXLSX(ItemsCatalogo.CAJAS_PALLET, "Transporte/Cajas-pallet.xlsx")
            self.form.leerArchivoXLSX(ItemsCatalogo.FAMILIA_DE_PRODUCTOS, "Transporte/Familia de productos.xlsx")
            self.form.leerArchivoXLSX(ItemsCatalogo.MAESTRO_MATERIALES, "Transporte/Maestro Materiales.xlsx")
            self.form.leerArchivoXLSX(ItemsCatalogo.NODOS, "Transporte/Nodos.xlsx")
            self.form.leerArchivoXLSX(ItemsCatalogo.TARIFAS, "Transporte/Tarifas.xlsx")
            self.form.leerArchivoXLSX(ItemsCatalogo.COMPARTIDOS, "Transporte/Compartidos.xlsx")
            self.form.leerArchivoXLSX(ItemsCatalogo.PROD_NO_CONSOLIDA, "Transporte/Calzado.xlsx")
            self.form.leerArchivoXLSX(ItemsCatalogo.COSTO_PRODUCCION, "Abastecimiento/Costo_29.04.2025.xlsx")
            self.form.leerArchivoXLSX(ItemsCatalogo.DEMANDA, "Abastecimiento/Abastecimiento_29.04.2025.xlsx")
            self.form.leerArchivoXLSX(ItemsCatalogo.PRECIO_VENTA, "Abastecimiento/Precio_29.04.2025.xlsx")
            self.form.leerArchivoXLSX(ItemsCatalogo.STOCK, "Abastecimiento/Stock_29.04.2025.xlsx")
            self.form.leerArchivoXLSX(ItemsCatalogo.SET, "Abastecimiento/Set_29.04.2025.xlsx")



    def mostrarMensaje(self, icono, titulo, mensaje):
        msg = QMessageBox()
        msg.setWindowTitle(titulo)
        msg.setIcon(icono)
        msg.setText(mensaje)
        msg.addButton("Cerrar", QMessageBox.YesRole)
        msg.setWindowIcon(self.windowIcon())
        ret = msg.exec_()

        self.closeLog.setHidden(False)


    def validar(self):
        detalle = ""
        resultado = self.form.validarFormulario()        

        if not resultado:
            detalle = "\t - El formulario tiene campos vacios."
        
        tdate = self.dateEdit.date() 
        fechaXLSX = '_{:02d}.{:02d}.{}.xlsx'.format(tdate.day(), tdate.month(), tdate.year())        
        fechaError = []
        if not self.lineEdit_2.text().endswith(fechaXLSX):
            fechaError.append("Stock")
            self.lineEdit_2.setStyleSheet("border: 1px solid red;")
            resultado = False
        else:
            self.lineEdit_2.setStyleSheet("border: 1px solid green;")
        if not self.lineEdit_4.text().endswith(fechaXLSX):
            fechaError.append("Demanda")
            self.lineEdit_4.setStyleSheet("border: 1px solid red;")
            resultado = False
        else:
            self.lineEdit_4.setStyleSheet("border: 1px solid green;")
        if not self.lineEdit.text().endswith(fechaXLSX):
            fechaError.append("Set")
            self.lineEdit.setStyleSheet("border: 1px solid red;")
            resultado = False
        else:
            self.lineEdit.setStyleSheet("border: 1px solid green;")
        if len(fechaError) > 0:
            detalle = detalle + "\n\t - El o Los nombre(s) de lo(s) archivo(s) de " + ', '.join(fechaError) + " deben terminar con la fecha seleccionada en el parámetro Fecha: " + fechaXLSX
                
        if not resultado:  
            self.mostrarMensaje(QMessageBox.Warning, "Error de Validación", detalle)

        return resultado


    def reiniciarDetalleProgreso(self):
        self.frame.setHidden(False)
        self.frame_2.setHidden(False)
        self.progressBar.setValue(0)
        self.label_23.setStyleSheet("color: grey;border-width: 0px 0px 0px 0px;font-weight: bold;")
        self.label_24.setStyleSheet("color: lightgrey;border-width: 0px 0px 0px 0px;")
        self.label_25.setStyleSheet("color: lightgrey;border-width: 0px 0px 0px 0px;")
        self.label_26.setStyleSheet("color: lightgrey;border-width: 0px 0px 0px 0px;")
        self.label_27.clear()
        self.label_28.clear()
        self.label_29.clear()
        self.label_30.clear()
        self.repaint()

    
    def actualizarProgreso(self, ignorar, avance):
        match avance:
            case 25:
                self.label_23.setStyleSheet("color: green;border-width: 0px 0px 0px 0px;font-weight: bold;font-size: 12px;")
                self.label_24.setStyleSheet("color: grey;border-width: 0px 0px 0px 0px;font-weight: bold;")
                self.label_27.setPixmap(self.pixmap)
            case 50:
                self.label_24.setStyleSheet("color: green;border-width: 0px 0px 0px 0px;font-weight: bold;font-size: 12px;")
                self.label_25.setStyleSheet("color: grey;border-width: 0px 0px 0px 0px;font-weight: bold;")
                self.label_28.setPixmap(self.pixmap)
            case 75:
                self.label_25.setStyleSheet("color: green;border-width: 0px 0px 0px 0px;font-weight: bold;font-size: 12px;")
                self.label_26.setStyleSheet("color: grey;border-width: 0px 0px 0px 0px;font-weight: bold;")
                self.label_29.setPixmap(self.pixmap)
            case 100:
                self.label_26.setStyleSheet("color: green;border-width: 0px 0px 0px 0px;font-weight: bold;font-size: 12px;")
                self.label_30.setPixmap(self.pixmap)

        self.progressBar.setValue(avance)
        self.repaint()


    def procesar(self):
        self.frame_5.setHidden(False)
        if not self.esPrimeraVez:
            self.form.recargarArchivos(self.iniciarTrabajo)
        else:
            self.iniciarTrabajo()    

    def iniciarTrabajo(self):
        if self.validar():
            self.esPrimeraVez = False
            self.textEdit.clear()
            contenedor.Contenedor().catalogo[ItemsCatalogo.TIEMPO_LIMITE] = int(self.spinBox.value()) * 60
            contenedor.Contenedor().catalogo[ItemsCatalogo.FECHA] = self.dateEdit.date().toPyDate()
            contenedor.Contenedor().catalogo[ItemsCatalogo.CON_CUADRATURA] = self.radioButton_2.isChecked()
            self.reiniciarDetalleProgreso()
            self.thread = QThread()
            self.trabajador = gestor.Gestor()
            self.trabajador.moveToThread(self.thread)
            self.thread.started.connect(self.trabajador.run)
            self.trabajador.senalProcesoFinalizado.connect(self.finalizarEjecucion)
            self.trabajador.finished.connect(self.thread.quit)
            self.trabajador.finished.connect(self.trabajador.deleteLater)
            self.thread.finished.connect(self.thread.deleteLater)
            self.trabajador.senalProgreso.connect(self.actualizarProgreso)
            self.thread.start()
        self.frame_5.setHidden(True)

    def cerrarLog(self):
        self.progressBar.setHidden(False)
        self.frame.setHidden(True)
        self.frame_2.setHidden(True)
        self.closeLog.setHidden(True)

            
    def finalizarEjecucion(self, resultado, excepcion):
        self.form.vaciarListaRespaldoThreads()
        if not excepcion  == "":
            self.mostrarMensaje(QMessageBox.Critical, "Error de Ejecución", excepcion)
        else:
            self.mostrarMensaje(QMessageBox.Information, "Ejecución Terminada", "Ejecución finalizada con éxito.")
            



############################################
# Main APP
############################################
if __name__ == '__main__':
    app = QApplication(sys.argv)
    myWindow = Interfaz()
    myWindow.show()

    sys.exit(app.exec())    
