# -*- coding: utf-8 -*-
from PyQt5.QtCore import QObject, pyqtSignal
import traceback
import contenedor
import estandarizador
import logistica
import agendamiento
import reportes
import time
import os



class Trabajador(QObject):
    finished = pyqtSignal()
    senalProcesoFinalizado = pyqtSignal(object, str)
    senalProgreso = pyqtSignal(str, int)
    resultado = None

    def run(self):
        excepcion = None
        try:
            self.ejecutar()
        except Exception as e:
            contenedor.Contenedor().colorActualLog = contenedor.bcolors.FAIL
            print("########################################################################")
            print(traceback.format_exc())
            contenedor.Contenedor().colorActualLog = contenedor.bcolors.PURPLE
            excepcion = str(e)
        self.senalProcesoFinalizado.emit(self.resultado, excepcion)
        self.finished.emit()

    def ejecutar(self):
        return None



class Gestor(Trabajador):
    def __init__(self):
        super(Trabajador, self).__init__()

    def ejecutar(self):
        estandarizador.ejecutar()
        self.senalProgreso.emit(None, 25)
        logistica.ejecutar()
        self.senalProgreso.emit(None, 50)
        agendamiento.ejecutar()
        self.senalProgreso.emit(None, 75)
        reportes.ejecutar()
        self.senalProgreso.emit(None, 100)

