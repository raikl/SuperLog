# -*- coding: utf-8 -*-
####################################################################################################
# SWAP: con el calendario del agendamiento fijo, decide en que camion va cada pallet.
#
# Lo llama agendamiento.ejecutar() al final; sin reglas no hace nada. Usa los datos que deja
# agendamiento.Ventanas.
#   BLOQUE S1  Paso a paso.
#   BLOQUE S2  Calendario fijo y Lo Miranda.
#   BLOQUE S3  Modelo del SWAP.
#   BLOQUE S4  Resultado en consola y reporte extra.
#   BLOQUE S5  Reescritura de los archivos del DFS que leen los reportes.
####################################################################################################
import contenedor
import lectura
import agendamiento

import os

import xlwt
from collections import Counter, defaultdict

from gurobipy import GRB, Model, quicksum


# Inicio de la grilla del agendamiento (18:00 de D-1). CAMBIO: el largo del bloque y el horizonte
# salen de agendamiento_modelador (deltap, n_periodos); antes eran 30 min y 216 bloques fijos.
INICIO_GRILLA = -6 * 3600

# CAMBIO: clasificacion de los camiones bolsa en transportes-cabecera (DFS desde el 26-11-2026).
CLASE_BOLSA = "BOLSA"

# Archivos del DFS que se pueden reescribir, y el reporte extra.
ARCHIVOS_DFS = ("SalidaDetalle.txt", "Rutas.txt", "capacidades.txt", "transportes-detalle.txt",
                "venta-traslado.txt", "SalidaDetalle2.txt", "transportes-cabecera.txt")
ARCHIVO_REPORTE = "reglas-prioritarias.xls"

# Columnas de transportes-detalle.txt por sector y estado.
COLUMNAS_TRANSPORTES_DETALLE = {
    ("Pollo", "Congelado"): "Po C", ("Cerdo", "Congelado"): "Cer C",
    ("Elaborado", "Congelado"): "El C", ("Salmón", "Congelado"): "Sa C",
    ("Pavo", "Congelado"): "Pa C", ("Hortalizas y Frutas", "Congelado"): "Ho C",
    ("Pollo", "Fresco"): "Po F", ("Cerdo", "Fresco"): "Ce F",
    ("Pavo", "Fresco"): "Pa F", ("Cecina", "Fresco"): "Ce",
    ("Salmón", "Fresco"): "Sa F",
}


####################################################################################################
# BLOQUE S1. ejecutar() y resolverJornada: el paso a paso
####################################################################################################

# Resuelve el SWAP, reescribe los archivos del DFS y graba el reporte. Si el SWAP falla,
# quedan los archivos del DFS.
def ejecutar():
    datos = contenedor.Contenedor().datosEstandarizados
    modVentanas = datos.prioridadesAgendamiento
    if len(modVentanas.reglas) == 0:
        return
    print("\n Ejecutando SWAP...")
    try:
        os.remove(os.path.join(datos.pathResultados, ARCHIVO_REPORTE))
    except OSError:
        pass
    try:
        asignacion, cambiados = resolverJornada(datos, modVentanas)
    except Exception as error:
        print(" AVISO: el SWAP no se aplico y los reportes muestran la carga del DFS. Motivo: " + str(error))
        return
    if reescribirArchivosDFS(datos, modVentanas, cambiados, asignacion):
        recargarCatalogo(datos, modVentanas.itinerario)
    grabarReporteReglas(datos, modVentanas, asignacion)  # REPORTE EXTRA: para quitarlo, borrar esta linea


# Itinerarios con el calendario fijo y resolucion del SWAP.
def resolverJornada(datos, modVentanas):
    fijarCalendario(modVentanas)
    loMiranda = construirLoMiranda(modVentanas)
    pallets = modVentanas.pallets
    servicioMinimo = {}
    if loMiranda is not None:
        servicioMinimo[agendamiento.NODO_LO_MIRANDA] = loMiranda["servicioUnEdificio"] * loMiranda["segundosBloque"]
    A = agendamiento.itinerariosPermitidos(modVentanas, pallets, servicioMinimo, True)
    for j in modVentanas.reglas:
        for p in modVentanas.palletsRegla[j]:
            p.regla = j
    itinerarios = [it for clave in A for it in A[clave]]
    elegido, U, estado = resolverSwap(modVentanas, pallets, itinerarios, loMiranda, datos.env, datos.tiempoLimite)
    porId = {}
    for it in itinerarios:
        porId[it.id] = it
    asignacion = {}
    for p in pallets:
        asignacion[p.clave] = None if elegido[p.clave] is None else porId[elegido[p.clave]]
    cambiados = [p for p in pallets if asignacion[p.clave] is None or asignacion[p.clave].nombre != p.itinerarioBase]
    informarResultado(modVentanas, pallets, asignacion, U, estado, len(porId), len(cambiados))
    return asignacion, cambiados


####################################################################################################
# BLOQUE S2. Calendario fijo y Lo Miranda
####################################################################################################

# Horarios y esperas de cada viaje, segun el agendamiento.
def fijarCalendario(modVentanas):
    modVentanas.horarios = {}
    modVentanas.espera = {}
    for v in modVentanas.trip:
        modVentanas.horarios[v] = {}
        modVentanas.espera[v] = {}
        for nodo in modVentanas.trip[v]:
            llegada, salida = modVentanas.itinerario[v, nodo]
            modVentanas.horarios[v][nodo] = (round(int(llegada) / 60) * 60, round(int(salida) / 60) * 60)
            modVentanas.espera[v][nodo] = round(modVentanas.alp[v, nodo])


# Servicio y andenes de Lo Miranda con las horas fijas, con service y nAnden de Agenda.
def construirLoMiranda(modVentanas):
    nodo = agendamiento.NODO_LO_MIRANDA
    visitan = [v for v in modVentanas.trip if nodo in modVentanas.trip[v]]
    if len(visitan) == 0:
        return None
    base = modVentanas.servicio[nodo].hours * 60 + modVentanas.servicio[nodo].minutes
    # CAMBIO: bloques como en agendamiento_modelador (intervalos e intersolo = max(intervalos - 2, 2)).
    # Con bloques de 30 min da lo mismo que antes (max(base - 60, 60) // 30).
    minutosBloque = modVentanas.minutosBloque
    segundosBloque = minutosBloque * 60
    bloquesHorizonte = modVentanas.bloquesHorizonte
    intervalos = int(base / minutosBloque)
    llegada = {}
    bloqueLlegada = {}
    disponibles = {}
    for v in visitan:
        entrada, salida = modVentanas.horarios[v][nodo]
        indice = modVentanas.trip[v].index(nodo)
        espera = 0
        if indice + 1 < len(modVentanas.trip[v]):
            espera = modVentanas.espera[v].get(modVentanas.trip[v][indice + 1], 0)
        llegada[v] = entrada
        bloqueLlegada[v] = (entrada - INICIO_GRILLA) // segundosBloque
        disponibles[v] = (salida - entrada) / segundosBloque + espera / minutosBloque
    capacidad = {}
    for edificio in agendamiento.EDIFICIOS_LO_MIRANDA:
        for b in range(bloquesHorizonte):
            capacidad[edificio, b] = (modVentanas.nAnden[agendamiento.ANDENES_POR_EDIFICIO[edificio], b]
                                      + modVentanas.gammaLoMiranda[b])
    return {"servicioBase": intervalos, "servicioUnEdificio": max(intervalos - 2, 2), "llegada": llegada,
            "bloqueLlegada": bloqueLlegada, "bloquesDisponibles": disponibles, "capacidad": capacidad,
            "segundosBloque": segundosBloque, "bloquesHorizonte": bloquesHorizonte}


