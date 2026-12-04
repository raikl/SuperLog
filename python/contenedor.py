# -*- coding: utf-8 -*-
import builtins


class bcolors:
    REVERSE = '<span style=\"color: white; background-color: #113f67;\">'
    OKGREEN = '<span style=\"color: green;\">'
    FAIL = '<span style=\"color: red;\">'
    PURPLE = '<span style=\"color: #000080;\">'
    ENDC = '</span>'


def imprimirTitulo(titulo):    
    Contenedor().colorActualLog = bcolors.REVERSE
    print("&nbsp;" + titulo + ("&nbsp;"*(200 - len(titulo))))
    Contenedor().colorActualLog = bcolors.PURPLE


class Contenedor(object):
    _instance = None

    def __new__(cls):
        if cls._instance is None:
            cls._instance = super(Contenedor, cls).__new__(cls)
            cls._instance.catalogo = {}
            cls._instance.datosEstandarizados = None
            cls._instance.colorActualLog = bcolors.PURPLE
        return cls._instance


