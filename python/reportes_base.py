# -*- coding: utf-8 -*-
import datetime
from datetime import time
import dateutil.relativedelta
import os
import xlwt
import openpyxl
import csv
import contenedor

    


###################################################################
# GRABA ARCHIVO ZLOGSUMINISTROS
###################################################################
def grabarZlogSuministros():
    print("-Grabando Zlog-Suministros-")
    datosEstandarizados = contenedor.Contenedor().datosEstandarizados
    ws = []
    #wsReserva = []
    ws0 = []
    ws0.append("Corr. Camión")
    ws0.append("Fecha")
    ws0.append("Tipo Viaje")
    ws0.append("Sector")        
    ws0.append("Estado")
    ws0.append("Material")
    ws0.append("Descripción")
    ws0.append("Nodo Origen")
    ws0.append("Nombre Origen")
    ws0.append("Nodo Destino")
    ws0.append("Nombre Destino")
    ws0.append("Total")
    ws.append(ws0)
    #wsReserva.append(ws0)
    pPlantas = []
    lcnt = 0
    arch = open(datosEstandarizados.pathTmpHeuristica + "/SalidaDetalle3.txt","r")         
    for lidx in arch.readlines():
        csl0 = lidx.split(";")#[0:-1]
        csl0[-1] = csl0[-1].strip()
        csl = csl0[1:]
        if lcnt == 0:
            pPlantas = csl
            lcnt = 1
        else:
            total = 0
            pos = 0
            for e in reversed(csl):
                pos += 1
                if pos > 7:
                    break
                if len(e) > 0:
                    total = e
                    clase = csl[0]
                    if clase == "BOLSA":
                        clase = "primario"
                    wse = []
                    wse.append(csl0[0])
                    wse.append(datosEstandarizados.fecha.strftime('%d/%m/%Y'))
                    wse.append(clase)
                    wse.append(datosEstandarizados.materiales[int(csl[1])].sector)
                    wse.append(datosEstandarizados.materiales[int(csl[1])].estado)
                    wse.append(int(csl[1]))
                    wse.append(datosEstandarizados.materiales[int(csl[1])].descripcion)
                        
                    wse.append(datosEstandarizados.varNodo[pPlantas[-pos]])
                    wse.append(datosEstandarizados.nodos[pPlantas[-pos]][2])
                    wse.append(datosEstandarizados.varNodo[csl[2]])
                    try:
                        if csl[3] == "S":
                            wse.append(datosEstandarizados.destinatariosMercOperZDM[csl[2]][-1])
                        else:
                            wse.append(datosEstandarizados.destinatariosMercOperZDM[csl[2]][0])
                    except:
                        wse.append(datosEstandarizados.nodos[csl[2]][2])
                    wse.append(int(total))
                    #if csl[1][0] == "9":
                    #    wsReserva.append(wse)
                    #else:
                    ws.append(wse)
                    lcnt += 1

    with open(datosEstandarizados.pathSap + "/ZLOG_Suministros.csv", "w", newline="") as f:
        writer = csv.writer(f, delimiter=';')
        for row in ws:
            writer.writerow(row)
        
    # with open(datosEstandarizados.pathSap + "/ZLOG_Suministros_Reserva.csv", "w", newline="") as f:
    #     writer = csv.writer(f, delimiter=';')
    #     for row in wsReserva:
    #         writer.writerow(row)


###################################################################
# GRABA ARCHIVO Reducción Demanda
###################################################################
def grabarReduccionDemanda():
    print("-Grabando Reducción Dedamana-")
    sts = xlwt.easyxf('font: colour black; borders: left thin, right thin, top thin, bottom thin;')
    stsNum = xlwt.easyxf('font: colour black; borders: left thin, right thin, top thin, bottom thin;', num_format_str = '#,##0.000')
    stsb = xlwt.easyxf('font: bold true, colour black; borders: left thin, right thin, top thin, bottom thin;')
    wb = xlwt.Workbook()
    ws = wb.add_sheet("Reducción")
    salidaReduccionDDA = contenedor.Contenedor().datosEstandarizados.salidaReduccionDDA
    ws.write(0, 0, salidaReduccionDDA[0][0], stsb)
    ws.write(0, 1, salidaReduccionDDA[0][1], stsb)
    ws.write(0, 2, salidaReduccionDDA[0][2], stsb)
    ws.write(0, 3, salidaReduccionDDA[0][3], stsb)

    for i in range(1, len(salidaReduccionDDA)):        
        ws.write(i, 0, salidaReduccionDDA[i][0], sts)
        ws.write(i, 1, salidaReduccionDDA[i][1], sts)
        ws.write(i, 2, salidaReduccionDDA[i][2][2:], sts)
        ws.write(i, 3, salidaReduccionDDA[i][3], sts)
    
    wb.save(contenedor.Contenedor().datosEstandarizados.pathResultados + "/reduccion-demanda.xls")            