####################################################################################################
# BLOQUE S3. Modelo del SWAP
####################################################################################################

# True si el itinerario llega en horario y en un camion elegido.
def enHorario(modVentanas, j, it):
    destino, desde, hasta, materiales = modVentanas.reglas[j]
    return desde * 60 <= it.llegada <= hasta * 60 and it.camionFinal in modVentanas.seleccion[j]


# NUEVO: minutos entre la llegada del itinerario y la ventana de la regla (0 si llega dentro).
def minutosFuera(modVentanas, j, it):
    destino, desde, hasta, materiales = modVentanas.reglas[j]
    minuto = it.llegada / 60
    return max(0, desde - minuto) + max(0, minuto - hasta)


# Edificios, servicio, andenes y transbordos de Lo Miranda, como en Agenda.
def agregarLoMiranda(m, lm, P, itinerarios, X):
    activa = {}
    for it in itinerarios:
        for v in {v for v, _ in it.tramos} & lm["llegada"].keys():
            for r in P[it.pallet].edificios:
                activa.setdefault((v, r), []).append(X[it.id])
    servicio = {}
    uso = {}
    for v in lm["llegada"]:
        perfil = {}
        unico = {}
        for r in agendamiento.EDIFICIOS_LO_MIRANDA:
            perfil[r] = y = m.addVar(vtype=GRB.BINARY, name="perfil[%s,%s]" % (v, r))
            a = activa.get((v, r), [])
            for x in a:
                m.addConstr(x <= y)
            m.addConstr(y <= quicksum(a))
        for r in agendamiento.EDIFICIOS_LO_MIRANDA:
            otros = [perfil[o] for o in agendamiento.EDIFICIOS_LO_MIRANDA if o != r]
            unico[r] = u = m.addVar(vtype=GRB.BINARY, name="unico[%s,%s]" % (v, r))
            m.addConstr(u <= perfil[r])
            for o in otros:
                m.addConstr(u <= 1 - o)
            m.addConstr(u >= perfil[r] - quicksum(otros))
        servicio[v] = lm["servicioBase"] - (lm["servicioBase"] - lm["servicioUnEdificio"]) * quicksum(unico.values())
        m.addConstr(servicio[v] <= lm["bloquesDisponibles"][v])
        for r in agendamiento.EDIFICIOS_LO_MIRANDA:
            for d in range(lm["servicioBase"]):
                b = lm["bloqueLlegada"][v] + d
                if b < lm["bloquesHorizonte"]:
                    if d >= lm["servicioUnEdificio"]:
                        uso.setdefault((r, b), []).append(perfil[r] - unico[r])
                    else:
                        uso.setdefault((r, b), []).append(perfil[r])
    for (r, b) in uso:
        m.addConstr(quicksum(uso[r, b]) <= lm["capacidad"][r, b], name="anden[%s,%s]" % (r, b))
    M = lm["bloquesHorizonte"] * lm["segundosBloque"]
    for it in itinerarios:
        if it.transbordo and it.transbordo[2] == agendamiento.NODO_LO_MIRANDA:
            prov, rec, nodo = it.transbordo
            m.addConstr(lm["llegada"][prov] + lm["segundosBloque"] * servicio[prov] <= lm["llegada"][rec] + M * (1 - X[it.id]))


