# -*- coding: utf-8 -*-
import logistica_modelo
import logistica_dfs
import contenedor


def ejecutar():
    contenedor.imprimirTitulo(" Ejecutando Modelo de Optimización...")
    modelo = logistica_modelo.Modelo()
    modelo.modelar()
    print()

    contenedor.imprimirTitulo(" Ejecutando Heurística...")
    logistica_dfs.ejecutar(contenedor.Contenedor().datosEstandarizados.tieneSolucion)
