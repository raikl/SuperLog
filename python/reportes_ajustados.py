# -*- coding: utf-8 -*-
import datetime
from datetime import time
import dateutil.relativedelta
import xlwt
from openpyxl import Workbook
from openpyxl.styles import NamedStyle, Font, Alignment, Border, Side
import contenedor



def timeRound(a):
    return time(a.hour, a.minute, 0)


def obtenerColnumaStr(n):
    string = ""
    while n > 0:
        n, remainder = divmod(n - 1, 26)
        string = chr(65 + remainder) + string
    return string



class Reporter:
    def __init__(self, srcRep, nodos, sap, sectores, materiales, estadosMaterial, nodoTransportista, fecha, pathSap, archivoIndicadores):
        self.srcRep = srcRep
        self.nodos = nodos
        self.sap = sap
        self.sectores = sectores
        self.materiales = materiales
        self.estadosMaterial = estadosMaterial
        self.nodoTransportista = nodoTransportista
        self.fecha = fecha
        self.pathSap = pathSap
        self.archivoIndicadores = archivoIndicadores

    def imprimirLineaTraslado(self, lcnt, sap, lin, sts, ws, stsDate):
        ws.write(lcnt, 0, sap[lin[0]]["Clase Pedido"], sts)
        ws.write(lcnt, 2, sap[lin[0]]["Org Compra"], sts)
        ws.write(lcnt, 3, sap[lin[0]]["Grupo Compra"], sts)
        ws.write(lcnt, 4, lin[3][2:], sts)
        if lin[4] == "S":
            ws.write(lcnt, 6, "CCS_" + lin[3][2:], sts)
        else:
            ws.write(lcnt, 6, lin[3][2:], sts)
        ws.write(lcnt, 8, int(lin[1]), sts)
        ws.write(lcnt, 9, int(lin[5]), sts)
        ws.write(lcnt, 10, "Cj", sts)
        ws.write(lcnt, 11, lin[2][2:], sts)
        ws.write(lcnt, 12, self.fecha, stsDate) 
        try:
            dtFecha = datetime.datetime.strptime(self.fecha.strftime('%Y%m%d'), '%Y%m%d')
            nFecha = dtFecha + datetime.timedelta(seconds=int(lin[6]))        
            ws.write(lcnt, 14, nFecha, stsDate) 
        except:
            pass                        

    def imprimirLineaVenta(self, lcnt, sap, lin, sts, ws, stsDate):
        ws.write(lcnt, 0, sap[lin[0]]["Clase Pedido"], sts)
        ws.write(lcnt, 2, sap[lin[0]]["Z1"], sts)
        ws.write(lcnt, 3, lin[3][2:], sts)
        ws.write(lcnt, 4, sap[lin[0]]["Z2"], sts)
        ws.write(lcnt, 7, int(lin[1]), sts)
        ws.write(lcnt, 8, int(lin[5]), sts)
        ws.write(lcnt, 9, "Cj", sts)
        ws.write(lcnt, 10, lin[2][2:], sts)
        ws.write(lcnt, 11, self.fecha, stsDate)

    def imprimirLineaCabecera(self, lcnt, sap, lin, sts, ws, stsDate):
        ws.write(lcnt, 0, int(lin[0]), sts)
        clase = lin[3]
        if clase == "BOLSA":
            clase = "primario"
        ws.write(lcnt, 1, sap[clase]["Clase Transp."], sts)
        ws.write(lcnt, 2, sap[clase]["PPTransp."], sts)
        ws.write(lcnt, 4, self.fecha, stsDate) 
        ws.write(lcnt, 5, lin[1].replace("P", " P"), sts)
        ws.write(lcnt, 6, lin[2].replace("S", "Si"), sts)
        spr = []
        descargas = ""
        stl = lin[4].split("-")
        for pr in stl:
            vr = pr 
            if not pr in self.nodos.keys():
                vr = int(pr)
            # if vr == 60472:
            #     vr = "P" + str(int(vr))
            spr.append(self.nodos[vr][2])
        pv = 1
        for e in range(1, len(spr)):
            if stl[e][0:2] == "Su":
                descargas += (str(pv) + "º Descarga: " + spr[e] + " - ")
                pv += 1
        if pv <= 2:
            descargas = ""
        try:
            ws.write(lcnt, 3, self.nodoTransportista[stl[-1]], sts)
        except:
            pass
        ws.write(lcnt, 7, spr[-1], sts)
        ws.write(lcnt, 8, descargas[:-3], sts)
        ws.write(lcnt, 11, sap[clase]["Ruta"], sts)

    def imprimirLineaDetalle(self, lcnt, sap, lin, sts, ws, stsDate, stsTime):
        ws.write(lcnt, 0, int(lin[0]), sts)
        vr = lin[1]
        if not vr in self.nodos.keys():
            try:
                vr = int(vr)
            except:
                pass                        
        ws.write(lcnt, 1, self.nodos[vr][5], sts)
        ws.write(lcnt, 2, lin[4], sts)
        tSup = datetime.time(0, 0, 59)
        tInf = datetime.time(0, 0, 0)
        dtFecha = datetime.datetime.strptime(self.fecha.strftime('%Y%m%d'), '%Y%m%d')
        nFecha = dtFecha + datetime.timedelta(seconds=int(lin[2]))
        ws.write(lcnt, 3, nFecha.date(), stsDate)
        nFT = nFecha.time()
        if nFT >= tInf and nFT <= tSup:
            nFT = (nFecha + datetime.timedelta(seconds=60)).time()
        ws.write(lcnt, 4, timeRound(nFT), stsTime)
        nFecha = dtFecha + datetime.timedelta(seconds=int(lin[3]))
        ws.write(lcnt, 5, nFecha.date(), stsDate)
        nFT = nFecha.time()
        if nFT >= tInf and nFT <= tSup:
            nFT = (nFecha + datetime.timedelta(seconds=60)).time()
        ws.write(lcnt, 6, timeRound(nFT), stsTime)
        for e in range(5, len(lin)):
            try:
                ws.write(lcnt, e+2, float(lin[e]), sts)
            except:
                pass
                
    def grabarExportSAP(self):
        print("-Grabando Export SAP-")
        cabeceras = {
        "PedTraCg": {"Hoja1":["Clase Pedido", "", "Org Compra", "Grupo Compra", "Centro Destino", "", "Destino", "", "Material", "Cajas", "Unidad", "Centro Origen", "Fecha", "", "Suministro"]},
        "PedTraFr": {"Hoja1":["Clase Pedido", "", "Org Compra", "Grupo Compra", "Centro Destino", "", "Destino", "", "Material", "Cajas", "Unidad", "Centro Origen", "Fecha", "", "Suministro"]},
        "PedVtaCg": {"Hoja1":["Clase Pedido", "Oferta", "Z1", "Centro Destino", "Z2", "", "", "Material", "Cajas", "Unidad", "Centro Origen", "Fecha"]}, 
        "PedVtaFr": {"Hoja1":["Clase Pedido", "Oferta", "Z1", "Centro Destino", "Z2", "", "", "Material", "Cajas", "Unidad", "Centro Origen", "Fecha"]}, 
        "transportes": {"Cabecera":["Corr. Camión", "Clase Transp.", "PPTransp.", "Emp. Transp.", "Fecha", "Tipo Camión", "Separador", "ZDMO", "Observaciones", "Otro 1", "Otro 2", "Ruta"],
                        "Detalle":["Corr. Camión", "Nodo", "Camion-Entrega", "Fec.Lleg.", "Hr.Lleg.", "Fec.Sal.", "Hr.Sal.", "Po C", "Cer C", "El C", "Sa C", "Pa C", "Ho C", "Po F", "Ce F", "Pa F", "Ce", "Sa F", "Vin", "Vacun", "Otro 4", "Otro 5", "Otro 6"]
                        },
        } 

        lineas = self.srcRep["venta-traslado"]
  
        sts = xlwt.easyxf('font: colour black;')
        #stsDate = xlwt.easyxf('font: colour black;', num_format_str='DD-MM-YYYY')
        stsDate = xlwt.easyxf('font: colour black;', num_format_str='DD.MM.YYYY')
        stsTime = xlwt.easyxf('font: colour black;', num_format_str='HH:mm')
        stsb = xlwt.easyxf('font: bold true, colour black;')
        wss = []
        for cab in cabeceras:
            wb = xlwt.Workbook()
            for hoj in cabeceras[cab].keys():
                ws = wb.add_sheet(hoj)
                wss.append(ws)
                ccnt = 0
                for col in cabeceras[cab][hoj]:
                    ws.write(0, ccnt, col, stsb)
                    ccnt += 1
                lcnt = 1
                sap = None
                for lin in lineas:
                    vr = lin[3]
                    if not vr in self.nodos.keys():
                        try:
                            vr = int(vr)
                        except:
                            pass                        
                    #lin[3] = lin[3].replace("T1632", "T163_2").replace("P60472", "60472")
                    if cab[3:6] == "Tra" and self.nodos[vr][0] != "Venta Directa":
                        sap = self.sap["SAP2"]
                        if cab[6:] == "Cg" and self.materiales[int(lin[1])].estado == "Congelado":
                            self.imprimirLineaTraslado(lcnt, sap, lin, sts, ws, stsDate)
                            lcnt += 1
                        if cab[6:] == "Fr" and self.materiales[int(lin[1])].estado == "Refrigerado":
                            self.imprimirLineaTraslado(lcnt, sap, lin, sts, ws, stsDate)
                            lcnt += 1
                    elif cab[3:6] == "Vta" and self.nodos[vr][0] == "Venta Directa":
                        sap = self.sap["SAP3"]                    
                        if cab[6:] == "Cg" and self.materiales[int(lin[1])].estado == "Congelado":
                            self.imprimirLineaVenta(lcnt, sap, lin, sts, ws, stsDate)
                            lcnt += 1
                        if cab[6:] == "Fr" and self.materiales[int(lin[1])].estado == "Refrigerado":
                            self.imprimirLineaVenta(lcnt, sap, lin, sts, ws, stsDate)
                            lcnt += 1
                if cab == "transportes":
                    sap = self.sap["SAP1"]
                    lineasT = []
                    lcnt = 1
                    if hoj == "Cabecera":
                        for lin in self.srcRep["transportes-cabecera"]:
                            self.imprimirLineaCabecera(lcnt, sap, lin, sts, ws, stsDate)
                            lcnt += 1
                    else:
                        for lin in self.srcRep["transportes-detalle"]:
                            self.imprimirLineaDetalle(lcnt, sap, lin, sts, ws, stsDate, stsTime)
                            lcnt += 1
                    
            wb.save(self.pathSap + "/" + cab + "_" + self.fecha.strftime('%d.%m.%Y') + ".xls")
            



    def imprimirLineaZlogTransportes_(self, ws, llegadasCamiones, csl, splr, valn, vr, lcnt, remplazoPlanta=None, esPSS=False, llegadasCamionesPL=None):
        ws.cell(row=lcnt, column=1, value=self.fecha).style = 'stsDate'
        if remplazoPlanta is None:
            ws.cell(row=lcnt, column=2, value=self.nodos[splr[-1]][2]).style = 'sts'
        else:
            ws.cell(row=lcnt, column=2, value=self.nodos[vr][2]).style = 'sts'
        if remplazoPlanta is None:
            dtFecha = datetime.datetime.strptime(self.fecha.strftime('%Y%m%d'), '%Y%m%d')
            nFecha = dtFecha + datetime.timedelta(seconds=int(llegadasCamiones[csl[0]]))
        else:            
            dtFecha = datetime.datetime.strptime(self.fecha.strftime('%Y%m%d'), '%Y%m%d')
            nFecha = dtFecha + datetime.timedelta(seconds=int(csl[5]))
        ws.cell(row=lcnt, column=3, value=nFecha.date()).style = 'stsDate'
        ws.cell(row=lcnt, column=4, value=nFecha.time()).style = 'stsTime'
        ws.cell(row=lcnt, column=5, value=valn).style = 'sts'
        ws.cell(row=lcnt, column=6, value=float(csl[0])).style = 'sts'
        if remplazoPlanta is None:
            ws.cell(row=lcnt, column=7, value=vr[2:]).style = 'sts'
        else:
            ws.cell(row=lcnt, column=7, value=remplazoPlanta[2:]).style = 'sts'
        ws.cell(row=lcnt, column=8, value=self.sectores[csl[9]]).style = 'sts'
        if not esPSS:
            dtFecha = datetime.datetime.strptime(self.fecha.strftime('%Y%m%d'), '%Y%m%d')
            nFecha = dtFecha + datetime.timedelta(seconds=int(csl[5]))
        else:
            dtFecha = datetime.datetime.strptime(self.fecha.strftime('%Y%m%d'), '%Y%m%d')
            nFecha = dtFecha + datetime.timedelta(seconds=int(llegadasCamionesPL[csl[0]][0]))
        ws.cell(row=lcnt, column=9, value=nFecha.date()).style = 'stsDate'
        ws.cell(row=lcnt, column=10, value=nFecha.time()).style = 'stsTime'
        if not esPSS:
            nFecha = dtFecha + datetime.timedelta(seconds=int(csl[6]))
        else:
            nFecha = dtFecha + datetime.timedelta(seconds=int(llegadasCamionesPL[csl[0]][1]))
        ws.cell(row=lcnt, column=11, value=nFecha.date()).style = 'stsDate'
        ws.cell(row=lcnt, column=12, value=nFecha.time()).style = 'stsTime'
        ws.cell(row=lcnt, column=13, value=float(csl[11])).style = 'stsNum'
        ws.cell(row=lcnt, column=14, value=str(int(self.estadosMaterial[csl[10].replace("Fresco", "refrigerado").lower()])).zfill(5)).style = 'sts'
        ws.cell(row=lcnt, column=15, value=csl[10].replace("Fresco", "refrigerado").upper()).style = 'sts'
        separador = ""
        if csl[7] == "S":
            separador = "mixto"
        else:
            separador = csl[10].lower()
        ws.cell(row=lcnt, column=16, value=separador).style = 'sts'
        ws.cell(row=lcnt, column=17, value=float(csl[12])).style = 'stsNum'
        compartido = ""
        if csl[8] == "C":
            compartido = "compartido"
        ws.cell(row=lcnt, column=18, value=compartido).style = 'sts'
        ws.cell(row=lcnt, column=19, value=csl[1].replace("P", " P")).style = 'sts'
        ws.cell(row=lcnt, column=20, value="").style = 'sts'
        ws.cell(row=lcnt, column=21, value="").style = 'sts'
        spr = []
        descargas = ""
        for pr in splr:
            vr = pr 
            if not pr in self.nodos.keys():
                vr = int(pr)
            # if vr == 60472:
            #     vr = "P" + str(int(vr))
            spr.append(self.nodos[vr][2])
        pv = 1
        for e in range(1, len(spr)):
            if splr[e][0:2] == "Su":
                descargas += (str(pv) + "º Descarga: " + spr[e] + " - ")
                pv += 1
        if pv <= 2:
            descargas = ""                
        ws.cell(row=lcnt, column=22, value=descargas).style = 'sts'
        interp = ""
        if csl[2] == "interplanta":
            interp = "X"
        ws.cell(row=lcnt, column=23, value=interp).style = 'sts'



    def grabarZlogTransportes(self):
        print("-Grabando Zlog-Transportes-")
        bd = Side(border_style='thin')
        border = Border(left=bd, top=bd, right=bd, bottom=bd)
        center = Alignment(horizontal="center", vertical="center")
        font = Font(bold=True)

        stsTitulo = NamedStyle(name="stsTitulo")
        stsTitulo.border = border
        stsTitulo.alignment = center
        stsTitulo.font = font

        sts = NamedStyle(name="sts")
        sts.border = border

        stsDate = NamedStyle(name="stsDate")
        stsDate.border = border
        stsDate.number_format = 'DD/MM/YYYY' 

        stsTime = NamedStyle(name="stsTime")
        stsTime.border = border
        stsTime.number_format = 'HH:mm:ss' 

        stsNum = NamedStyle(name="stsNum")
        stsNum.border = border
        stsNum.number_format = '#,##0.000' 

        wb = Workbook()
        wb.add_named_style(stsTitulo)
        wb.add_named_style(sts)
        wb.add_named_style(stsDate)
        wb.add_named_style(stsTime)
        wb.add_named_style(stsNum)

        ws = wb.active
        ws.title = "Transportes"
        ws.cell(row=1, column=1, value="Fecha de Despacho").style = 'stsTitulo'
        ws.cell(row=1, column=2, value="Destino").style = 'stsTitulo'
        ws.cell(row=1, column=3, value="Fecha Destino").style = 'stsTitulo'
        ws.cell(row=1, column=4, value="Hora Destino").style = 'stsTitulo'
        ws.cell(row=1, column=5, value="Transportista").style = 'stsTitulo'
        ws.cell(row=1, column=6, value="N° Camión SAP").style = 'stsTitulo'
        ws.cell(row=1, column=7, value="Planta").style = 'stsTitulo'
        ws.cell(row=1, column=8, value="Tipo Material").style = 'stsTitulo'
        ws.cell(row=1, column=9, value="Fecha Citación").style = 'stsTitulo'
        ws.cell(row=1, column=10, value="Hora Citación").style = 'stsTitulo'
        ws.cell(row=1, column=11, value="Fecha Salida").style = 'stsTitulo'
        ws.cell(row=1, column=12, value="Hora Salida").style = 'stsTitulo'
        ws.cell(row=1, column=13, value="Cantidad Pallet").style = 'stsTitulo'
        ws.cell(row=1, column=14, value="Estado").style = 'stsTitulo'
        ws.cell(row=1, column=15, value="Descripción Estado").style = 'stsTitulo'
        ws.cell(row=1, column=16, value="Separador").style = 'stsTitulo'
        ws.cell(row=1, column=17, value="Cantidad de Kilos").style = 'stsTitulo'
        ws.cell(row=1, column=18, value="Compartido").style = 'stsTitulo'
        ws.cell(row=1, column=19, value="Tipo de Camión").style = 'stsTitulo'
        ws.cell(row=1, column=20, value="Ruta").style = 'stsTitulo'
        ws.cell(row=1, column=21, value="Estado Carga").style = 'stsTitulo'
        ws.cell(row=1, column=22, value="Observaciones").style = 'stsTitulo'
        ws.cell(row=1, column=23, value="Interplanta").style = 'stsTitulo'
        llegadasCamiones = {}
        llegadasCamionesPL = {}
        camionRuta = {}
        for csl in self.srcRep["transportes-detalle"]:
            llegadasCamiones[csl[0]] = csl[2]
            if csl[1].startswith("Pl"):
                llegadasCamionesPL[csl[0]] = [csl[2], csl[3]]
        lcnt = 2
        llaves = set()
        uAndenes = []
        for csl in self.srcRep["capacidades"]:
            vr = csl[3]
            spr = []
            valn = ""
            splr = csl[4].split("-")
            if not csl[0] in camionRuta.keys() and len(splr) == 3 and vr==splr[0] and not splr[1].startswith("Pl") and not splr[2].startswith("Pl"):
                camionRuta[csl[0]] = {}
                camionRuta[csl[0]][splr[1]] = []
                camionRuta[csl[0]][splr[2]] = []
                continue

            if csl[0] in camionRuta.keys() and len(splr) == 3 and vr==splr[0] and not splr[1].startswith("Pl") and not splr[2].startswith("Pl"):
                continue

            if csl[0] in camionRuta.keys() and csl[3] in camionRuta[csl[0]].keys():
                camionRuta[csl[0]][csl[3]].append(csl)
                continue
            else:
                for pr in splr:
                    spr.append(self.nodos[pr][2])
                try:
                    valn = self.nodoTransportista[splr[-1]]
                except:
                    pass
                if (csl[3].startswith("Pl") and csl[3] != splr[1]) or (csl[3].startswith("Pl") and csl[3] == splr[1] and len(splr) != 2):
                    self.imprimirLineaZlogTransportes_(ws, llegadasCamiones, csl, splr, valn, vr, lcnt)
                    lcnt += 1
                 
        for i in camionRuta.keys():
            for j in camionRuta[i].keys():
                for csl in camionRuta[i][j]:
                    vr = csl[3]
                    spr = []
                    valn = ""
                    splr = csl[4].split("-")
                    for pr in splr:
                        spr.append(self.nodos[pr][2])
                    try:
                        valn = self.nodoTransportista[splr[-1]]
                    except:
                        pass
                    self.imprimirLineaZlogTransportes_(ws, llegadasCamiones, csl, splr, valn, vr, lcnt, splr[0], splr[0].startswith("Pl") and not splr[1].startswith("Pl")  and not splr[2].startswith("Pl"), llegadasCamionesPL)
                    lcnt += 1

        wb.save(self.pathSap + "/ZLOG_Transportes.xlsx")



    def agregarIndicadoresCapacidadAgendamiento(self, wb):
        print("-Grabando Indicadores-capacidad-agendamiento-")
        sts = xlwt.easyxf('font: colour black; borders: left thin, right thin, top thin, bottom thin;')
        stsNum = xlwt.easyxf('font: colour black; borders: left thin, right thin, top thin, bottom thin;', num_format_str = '#,##0.000')
        stsb = xlwt.easyxf('font: bold true, colour black; borders: left thin, right thin, top thin, bottom thin;')
        #wb = xlwt.Workbook()

        stsDate = xlwt.easyxf('font: colour black; borders: left thin, right thin, top thin, bottom thin;', num_format_str='DD/MM/YYYY')
        stsTime = xlwt.easyxf('font: colour black; borders: left thin, right thin, top thin, bottom thin;', num_format_str='HH:mm')
        ws = wb.add_sheet("Utilización Capacidades")
        ws.write(0, 0, "Fecha de Programa", stsb)
        ws.write(0, 1, "Número Camión", stsb)
        ws.write(0, 2, "Tipo Camión", stsb)
        ws.write(0, 3, "Agente Servicios", stsb)
        ws.write(0, 4, "Tipo Viaje", stsb)
        ws.write(0, 5, "Tipo Nodo", stsb)
        ws.write(0, 6, "Nodo", stsb)
        ws.write(0, 7, "Nombre Nodo", stsb)
        ws.write(0, 8, "Ruta", stsb)
        ws.write(0, 9, "Fec.Lleg.", stsb)        
        ws.write(0, 10, "Hr.Lleg.", stsb)
        ws.write(0, 11, "Fec.Sal.", stsb)
        ws.write(0, 12, "Hor.Sal.", stsb)
        ws.write(0, 13, "Separador", stsb)
        ws.write(0, 14, "Compartido", stsb)
        ws.write(0, 15, "Sector", stsb)
        ws.write(0, 16, "Descripción Estado", stsb)
        ws.write(0, 17, "Pallets", stsb)
        ws.write(0, 18, "Kilos", stsb)
        ws.write(0, 19, "Inicio", stsb)        
        ws.write(0, 20, "Operación", stsb) 
        
        lcnt = 1
        llaves = set()
        uAndenes = []
        for lidx in self.srcRep["capacidades"]:
            csl = lidx#.split(";")[0:-1]
            #if lcnt > 0:
            uaLinea = []
            ws.write(lcnt, 0, self.fecha, stsDate)
            uaLinea.append(self.fecha)
            ws.write(lcnt, 1, float(csl[0]), sts)
            uaLinea.append(float(csl[0]))
            ws.write(lcnt, 2, csl[1].replace("P", " P"), sts)
            uaLinea.append(csl[1])
            spr = []
            valn = ""
            splr = csl[4].split("-")
            for pr in splr:
                spr.append(self.nodos[pr][2])
            try:
                valn = self.nodoTransportista[splr[-1]]
            except:
                pass
            ws.write(lcnt, 3, valn, sts)
            uaLinea.append(valn)
            ws.write(lcnt, 4, csl[2], sts)
            uaLinea.append(csl[2])
            vr = csl[3]
            ws.write(lcnt, 5, self.nodos[vr][0], sts)
            uaLinea.append(self.nodos[vr][0])
            ws.write(lcnt, 6, vr[2:], sts)
            uaLinea.append(vr)
            ws.write(lcnt, 7, self.nodos[vr][2], sts)
            uaLinea.append(self.nodos[vr][2])

            ws.write(lcnt, 8, " - ".join(spr), sts)
            uaLinea.append(" - ".join(spr))
            dtFecha = datetime.datetime.strptime(self.fecha.strftime('%Y%m%d'), '%Y%m%d')
            nFecha = dtFecha + datetime.timedelta(seconds=int(csl[5]))
            ws.write(lcnt, 9, nFecha.date(), stsDate)
            ws.write(lcnt, 10, nFecha.time(), stsTime)
            uaLinea.append(nFecha)
            uaLinea.append(int(csl[6])-int(csl[5]))
            nFecha = dtFecha + datetime.timedelta(seconds=int(csl[6]))
            ws.write(lcnt, 11, nFecha.date(), stsDate)
            ws.write(lcnt, 12, nFecha.time(), stsTime)
            separador = ""
            if csl[7] == "S":
                separador = "si"
            ws.write(lcnt, 13, separador, sts)
            uaLinea.append(separador)
            compartido = ""
            if csl[8] == "C":
                compartido = "compartido"
            ws.write(lcnt, 14, compartido, sts)
            uaLinea.append(compartido)
            ws.write(lcnt, 15, csl[9].capitalize(), sts)
            ws.write(lcnt, 16, csl[10].upper(), sts)
            ws.write(lcnt, 17, float(csl[11]), stsNum)
            ws.write(lcnt, 18, float(csl[12]), stsNum)
            x= "X"
            if csl[0]+csl[3]+csl[4] in llaves:
                x=""
            else:
                uaLinea.append(csl[13].capitalize())
                uAndenes.append(uaLinea)

            ws.write(lcnt, 19, x, stsNum)
            llaves.add(csl[0]+csl[3]+csl[4])
            ws.write(lcnt, 20, csl[13].capitalize(), sts)
            lcnt += 1
        
        ws = wb.add_sheet("Utilización Andenes")
        ws.write(0, 0, "Fecha de Programa", stsb)
        ws.write(0, 1, "Número Camión", stsb)
        ws.write(0, 2, "tipo Camión", stsb)
        ws.write(0, 3, "Agente Servicios", stsb)
        ws.write(0, 4, "Tipo Viaje", stsb)
        ws.write(0, 5, "Tipo Nodo", stsb)
        ws.write(0, 6, "Nodo", stsb)
        ws.write(0, 7, "Nombre Nodo", stsb)
        ws.write(0, 8, "Ruta", stsb)
        ws.write(0, 9, "Fecha", stsb)        
        ws.write(0, 10, "Hora", stsb)
        ws.write(0, 11, "Separador", stsb)
        ws.write(0, 12, "Compartido", stsb)
        ws.write(0, 13, "Inicio", stsb)        
        ws.write(0, 14, "Operación", stsb) 
        lcnt = 1
        for lin in uAndenes: 
            for e in range(0, int(int(lin[10])/1800)+1):
                ws.write(lcnt, 0, lin[0], stsDate)
                ws.write(lcnt, 1, lin[1], sts)                
                ws.write(lcnt, 2, lin[2].replace("P", " P"), sts)
                ws.write(lcnt, 3, lin[3], sts)
                ws.write(lcnt, 4, lin[4], sts)
                ws.write(lcnt, 5, lin[5], sts)
                ws.write(lcnt, 6, lin[6][2:], sts)
                ws.write(lcnt, 7, lin[7], sts)
                ws.write(lcnt, 8, lin[8], sts)
                nFecha = lin[9] + datetime.timedelta(seconds=1800*e)
                ws.write(lcnt, 9, nFecha.date(), stsDate)
                ws.write(lcnt, 10, nFecha.time(), stsTime)
                ws.write(lcnt, 11, lin[11], sts)
                ws.write(lcnt, 12, lin[12], sts)
                inicio = ""
                if e == 0:
                    inicio = "X"
                ws.write(lcnt, 13, inicio, sts)
                ws.write(lcnt, 14, lin[13], sts)
                lcnt += 1
        wb.save(self.archivoIndicadores)



    # ###################################################################
    # # GRABA ARCHIVO CARGA-SECTOR-PALLET
    # ###################################################################
    # def grabarDetalleCargaSectorPallets(self):
    #     datosEstandarizados = contenedor.Contenedor().datosEstandarizados
    #     print("-Grabando Detalle Carga-Sector-Pallets-")
    #     sts = xlwt.easyxf('font: colour black; borders: left thin, right thin, top thin, bottom thin;')
    #     stsb = xlwt.easyxf('font: bold true, colour black; borders: left thin, right thin, top thin, bottom thin;')
    #     wb = xlwt.Workbook()

    #     ########################################
    #     # Hoja Detalle
    #     ########################################
    #     contadorPallets = {}
    #     arch = open(datosEstandarizados.pathTmp + "/SalidaDetalle.txt","r") 
    #     linea = 0
    #     for lidx in arch.readlines():
    #         if linea > 0:
    #             csl = lidx.split(";")[0:-1]
    #             if not (csl[0], csl[1], csl[4], csl[5], csl[6], csl[8], self.materiales[int(csl[3])].sector, self.materiales[int(csl[3])].estado) in contadorPallets.keys():
    #                 contadorPallets[(csl[0], csl[1], csl[4], csl[5], csl[6], csl[8], self.materiales[int(csl[3])].sector, self.materiales[int(csl[3])].estado)] = set()    
    #             contadorPallets[(csl[0], csl[1], csl[4], csl[5], csl[6], csl[8], self.materiales[int(csl[3])].sector, self.materiales[int(csl[3])].estado)].add(csl[2])
    #         linea += 1

    #     ws = wb.add_sheet("Sect-Pal-Cam")
    #     lcnt = 1
    #     cabecera = ["Fecha", "Nro. Camión", "Tipo Viaje", "Centro Descarga", "Sector", "Estado", "Nodo Origen", "Nombre Origen", "Nodo Destino", "Nombre Destino", "Pallets"]
                    
    #     ccnt = 0
    #     for e in cabecera:
    #         ws.write(0, ccnt, e, stsb)
    #         ccnt += 1

    #     for key, value in contadorPallets.items():
    #         csl = key
    #         ws.write(lcnt, 0, self.fecha.strftime('%d/%m/%Y'), sts)
    #         ws.write(lcnt, 1, float(csl[0]), sts)                    
    #         ws.write(lcnt, 2, csl[1], sts)                    
    #         ws.write(lcnt, 3, self.nodos[csl[5]][2], sts)
    #         ws.write(lcnt, 4, csl[6], sts)
    #         ws.write(lcnt, 5, csl[7], sts)
    #         ws.write(lcnt, 6, datosEstandarizados.varNodo[csl[2]], sts)
    #         ws.write(lcnt, 7, self.nodos[csl[2]][2], sts)
    #         ws.write(lcnt, 8, datosEstandarizados.varNodo[csl[3]], sts)
    #         vr = self.nodos[csl[3]][2]
    #         try:
    #             if csl[6] == "S":
    #                 vr = datosEstandarizados.destinatariosMercOperZDM[csl[3]][-1]
    #             else:
    #                 vr = datosEstandarizados.destinatariosMercOperZDM[csl[3]][0]
    #         except:
    #             pass
    #         ws.write(lcnt, 9, vr, sts)
    #         ws.write(lcnt, 10, len(value), sts)
    #         lcnt += 1            

    #     wb.save(datosEstandarizados.archivoDetalle[:-4] + "_sector_pallets.xls")



    ###################################################################
    # GRABA ARCHIVO DETALLE CARGA
    ###################################################################
    def grabarDetalle(self):
        datosEstandarizados = contenedor.Contenedor().datosEstandarizados
        print("-Grabando Detalle Carga-")
        sts = xlwt.easyxf('font: colour black; borders: left thin, right thin, top thin, bottom thin;')
        stsb = xlwt.easyxf('font: bold true, colour black; borders: left thin, right thin, top thin, bottom thin;')
        wb = xlwt.Workbook()
        ########################################
        # Pre procesado SalidaDetalle.txt
        ########################################
        arch = open(datosEstandarizados.pathTmpHeuristica + "/SalidaDetalle.txt","r") 
        salidaDetalle = []
        camionesPrimeriosPalletMaterial = {}
        filasAcumuladas = {}
        for idx, linea in enumerate(arch.readlines()):
            fila = linea.split(";")[0:-1]
            llave = f"{fila[0]};{fila[1]};{fila[2]};{fila[3]};{fila[4]};{fila[5]};{fila[6]};{fila[8]};{fila[9]}"
            if idx > 0:
                if not llave in filasAcumuladas.keys():
                    filasAcumuladas[llave] = fila
                    filasAcumuladas[llave][7] = int(filasAcumuladas[llave][7])
                else:
                    filasAcumuladas[llave][7] += int(fila[7])
                
        for idx, fila in enumerate(filasAcumuladas.values()):
            if fila[1] == "primario" or fila[1] == "BOLSA":
                #idCamino;idPallet;idMaterial;cuadratura
                llave = f"{fila[0]};{fila[2]};{fila[3]};{fila[9]}"
                if not llave in camionesPrimeriosPalletMaterial.keys():
                    camionesPrimeriosPalletMaterial[llave] = [fila[4], fila[5]]
                else:
                    camionesPrimeriosPalletMaterial[llave] = [fila[4]] + camionesPrimeriosPalletMaterial[llave]

        ########################################
        # Hoja Detalle
        ########################################
        ws = wb.add_sheet("Mat-Pal-Cam")
        lcnt = 0
        ccnt = 0
        cabecera = ["Fecha", "Nro. Camión", "Tipo Viaje", "Id Pallet", "Centro Descarga", "Sector", "Estado", "Material", "Descripción", "Nodo Origen", "Nombre Origen", "Nodo Destino", "Nombre Destino", "Cajas"]
        for e in cabecera:
            ws.write(lcnt, ccnt, e, stsb)
            ccnt += 1
        lcnt += 1
        for csl in filasAcumuladas.values():        
            ccnt = 0            
            ws.write(lcnt, ccnt, self.fecha.strftime('%d/%m/%Y'), sts)
            ccnt += 1
            for pcel in range(0, len(csl)-2):
                cel = csl[pcel]
                if pcel == 6:
                    continue
                if ccnt == 2:
                    if cel == "BOLSA":
                        cel = "primario"
                if ccnt == 4:
                    ws.write(lcnt, ccnt, self.nodos[csl[-2]][2], sts)
                    ccnt += 1
                    ws.write(lcnt, ccnt, self.materiales[int(cel)].sector, sts)
                    ws.write(lcnt, ccnt + 1, self.materiales[int(cel)].estado, sts)
                    ccnt += 2
                celf = cel
                if cel in datosEstandarizados.varNodo.keys():
                    celf = datosEstandarizados.varNodo[cel]
                try:
                    celf = float(cel)
                except:
                    pass                        
                if csl[1] != "interplanta" and ccnt == 11:
                    llave = f"{csl[0]};{csl[2]};{csl[3]};{csl[9]}"
                    celf = camionesPrimeriosPalletMaterial[llave][-1]
                ws.write(lcnt, ccnt, celf, sts)                    
                if ccnt == 9 or ccnt == 11:
                    if csl[1] != "interplanta" and ccnt == 11:
                        vr = celf
                    else:
                        vr = cel
                    if not cel in self.nodos.keys():
                        vr = int(cel)
                    ccnt += 1
                    ccs = ""
                    if ccnt == 12:
                        try:
                            if csl[6] == "S":
                                ws.write(lcnt, ccnt, datosEstandarizados.destinatariosMercOperZDM[vr][-1], sts)
                            else:
                                ws.write(lcnt, ccnt, datosEstandarizados.destinatariosMercOperZDM[vr][0], sts)
                        except:
                            ws.write(lcnt, ccnt, self.nodos[vr][2], sts)
                    if ccnt == 10:
                        ws.write(lcnt, ccnt, self.nodos[vr][2], sts)
                if ccnt == 7:
                    ccnt += 1
                    ws.write(lcnt, ccnt, self.materiales[int(cel)].descripcion, sts)
                ccnt += 1
            lcnt += 1            

        ########################################
        # Hoja Detalle2
        ########################################
        arch = open(datosEstandarizados.pathTmpHeuristica + "/SalidaDetalle2.txt","r") 
        ws = wb.add_sheet("Mat OD")
        lcnt = 0
        jhsetKeys = datosEstandarizados.JHSET.keys()
        ddCajasKeys = datosEstandarizados.ddCajas.keys() 
        ddaModelo = set()
        cabecera = ["Fecha", "Tipo Viaje", "Sector", "Estado", "Env-Granel", "Set", "Material", "Descripción", "Nodo Destino", "Nombre Destino", "Input"]
        for lidx in arch.readlines():
            ccnt = 0
            nPlantas = 0
            csl = lidx.split(";")[0:-1]
            if lcnt == 0:
                for e in cabecera:
                    ws.write(lcnt, ccnt, e, stsb)
                    ccnt += 1
                
                for e in csl[4:]:
                    ws.write(lcnt, ccnt, datosEstandarizados.varNodo[e], stsb)
                    ccnt += 1
            else:
                ws.write(lcnt, ccnt, self.fecha.strftime('%d/%m/%Y'), sts)
                clase = csl[0]
                if clase == "BOLSA":
                    clase = "primario"
                ws.write(lcnt, ccnt + 1, clase, sts)
                ws.write(lcnt, ccnt + 2, self.materiales[int(csl[1])].sector, sts)
                ws.write(lcnt, ccnt + 3, self.materiales[int(csl[1])].estado, sts)
                ws.write(lcnt, ccnt + 4, self.materiales[int(csl[1])].envgranel, sts)
                if (csl[2]+csl[3], int(csl[1])) in jhsetKeys:
                    ws.write(lcnt, ccnt + 5, "TRUE", sts)
                else:
                    ws.write(lcnt, ccnt + 5, "FALSE", sts)
                ws.write(lcnt, ccnt + 6, int(csl[1]), sts)
                ws.write(lcnt, ccnt + 7, self.materiales[int(csl[1])].descripcion, sts)
                cel = csl[2]
                celf = cel
                if cel in datosEstandarizados.varNodo.keys():
                    celf = datosEstandarizados.varNodo[cel]                
                ws.write(lcnt, ccnt + 8, celf, sts)                    
                vr = cel
                if not cel in self.nodos.keys():
                    try:
                        vr = int(cel)
                    except:
                        pass                        
                try:
                    if csl[3] == "S":
                        ws.write(lcnt, ccnt + 9, datosEstandarizados.destinatariosMercOperZDM[vr][-1], sts)
                    else:
                        ws.write(lcnt, ccnt + 9, datosEstandarizados.destinatariosMercOperZDM[vr][0], sts)
                except:
                    ws.write(lcnt, ccnt + 9, self.nodos[vr][2], sts)
                ddaModelo.add((csl[2]+csl[3], int(csl[1])))
                if (csl[2]+csl[3], int(csl[1])) in ddCajasKeys:
                    ws.write(lcnt, ccnt + 10, datosEstandarizados.ddCajas[csl[2]+csl[3], int(csl[1])], sts)
                for e in csl[4:]:
                    if e != "":
                        ws.write(lcnt, ccnt + 11, int(e), sts)
                    else:
                        ws.write(lcnt, ccnt + 11, 0, sts)
                    ccnt += 1
                    nPlantas += 1
            lcnt += 1
        difDda = ddCajasKeys - ddaModelo
        for e in difDda:
            ccnt = 0
            ws.write(lcnt, ccnt, self.fecha.strftime('%d/%m/%Y'), sts)
            ws.write(lcnt, ccnt + 1, "primario", sts) #"insatisfecho", sts)
            ws.write(lcnt, ccnt + 2, self.materiales[e[1]].sector, sts)
            ws.write(lcnt, ccnt + 3, self.materiales[e[1]].estado, sts)
            ws.write(lcnt, ccnt + 4, self.materiales[e[1]].envgranel, sts)
            if e in jhsetKeys:
                ws.write(lcnt, ccnt + 5, "TRUE", sts)
            else:
                ws.write(lcnt, ccnt + 5, "FALSE", sts)
            ws.write(lcnt, ccnt + 6, e[1], sts)
            ws.write(lcnt, ccnt + 7, self.materiales[e[1]].descripcion, sts)
            if e[0][-1] == "S":
                cel = e[0][:-1]
            else:
                cel = e[0]
            if cel in datosEstandarizados.varNodo.keys():
                celf = datosEstandarizados.varNodo[cel]            
            ws.write(lcnt, ccnt + 8, celf, sts)                    
            vr = cel
            if not cel in self.nodos.keys():
                try:
                    vr = int(cel)
                except:
                    pass                        
            try:
                if e[0][-1] == "S":
                    ws.write(lcnt, ccnt + 9, datosEstandarizados.destinatariosMercOperZDM[vr][-1], sts)
                else:
                    ws.write(lcnt, ccnt + 9, datosEstandarizados.destinatariosMercOperZDM[vr][0], sts)
            except:
                ws.write(lcnt, ccnt + 9, self.nodos[vr][2], sts)
            
            ws.write(lcnt, ccnt + 10, datosEstandarizados.ddCajas[e[0], e[1]], sts)
            for i in range(0, nPlantas):
                ws.write(lcnt, ccnt + 11, 0, sts)
                ccnt += 1
            lcnt += 1

        ########################################
        # Hoja Detalle3
        ########################################
        horaDescarga = {}
        for linea in self.srcRep["capacidades"]:
            if linea[13] == "descarga":
                horaDescarga[(linea[0], linea[3])] = int(linea[5])

        stsDate = xlwt.easyxf('font: colour black; borders: left thin, right thin, top thin, bottom thin;', num_format_str='DD/MM/YYYY')
        stsTime = xlwt.easyxf('font: colour black; borders: left thin, right thin, top thin, bottom thin;', num_format_str='HH:mm')
        ws = wb.add_sheet("Hora Llegada Mat")
        lcnt = 0
        ccnt = 0
        cabecera = ["Fecha", "Nro. Camión", "Tipo Viaje", "Id Pallet", "Centro Descarga", "Sector", "Estado", "Material", "Descripción", "Nodo Origen", "Nombre Origen", "Nodo Destino", "Nombre Destino", "Fecha Llegada", "Hora Llegada", "Cajas Sin Cuadratura", "Cajas Cuadratura"]
        for e in cabecera:
            ws.write(lcnt, ccnt, e, stsb)
            ccnt += 1
        lcnt += 1
        for csl in filasAcumuladas.values():        
            ccnt = 0            
            ws.write(lcnt, ccnt, self.fecha.strftime('%d/%m/%Y'), sts)
            ccnt += 1
            for pcel in range(0, len(csl)-3):
                cel = csl[pcel]
                if pcel == 6:
                    continue
                if ccnt == 2:
                    if cel == "BOLSA":
                        cel = "primario"                    
                if ccnt == 4:
                    ws.write(lcnt, ccnt, self.nodos[csl[-2]][2], sts)
                    ccnt += 1
                    ws.write(lcnt, ccnt, self.materiales[int(cel)].sector, sts)
                    ws.write(lcnt, ccnt + 1, self.materiales[int(cel)].estado, sts)
                    ccnt += 2
                celf = cel
                if cel in datosEstandarizados.varNodo.keys():
                    celf = datosEstandarizados.varNodo[cel]
                try:
                    celf = float(cel)
                except:
                    pass          
                if csl[1] != "interplanta" and ccnt == 11:
                    llave = f"{csl[0]};{csl[2]};{csl[3]};{csl[9]}"
                    celf = camionesPrimeriosPalletMaterial[llave][-1]
                ws.write(lcnt, ccnt, celf, sts)                    
                if ccnt == 9 or ccnt == 11:
                    if csl[1] != "interplanta" and ccnt == 11:
                        vr = celf
                    else:
                        vr = cel
                    if not cel in self.nodos.keys():
                        vr = int(cel)
                    ccnt += 1
                    ccs = ""
                    if ccnt == 12:
                        try:
                            if csl[6] == "S":
                                ws.write(lcnt, ccnt, datosEstandarizados.destinatariosMercOperZDM[vr][-1], sts)
                            else:
                                ws.write(lcnt, ccnt, datosEstandarizados.destinatariosMercOperZDM[vr][0], sts)
                        except:
                            ws.write(lcnt, ccnt, self.nodos[vr][2], sts)
                    if ccnt == 10:
                        ws.write(lcnt, ccnt, self.nodos[vr][2], sts)
                if ccnt == 7:
                    ccnt += 1
                    ws.write(lcnt, ccnt, self.materiales[int(cel)].descripcion, sts)
                ccnt += 1
            try: 
                dtFecha = datetime.datetime.strptime(self.fecha.strftime('%Y%m%d'), '%Y%m%d')
                nFecha = dtFecha + datetime.timedelta(seconds=horaDescarga[(csl[0], csl[-5])])
                ws.write(lcnt, 13, nFecha.date(), stsDate)
                ws.write(lcnt, 14, nFecha.time(), stsTime)
            except:
                ws.write(lcnt, 13, "", sts)
                ws.write(lcnt, 14, "", sts)
            if csl[-1] == "SI":
                ws.write(lcnt, 15, "0", sts)                    
                ws.write(lcnt, 16, csl[len(csl)-3], sts)
            else:
                ws.write(lcnt, 15, csl[len(csl)-3], sts)                    
                ws.write(lcnt, 16, "0", sts)

            lcnt += 1     


        # ########################################
        # # Hoja Detalle 4
        # ########################################
        # contadorPallets = {}
        # arch = open(datosEstandarizados.pathTmp + "/SalidaDetalle.txt","r") 
        # linea = 0
        # for lidx in arch.readlines():
        #     if linea > 0:
        #         csl = lidx.split(";")[0:-1]
        #         if not (csl[0], csl[1], csl[4], csl[5], csl[6], csl[8], self.materiales[int(csl[3])].sector, self.materiales[int(csl[3])].estado) in contadorPallets.keys():
        #             contadorPallets[(csl[0], csl[1], csl[4], csl[5], csl[6], csl[8], self.materiales[int(csl[3])].sector, self.materiales[int(csl[3])].estado)] = set()    
        #         contadorPallets[(csl[0], csl[1], csl[4], csl[5], csl[6], csl[8], self.materiales[int(csl[3])].sector, self.materiales[int(csl[3])].estado)].add(csl[2])
        #     linea += 1

        # arch = open(datosEstandarizados.pathTmp + "/SalidaDetalle.txt","r") 
        # ws = wb.add_sheet("Sect-Pal-Cam")
        # lcnt = 0
        # cabecera = ["Fecha", "Nro. Camión", "Tipo Viaje", "Cantidad Pallets", "Centro Descarga", "Sector", "Estado", "Material", "Descripción", "Nodo Origen", "Nombre Origen", "Nodo Destino", "Nombre Destino", "Cajas"]
        # for lidx in arch.readlines():
        #     ccnt = 0
        #     if lcnt == 0:
        #         for e in cabecera:
        #             ws.write(lcnt, ccnt, e, stsb)
        #             ccnt += 1
        #     else:
        #         csl = lidx.split(";")[0:-1]
        #         ws.write(lcnt, ccnt, self.fecha.strftime('%d/%m/%Y'), sts)
        #         ccnt += 1
        #         for pcel in range(0, len(csl)-2):
        #             cel = csl[pcel]
        #             if pcel == 6:
        #                 continue
        #             if ccnt == 4:
        #                 ws.write(lcnt, ccnt, self.nodos[csl[-2]][2], sts)
        #                 ccnt += 1
        #                 ws.write(lcnt, ccnt, self.materiales[int(cel)].sector, sts)
        #                 ws.write(lcnt, ccnt + 1, self.materiales[int(cel)].estado, sts)
        #                 ccnt += 2
        #             celf = cel
        #             if cel in datosEstandarizados.varNodo.keys():
        #                 celf = datosEstandarizados.varNodo[cel]
        #             try:
        #                 celf = float(cel)
        #             except:
        #                 pass    
        #             if ccnt == 3:
        #                 cantidad = len(contadorPallets[(csl[0], csl[1], csl[4], csl[5], csl[6], csl[8], self.materiales[int(csl[3])].sector, self.materiales[int(csl[3])].estado)])
        #                 ws.write(lcnt, ccnt, cantidad, sts)
        #             else:                    
        #                 ws.write(lcnt, ccnt, celf, sts)                    
        #             if ccnt == 9 or ccnt == 11:
        #                 vr = cel
        #                 if not cel in self.nodos.keys():
        #                     vr = int(cel)
        #                 # if vr == 60472:
        #                 #     vr = "P" + str(vr)                 
        #                 ccnt += 1
        #                 ccs = ""
        #                 if ccnt == 12:
        #                     try:
        #                         # if vr == "P60472":
        #                         #     vr = 60472
        #                         if csl[6] == "S":
        #                             ws.write(lcnt, ccnt, datosEstandarizados.destinatariosMercOperZDM[vr][-1], sts)
        #                         else:
        #                             ws.write(lcnt, ccnt, datosEstandarizados.destinatariosMercOperZDM[vr][0], sts)
        #                     except:
        #                         ws.write(lcnt, ccnt, self.nodos[vr][2], sts)
        #                 if ccnt == 10:
        #                     ws.write(lcnt, ccnt, self.nodos[vr][2], sts)
        #             if ccnt == 7:
        #                 ccnt += 1
        #                 ws.write(lcnt, ccnt, self.materiales[int(cel)].descripcion, sts)
        #             ccnt += 1
        #     lcnt += 1            


        wb.save(datosEstandarizados.archivoDetalle)



    ###################################################################
    # GRABA ARCHIVO RUTAS
    ###################################################################
    def leerCargaRutas(self, archivo):
        cargaRutas = {}
        origenes = {}
        arch = open(archivo,"r") 
        for l in arch.readlines():
            sl = l.split(";")
            ssi = ""
            if sl[7] == "1":
                ssi = "si"
            cargaRutas[tuple(sl[0:6])] = (float(sl[6]), ssi, float(sl[8]), sl[9], sl[10][2:])
            if not sl[1] in origenes.keys():
                origenes[sl[1]] = {}
            if not sl[4] in origenes[sl[1]].keys():
                origenes[sl[1]][sl[4]] = {}
            origenes[sl[1]][sl[4]][sl[5]] = 0
        arch.close()
        return cargaRutas, origenes
        

    def grabarRutas(self):
        print("-Grabando Rutas-")
        fc = {"Refrigerado":('F', 'light_yellow'), "Congelado":('C', 'pale_blue')}
        datosEstandarizados = contenedor.Contenedor().datosEstandarizados
        cargaRutas, origenes = self.leerCargaRutas(datosEstandarizados.pathTmpHeuristica + "/Rutas.txt")
        wb = xlwt.Workbook()
        ws = wb.add_sheet("Rutas", cell_overwrite_ok=True)                
        sts = xlwt.easyxf('font: colour black; pattern: pattern solid; borders: left thin, right thin, top thin, bottom thin;')
        stsNum = xlwt.easyxf('font: colour black;', num_format_str = '#,###')
        stsDateTime = xlwt.easyxf('font: colour black;', num_format_str='DD/MM/YYYY HH:mm')
        sts.pattern.pattern_fore_colour = xlwt.Style.colour_map["grey25"]
        
        tiemposCamino = {}
        for linea in self.srcRep["capacidades"]:
            tiemposCamino[(linea[0], linea[3])] = [int(linea[5]), int(linea[6])]
        # idx = open(datosEstandarizados.pathTmp + "/capacidades.txt", "r") 
        # lcnt = 0
        # for lidx in idx.readlines():
        #     csl = lidx.split(";")[0:-1]
        #     if lcnt > 0:
        #         tiemposCamino[csl[0], csl[3]] = [int(csl[5]), int(csl[6])]
        #     lcnt = +1
        
        ws.write(2, 0, "Número", sts)
        ws.write(3, 0, "Camión", sts)
        ws.write(2, 1, "Rut", sts)
        ws.write(3, 1, "Transp.", sts)
        ws.write(2, 2, "Fecha-Hora", sts)
        ws.write(3, 2, "Inicio", sts)
        ws.write(2, 3, "Fecha-Hora", sts)
        ws.write(3, 3, "Término", sts)
        ws.write(2, 4, "Tipo", sts)
        ws.write(3, 4, "Viaje", sts)
        ws.write(2, 5, "Costo", sts)
        ws.write(3, 5, "Ruta", sts)
        ws.write(2, 6, "Camión", sts)
        ws.write(3, 6, "Suministrador", sts)
        ws.write(2, 7, "Códigos", sts)
        ws.write(3, 7, "Ruta", sts)
        ws.write(2, 8, "Descripción", sts)
        ws.write(3, 8, "Ruta", sts)
        ws.write(2, 9, "Tipo", sts)
        ws.write(3, 9, "Destino", sts)
        ws.write(2, 10, "Tipo", sts)
        ws.write(3, 10, "Camión", sts)
        ws.write(2, 11, "", sts)
        ws.write(3, 11, "Separador", sts)
        ws.write(2, 12, "Total", sts)
        ws.write(3, 12, "Pallets", sts)
        cntCol = 9 + 4
        for e in origenes.keys():
            ws.write(0, cntCol, self.nodos[e][2])
            for s in origenes[e].keys():
                for t in origenes[e][s].keys():
                    ws.write(2, cntCol, self.nodos[e][3], sts)
                    st = xlwt.easyxf('pattern: pattern solid; borders: left thin, right thin, top thin, bottom thin;')
                    st.pattern.pattern_fore_colour = xlwt.Style.colour_map[fc[t][1]]
                    ws.write(1, cntCol, xlwt.Formula("SUM(" + obtenerColnumaStr(cntCol + 1) +"5:" + obtenerColnumaStr(cntCol + 1) + str(len(cargaRutas) + 10) + ")"))
                    ws.write(3, cntCol, s[0:3] + " " + fc[t][0], st)
                    origenes[e][s][t] = cntCol
                    cntCol += 1
        cnt = 4        
        eAnt = list(cargaRutas.keys())[0]
        for e in cargaRutas.keys():
            if e[0] != eAnt[0] or e[2] != eAnt[2] or e[3] != eAnt[3]:
                cnt += 1
            spr = ""
            sTipo = ""
            epr = ""
            splr = e[0].split("-")
            for pr in splr:
                spr += self.nodos[pr][2] + "-"
                epr += datosEstandarizados.varNodo[pr] + "-"
                sTipo = self.nodos[pr][0]
            spr = spr[:-1]
            epr = epr[:-1]
            try:
                ws.write(cnt, 1, datosEstandarizados.nodoTransportista[splr[-1]])
            except:
                pass
            try:
                dtFecha = datetime.datetime.strptime(self.fecha.strftime('%Y%m%d'), '%Y%m%d')
                nFecha = dtFecha + datetime.timedelta(seconds=round(int(tiemposCamino[e[3], splr[0]][0])/60)*60)            
                ws.write(cnt, 2, nFecha, stsDateTime)
            except:
                pass
            try:
                dtFecha = datetime.datetime.strptime(self.fecha.strftime('%Y%m%d'), '%Y%m%d')
                nFecha = dtFecha + datetime.timedelta(seconds=round(int(tiemposCamino[e[3], splr[-1]][1])/60)*60)            
                ws.write(cnt, 3, nFecha, stsDateTime)
            except:
                pass
            ws.write(cnt, 6, cargaRutas[e][4])
            ws.write(cnt, 7, epr)
            ws.write(cnt, 8, spr[0:255])       
            ws.write(cnt, 9, sTipo)                   
            st = xlwt.easyxf('pattern: pattern solid;')
            st.pattern.pattern_fore_colour = xlwt.Style.colour_map[fc[e[5]][1]]                            
            ws.write(cnt, origenes[e[1]][e[4]][e[5]], float(cargaRutas[e][0]), st)            
            ws.write(cnt, 10, e[2].replace("P", " P"))
            ws.write(cnt, 11, cargaRutas[e][1])
            ws.write(cnt, 0, int(e[3]))
            ws.write(cnt, 5, cargaRutas[e][2], stsNum)
            clase = cargaRutas[e][3]
            if clase == "BOLSA":
                clase ="primario"
            ws.write(cnt, 4, clase)
            ws.write(cnt, 12, xlwt.Formula("SUM(" + obtenerColnumaStr(14) + str(cnt+1) + ":" + obtenerColnumaStr(cntCol) + str(cnt+1) + ")")) 
            eAnt = e
        wb.save(datosEstandarizados.archivoRutas)



    ###################################################################
    # GRABA ARCHIVO INDICADORES
    ###################################################################
    def grabarIndicadores(self):
        print("-Grabando Indicadores-")
        sts = xlwt.easyxf('font: colour black; borders: left thin, right thin, top thin, bottom thin;')
        stsNum = xlwt.easyxf('font: colour black; borders: left thin, right thin, top thin, bottom thin;', num_format_str = '#,##0.000')
        stsb = xlwt.easyxf('font: bold true, colour black; borders: left thin, right thin, top thin, bottom thin;')
        wb = xlwt.Workbook()
        arch = open(contenedor.Contenedor().datosEstandarizados.pathTmpHeuristica + "/catalogo-idx.txt","r") 
        cnt = 0
        cabeceraSinFormato = ["OUTCamiones", "INCamiones", "IDcamion", "#PtosCarga", "CodigoDestino", "CodigoNodo", "IDProducto", "CodigoNodoDestino"]
        for l in arch.readlines():
            sl = l.split(";")
            ws = wb.add_sheet(sl[1][:31].replace("Indicadores", "").replace("Indicador", ""))
            idx = open(contenedor.Contenedor().datosEstandarizados.pathTmpHeuristica + "/" + sl[0],"r") 
            lcnt = 0
            cabecera = []
            for lidx in idx.readlines():
                csl = lidx.split(";")[0:-1]
                if lcnt == 0:
                    cabecera = csl
                ccnt = 0
                for cel in csl:
                    if (cnt == 0 and ccnt == 0) or (cnt != 0 and lcnt == 0):
                        cel = cel.replace("Ã³", "ó")
                        ws.write(lcnt, ccnt, cel, stsb)
                    else:
                        ssts = sts
                        if sl[0] == "IndicadorVisitaNodosPlanta.txt" and ccnt == 2:
                            spr = []
                            for pr in cel.split("-"):
                                spr.append(contenedor.Contenedor().datosEstandarizados.varNodo[pr])
                            cel = " - ".join(spr)
                        if cel in contenedor.Contenedor().datosEstandarizados.varNodo.keys():
                            cel = contenedor.Contenedor().datosEstandarizados.varNodo[cel]#.replace("T1632", "T163_2").replace("P60472", "60472")
                        try:
                            if cel != "0002" and cel != "60472":
                                cel = float(cel)  
                                if cabecera[ccnt] not in cabeceraSinFormato:
                                    ssts = stsNum
                        except:
                            pass
                        ws.write(lcnt, ccnt, cel, ssts)
                    ccnt += 1
                lcnt += 1
            cnt += 1

        self.agregarIndicadoresCapacidadAgendamiento(wb)