# Cada pallet en uno de sus itinerarios sin pasar la capacidad de ningun tramo; solo un pallet
# de una regla puede quedar fuera.
def resolverSwap(modVentanas, pallets, itinerarios, loMiranda, env, tiempoLimite):
    P = {}
    A = {}
    for p in pallets:
        P[p.clave] = p
        A[p.clave] = []
    for it in itinerarios:
        A[it.pallet].append(it)
    m = Model("swap", env=env)
    m.Params.OutputFlag = 0
    m.Params.MIPGap = 0
    m.Params.TimeLimit = tiempoLimite
    X = {}
    for it in itinerarios:
        X[it.id] = m.addVar(vtype=GRB.BINARY, name="X[%s]" % it.id)
    D = {}
    for p in pallets:
        D[p.clave] = m.addVar(vtype=GRB.BINARY, name="D[%s]" % p.clave)

    for p in pallets:
        m.addConstr(quicksum(X[it.id] for it in A[p.clave]) + D[p.clave] == 1)
        if p.regla is None:
            D[p.clave].ub = 0

    # CAMBIO: camiones bolsa del DFS (clase BOLSA). El DFS los acepta aunque pasen la capacidad
    # referencial o suban congelado despues de fresco (quedan como advertencia en
    # InfactibilidadesCamionesBolsa.txt). El SWAP los ignora: sus pallets se quedan en el bolsa,
    # ningun otro pallet sube a el, y sus tramos no llevan restricciones de carga ni fresco1capa.
    bolsa = set(v for v in modVentanas.clasificacion if modVentanas.clasificacion[v] == CLASE_BOLSA)
    enBolsa = set(p.clave for p in pallets if any(v in bolsa for v in p.itinerarioBase.split("|")[1:]))
    for it in itinerarios:
        if it.nombre != P[it.pallet].itinerarioBase and (it.pallet in enBolsa or any(v in bolsa for v, _ in it.tramos)):
            X[it.id].ub = 0

    # Un IdPallet por camion.
    mismoId = defaultdict(list)
    for it in itinerarios:
        for v in {v for v, _ in it.tramos}:
            mismoId[v, P[it.pallet].idPallet].append(X[it.id])
    for (v, idPallet) in mismoId:
        if len(mismoId[v, idPallet]) > 1:
            m.addConstr(quicksum(mismoId[v, idPallet]) <= 1, name="id_pallet_unico[%s,%s]" % (v, idPallet))

    # Capacidad de cada tramo (bloque 3 de agendamiento.py).
    carga = {}
    for it in itinerarios:
        for tramo in it.tramos:
            carga.setdefault(tramo, []).append((P[it.pallet], X[it.id]))
    for (v, l) in carga:
        if v in bolsa:  # CAMBIO: bolsa con la carga del DFS
            continue
        k = modVentanas.tipoCamion[v]
        agendamiento.agregarCargaTramo(m, carga[v, l], modVentanas.cap[k], modVentanas.kg[k], modVentanas.mincap[k],
                                       modVentanas.maxcap[k], "%s,%s" % (v, l))

    # Fresco1capa del DFS: si el camion trae fresco, ahi no sube congelado.
    subeCongelado = defaultdict(list)
    for it in itinerarios:
        if P[it.pallet].congelado:
            for camion, tramos in ((it.primerCamion, it.tramosPrimerCamion),
                                   (it.segundoCamion, it.tramosSegundoCamion)):
                if tramos and tramos[0] > 0:
                    subeCongelado[camion, tramos[0]].append(X[it.id])
    for (v, l) in subeCongelado:
        if v in bolsa:  # CAMBIO: bolsa con la carga del DFS
            continue
        frescos = [x for p, x in carga.get((v, l - 1), []) if not p.congelado]
        if len(frescos) > 0:
            traeFresco = m.addVar(vtype=GRB.BINARY, name="trae_fresco[%s,%s]" % (v, l))
            for x in frescos:
                m.addConstr(x <= traeFresco)
            m.addConstr(quicksum(subeCongelado[v, l]) <= len(subeCongelado[v, l]) * (1 - traeFresco),
                        name="fresco1capa[%s,%s]" % (v, l))

    if loMiranda is not None:
        agregarLoMiranda(m, loMiranda, P, itinerarios, X)

    # U_j: pallets de la regla que no llegan en horario.
    U = {}
    descarteRegla = {}
    for j in modVentanas.reglas:
        deJ = [p for p in pallets if p.regla == j]
        U[j] = m.addVar(name="U[%s]" % j)
        m.addConstr(U[j] == quicksum(X[it.id] for p in deJ for it in A[p.clave] if not enHorario(modVentanas, j, it)))
        descarteRegla[j] = quicksum(D[p.clave] for p in deJ)

    # NUEVO: pallets de una regla en un camion que no fue marcado para ella.
    noMarcados = quicksum(X[it.id] for it in itinerarios if P[it.pallet].regla is not None
                          and it.camionFinal not in modVentanas.seleccion[P[it.pallet].regla])

    # NUEVO: minutos fuera de la ventana de los pallets de una regla que no llegan en horario.
    minutos = quicksum(minutosFuera(modVentanas, P[it.pallet].regla, it) * X[it.id] for it in itinerarios
                       if P[it.pallet].regla is not None and not enHorario(modVentanas, P[it.pallet].regla, it))

    # Objetivo, en orden: pallets fuera, pallets de reglas fuera, U_j, pallets de reglas en camiones
    # no marcados (NUEVO), minutos fuera de la ventana (NUEVO) y cambios de itinerario.
    cambia = [it for it in itinerarios if it.nombre != P[it.pallet].itinerarioBase]
    objetivos = [(quicksum(D.values()), 2000, "descarte_total"),
                 (quicksum(descarteRegla.values()), 1002, "descarte_reglas"),
                 (quicksum(U.values()), 1001, "U_reglas"),
                 (noMarcados, 1000, "no_marcados"),  # NUEVO
                 (minutos, 800, "minutos_fuera"),  # NUEVO
                 (quicksum(X[it.id] for it in cambia), 600, "cambios")]
    m.ModelSense = GRB.MINIMIZE
    for i in range(len(objetivos)):
        expr, prioridad, nombre = objetivos[i]
        m.setObjectiveN(expr, i, priority=prioridad, name=nombre)
    m.optimize()
    if m.Status in (GRB.INFEASIBLE, GRB.INF_OR_UNBD):
        raise ValueError("SWAP infactible (estado Gurobi " + str(m.Status) + ").")
    if m.Status not in (GRB.OPTIMAL, GRB.TIME_LIMIT) or m.SolCount == 0:
        raise RuntimeError("SWAP sin solucion: " + agendamiento.estadoGurobi(m.Status) + ".")
    fuera = round(sum(d.X for d in D.values()))
    if m.Status != GRB.OPTIMAL and fuera > 0:
        raise RuntimeError("El SWAP llego al limite de tiempo con " + str(fuera) + " pallet(s) fuera del plan. "
                           "Esa solucion no prueba que no quepan; aumente el tiempo limite.")

    elegido = {}
    for p in pallets:
        if D[p.clave].X > 0.5:
            elegido[p.clave] = None
        else:
            elegido[p.clave] = max(A[p.clave], key=lambda it: X[it.id].X).id
    valorU = {}
    for j in U:
        valorU[j] = U[j].X
    return elegido, valorU, m.Status


####################################################################################################
# BLOQUE S4. Resultado en consola y reporte extra Resultados/reglas-prioritarias.xls
####################################################################################################

# Imprime el resultado por regla.
def informarResultado(modVentanas, pallets, asignacion, U, estado, nItinerarios, nCambiados):
    fuera = sum(1 for p in pallets if asignacion[p.clave] is None)
    print(" SWAP: " + agendamiento.estadoGurobi(estado) + "; " + str(len(pallets)) + " pallets y "
          + str(nItinerarios) + " itinerarios; " + str(nCambiados - fuera) + " pallets cambiaron de camion y "
          + str(fuera) + " quedaron fuera del plan.")
    for j in modVentanas.reglas:
        deRegla = modVentanas.palletsRegla[j]
        cumplen = sum(1 for p in deRegla if asignacion[p.clave] is not None
                      and enHorario(modVentanas, j, asignacion[p.clave]))
        sinCamion = sum(1 for p in deRegla if asignacion[p.clave] is None)
        noMarcados = sum(1 for p in deRegla if asignacion[p.clave] is not None
                         and asignacion[p.clave].camionFinal not in modVentanas.seleccion[j])  # NUEVO
        fueraMin = sum(minutosFuera(modVentanas, j, asignacion[p.clave]) for p in deRegla
                       if asignacion[p.clave] is not None and not enHorario(modVentanas, j, asignacion[p.clave]))  # NUEVO
        print("  " + j + ": " + str(len(deRegla)) + " pallets; " + str(cumplen) + " llegan en un camion elegido "
              "dentro del horario, " + str(round(U[j])) + " no (U), " + str(noMarcados) + " van en un camion no "
              "elegido, " + str(sinCamion) + " quedaron fuera del plan; " + str(round(fueraMin))
              + " minutos fuera de la ventana entre los que no llegan en horario.")


