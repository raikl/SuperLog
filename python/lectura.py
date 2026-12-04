# -*- coding: utf-8 -*-
import os
import openpyxl
import datetime
import dateutil
from enum import Enum
import itertools
import gestor



class TipoDato(Enum):
    STRING = 1
    INT = 2
    INT_VACIO = 3
    INT_POSITIVO = 4
    FLOAT = 5
    FLOAT_VACIO = 6
    FLOAT_POSITIVO = 7
    FLOAT_COLUMNAS_SIGUIENTES = 8
    FLOAT_POSITIVO_COLUMNAS_SIGUIENTES = 9
    DATE = 10
    DATE_VACIO = 11
    TIME = 12
    TIME_VACIO = 13
    STRING_VACIO = 14




class DataMatrz():
    def __init__(self, cabeceras):
        self.matriz = []
        self.cabeceras = cabeceras
        self.iterador = None

    def __iter__(self):
        self.iterador = iter(self.matriz)
        return self.iterador

    def __len__(self):
        return len(self.matriz)

    def __getitem__(self, posicion):
        return self.matriz[posicion]        

    def extraerColumnaConPosicion(self, idColumna):
        ls = []
        for i in range(0, len(self.matriz)):
            ls.append(self.matriz[i][idColumna])
        return ls

    def extraerColumnaConCabecera(self, idCabecera):
        idColumna = cabeceras.index(idCabecera)
        return self.extraerColumnaConPosicion(idColumna)

    def agregarFila(self, fila):
        self.matriz.append(fila)

    def extraerFilaDesde(self, idFila, desde):
        ls = []
        for i in range(desde, len(self.matriz[idFila])):
            try:
                paso = float(self.matriz[idFila][i])
                ls.append(self.matriz[idFila][i])
            except:
                ls.append(None)
        return ls


