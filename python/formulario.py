# -*- coding: utf-8 -*-
from PyQt5.QtWidgets import QFileDialog, QMessageBox
from PyQt5.QtCore import QRegExp, QThread
from PyQt5.QtGui import QRegExpValidator
from functools import partial
import contenedor
import lectura



class Formulario:
    def __init__(self, parent):
        self.catalogo = contenedor.Contenedor().catalogo
        self.ventana = parent
        self.barras = {}
        self.destacadores = {}
        self.propiedadesHojas = {}
        self.threads = {}
        self.trabajadores = {}
        self.nombresArchivos = {}
        self.listaRespaldoThreads = []
        self.listaRespaldoThreadsAux = []
        self.funcionRetornoEsperaProcesar = None
        self.esperandoParaProcesamiento = False

        # Comprobador de caracteres y números
        regNombreArchivo = QRegExp('[a-zA-Z_][a-zA-Z_0-9]+$')
        regPath = QRegExp('[a-zA-Z_][a-zA-Z_0-9\\:\\-\\./]+$')
        # Crea validadores
        self.validatorNombreArchivo = QRegExpValidator(parent)
        self.validatorNombreArchivo.setRegExp(regNombreArchivo)
        self.validatorPath = QRegExpValidator(parent)
        self.validatorPath.setRegExp(regPath)


    
    def agregarSeleccionArchivoXLSX(self, codigo, display, boton, bProgreso, propiedadesHojas): #propiedadesHojas = [ [hoja, filaInicio, idsColumnas],... ]
        self.catalogo[codigo] = None
        self.barras[codigo] = bProgreso        
        self.destacadores[codigo] = display
        self.propiedadesHojas[codigo] = propiedadesHojas
        display.validar = self.validarCampoVacio
        display.setValidator(self.validatorPath)
        display.editingFinished.connect(partial(self.actualizarArchivoXLSX, codigo))
        bProgreso.setHidden(True)
        boton.clicked.connect(partial(self.seleccionarArchvioXLSX, codigo))


    def agregarSeleccionCarpeta(self, codigo, display, boton):
        self.catalogo[codigo] = None
        self.destacadores[codigo] = display
        display.validar = self.validarCampoVacio
        boton.clicked.connect(partial(self.seleccionarCarpeta, codigo, display))
    

    def agregarSeleccionArchivoEnv(self, codigo, display, boton, opcional):
        self.catalogo[codigo] = None
        self.destacadores[codigo] = display
        if opcional:
            display.validar = self.validarOmitido
        else:    
            display.validar = self.validarCampoVacio
        boton.clicked.connect(partial(self.seleccionarArchvioEnv, codigo, display))


    def agregarIngresoTexto(self, codigo, display):
        self.catalogo[codigo] = display.text()
        self.destacadores[codigo] = display
        display.validar = self.validarCampoVacio
        display.setValidator(self.validatorNombreArchivo)
        display.textChanged.connect(partial(self.actualizacionCatalogo, codigo, display))

    
    def seleccionarArchvioXLSX(self, codigo):
        if not self.destacadores[codigo] is None:
            options = QFileDialog.Options()
            archivo, _ = QFileDialog.getOpenFileName(self.ventana, "Seleccione Archivo de " + codigo, "*.xlsx","Archivos excel (*.xlsx)", options=options)
            self.leerArchivoXLSX(codigo, archivo)


    def actualizarArchivoXLSX(self, codigo):
        if not codigo in self.nombresArchivos.keys() or self.nombresArchivos[codigo] != self.destacadores[codigo].text():
            self.leerArchivoXLSX(codigo, self.destacadores[codigo].text())
            self.nombresArchivos[codigo] = self.destacadores[codigo].text()


    def recargarArchivos(self, funcionRetorno):
        self.funcionRetornoEsperaProcesar = funcionRetorno
        self.esperandoParaProcesamiento = True
        self.listaRespaldoThreadsAux = self.listaRespaldoThreads
        self.listaRespaldoThreads = []

        for codigo in self.nombresArchivos.keys():
            self.leerArchivoXLSX(codigo, self.nombresArchivos[codigo])  
            #print(codigo)  


    def vaciarListaRespaldoThreads(self):
        self.listaRespaldoThreads.clear()
        self.listaRespaldoThreadsAux.clear()


    def leerArchivoXLSX(self, codigo, archivo):
        if archivo:
            #print(archivo)
            self.nombresArchivos[codigo] = archivo
            self.destacadores[codigo].setText(archivo)
            self.barras[codigo].setHidden(False)

            self.threads[codigo] = QThread()
            thread = self.threads[codigo]
            self.listaRespaldoThreads.append(thread)
            self.trabajadores[codigo] = lectura.LectorXLSX(codigo, archivo, self.propiedadesHojas[codigo])
            trabajador = self.trabajadores[codigo]

            trabajador.moveToThread(thread)
            thread.started.connect(trabajador.run)
            trabajador.senalProcesoFinalizado.connect(self.terminarSeleccionArchivoXLSX)
            trabajador.finished.connect(thread.quit)
            trabajador.finished.connect(trabajador.deleteLater)
            thread.finished.connect(thread.deleteLater)
            trabajador.senalProgreso.connect(self.actualizarProgreso)
            thread.start()


    def terminarSeleccionArchivoXLSX(self, resultado, excepcion):
        if excepcion == "":
            self.catalogo[resultado["codigo"]] = resultado["matriz"]
            self.barras[resultado["codigo"]].setHidden(True)
            self.destacadores[resultado["codigo"]].setStyleSheet("border: 1px solid green;")

            self.listaRespaldoThreads.remove(self.threads[resultado["codigo"]])
            #Al presionar el botón procesar, espera que todos los threads, de lectura, terminen
            if self.esperandoParaProcesamiento and len(self.listaRespaldoThreads) == 0:
                self.esperandoParaProcesamiento = False
                self.funcionRetornoEsperaProcesar()

        else:
            self.destacadores[resultado["codigo"]].setStyleSheet("border: 1px solid red;")
            self.barras[resultado["codigo"]].setHidden(True)
            self.destacadores[resultado["codigo"]].setText("")
            self.ventana.mostrarMensaje(QMessageBox.Warning, "Error de Lectura", excepcion)


    def seleccionarArchvioEnv(self, codigo, display):
        if not display is None:
            options = QFileDialog.Options()
            fileName, _ = QFileDialog.getOpenFileName(self.ventana, "Seleccione Archivo de " + codigo, "*.env","Archivos de entorno (*.env)", options=options)
            if fileName:
                display.setText(fileName)
                self.catalogo[codigo] = fileName
                display.setStyleSheet("border: 1px solid green;")


    def actualizarProgreso(self, codigo, avance):
        if not self.barras[codigo] is None:
            self.barras[codigo].setValue(avance)
            self.ventana.repaint()
    

    def actualizacionCatalogo(self, codigo, display):
        if not display is None:
            self.catalogo[codigo] = display.text()

    
    def seleccionarCarpeta(self, codigo, display):
        if not display is None:
            carpeta = str(QFileDialog.getExistingDirectory(self.ventana, "Seleccione " + codigo))
            if carpeta:
                display.setText(carpeta)
                self.catalogo[codigo] = carpeta
                display.setStyleSheet("border: 1px solid green;")


    def validarFormulario(self):
        resultado = True
        for elemento in self.destacadores.values():
            if not elemento is None:
                if (not elemento.validar(elemento)):
                    resultado = False
        return resultado


    def validarCampoVacio(self, elemento):
        if elemento.text() == "":
            elemento.setStyleSheet("border: 1px solid red;")
            return False
        else:
            elemento.setStyleSheet("border: 1px solid green;")
            return True


    def validarOmitido(self, elemento):
        return True