# Reporte extra reglas-prioritarias.xls, con xlwt como los reportes del profesor.
def grabarReporteReglas(datos, modVentanas, asignacion):
    print("-Grabando Reglas Prioritarias-")
    sts = xlwt.easyxf('font: colour black; borders: left thin, right thin, top thin, bottom thin;')
    stsb = xlwt.easyxf('font: bold true, colour black; borders: left thin, right thin, top thin, bottom thin;')
    wb = xlwt.Workbook()
    ws = wb.add_sheet("Reglas")
    cabecera = ["Regla", "Destino", "Desde", "Hasta", "Materiales", "Camiones (N)", "Camiones elegidos",
                "Pallets de la regla", "En horario", "Fuera de horario", "En camion no elegido", "Descartados",
                "Cajas descartadas"]  # CAMBIO: columna En camion no elegido
    for c in range(len(cabecera)):
        ws.write(0, c, cabecera[c], stsb)
    ws2 = wb.add_sheet("Descartados")
    cabecera2 = ["Regla", "IdPallet", "Camion DFS", "Origen", "Destino", "Materiales", "Cajas"]
    for c in range(len(cabecera2)):
        ws2.write(0, c, cabecera2[c], stsb)
    fila = 1
    fila2 = 1
    for j in modVentanas.reglas:
        destino, desde, hasta, materiales = modVentanas.reglas[j]
        deRegla = modVentanas.palletsRegla[j]
        descartados = [p for p in deRegla if asignacion[p.clave] is None]
        enHorarioRegla = sum(1 for p in deRegla if asignacion[p.clave] is not None
                             and enHorario(modVentanas, j, asignacion[p.clave]))
        valores = [j, destino, agendamiento.horaTexto(desde), agendamiento.horaTexto(hasta),
                   " ".join(sorted(materiales)), modVentanas.nCamiones[j],
                   " ".join(sorted(modVentanas.seleccion[j], key=int)), len(deRegla), enHorarioRegla,
                   len(deRegla) - enHorarioRegla - len(descartados),
                   sum(1 for p in deRegla if asignacion[p.clave] is not None
                       and asignacion[p.clave].camionFinal not in modVentanas.seleccion[j]),
                   len(descartados),
                   sum(p.cajas for p in descartados)]
        for c in range(len(valores)):
            ws.write(fila, c, valores[c], sts)
        fila += 1
        for p in descartados:
            valores2 = [j, p.idPallet, p.camionBase, p.origen, p.destinoFinal,
                        " ".join(m for m, cajas in p.lineas), p.cajas]
            for c in range(len(valores2)):
                ws2.write(fila2, c, valores2[c], sts)
            fila2 += 1
    wb.save(os.path.join(datos.pathLog, ARCHIVO_REPORTE))


####################################################################################################
# BLOQUE S5. Reescritura de los archivos del DFS
####################################################################################################
# Solo cambian las filas que el SWAP movio; el resto queda como lo escribio el DFS.

# Texto de consola de cada archivo reescrito.
MOTIVOS = {
    "SalidaDetalle.txt": "filas de los pallets que cambiaron de camion (reportes lo lee de disco)",
    "Rutas.txt": "carga por camion y nodo de carga de los camiones afectados (reportes lo lee de disco)",
    "capacidades.txt": "pallets y kilos de las paradas afectadas (reportes lo lee en catalogoDFS)",
    "transportes-detalle.txt": "carga por sector de las paradas afectadas (reportes lo lee en catalogoDFS)",
    "venta-traslado.txt": "hora de suministro, y cajas si algun pallet quedo fuera del plan (reportes lo lee en catalogoDFS)",
    "SalidaDetalle2.txt": "cajas por origen de los pallets que quedaron fuera del plan (reportes lo lee de disco)",
    # NUEVO: SalidaDetalle3.txt (DFS desde el 26-11-2026), que lee ZLOG_Suministros.
    "SalidaDetalle3.txt": "camion de los pallets que cambiaron de camion (ZLOG_Suministros lo lee de disco)",
    "transportes-cabecera.txt": "marca Separador de los camiones que pasan a llevar, o dejan de llevar, "
                                "congelado y refrigerado en el mismo tramo (reportes lo lee en catalogoDFS)",
}


# Un archivo del DFS en memoria, con su mismo fin de linea.
class ArchivoDFS:
    def __init__(self, ruta):
        archivo = open(ruta, encoding="utf-8", newline="")
        self.original = archivo.read()
        archivo.close()
        self.finDeLinea = "\n"
        if "\r\n" in self.original:
            self.finDeLinea = "\r\n"
        self.lineas = self.original.split(self.finDeLinea)
        if len(self.lineas) > 0 and self.lineas[-1] == "":
            self.lineas.pop()

    def campos(self, i):
        return self.lineas[i].split(";")[:-1]

    def filas(self, desde=0):
        return [(i, self.campos(i)) for i in range(desde, len(self.lineas)) if self.lineas[i] is not None]

    def poner(self, i, campos):
        self.lineas[i] = ";".join(campos) + ";"

    def quitar(self, i):
        self.lineas[i] = None

    def insertar(self, despuesDe, campos):
        corte = len(self.lineas)
        if despuesDe is not None:
            corte = despuesDe + 1
        self.lineas.insert(corte, ";".join(campos) + ";")

    def texto(self):
        return "".join(linea + self.finDeLinea for linea in self.lineas if linea is not None)


# Camiones y tramos de un pallet en un itinerario.
def etapas(p, nombreItinerario):
    partes = nombreItinerario.split("|")
    if partes[0] == "D":
        return [(partes[1], p.origen, p.destinoFinal)]
    return [(partes[1], p.origen, partes[2]), (partes[3], partes[2], p.destinoFinal)]


# Filas de SalidaDetalle.txt del pallet en su itinerario nuevo.
def filasNuevas(modVentanas, p, it):
    superFinal = {}
    for indice, campos in p.filas:
        if campos[agendamiento.SD_DESTINO] == p.destinoFinal:
            superFinal[campos[agendamiento.SD_MATERIAL]] = campos[agendamiento.SD_SUPER]
    # CAMBIO: marca de cuadratura de cada linea del pallet, en el orden de p.lineas. Un pallet puede
    # llevar el mismo material en dos lineas, una con cuadratura y otra sin; antes se usaba la marca
    # de la primera para todas.
    cuadratura = [campos[agendamiento.SD_CUADRATURA] for indice, campos in p.filas
                  if campos[agendamiento.SD_ORIGEN] == p.origen]
    if [campos[agendamiento.SD_MATERIAL] for indice, campos in p.filas
            if campos[agendamiento.SD_ORIGEN] == p.origen] != [material for material, cajas in p.lineas]:
        raise ValueError("las lineas del pallet " + p.clave + " no calzan con sus filas de SalidaDetalle.txt")
    filas = []
    for v, desde, hasta in etapas(p, it.nombre):
        ruta = modVentanas.trip[v]
        clasificacion = modVentanas.clasificacion[v]
        for k in agendamiento.tramosEntre(modVentanas, v, desde, hasta):
            a = ruta[k]
            b = ruta[k + 1]
            for linea, (material, cajas) in enumerate(p.lineas):
                marca = ""
                if clasificacion == agendamiento.PRIMARIO and b == p.destinoFinal:
                    marca = superFinal.get(material, "")
                filas.append([v, clasificacion, p.idPallet, material, a, b, marca, str(cajas),
                              p.destinoComercial, cuadratura[linea]])
    return filas