class LectorXLSX(gestor.Trabajador):
    def __init__(self, codigo, archivo, propiedadesHojas):
        super(gestor.Trabajador, self).__init__()
        self.codigo = codigo
        self.archivo = archivo
        self.propiedadesHojas = propiedadesHojas
        self.resultado = {"codigo":self.codigo, "matriz":None}


    def ejecutar(self):
        if not os.path.exists(self.archivo): 
            raise Exception("El archivo \'" + self.archivo + "\' no existe.")
        resultado = {}
        self.resultado["matriz"] = resultado
        self.senalProgreso.emit(self.codigo, 10)
        book = openpyxl.load_workbook(self.archivo, read_only=True, data_only=True)
        for h in self.propiedadesHojas: 
            hoja = h[0]
            filaDeCabeceras = h[1]
            nombresCabeceras = h[2]
            tiposColumnas = h[3]
            filaInicio = h[4]            
            idsColumnas = h[5]
            sh = None

            try:
                sh = book[hoja]
            except:
                book.close()
                raise Exception("El documento \'" + os.path.basename(self.archivo) + "\', no contiene la hoja \'" + hoja + "\'")

            if tiposColumnas[-1] == TipoDato.FLOAT_COLUMNAS_SIGUIENTES or tiposColumnas[-1] == TipoDato.FLOAT_POSITIVO_COLUMNAS_SIGUIENTES:
                columnaPivote = idsColumnas[-1]
                tiposColumnas = tiposColumnas[:-1]
                nombresCabeceras = list(nombresCabeceras)
                idsColumnas = idsColumnas[:-1]
                for col_idx in range(columnaPivote, sh.max_column):
                    idsColumnas.append(col_idx)
                    nombresCabeceras.append(sh.cell(row=filaDeCabeceras + 1, column=col_idx + 1).value)
                    if tiposColumnas[-1] == TipoDato.FLOAT_COLUMNAS_SIGUIENTES:
                        tiposColumnas.append(TipoDato.FLOAT)
                    else:
                        tiposColumnas.append(TipoDato.FLOAT_POSITIVO)

            mData = DataMatrz(nombresCabeceras)

            for i in range(0, len(idsColumnas)):
                if sh.cell(row=filaDeCabeceras + 1, column=idsColumnas[i] + 1).value != nombresCabeceras[i]:
                    nombreCabecera = str(sh.cell(row=filaDeCabeceras + 1, column=idsColumnas[i] + 1).value)
                    book.close()
                    raise Exception("La cabecera \'" + nombreCabecera + "\', no corresponde a \'" + str(nombresCabeceras[i]) + "\'. En el documento \'" + os.path.basename(self.archivo) + "\', hoja \'" + hoja + "\'")

            numeroXRefresco = int(sh.max_row * 0.05) + 1
            row_idx = 0
            for row in sh.iter_rows(values_only=True):
                if row_idx >= filaInicio:
                    fila = []
                    if not any(row):  # Si TODOS los elementos son None, False o 0, salta la fila
                        continue                    

                    for i in range(0, len(idsColumnas)):
                        col_idx = idsColumnas[i]
                        if col_idx < sh.max_column:
                            valorCelda = row[col_idx]

                            if valorCelda is None:
                                valorCelda = ''

                            try:
                                match tiposColumnas[i]:
                                    case TipoDato.INT:
                                        valorCelda = int(valorCelda)
                                    case TipoDato.INT_POSITIVO:
                                        valorCelda = int(valorCelda)
                                        if valorCelda < 0:
                                            raise Exception()
                                    case TipoDato.FLOAT:
                                        valorCelda = float(valorCelda)
                                    case TipoDato.FLOAT_POSITIVO:
                                        valorCelda = float(valorCelda)
                                        if valorCelda < 0:
                                            raise Exception()
                                    case TipoDato.DATE:
                                        valorCelda = ajustarValorAFecha(valorCelda)
                                    case TipoDato.INT_VACIO:
                                        if valorCelda != '':
                                            valorCelda = int(valorCelda)
                                    case TipoDato.FLOAT_VACIO:
                                        if valorCelda != '':
                                            valorCelda = float(valorCelda)
                                    case TipoDato.DATE_VACIO:
                                        if valorCelda != '':
                                            valorCelda = ajustarValorAFecha(valorCelda)
                                    case TipoDato.TIME_VACIO:
                                        if valorCelda != '':
                                            segundos = (valorCelda.hour * 60 + valorCelda.minute) * 60 + valorCelda.second
                                            segundosDia = 24 * 3600
                                            valorCelda = segundos / segundosDia
                                    case TipoDato.TIME:
                                        segundos = (valorCelda.hour * 60 + valorCelda.minute) * 60 + valorCelda.second
                                        segundosDia = 24 * 3600
                                        valorCelda = segundos / segundosDia
                                    case TipoDato.STRING:
                                        if valorCelda == '':
                                            raise Exception()
                                        if isinstance(valorCelda, float):
                                            valorCelda = int(valorCelda)
                                        valorCelda = str(valorCelda)
                                    case TipoDato.STRING_VACIO:
                                        if isinstance(valorCelda, float):
                                            valorCelda = int(valorCelda)
                                        valorCelda = str(valorCelda)

                            except Exception as e: 
                                #print(e)
                                book.close()
                                raise Exception("Formato incorrecto en la columna \'" + nombresCabeceras[i] + "\'. Se intentó ingresar el valor \'" + str(valorCelda) + "\', en la fila " + str(row_idx + 1) + ", del documento \'" + os.path.basename(self.archivo) + "\', hoja \'" + hoja + "\'")

                            fila.append(valorCelda)
                    mData.agregarFila(fila)
                if row_idx % numeroXRefresco == 0:
                    self.senalProgreso.emit(self.codigo, int(50+50*row_idx/sh.max_row))
                    avanceAnterior = int(row_idx/sh.max_row)
                row_idx += 1
            resultado[hoja] = mData
        book.close()
        



def leerCSV(archivo, funcProgreso, conCabecera):
    mData = None
    cnt = 0
    arch = open(archivo, mode="r", encoding="utf-8") 
    aLineas = arch.readlines()
    totalLineas = len(aLineas)
    if conCabecera:
        mData = DataMatrz(aLineas[0].split(";"))
    else:
        mData = DataMatrz([])
    for lidx in aLineas:
        if cnt > 0 or not conCabecera:
            mData.agregarFila(lidx.split(";")[:-1])
            funcProgreso(100*cnt/totalLineas)
        cnt += 1
    return mData



def ajustarValorAFecha(valor):
    formato = "%d/%m/%Y"
    if isinstance(valor, float):
        rtn = datetime.datetime.fromtimestamp(valor*3600*24) - dateutil.relativedelta.relativedelta(years=70) - dateutil.relativedelta.relativedelta(days=1) - dateutil.relativedelta.relativedelta(hours=20)
    else:
        if isinstance(valor, datetime.datetime):
            rtn = valor
        else:        
            rtn = datetime.datetime.strptime(valor, formato)
    return rtn
