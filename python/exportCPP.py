from enum import StrEnum


class ItemsExport(StrEnum):
    STOCK = "dataStock"
    DEMANDA = "dataDemanda"
    MATERIALES = "dataMateriales"
    FAMILIAS = "dataFamilias"
    CAJAS_PALLET = "dataCajasPallet"
    COSTO_PRODUCCION = "dataCostoProduccion"
    PRECIOS_VENTA = "dataPreciosVenta"
    CV = "dataCV"
    TRANSPORTES = "dataTransportes"
    NODOS = "dataNodos"
    TVIAJES = "dataTViajes"
    CAJAS_PALLETDEST = "dataCajasPalletDest"


class ExportCPP:
	def __init__(self):
		self.catalogo = {
			#				  Se redefinen al leer el archivo de stock
			ItemsExport.STOCK:[], 
        	#  			        "Material", "Sucursal", "Destino", "Cajas"
			ItemsExport.DEMANDA:[0, 1, 2, 3], #[2, 4, 5, 6], 
			#                       "Material", "Sector", "Vida Util", "Kilos por Caja", "Estado"
			ItemsExport.MATERIALES: [0, 2, 4, 5, 6], #[0, 3, 18, 19, 20], 
	        #		             "Familia", "Estado", "Sector", "Pallet Congelado"
			ItemsExport.FAMILIAS:[0, 1, 2, 3],
			#			             "Material", "Cajas/Pallet"
			ItemsExport.CAJAS_PALLET:[0, 1], #[0, 2], 
        	#        				     "Material", "Cto. de Vta."
			ItemsExport.COSTO_PRODUCCION:[0, 1], #[1, 3], 
        	#  			              "Material", "Sucursal", "PrecioFacturadoKG"
			ItemsExport.PRECIOS_VENTA:[0, 1, 3], #[1, 3, 5], 
        	#   	       "Nodo Origen", "Nodo Destino", "Tipo Transporte", "Tarifa"
			ItemsExport.CV:[0, 1, 2, 3], #[0, 2, 4, 5], 
        	#     				    "Tipo Transporte", "Peso", "Volumen", "Min.Pallets", "Max.Pallets"
			ItemsExport.TRANSPORTES:[0, 1, 2, 3, 4], 
            #                 "Tipo Centro", "Centro", "Longitud", "Latitud", "Ventana [A]", "Ventana [B]", "TCarga", "TDescarga", "Andenes"
			ItemsExport.NODOS:[0, 1, 5, 6, 7, 8, 9, 10, 11], #[0, 1, 6, 7, 8, 9, 10, 11, 12], 
        	#      			    "Origen", "Destino", "Tiempo viaje (hr)"
			ItemsExport.TVIAJES:[0, 1, 2], 
        	#      			    "Material", "Destino", "Cajas/Pallet"
			ItemsExport.CAJAS_PALLETDEST:[0, 1, 2] 
		}
		self.almacen = {
			ItemsExport.STOCK:[], 
			ItemsExport.DEMANDA:[], 
			ItemsExport.MATERIALES:[], 
			ItemsExport.FAMILIAS:[], 
			ItemsExport.CAJAS_PALLET:[], 
			ItemsExport.COSTO_PRODUCCION:[], 
			ItemsExport.PRECIOS_VENTA:[], 
			ItemsExport.CV:[], 
			ItemsExport.TRANSPORTES:[], 
			ItemsExport.NODOS:[], 
			ItemsExport.TVIAJES:[],
			ItemsExport.CAJAS_PALLETDEST:[] 		
		}

	def agregarFila(self, llave, fila, formateador=None, columnaAFormatear=None):
		lFila = []
		for pos in self.catalogo[llave]:
			val = fila[pos]
			if not columnaAFormatear is None and pos == columnaAFormatear:
				val = formateador(val)
			else:
				if isinstance(val, float) and int(val) == val:
					val = int(val)
			lFila.append(val)
		self.almacen[llave].append(lFila)

	def grabarAlmacen(self, nombreArchivo):
		with open(nombreArchivo, 'w', encoding='utf-8') as f:
			for k in self.almacen.keys():
				for l in self.almacen[k]:
					linea = k + ':'
					for e in l:
						linea += (str(e) + ';')
					linea += '\n'
					f.write(linea)