# Reemplaza las filas de los pallets que cambiaron.
def reescribirSalidaDetalle(modVentanas, archivo, cambiados, asignacion):
    viejas = {}
    nuevas = {}
    porLinea = {}
    for p in cambiados:
        viejas[p.clave] = []
        for indice, campos in p.filas:
            viejas[p.clave].append(campos)
            porLinea[indice] = p
        nuevas[p.clave] = []
        if asignacion[p.clave] is not None:
            nuevas[p.clave] = filasNuevas(modVentanas, p, asignacion[p.clave])
    # CAMBIO: cada fila nueva va en el bloque de su camion y tramo, como escribe el DFS (por arco y,
    # dentro del arco, por camion). Antes quedaba donde estaban las filas viejas del pallet, en el
    # bloque del camion anterior.
    def tramo(campos):
        return (campos[agendamiento.SD_CAMION], campos[agendamiento.SD_ORIGEN], campos[agendamiento.SD_DESTINO])
    ancla = {}
    for indice in range(1, len(archivo.lineas)):
        ancla.setdefault(tramo(archivo.lineas[indice].split(";")), indice)
    lineas = [(indice, archivo.lineas[indice], None if indice == 0 else tramo(archivo.lineas[indice].split(";")))
              for indice in range(len(archivo.lineas)) if indice not in porLinea]
    for p in sorted(cambiados, key=lambda q: min(indice for indice, campos in q.filas)):
        inicioPallet = min(indice for indice, campos in p.filas)
        for campos in nuevas[p.clave]:
            t = tramo(campos)
            mismos = [k for k in range(len(lineas)) if lineas[k][2] == t]
            if mismos:
                k = mismos[-1] + 1
            else:
                inicio = ancla.get(t, inicioPallet)
                k = next((k for k in range(1, len(lineas)) if lineas[k][0] > inicio), len(lineas))
            lineas.insert(k, (lineas[k - 1][0], ";".join(campos) + ";", t))
    archivo.lineas = [texto for indice, texto, t in lineas]
    return viejas, nuevas


# Cajas que suben y bajan por camion, nodo y material.
def balance(filas):
    saldo = defaultdict(int)
    for campos in filas:
        cajas = int(float(campos[agendamiento.SD_CAJAS]))
        saldo[campos[agendamiento.SD_CAMION], campos[agendamiento.SD_ORIGEN], campos[agendamiento.SD_MATERIAL]] += cajas
        saldo[campos[agendamiento.SD_CAMION], campos[agendamiento.SD_DESTINO], campos[agendamiento.SD_MATERIAL]] -= cajas
    return saldo


# Pallets y kilos por parada, como capacidades.txt.
def operaciones(modVentanas, saldo, paradas):
    materiales = contenedor.Contenedor().datosEstandarizados.materiales
    resultado = defaultdict(lambda: [0.0, 0.0])
    for (v, nodo, material), cajas in saldo.items():
        if not cajas or (v, nodo) not in paradas:
            continue
        h = int(material)
        estado = "Fresco"
        if modVentanas.estado[h] == agendamiento.CONGELADO:
            estado = "Congelado"
        operacion = "descarga"
        if cajas > 0:
            operacion = "carga"
        clave = (v, nodo, materiales[h].sector, estado, operacion)
        resultado[clave][0] += abs(cajas) / modVentanas.cajaspallet[h]
        resultado[clave][1] += abs(cajas) * modVentanas.pesocaja[h]
    return resultado


# Valor nuevo de una celda: exacto si la celda coincide con el calculo, o con la diferencia si no.
def valorCorregido(texto, antes, despues, formato):
    esperado = ""
    if antes > 1e-9:
        esperado = format(antes, formato)
    if texto == esperado:
        return despues
    valor = 0.0
    if texto:
        valor = float(texto)
    return valor + despues - antes


# CAMBIO: datos de un camion que no tiene filas en capacidades.txt, desde transportes-cabecera.txt.
# El DFS solo escribe en capacidades.txt los sectores y estados de COLUMNAS_TRANSPORTES_DETALLE
# (KilosPorSector): un camion que solo lleva, por ejemplo, Elaborado fresco no tiene filas.
# Compartido: el DFS marca "C" en los camiones planta-sucursal-sucursal (ys).
def modeloDesdeCabecera(cabecera, v):
    for i, c in cabecera.filas(1):
        if c[0] == v:
            compartido = ""
            if sum(1 for nodo in c[4].split("-") if not nodo.startswith("Pl")) >= 2:
                compartido = "C"
            return [v, c[1], c[3], "", c[4], "", "", c[2], compartido]
    raise ValueError("el camion " + v + " no esta en transportes-cabecera.txt")


# Corrige capacidades.txt y transportes-detalle.txt en las paradas que cambiaron.
def reescribirCapacidadesYDetalle(modVentanas, capacidades, detalle, transportesCabecera, viejas, nuevas, filasDFS, llegadasDFS):
    deltaSaldo = balance(nuevas)
    for clave, cajas in balance(viejas).items():
        deltaSaldo[clave] -= cajas
    paradas = {(v, nodo) for (v, nodo, _), cajas in deltaSaldo.items() if cajas}
    antesSaldo = balance(filasDFS)
    despuesSaldo = defaultdict(int, antesSaldo)
    for clave, cajas in deltaSaldo.items():
        despuesSaldo[clave] += cajas
    antes = operaciones(modVentanas, antesSaldo, paradas)
    despues = operaciones(modVentanas, despuesSaldo, paradas)
    claves = sorted(set(antes) | set(despues))

    posicion = {}
    for i, c in capacidades.filas(1):
        posicion[c[0], c[3], c[9], c[10], c[13]] = i
    agregar = []
    porQuitar = []  # CAMBIO: se quitan al final, para no dejar sin filas a un camion que recibe carga nueva
    for clave in claves:
        a = antes[clave]
        d = despues[clave]
        if abs(d[0] - a[0]) < 1e-9 and abs(d[1] - a[1]) < 1e-9:
            continue
        if clave in posicion:
            c = capacidades.campos(posicion[clave])
            pallets = valorCorregido(c[11], a[0], d[0], "g")
            kilos = valorCorregido(c[12], a[1], d[1], "g")
            if pallets < 1e-4 or kilos < 0.5:
                porQuitar.append(posicion[clave])
            else:
                capacidades.poner(posicion[clave], c[:11] + [format(pallets, "g"), format(kilos, "g")] + c[13:])
        elif d[0] > 1e-9:
            agregar.append(clave)
    for clave in agregar:
        v, nodo, sector, estado, operacion = clave
        delCamion = [i for i, c in capacidades.filas(1) if c[0] == v]
        if delCamion:
            modelo = capacidades.campos(delCamion[0])
        else:
            modelo = modeloDesdeCabecera(transportesCabecera, v)
        deLaParada = [i for i in delCamion if capacidades.campos(i)[3] == nodo]
        llegada, salida = llegadasDFS[v, nodo]
        despuesDe = (deLaParada or delCamion or [None])[-1]
        capacidades.insertar(despuesDe, [
            v, modelo[1], modelo[2], nodo, modelo[4], str(llegada), str(salida), modelo[7], modelo[8],
            sector, estado, format(despues[clave][0], "g"), format(despues[clave][1], "g"), operacion])
        if despuesDe is not None:
            porQuitar = [i + 1 if i > despuesDe else i for i in porQuitar]
    for i in porQuitar:
        capacidades.quitar(i)

    columna = {}
    cabecera = detalle.campos(0)
    for j in range(len(cabecera)):
        if cabecera[j]:
            columna[cabecera[j]] = j
    columnaAntes = defaultdict(lambda: defaultdict(float))
    columnaDespues = defaultdict(lambda: defaultdict(float))
    for clave in claves:
        v, nodo, sector, estado, operacion = clave
        if operacion != "carga":
            continue
        etiqueta = COLUMNAS_TRANSPORTES_DETALLE.get((sector, estado))
        if etiqueta not in columna:
            continue
        columnaAntes[v, nodo][columna[etiqueta]] += antes[clave][0]
        columnaDespues[v, nodo][columna[etiqueta]] += despues[clave][0]
    for i, c in detalle.filas(1):
        parada = (c[0], c[1])
        if parada not in paradas:
            continue
        for j in set(columnaAntes[parada]) | set(columnaDespues[parada]):
            a = columnaAntes[parada][j]
            d = columnaDespues[parada][j]
            if abs(d - a) < 1e-9:
                continue
            c += [""] * (j + 1 - len(c))
            valor = valorCorregido(c[j], a, d, ".1f")
            c[j] = ""
            if valor > 1e-6:
                c[j] = format(valor, ".1f")
        detalle.poner(i, c)


