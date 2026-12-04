# -*- coding: utf-8 -*-
import contenedor
import reportes_base
import reportes_ajustados 


def ejecutar():
    contenedor.imprimirTitulo(" Generando Reportes...")
 
    reportes_base.grabarZlogSuministros()
    reportes_base.grabarReduccionDemanda()

    ######self.mod.grabarCuadratura()
    

    rp = reportes_ajustados.Reporter(
        contenedor.Contenedor().datosEstandarizados.catalogoDFS, 
        contenedor.Contenedor().datosEstandarizados.nodos, 
        contenedor.Contenedor().datosEstandarizados.sap, 
        contenedor.Contenedor().datosEstandarizados.sectores, 
        contenedor.Contenedor().datosEstandarizados.materiales, 
        contenedor.Contenedor().datosEstandarizados.estadosMaterial, 
        contenedor.Contenedor().datosEstandarizados.nodoTransportista, 
        contenedor.Contenedor().datosEstandarizados.fecha, 
        contenedor.Contenedor().datosEstandarizados.pathSap,
        contenedor.Contenedor().datosEstandarizados.archivoIndicadores
        )
    rp.grabarRutas()
    rp.grabarExportSAP()
    rp.grabarZlogTransportes()
    rp.grabarIndicadores()
    rp.grabarDetalle()


    # catalogo = contenedor.Contenedor().catalogo
    # for codigo in catalogo.keys():
    #     if not isinstance(catalogo[codigo], dict):
    #         print("   --- " + codigo + " ---")
    #         print(catalogo[codigo])
    #     else:
    #         for hoja in catalogo[codigo].keys():
    #             cnt = 0
    #             print("   --- " + codigo + " / " + hoja + " --- [primeras 5 líneas]")
    #             for linea in catalogo[codigo][hoja]:
    #                 print(linea)
    #                 cnt += 1
    #                 if cnt > 4:
    #                     break