# Marca de separador (congelado y refrigerado juntos) por tramo y por camion.
def separadores(modVentanas, pallets, nombreItinerario):
    estadosTramo = defaultdict(set)
    estadosCarga = defaultdict(set)
    for p in pallets:
        nombre = nombreItinerario(p)
        if nombre is None:
            continue
        for v, desde, hasta in etapas(p, nombre):
            for k in agendamiento.tramosEntre(modVentanas, v, desde, hasta):
                estadosTramo[v, k].add(p.congelado)
            for m, cajas in p.lineas:
                estadosCarga[v].add(modVentanas.estado[int(m)])
    mixtoTramo = {}
    for tramo in estadosTramo:
        mixtoTramo[tramo] = len(estadosTramo[tramo]) == 2
    mixtoCarga = {}
    for v in estadosCarga:
        mixtoCarga[v] = len(estadosCarga[v]) == 2
    return mixtoTramo, mixtoCarga


# Corrige el separador en transportes-cabecera.txt y capacidades.txt.
def reescribirSeparadores(modVentanas, cabecera, capacidades, mixtoAntes, mixtoDespues):
    cambia = set(tramo for tramo in set(mixtoAntes) | set(mixtoDespues)
                 if mixtoAntes.get(tramo, False) != mixtoDespues.get(tramo, False))
    for i, c in cabecera.filas(1):
        if (c[0], 0) in cambia:
            c[2] = ""
            if mixtoDespues.get((c[0], 0), False):
                c[2] = "S"
            cabecera.poner(i, c)
    for i, c in capacidades.filas(1):
        ruta = modVentanas.trip.get(c[0])
        if ruta is None or c[3] not in ruta:
            continue
        k = ruta.index(c[3])
        if c[13] == "descarga":
            k -= 1
        if (c[0], k) in cambia:
            c[7] = ""
            if mixtoDespues.get((c[0], k), False):
                c[7] = "S"
            capacidades.poner(i, c)


# Carga por camion, nodo, sector y estado, como Rutas.txt.
def cargasRutas(modVentanas, pallets, nombreItinerario):
    materiales = contenedor.Contenedor().datosEstandarizados.materiales
    cargas = defaultdict(float)
    for p in pallets:
        nombre = nombreItinerario(p)
        if nombre is None:
            continue
        for v, desde, hasta in etapas(p, nombre):
            for m, cajas in p.lineas:
                h = int(m)
                cargas[v, desde, materiales[h].sector, modVentanas.estado[h]] += cajas / modVentanas.cajaspallet[h]
    return cargas


# Columna de proveedores de Rutas.txt.
def proveedoresRutas(modVentanas, filas):
    interplanta = set(v for v in modVentanas.trip if modVentanas.clasificacion[v] == agendamiento.INTERPLANTA
                      and len(modVentanas.trip[v]) == 2 and all(nodo.startswith("Pl") for nodo in modVentanas.trip[v]))
    palletsQueSalen = defaultdict(set)
    interplantaDe = defaultdict(set)
    for campos in filas:
        palletsQueSalen[campos[agendamiento.SD_CAMION], campos[agendamiento.SD_ORIGEN]].add(campos[agendamiento.SD_PALLET])
        if campos[agendamiento.SD_CAMION] in interplanta:
            interplantaDe[campos[agendamiento.SD_PALLET]].add(campos[agendamiento.SD_CAMION])
    texto = {}
    for (v, nodo), idsPallet in palletsQueSalen.items():
        ids = sorted(set(c for p in idsPallet for c in interplantaDe[p] if c != v), key=int)
        texto[v, nodo] = ""
        if len(ids) > 0:
            texto[v, nodo] = modVentanas.trip[v][0] + "(" + "-".join(ids) + ")"
    return texto


# Corrige carga, separador y proveedores de Rutas.txt.
def reescribirRutas(modVentanas, rutas, pallets, asignacion, filasDFS, filasFinal, cargaMixtaAntes,
                    cargaMixtaDespues):
    antes = cargasRutas(modVentanas, pallets, lambda p: p.itinerarioBase)
    despues = cargasRutas(modVentanas, pallets,
                          lambda p: None if asignacion[p.clave] is None else asignacion[p.clave].nombre)
    cambian = set(clave for clave in set(antes) | set(despues) if abs(despues[clave] - antes[clave]) > 1e-9)
    proveedoresAntes = proveedoresRutas(modVentanas, filasDFS)
    proveedoresDespues = proveedoresRutas(modVentanas, filasFinal)

    def claveDe(c):
        estado = agendamiento.REFRIGERADO
        if "congel" in c[agendamiento.RUTAS_ESTADO].lower():
            estado = agendamiento.CONGELADO
        return (c[agendamiento.RUTAS_CAMION], c[agendamiento.RUTAS_NODO], c[agendamiento.RUTAS_SECTOR], estado)

    def separador(v):
        if cargaMixtaDespues.get(v, False):
            return "1"
        return "0"

    posicion = {}
    for i, c in rutas.filas():
        posicion[claveDe(c)] = i
    for i, c in rutas.filas():
        clave = claveDe(c)
        parada = (c[agendamiento.RUTAS_CAMION], c[agendamiento.RUTAS_NODO])
        if clave in cambian:
            valor = valorCorregido(c[agendamiento.RUTAS_CARGA], antes[clave], despues[clave], ".3f")
            c[agendamiento.RUTAS_CARGA] = format(max(valor, 0.0), ".3f")
        if proveedoresAntes.get(parada, "") != proveedoresDespues.get(parada, ""):
            c[agendamiento.RUTAS_PROVEEDORES] = proveedoresDespues.get(parada, "")
        v = c[agendamiento.RUTAS_CAMION]
        if cargaMixtaAntes.get(v, False) != cargaMixtaDespues.get(v, False):
            c[agendamiento.RUTAS_SEPARADOR] = separador(v)
        rutas.poner(i, c)
    for clave in sorted(k for k in cambian if k not in posicion and despues[k] > 1e-9):
        v, nodo, sector, estado = clave
        delCamion = [i for i, c in rutas.filas() if c[agendamiento.RUTAS_CAMION] == v]
        deLaParada = [i for i in delCamion if rutas.campos(i)[agendamiento.RUTAS_NODO] == nodo]
        columna8 = "0"
        if len(delCamion) > 0:
            columna8 = rutas.campos(delCamion[0])[agendamiento.RUTAS_COLUMNA_8]
        textoEstado = "Refrigerado"
        if estado == agendamiento.CONGELADO:
            textoEstado = "Congelado"
        rutas.insertar((deLaParada or delCamion or [None])[-1], [
            "-".join(modVentanas.trip[v]), nodo, modVentanas.tipoCamion[v], v, sector, textoEstado,
            format(despues[clave], ".3f"), separador(v), columna8, modVentanas.clasificacion[v],
            proveedoresDespues.get((v, nodo), "")])
    # CAMBIO: las filas que quedan sin carga se quitan al final. Antes se quitaban antes de agregar las
    # nuevas, y un camion que cambiaba toda su carga quedaba sin filas: las nuevas salian con costo 0
    # (columna 8) y al final del archivo.
    for i, c in rutas.filas():
        if claveDe(c) in cambian and float(c[agendamiento.RUTAS_CARGA]) == 0:
            rutas.quitar(i)


# Claves de venta-traslado.txt y SalidaDetalle2.txt de un pallet.
def contribucionComercial(modVentanas, filas):
    porCamion = defaultdict(list)
    for campos in filas:
        porCamion[campos[agendamiento.SD_CAMION]].append(campos)
    resultado = []
    for v, filasCamion in porCamion.items():
        origen, destino = agendamiento.extremosCadena(filasCamion)
        finales = defaultdict(set)
        for campos in filasCamion:
            if campos[agendamiento.SD_DESTINO] == destino:
                finales[campos[agendamiento.SD_MATERIAL]].add(campos[agendamiento.SD_SUPER])
        clasificacion = modVentanas.clasificacion[v]
        transbordadoLejos = (len(porCamion) > 1 and clasificacion == agendamiento.PRIMARIO
                             and origen != modVentanas.trip[v][0])
        interplanta = clasificacion == agendamiento.INTERPLANTA
        for campos in filasCamion:
            if campos[agendamiento.SD_ORIGEN] != origen:
                continue
            material = campos[agendamiento.SD_MATERIAL]
            prefijo = (clasificacion, material, origen, destino)
            venta = None
            if not transbordadoLejos:
                venta = prefijo + ("" if interplanta else campos[agendamiento.SD_SUPER],)
            detalle = prefijo + ("" if interplanta else next(iter(finales[material])),)
            resultado.append((venta, detalle, int(float(campos[agendamiento.SD_CAJAS])), v))
    return resultado


# Corrige venta-traslado.txt (cajas y hora de suministro) y SalidaDetalle2.txt.
def reescribirComerciales(modVentanas, ventas, detalle2, filasDFS, filasFinal, cambiados, llegadasDFS):
    deltaVenta = defaultdict(int)
    deltaDetalle = defaultdict(int)
    for clave in cambiados:
        for venta, detalle, cajas, v in contribucionComercial(modVentanas, filasDFS[clave]):
            if venta:
                deltaVenta[venta] -= cajas
            deltaDetalle[detalle] -= cajas
        for venta, detalle, cajas, v in contribucionComercial(modVentanas, filasFinal[clave]):
            if venta:
                deltaVenta[venta] += cajas
            deltaDetalle[detalle] += cajas

    def llegadaMaxima(filasPorPallet):
        llega = {}
        for clave in filasPorPallet:
            for venta, detalle, cajas, v in contribucionComercial(modVentanas, filasPorPallet[clave]):
                if venta:
                    hora = llegadasDFS[v, venta[3]][0]
                    llega[venta] = max(llega.get(venta, hora), hora)
        return llega

    def toca(filas):
        return any(venta in afectadas for venta, detalle, cajas, v in contribucionComercial(modVentanas, filas))

    afectadas = set()
    for clave in cambiados:
        for filas in (filasDFS[clave], filasFinal[clave]):
            for venta, detalle, cajas, v in contribucionComercial(modVentanas, filas):
                if venta:
                    afectadas.add(venta)
    llegaAntes = llegadaMaxima({clave: filasDFS[clave] for clave in filasDFS if toca(filasDFS[clave])})
    llegaDespues = llegadaMaxima({clave: filasFinal[clave] for clave in filasFinal if toca(filasFinal[clave])})

    posicion = {}
    for i, c in ventas.filas(1):
        posicion[tuple(c[:5])] = i
    for clave in sorted(afectadas | set(deltaVenta)):
        c = ventas.campos(posicion[clave])
        cajas = int(float(c[5])) + deltaVenta.get(clave, 0)
        if cajas == 0:
            ventas.quitar(posicion[clave])
            continue
        c[5] = str(cajas)
        if clave[0] == agendamiento.PRIMARIO and clave in llegaDespues and c[6] == str(llegaAntes.get(clave)):
            c[6] = str(llegaDespues[clave])
        ventas.poner(posicion[clave], c)

    cabecera = detalle2.campos(0)
    columna = {}
    for j in range(4, len(cabecera)):
        if cabecera[j]:
            columna[cabecera[j]] = j
    porFila = defaultdict(lambda: defaultdict(int))
    for (clasificacion, material, origen, destino, marca), delta in deltaDetalle.items():
        if delta:
            porFila[clasificacion, material, destino, marca][origen] += delta
    posicion = {}
    for i, c in detalle2.filas(1):
        posicion[tuple(c[:4])] = i
    for clave in sorted(porFila):
        c = detalle2.campos(posicion[clave])
        c += [""] * (len(cabecera) - len(c))
        for origen, delta in porFila[clave].items():
            valor = delta
            if c[columna[origen]]:
                valor += int(float(c[columna[origen]]))
            c[columna[origen]] = str(valor) if valor else ""
        if any(c[4:]):
            detalle2.poner(posicion[clave], c)
        else:
            detalle2.quitar(posicion[clave])


# NUEVO: aporte a SalidaDetalle3.txt de filas de SalidaDetalle.txt. Por cada etapa (camion, IdPallet),
# las cajas de las filas que llegan al final de la etapa, en la columna de la planta donde empieza.
# Reproduce SalidaDetalle3.txt del DFS a partir de su SalidaDetalle.txt.
def aporteDetalle3(filas):
    porEtapa = defaultdict(list)
    for campos in filas:
        porEtapa[campos[agendamiento.SD_CAMION], campos[agendamiento.SD_PALLET]].append(campos)
    aporte = Counter()
    for (v, idPallet), etapa in porEtapa.items():
        origen, destino = agendamiento.extremosCadena(etapa)
        for campos in etapa:
            if campos[agendamiento.SD_DESTINO] == destino:
                clave = (v, campos[1], campos[agendamiento.SD_MATERIAL], destino, campos[agendamiento.SD_SUPER], origen)
                aporte[clave] += int(float(campos[agendamiento.SD_CAJAS]))
    return aporte


# NUEVO: corrige SalidaDetalle3.txt: las cajas de los pallets que cambiaron pasan del camion del DFS al
# del SWAP. Sus filas no terminan en ";", por eso se trabaja con las lineas y no con campos().
def reescribirSalidaDetalle3(detalle3, viejas, nuevas):
    cabecera = detalle3.lineas[0].split(";")
    plantas = cabecera[5:]
    filas = []
    for linea in detalle3.lineas[1:]:
        c = linea.split(";")
        cajas = [int(float(x)) if x.strip() else 0 for x in c[5:]]
        cajas += [0] * (len(plantas) - len(cajas))
        filas.append([c[:5], cajas])
    delta = Counter()
    for pallet in viejas:  # cada pallet por separado: dos pallets pueden tener el mismo IdPallet en un camion
        for clave, cajas in aporteDetalle3(nuevas[pallet]).items():
            delta[clave] += cajas
        for clave, cajas in aporteDetalle3(viejas[pallet]).items():
            delta[clave] -= cajas
    for (v, clasificacion, material, destino, marca, origen), cajas in sorted(delta.items()):
        if cajas == 0:
            continue
        if origen not in plantas:
            raise ValueError("SalidaDetalle3.txt no tiene la columna de la planta " + origen)
        clave = [v, clasificacion, material, destino, marca]
        fila = next((f for f in filas if f[0] == clave), None)
        if fila is None:
            fila = [clave, [0] * len(plantas)]
            grupo = [i for i, f in enumerate(filas) if f[0][2:] == clave[2:]]
            antes = [i for i in grupo if int(filas[i][0][0]) > int(v)]
            if antes:
                filas.insert(antes[0], fila)
            elif grupo:
                filas.insert(grupo[-1] + 1, fila)
            else:
                filas.append(fila)
        fila[1][plantas.index(origen)] += cajas
        if fila[1][plantas.index(origen)] < 0:
            raise ValueError("SalidaDetalle3.txt quedaria con cajas negativas: " + ";".join(clave) + " " + origen)
    detalle3.lineas = [detalle3.lineas[0]] + [
        ";".join(clave + [str(x) if x >= 1 else "" for x in cajas]) for clave, cajas in filas if any(cajas)]


# Filas quitadas y escritas, para la consola.
def contarCambios(original, nuevo):
    antes = Counter(original.splitlines())
    despues = Counter(nuevo.splitlines())
    return sum((antes - despues).values()), sum((despues - antes).values())


# Reescribe los archivos que cambiaron e imprime cuales.
def reescribirArchivosDFS(datos, modVentanas, cambiados, asignacion):
    if len(cambiados) == 0:
        print(" El SWAP no modifico ningun archivo: ningun pallet cambio de camion.")
        return []
    archivos = {}
    for nombre in ARCHIVOS_DFS:
        archivos[nombre] = ArchivoDFS(datos.pathTmpHeuristica + "/" + nombre)
    # NUEVO: SalidaDetalle3.txt, si el DFS lo escribio.
    if os.path.exists(datos.pathTmpHeuristica + "/SalidaDetalle3.txt"):
        archivos["SalidaDetalle3.txt"] = ArchivoDFS(datos.pathTmpHeuristica + "/SalidaDetalle3.txt")
    salidaDetalle = archivos["SalidaDetalle.txt"]
    filasDFS = [c for i, c in salidaDetalle.filas(1)]
    llegadasDFS = {}
    for i, c in archivos["transportes-detalle.txt"].filas(1):
        if c[2] == "" or c[3] == "":  # CAMBIO: los camiones bolsa vienen del DFS sin hora
            continue
        llegadasDFS[c[0], c[1]] = (int(float(c[2])), int(float(c[3])))
    viejas, nuevas = reescribirSalidaDetalle(modVentanas, salidaDetalle, cambiados, asignacion)
    reescribirCapacidadesYDetalle(modVentanas, archivos["capacidades.txt"], archivos["transportes-detalle.txt"],
                                  archivos["transportes-cabecera.txt"],
                                  [f for clave in viejas for f in viejas[clave]],
                                  [f for clave in nuevas for f in nuevas[clave]], filasDFS, llegadasDFS)
    planDFS = lambda p: p.itinerarioBase
    planFinal = lambda p: None if asignacion[p.clave] is None else asignacion[p.clave].nombre
    mixtoAntes, cargaMixtaAntes = separadores(modVentanas, modVentanas.pallets, planDFS)
    mixtoDespues, cargaMixtaDespues = separadores(modVentanas, modVentanas.pallets, planFinal)
    reescribirSeparadores(modVentanas, archivos["transportes-cabecera.txt"], archivos["capacidades.txt"],
                          mixtoAntes, mixtoDespues)
    reescribirRutas(modVentanas, archivos["Rutas.txt"], modVentanas.pallets, asignacion, filasDFS,
                    [c for i, c in salidaDetalle.filas(1)], cargaMixtaAntes, cargaMixtaDespues)
    filasPorPallet = {}
    for p in modVentanas.pallets:
        filasPorPallet[p.clave] = [campos for indice, campos in p.filas]
    filasFinal = dict(filasPorPallet)
    filasFinal.update(nuevas)
    reescribirComerciales(modVentanas, archivos["venta-traslado.txt"], archivos["SalidaDetalle2.txt"],
                          filasPorPallet, filasFinal, list(viejas), llegadasDFS)
    if "SalidaDetalle3.txt" in archivos:  # NUEVO
        reescribirSalidaDetalle3(archivos["SalidaDetalle3.txt"], viejas, nuevas)

    modificados = []
    for nombre in archivos:
        texto = archivos[nombre].texto()
        if texto == archivos[nombre].original:
            continue
        archivo = open(datos.pathTmpHeuristica + "/" + nombre, "w", encoding="utf-8", newline="")
        archivo.write(texto)
        archivo.close()
        quitadas, escritas = contarCambios(archivos[nombre].original, texto)
        modificados.append((nombre, quitadas, escritas))
    print(" Archivos de tmp que reescribio el SWAP:")
    for nombre, quitadas, escritas in modificados:
        print("  " + nombre + ": " + str(quitadas) + " filas del DFS cambiadas o quitadas, " + str(escritas)
              + " filas escritas; " + MOTIVOS[nombre])
    return modificados


# Vuelve a cargar catalogoDFS con las horas del agendamiento, igual que ejecutar().
def recargarCatalogo(datos, itinerario):
    catalogoDFS = {}
    for clave in ("venta-traslado", "capacidades", "transportes-cabecera", "transportes-detalle"):
        # CAMBIO: faltaba "datos." (NameError al recargar el catalogo despues del SWAP).
        catalogoDFS[clave] = lectura.leerCSV(datos.pathTmpHeuristica + "/" + clave + ".txt", agendamiento.actualizarProgreso, True)
    mat1 = []
    mat2 = []
    for e in catalogoDFS["transportes-detalle"]:
        if (e[0], e[1]) in itinerario:
            e[2] = itinerario[e[0], e[1]][0]
            e[3] = itinerario[e[0], e[1]][1]
            mat1.append(e)
    for e in catalogoDFS["capacidades"]:
        if (e[0], e[3]) in itinerario:
            e[5] = itinerario[e[0], e[3]][0]
            e[6] = itinerario[e[0], e[3]][1]
            mat2.append(e)
    catalogoDFS["transportes-detalle"] = mat1
    catalogoDFS["capacidades"] = mat2
    datos.catalogoDFS.update(catalogoDFS)
