// AGROSUPER 3D.5g - consolidacion estructural de headers (sin cambios en la heuristica).
// Cada seccion conserva sus namespaces, rutinas y guardas de inclusion originales.
// No reordenar secciones: respetan el orden de dependencias de DFS.cpp.
#pragma once


// ========================================================================
// SECCION: CamionesBolsaPublicacionV3D2.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_CAMIONES_BOLSA_PUBLICACION_V3D2_HPP
#define AGROSUPER_CAMIONES_BOLSA_PUBLICACION_V3D2_HPP

// 3D.2: conjunto coherente de 27 salidas de flota EFECTIVA.
// Es una carpeta aislada hasta validar en Mac. Ninguna asignacion, Pallet,
// Edge, GRASP ni paths.h se altera. Las horas de CamionesB se dejan vacias
// deliberadamente: agendamiento corresponde a un proceso posterior.
#include <map>
#include <set>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include "FormatoTransportesDetalle3D5f.hpp"

#include "RutasArchivosSinCarpetas.hpp"

namespace Bolsa3D2 {

static const char* const CARPETA="SALIDAS_BOLSA_FLOTA_EFECTIVA";

static std::string Archivo(const std::string& raiz,const std::string& nombre) {
    return RutasArchivosSinCarpetas::Archivo(raiz,nombre);
}
static std::string EnteroStr(int n) {return std::to_string(n);}
static std::ofstream Abrir(const std::string& dir,const std::string& n) {
    std::ofstream o(Archivo(dir,n).c_str());
    if(!o)throw std::runtime_error("BOLSA 3D2: no se pudo escribir "+n);
    return o;
}
static void CopiarChequeado(const std::string& origen,const std::string& destino) {
    Bolsa3C1::Copiar(origen,destino);
}
static int IdOriginal(const std::vector<std::string>& c,const std::string& nombre) {
    int id=0;
    if(c.empty() || !Bolsa3B2::Entero(c[0],id) || id<=0)
        throw std::runtime_error("BOLSA 3D2: ID invalido en "+nombre);
    return id;
}
static std::map<int,const Bolsa3B1::CamionBActivo*> IndiceBolsas(
        const Bolsa3B2::FlotaOperativa& f,const Bolsa3B1::FlotaEfectiva& flota) {
    return Bolsa3C1::IndiceBolsas(f,flota);
}
static std::string Formato(double v,int precision=5) {
    std::ostringstream s;
    s<<std::fixed<<std::setprecision(precision)<<v;
    return s.str();
}

struct GrupoCarga {
    double pallets,kilos;
    GrupoCarga() : pallets(0),kilos(0) {}
};
// Pallets equivalentes bajo el CPP producto-destino; peso propio por sector.
static std::map<std::pair<std::string,std::string>,GrupoCarga> Grupos(
        const Bolsa3B1::CamionBActivo& b,const std::string& planta,
        std::vector<Producto>& productos,std::vector<Familia>& familias) {
    typedef std::pair<std::string,std::string> Clave;
    std::map<Clave,GrupoCarga> total;
    for(size_t i=0;i<b.camion.recogidas.size();++i) {
        if(b.camion.recogidas[i].planta!=planta)continue;
        Pallet p=b.camion.carga[i];
        if(p.familia<0 || (size_t)p.familia>=familias.size())
            throw std::runtime_error("BOLSA 3D2: familia no valida");
        const std::string estado=familias[p.familia].congelado?"Congelado":"Refrigerado";
        std::set<std::string> sectores;
        for(size_t j=0;j<p.BC.size();++j) {
            Bunch_cajas x=p.BC[j];
            if(x.getCajas()<=0)continue;
            const std::string sector=x.getSector(productos);
            sectores.insert(sector);
            total[Clave(sector,estado)].pallets+=x.ocupBunch(productos);
        }
        for(std::set<std::string>::const_iterator s=sectores.begin();s!=sectores.end();++s)
            total[Clave(*s,estado)].kilos+=p.ParteSectorKilos(*s,productos);
    }
    return total;
}

// Los 22 archivos de 3C.2 son la unica fuente de datos de flota efectiva.
// No se recorre nuevamente CamionesD/2/S para volver a calcular indicadores.
static void Copiar22(const std::string& raiz,const std::string& salida) {
    const std::string anterior=RutasArchivosSinCarpetas::Etapa(raiz,"SALIDAS_BOLSA_ETAPA3C2");
    const char* operativos[]={"transportes-cabecera.txt","CargaCamiones.txt",
      "SalidaDetalle.txt","SalidaDetalle2.txt","SalidaDetalle3.txt","venta-traslado.txt"};
    for(size_t j=0;j<sizeof(operativos)/sizeof(operativos[0]);++j)
        CopiarChequeado(Archivo(anterior,operativos[j]),Archivo(salida,operativos[j]));
    for(size_t j=0;j<16;++j)
        CopiarChequeado(Archivo(anterior,Bolsa3C2::Archivos[j]),
                       Archivo(salida,Bolsa3C2::Archivos[j]));
}

static void RutasFinales(const std::string& raiz,const std::string& salida,
        const Bolsa3B1::FlotaEfectiva& flota,
        const Bolsa3B2::FlotaOperativa& f,
        std::vector<Producto>& productos,std::vector<Familia>& familias,
        const BolsaTarifas::Tabla& precios) {
    std::ifstream in(Archivo(raiz,"Rutas.txt").c_str());
    std::ofstream out=Abrir(salida,"Rutas.txt");
    if(!in)throw std::runtime_error("BOLSA 3D2: faltan Rutas originales");
    std::string linea;
    while(std::getline(in,linea)) {
        if(linea.empty())continue;
        std::vector<std::string> c=Bolsa3B2::Partir(linea);
        if(c.size()<10)throw std::runtime_error("BOLSA 3D2: fila de Rutas incompleta");
        int id=0;
        if(!Bolsa3B2::Entero(c[3],id))
            throw std::runtime_error("BOLSA 3D2: ID invalido en Rutas");
        if(flota.CamionFuenteRetirado(id))continue;
        c[3]=EnteroStr(f.IdFinal(id));
        // FEEDC en columna 10 contiene referencias a camiones auxiliares.
        // Se dejan vacias SOLO cuando no hay referencias; las otras se
        // transforman usando los IDs físicos nuevos.
        if(c.size()>10 && !c[10].empty()) {
            const size_t a=c[10].find('('), z=c[10].find(')');
            if(a!=std::string::npos && z!=std::string::npos && z>a+1) {
                std::istringstream ids(c[10].substr(a+1,z-a-1));
                std::string token,recon;
                while(std::getline(ids,token,'-')) {
                    int fuente=0;
                    if(!Bolsa3B2::Entero(token,fuente))
                        throw std::runtime_error("BOLSA 3D2: feeder invalido Rutas");
                    if(flota.CamionFuenteRetirado(fuente))
                        throw std::runtime_error("BOLSA 3D2: camion feeder retirado referenciado por camion vigente");
                    if(!recon.empty())recon+='-';
                    recon+=EnteroStr(f.IdFinal(fuente));
                }
                c[10]=c[10].substr(0,a+1)+recon+c[10].substr(z);
            }
        }
        out<<Bolsa3B2::Unir(c)<<'\n';
    }
    for(size_t i=0;i<flota.camionesBolsa.size();++i) {
        const Bolsa3B1::CamionBActivo& b=flota.camionesBolsa[i];
        const int id=f.bolsas.at(b.idProvisional);
        double costo=0;
        const std::vector<std::string>& visitas=b.camion.visitaPropuesta;
        for(size_t j=0;j<visitas.size();++j) {
            const std::string& origen=visitas[j];
            const std::string destino=(j+1<visitas.size()?visitas[j+1]:b.camion.destino);
            double c=0;
            if(!BolsaTarifas::Precio(precios,origen,destino,c))
                throw std::runtime_error("BOLSA 3D2: tarifa faltante "+origen+"-"+destino);
            costo+=c;
        }
        for(size_t j=0;j<visitas.size();++j) {
            const std::map<std::pair<std::string,std::string>,GrupoCarga> g=
                Grupos(b,visitas[j],productos,familias);
            for(std::map<std::pair<std::string,std::string>,GrupoCarga>::const_iterator it=g.begin();it!=g.end();++it) {
                if(it->second.pallets<=0)continue;
                out<<Bolsa3B2::Ruta(b)<<';'<<visitas[j]<<";BOLSA;"<<id<<';'
                   <<it->first.first<<';'<<it->first.second<<';'
                   <<Formato(it->second.pallets)<<';'<<(b.requiereSeparador?1:0)<<';'
                   <<Formato(costo,0)<<";primario;;\n";
            }
        }
    }
    out.flush();
    if(!out)throw std::runtime_error("BOLSA 3D2: error escribiendo Rutas");
}
static void CapacidadesFinales(const std::string& raiz,const std::string& salida,
        const Bolsa3B1::FlotaEfectiva& flota,const Bolsa3B2::FlotaOperativa& f,
        std::vector<Producto>& productos,std::vector<Familia>& familias) {
    std::ifstream in(Archivo(raiz,"capacidades.txt").c_str());
    std::ofstream out=Abrir(salida,"capacidades.txt");
    if(!in)throw std::runtime_error("BOLSA 3D2: falta capacidades origen");
    std::string linea;
    if(!std::getline(in,linea) || linea.find("idCamion;")!=0)
        throw std::runtime_error("BOLSA 3D2: encabezado capacidades invalido");
    out<<linea<<'\n';
    while(std::getline(in,linea)) {
        if(linea.empty())continue;
        std::vector<std::string> c=Bolsa3B2::Partir(linea);
        if(c.size()<14)throw std::runtime_error("BOLSA 3D2: capacidades columnas insuficientes");
        const int id=IdOriginal(c,"capacidades");
        if(flota.CamionFuenteRetirado(id))continue;
        c[0]=EnteroStr(f.IdFinal(id));
        out<<Bolsa3B2::Unir(c)<<'\n';
    }
    for(size_t i=0;i<flota.camionesBolsa.size();++i) {
        const Bolsa3B1::CamionBActivo& b=flota.camionesBolsa[i];
        const int id=f.bolsas.at(b.idProvisional);
        const std::string ruta=Bolsa3B2::Ruta(b);
        std::map<std::pair<std::string,std::string>,GrupoCarga> completo;
        for(size_t j=0;j<b.camion.visitaPropuesta.size();++j) {
            const std::string& planta=b.camion.visitaPropuesta[j];
            const std::map<std::pair<std::string,std::string>,GrupoCarga> grupos=Grupos(b,planta,productos,familias);
            for(std::map<std::pair<std::string,std::string>,GrupoCarga>::const_iterator it=grupos.begin();it!=grupos.end();++it) {
                if(it->second.pallets<=0)continue;
                completo[it->first].pallets+=it->second.pallets;
                completo[it->first].kilos+=it->second.kilos;
                out<<id<<";BOLSA;primario;"<<planta<<';'<<ruta<<";;;"
                   <<(b.requiereSeparador?"S":"")<<';'<<";"
                   <<it->first.first<<';'<<it->first.second<<';'
                   <<Formato(it->second.pallets)<<';'<<Formato(it->second.kilos)<<";carga;\n";
            }
        }
        for(std::map<std::pair<std::string,std::string>,GrupoCarga>::const_iterator it=completo.begin();it!=completo.end();++it) {
            out<<id<<";BOLSA;primario;"<<b.camion.destino<<';'<<ruta<<";;;"
               <<(b.requiereSeparador?"S":"")<<';'<<";"
               <<it->first.first<<';'<<it->first.second<<';'
               <<Formato(it->second.pallets)<<';'<<Formato(it->second.kilos)<<";descarga;\n";
        }
    }
    out.flush();
    if(!out)throw std::runtime_error("BOLSA 3D2: error escribiendo capacidades");
}

static void TransportesDetalleFinal(const std::string& raiz,const std::string& salida,
        const Bolsa3B1::FlotaEfectiva& flota,const Bolsa3B2::FlotaOperativa& f,
        std::vector<Producto>& productos,std::vector<Familia>& familias) {
    std::ifstream in(Archivo(raiz,"transportes-detalle.txt").c_str());
    std::ofstream out=Abrir(salida,"transportes-detalle.txt");
    if(!in)throw std::runtime_error("BOLSA 3D2: falta transportes-detalle origen");
    std::string linea;
    if(!std::getline(in,linea) || linea.find("CorrCamion;")!=0)
        throw std::runtime_error("BOLSA 3D2: cabecera transportes-detalle invalida");
    FormatoTransportesDetalle3D5f::VerificarCabecera(linea);
    out<<linea<<'\n';
    while(std::getline(in,linea)) {
        if(linea.empty())continue;
        std::vector<std::string> c=Bolsa3B2::Partir(linea);
        if(c.size()<5)throw std::runtime_error("BOLSA 3D2: detalle transportes incompleto");
        const int id=IdOriginal(c,"transportes-detalle");
        if(flota.CamionFuenteRetirado(id))continue;
        c[0]=EnteroStr(f.IdFinal(id));
        out<<FormatoTransportesDetalle3D5f::NormalizarFila(Bolsa3B2::Unir(c))<<'\n';
    }
    // Filas con ruta y carga conocidas, pero horarios explicitamente vacios.
    // El posterior agendamiento reemplazara esos blancos. No fingir segundos.
    const char* sectoresC[]={"Pollo","Cerdo","Elaborado","Salmón","Pavo","Hortalizas y Frutas",
         "Pollo","Cerdo","Pavo","Cecina","Salmón"};
    const bool cong[]={true,true,true,true,true,true,false,false,false,false,false};
    for(size_t i=0;i<flota.camionesBolsa.size();++i) {
        const Bolsa3B1::CamionBActivo& b=flota.camionesBolsa[i];
        const int id=f.bolsas.at(b.idProvisional);
        for(size_t j=0;j<b.camion.visitaPropuesta.size();++j) {
            const std::string& planta=b.camion.visitaPropuesta[j];
            const std::map<std::pair<std::string,std::string>,GrupoCarga> grupos=Grupos(b,planta,productos,familias);
            // Escribir exactamente las 18 columnas historicas, conservando
            // el delimitador final. Los horarios permanecen vacios (sin agendamiento).
            std::vector<std::string> fila(19,"");
            fila[0]=EnteroStr(id);
            fila[1]=planta;
            fila[4]="X";
            for(int s=0;s<13;++s) {
                double valor=0;
                if(s<11) {
                    const std::string estado=cong[s]?"Congelado":"Refrigerado";
                    const std::map<std::pair<std::string,std::string>,GrupoCarga>::const_iterator it=
                        grupos.find(std::make_pair(std::string(sectoresC[s]),estado));
                    if(it!=grupos.end())valor=it->second.pallets;
                }
                if(valor>1e-9)fila[5+s]=Formato(valor,1);
            }
            out<<FormatoTransportesDetalle3D5f::NormalizarFila(
                FormatoTransportesDetalle3D5f::Unir(fila))<<'\n';
        }
        std::vector<std::string> destino(19,"");
        destino[0]=EnteroStr(id);
        destino[1]=b.camion.destino;
        out<<FormatoTransportesDetalle3D5f::NormalizarFila(
            FormatoTransportesDetalle3D5f::Unir(destino))<<'\n';
    }
    out.flush();
    if(!out)throw std::runtime_error("BOLSA 3D2: error escribiendo transportes-detalle");
}

static void VerificarIDs(const std::string& salida,
        const Bolsa3B2::FlotaOperativa& f) {
    const char* nombres[]={"Rutas.txt","capacidades.txt","transportes-detalle.txt"};
    const int col[]={3,0,0};
    for(int a=0;a<3;++a) {
        std::ifstream in(Archivo(salida,nombres[a]).c_str());
        std::string linea;int n=0;
        if(!in)throw std::runtime_error("BOLSA 3D2: archivo ausente "+std::string(nombres[a]));
        if(a>0)std::getline(in,linea);
        while(std::getline(in,linea)) {
            if(linea.empty())continue;
            const std::vector<std::string> c=Bolsa3B2::Partir(linea);
            if(c.size()<=(size_t)col[a])throw std::runtime_error("BOLSA 3D2: campos insuficientes");
            int id=0;
            if(!Bolsa3B2::Entero(c[col[a]],id) || id<1 || id>f.finales)
                throw std::runtime_error("BOLSA 3D2: ID fuera de flota en "+std::string(nombres[a]));
            ++n;
        }
        if(n==0)throw std::runtime_error("BOLSA 3D2: sin filas en "+std::string(nombres[a]));
    }
}
static void Publicar(const std::string& raiz,
        std::vector<Edge>& edges,const Bolsa3B1::FlotaEfectiva& flota,
        std::vector<Producto>& productos,std::vector<Familia>& familias,
        const ImportPython& datos) {
    if(!flota.activa)return;
    const Bolsa3B2::FlotaOperativa f=Bolsa3B2::Numerar(flota,edges);
    const std::string salida=RutasArchivosSinCarpetas::Etapa(raiz,CARPETA);
    Bolsa3C1::CrearDirectorio(salida);
    std::ofstream audit=Abrir(raiz,"AUDIT_PUBLICACION_CAMIONES_BOLSA_3D2.csv");
    audit<<"Control;Valor;Estado\nProceso;EN_CURSO;NO_PUBLICAR\n";
    Copiar22(raiz,salida);
    CopiarChequeado(Archivo(raiz,"Cuadratura.txt"),Archivo(salida,"Cuadratura.txt"));
    CopiarChequeado(Archivo(raiz,"catalogo-idx.txt"),Archivo(salida,"catalogo-idx.txt"));
    const BolsaTarifas::Tabla tarifas=BolsaTarifas::Leer(datos);
    RutasFinales(raiz,salida,flota,f,productos,familias,tarifas);
    CapacidadesFinales(raiz,salida,flota,f,productos,familias);
    TransportesDetalleFinal(raiz,salida,flota,f,productos,familias);
    VerificarIDs(salida,f);
    const std::set<int> camiones=Bolsa3C1::VerificarFlota(salida,f,
        IndiceBolsas(f,flota),"transportes-cabecera.txt",true);
    if((int)camiones.size()!=f.finales)throw std::runtime_error("BOLSA 3D2: error de flota");
    Bolsa3C1::VerificarCajas(salida,camiones,IndiceBolsas(f,flota));
    audit<<"Proceso;CONJUNTO_COMPLETO_FLOTA_EFECTIVA;OK\n"
         <<"Camiones;"<<f.finales<<";OK\n"
         <<"Archivos;27;OK\n"
         <<"HorariosBolsa;SIN_AGENDAR;PENDIENTE_PROCESO_POSTERIOR\n"
         <<"CapacidadesEspeciales;AUDIT_CAPACIDADES_DESTINO_V55a.csv;AUDITAR\n";
    audit.flush();
    if(!audit)throw std::runtime_error("BOLSA 3D2: no se pudo terminar acta");
}
} // namespace Bolsa3D2
#endif

// ========================================================================
// SECCION: CamionesBolsaCertificacionV3D3.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_CAMIONES_BOLSA_CERTIFICACION_V3D3_HPP
#define AGROSUPER_CAMIONES_BOLSA_CERTIFICACION_V3D3_HPP

// 3D.3. Publicacion definitiva de los 27 archivos efectivos en ioPATH.
// 1) valida el juego candidato 3D.2;
// 2) lo copia a una carpeta de staging en el mismo volumen;
// 3) conserva los 27 historicos en un respaldo numerado;
// 4) publica mediante rename con rollback ante errores controlados;
// 5) verifica equivalencia binaria y coherencia entre archivos.
// No modifica Edge, el GRASP, pallets, caminos, datos ni paths.h.
#include <filesystem>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <cmath>
#include <iostream>
#include <map>
#include <set>
#include <tuple>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>


#include "RutasArchivosSinCarpetas.hpp"

namespace Bolsa3D3 {
static std::string Archivo(const std::string& d,const std::string& n) {return RutasArchivosSinCarpetas::Archivo(d,n);}
static std::vector<std::string> Archivos() {
    const char* operacionales[]={"CargaCamiones.txt","Cuadratura.txt","Rutas.txt",
        "SalidaDetalle.txt","SalidaDetalle2.txt","SalidaDetalle3.txt","capacidades.txt",
        "catalogo-idx.txt","transportes-cabecera.txt","transportes-detalle.txt","venta-traslado.txt"};
    std::vector<std::string> nombres(operacionales,operacionales+11);
    for(int i=0;i<16;++i)nombres.push_back(Bolsa3C2::Archivos[i]);
    if(nombres.size()!=27 || std::set<std::string>(nombres.begin(),nombres.end()).size()!=27)
        throw std::runtime_error("BOLSA 3D3: lista de 27 archivos invalida");
    return nombres;
}
static bool Existe(const std::string& p) {
    std::ifstream f(p.c_str(),std::ios::binary);
    return (bool)f;
}
static std::uint64_t Huella(const std::string& p) {
    std::ifstream f(p.c_str(),std::ios::binary);
    if(!f)throw std::runtime_error("BOLSA 3D3: falta archivo para huella: "+p);
    std::uint64_t h=UINT64_C(14695981039346656037);
    char c;
    std::size_t n=0;
    while(f.get(c)){h^=(unsigned char)c;h*=UINT64_C(1099511628211);++n;}
    if(!f.eof() || n==0)throw std::runtime_error("BOLSA 3D3: archivo vacio/no legible: "+p);
    return h;
}
static std::string Hex(std::uint64_t h) {
    std::ostringstream s;
    s<<std::hex<<std::setfill('0')<<std::setw(16)<<h;
    return s.str();
}
static std::string DirNuevo(const std::string& root,const std::string& prefijo) {
    // Mantiene las etapas historicas sin carpetas: solo prefijos de archivos.
    return RutasArchivosSinCarpetas::Etapa(root,prefijo);
}
static void QuitarDirVacia(const std::string&) { /* No hay directorio */ }
static bool Id(const std::string& s,int& id){return Bolsa3B2::Entero(s,id);}
static void VerificarBolsas(const std::string& d,const Bolsa3B1::FlotaEfectiva& flota,
        const Bolsa3B2::FlotaOperativa& f) {
    const std::map<int,const Bolsa3B1::CamionBActivo*> bolsas=Bolsa3C1::IndiceBolsas(f,flota);
    const std::set<int> ids=Bolsa3C1::VerificarFlota(d,f,bolsas,"transportes-cabecera.txt",true);
    Bolsa3C1::VerificarFlota(d,f,bolsas,"CargaCamiones.txt",false);
    Bolsa3C1::VerificarCajas(d,ids,bolsas);
    Bolsa3D2::VerificarIDs(d,f);
    std::map<int,std::set<std::string> > plantasCap;
    std::map<int,int> descargasCap,filasRutas;
    {
        std::ifstream in(Archivo(d,"Rutas.txt").c_str());
        std::string l;
        while(std::getline(in,l)) {
            if(l.empty())continue;
            const std::vector<std::string> c=Bolsa3B2::Partir(l);
            if(c.size()<11)throw std::runtime_error("BOLSA 3D3: columnas incompletas Rutas");
            int id=0;if(!Id(c[3],id))throw std::runtime_error("BOLSA 3D3: ID Rutas invalido");
            const auto b=bolsas.find(id);
            if(b==bolsas.end()){
                if(c[2]=="BOLSA")throw std::runtime_error("BOLSA 3D3: bolsa desconocida en Rutas");
                continue;
            }
            if(c[2]!="BOLSA" || c[0]!=Bolsa3B2::Ruta(*b->second))
                throw std::runtime_error("BOLSA 3D3: ruta bolsa inconsistente en Rutas");
            ++filasRutas[id];
        }
    }
    {
        std::ifstream in(Archivo(d,"capacidades.txt").c_str());
        std::string l;std::getline(in,l);
        while(std::getline(in,l)){
            if(l.empty())continue;
            const auto c=Bolsa3B2::Partir(l);
            if(c.size()<14)throw std::runtime_error("BOLSA 3D3: columnas capacidades incompletas");
            int id=0;if(!Id(c[0],id))throw std::runtime_error("BOLSA 3D3: ID capacidades invalido");
            const auto b=bolsas.find(id);
            if(b==bolsas.end()){
                if(c[1]=="BOLSA")throw std::runtime_error("BOLSA 3D3: bolsa desconocida capacidades");
                continue;
            }
            if(c[1]!="BOLSA" || c[4]!=Bolsa3B2::Ruta(*b->second) || !c[5].empty() || !c[6].empty())
                throw std::runtime_error("BOLSA 3D3: ruta u horarios de bolsa invalidos capacidades");
            if(c[13]=="carga")plantasCap[id].insert(c[3]);
            else if(c[13]=="descarga"){
                if(c[3]!=b->second->camion.destino)
                    throw std::runtime_error("BOLSA 3D3: descarga en destino erroneo");
                ++descargasCap[id];
            }else throw std::runtime_error("BOLSA 3D3: operacion desconocida en capacidades bolsa");
        }
    }
    std::map<int,std::vector<std::string> > paradas;
    {
        std::ifstream in(Archivo(d,"transportes-detalle.txt").c_str());
        std::string l;std::getline(in,l);
        while(std::getline(in,l)) {
            if(l.empty())continue;
            const auto c=Bolsa3B2::Partir(l);
            if(c.size()<4)throw std::runtime_error("BOLSA 3D3: columnas transportes-detalle incompletas");
            int id=0;if(!Id(c[0],id))throw std::runtime_error("BOLSA 3D3: ID transportes-detalle invalido");
            const auto b=bolsas.find(id);
            if(b==bolsas.end())continue;
            if(!c[2].empty() || !c[3].empty())
                throw std::runtime_error("BOLSA 3D3: se publicaron horarios bolsa indebidos");
            paradas[id].push_back(c[1]);
        }
    }
    for(const auto& entry:bolsas){
        const int id=entry.first;
        const auto& b=*entry.second;
        std::vector<std::string> ruta=b.camion.visitaPropuesta;
        ruta.push_back(b.camion.destino);
        if(paradas[id]!=ruta)
            throw std::runtime_error("BOLSA 3D3: orden de paradas distinto en transportes-detalle");
        if(filasRutas[id]<=0 || descargasCap[id]<=0)
            throw std::runtime_error("BOLSA 3D3: falta ruta o descarga bolsa");
        if(plantasCap[id]!=std::set<std::string>(b.camion.visitaPropuesta.begin(),b.camion.visitaPropuesta.end()))
            throw std::runtime_error("BOLSA 3D3: plantas de carga inconsistentes");
    }
}
static double SumarColCostos(const std::string& d,const std::string& nombre) {
    std::ifstream in(Archivo(d,nombre).c_str());
    std::string l;double total=0;
    if(!std::getline(in,l) || l.find("CodigoNodoOrigen;")!=0)
        throw std::runtime_error("BOLSA 3D3: indicador costos sin encabezado: "+nombre);
    while(std::getline(in,l)) {
        if(l.empty())continue;
        const auto c=Bolsa3B2::Partir(l);
        if(c.size()<3)throw std::runtime_error("BOLSA 3D3: fila costos incompleta");
        try{ total+=std::stod(c[2]); }
        catch(...){throw std::runtime_error("BOLSA 3D3: costo no numerico "+nombre);}
    }
    return total;
}
static void VerificarIndicadores(const std::string& d){
    const double t=SumarColCostos(d,"IndicadorCostosDistribucion.txt");
    const double p=SumarColCostos(d,"IndicadorCostosDistribucionPrimario.txt");
    const double i=SumarColCostos(d,"IndicadorCostosDistribucionInterplanta.txt");
    if(std::abs(t-p-i)>1.0)
        throw std::runtime_error("BOLSA 3D3: total costos distinto de primario + interplanta");
    std::ifstream in(Archivo(d,"IndicadoresGlobales.txt").c_str());
    std::string l;bool encontrado=false;
    while(std::getline(in,l)){
        const auto c=Bolsa3B2::Partir(l);
        if(c.size()<2)continue;
        if(c[0]=="Costos Distribución Total" || c[0]=="Costos Distribucion Total"){
            if(std::abs(std::stod(c[1])-t)>1.0)
                throw std::runtime_error("BOLSA 3D3: costos globales no concilian con arcos");
            encontrado=true;break;
        }
    }
    if(!encontrado)throw std::runtime_error("BOLSA 3D3: no hay costo total global");
    std::ifstream cat(Archivo(d,"catalogo-idx.txt").c_str());
    std::set<std::string> nombres;int entradas=0;
    while(std::getline(cat,l)) {
        if(l.empty())continue;
        const auto c=Bolsa3B2::Partir(l);
        if(c.empty() || !nombres.insert(c[0]).second)
            throw std::runtime_error("BOLSA 3D3: catalogo duplicado/invalido");
        if(!Existe(Archivo(d,c[0])))throw std::runtime_error("BOLSA 3D3: catalogo apunta a archivo ausente");
        ++entradas;
    }
    if(entradas!=16)throw std::runtime_error("BOLSA 3D3: catalogo no contiene 16 indicadores");
}
// Control de conciliacion dentro del motor C++: evita publicar una version
// donde se omitan o dupliquen cajas de entrega al cliente o interplanta.
// En venta-traslado BOLSA se agrega dentro de primario, como se acordo.
static void VerificarVentaVsDetalle3(const std::string& d) {
    typedef std::tuple<std::string,std::string,std::string,std::string> Clave;
    std::map<Clave,long long> ventas, detalles;
    {
        std::ifstream in(Archivo(d,"venta-traslado.txt").c_str());
        std::string l;
        if(!std::getline(in,l) || l.find("Clasificacion;Material;")!=0)
            throw std::runtime_error("VENTA: encabezado original no reconocido");
        while(std::getline(in,l)) {
            if(l.empty())continue;
            const std::vector<std::string> c=Bolsa3B2::Partir(l);
            if(c.size()<6)throw std::runtime_error("VENTA: fila incompleta");
            std::string tipo=(c[0]=="BOLSA")?"primario":c[0];
            if(tipo!="primario" && tipo!="interplanta")
                throw std::runtime_error("VENTA: clasificacion desconocida "+c[0]);
            long long n=std::stoll(c[5]);
            if(n<0)throw std::runtime_error("VENTA: cajas negativas");
            ventas[Clave(tipo,c[1],c[2],c[3])]+=n;
        }
    }
    {
        std::ifstream in(Archivo(d,"SalidaDetalle3.txt").c_str());
        std::string l;
        if(!std::getline(in,l))throw std::runtime_error("DETALLE3: sin encabezado");
        const auto h=Bolsa3B2::Partir(l);
        if(h.size()<6 || h[0]!="IdCamion" || h[1]!="TipoViaje" ||
           h[2]!="Material" || h[3]!="CodeNdestino")
            throw std::runtime_error("DETALLE3: encabezado original no reconocido");
        while(std::getline(in,l)) {
            if(l.empty())continue;
            const auto c=Bolsa3B2::Partir(l);
            if(c.size()<h.size())throw std::runtime_error("DETALLE3: fila incompleta");
            std::string tipo=(c[1]=="BOLSA")?"primario":c[1];
            if(tipo!="primario" && tipo!="interplanta")
                throw std::runtime_error("DETALLE3: clasificacion desconocida "+c[1]);
            for(size_t j=5;j<h.size();++j) {
                if(c[j].empty())continue;
                const long long n=std::stoll(c[j]);
                if(n<0)throw std::runtime_error("DETALLE3: cajas negativas");
                detalles[Clave(tipo,c[2],h[j],c[3])]+=n;
            }
        }
    }
    std::set<Clave> claves;
    for(const auto& x:ventas)claves.insert(x.first);
    for(const auto& x:detalles)claves.insert(x.first);
    for(const auto& k:claves)
        if(ventas[k]!=detalles[k]) {
            std::ostringstream err;
            err<<"VENTA != DETALLE3: tipo="<<std::get<0>(k)
               <<" material="<<std::get<1>(k)
               <<" origen="<<std::get<2>(k)
               <<" destino="<<std::get<3>(k)
               <<" ventas="<<ventas[k]<<" detalle="<<detalles[k];
            throw std::runtime_error(err.str());
        }
}

static void VerificarJuego(const std::string& d,const Bolsa3B1::FlotaEfectiva& flota,
        const Bolsa3B2::FlotaOperativa& f){
    for(const auto& nombre:Archivos())(void)Huella(Archivo(d,nombre));
    VerificarBolsas(d,flota,f);
    VerificarIndicadores(d);
    VerificarVentaVsDetalle3(d);
}
static void Acta(const std::string& root,const std::string& estado,
        const std::string& respaldo,const std::string& detalle){
    std::ofstream out(Archivo(root,"AUDIT_PUBLICACION_CAMIONES_BOLSA_3D3.csv").c_str());
    if(!out)throw std::runtime_error("BOLSA 3D3: no se pudo escribir acta");
    out<<"Campo;Valor;Estado\nEtapa;3D3;"<<estado<<"\n"
       <<"RespaldoOriginal;"<<respaldo<<";"<<estado<<"\n"
       <<"Detalle;"<<detalle<<";"<<estado<<"\n"
       <<"HorariosCamionesBolsa;VACIOS;AGENDAMIENTO_EXPOST\n";
    if(estado=="PUBLICADO")for(const auto& n:Archivos())
        out<<"Archivo;"<<n<<";"<<Hex(Huella(Archivo(root,n)))<<"\n";
    out.flush();
    if(!out)throw std::runtime_error("BOLSA 3D3: acta incompleta");
}
// Se marca ANTES de abrir/truncar las salidas antiguas. Una corrida fallida
// jamas debe dejar vigente el PUBLICADO de una ejecucion anterior.
static void Iniciar(const std::string& root) {
    std::ofstream out(Archivo(root,"AUDIT_PUBLICACION_CAMIONES_BOLSA_3D3.csv").c_str());
    if(!out)throw std::runtime_error("BOLSA 3D3: no se puede marcar inicio de publicacion");
    out<<"Campo;Valor;Estado\nEtapa;3D3;GENERANDO_NO_CONSUMIR\n"
       <<"Detalle;Salidas historicas temporales;NO_PUBLICADO\n";
    out.flush();
    if(!out)throw std::runtime_error("BOLSA 3D3: acta de inicio incompleta");
}
static void Publicar(const std::string& root,
        std::vector<Edge>& edges,const Bolsa3B1::FlotaEfectiva& flota){
    if(!flota.activa){
        Acta(root,"SIN_REEMPLAZOS","","Se publicaron los archivos normales, sin bolsas");
        return;
    }
    const Bolsa3B2::FlotaOperativa f=Bolsa3B2::Numerar(flota,edges);
    const std::string candidato=Archivo(root,Bolsa3D2::CARPETA);
    const auto nombres=Archivos();
    VerificarJuego(candidato,flota,f); // antes de cualquier cambio canonico
    for(const auto& n:nombres)if(!Existe(Archivo(root,n)))
        throw std::runtime_error("BOLSA 3D3: falta archivo canonico anterior "+n);
    const std::string staging=DirNuevo(root,"_STAGING_PUBLICACION_3D3_");
    std::string respaldo;
    std::vector<std::string> movidos;
    try {
        for(const auto& n:nombres) {
            Bolsa3C1::Copiar(Archivo(candidato,n),Archivo(staging,n));
            if(Huella(Archivo(staging,n))!=Huella(Archivo(candidato,n)))
                throw std::runtime_error("BOLSA 3D3: staging distinto de candidato: "+n);
        }
        VerificarJuego(staging,flota,f);
        respaldo=DirNuevo(root,"_RESPALDO_PRE_BOLSA_3D3_");
        Acta(root,"EN_CURSO",respaldo,"Validacion previa completa");
        for(const auto& n:nombres) {
            // Dos rename en el mismo filesystem: nunca se sobrescribe una
            // copia historica sin haberla preservado primero.
            if(std::rename(Archivo(root,n).c_str(),Archivo(respaldo,n).c_str())!=0)
                throw std::runtime_error("BOLSA 3D3: no se pudo respaldar: "+n);
            movidos.push_back(n);
            if(std::rename(Archivo(staging,n).c_str(),Archivo(root,n).c_str())!=0)
                throw std::runtime_error("BOLSA 3D3: no se pudo publicar: "+n);
        }
        for(const auto& n:nombres)
            if(Huella(Archivo(root,n))!=Huella(Archivo(candidato,n)))
                throw std::runtime_error("BOLSA 3D3: falla verificacion binaria raiz: "+n);
        VerificarJuego(root,flota,f);
        Acta(root,"PUBLICADO",respaldo,"27 archivos coinciden byte a byte; flota e indicadores OK");
    }catch(const std::exception& ex){
        bool rollbackOK=true;
        for(auto it=movidos.rbegin();it!=movidos.rend();++it){
            const std::string destino=Archivo(root,*it);
            // remueve posible nuevo canonico antes de restaurar el anterior
            if(Existe(destino) && std::remove(destino.c_str())!=0)rollbackOK=false;
            if(std::rename(Archivo(respaldo,*it).c_str(),destino.c_str())!=0)rollbackOK=false;
        }
        try{Acta(root,"ABORTADO",respaldo,
            (rollbackOK?"ROLLBACK_OK: ":"ROLLBACK_FALLIDO_REVISAR_MANUALMENTE: ")+std::string(ex.what()));}
        catch(...){rollbackOK=false;}
        if(!rollbackOK)throw std::runtime_error("BOLSA 3D3 ERROR CRITICO: rollback incompleto: "+std::string(ex.what()));
        throw;
    }
    QuitarDirVacia(staging);
    std::cout<<"[BOLSA 3D3 CERTIFICACION] 27 salidas canonicas PUBLICADAS en "
             <<root<<" ; respaldo="<<respaldo<<" ; flota="<<f.finales<<"\n";
}
} // namespace Bolsa3D3
#endif

// ========================================================================
// SECCION: CamionesBolsaProduccionV3D5.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_CAMIONES_BOLSA_PRODUCCION_V3D5_HPP
#define AGROSUPER_CAMIONES_BOLSA_PRODUCCION_V3D5_HPP
// V5.5d2 3D.5: salida operacional de 28 archivos generada EN EL C++.
// Fuente: 27 archivos de flota efectiva ya validados por Bolsa3D3 y la
// estructura fisica de CamionesB. NO ejecuta scripts externos.
// Ninguna alteracion a la heuristica / GRASP ni al conteo de indicadores.
#include <map>
#include <set>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <stdexcept>
#include <cmath>
#include <iomanip>
#include <algorithm>
#include <cstdio>
#include <filesystem>

#include "RutasArchivosSinCarpetas.hpp"

namespace Bolsa3D5 {
static const char* const CARPETA="SALIDAS_OPERACIONALES_3D5";
static std::string Ruta(const std::string& d,const std::string& n){return RutasArchivosSinCarpetas::Archivo(d,n);}
static std::vector<std::string> Partir(const std::string& s){return Bolsa3B2::Partir(s);}
static std::string Unir(const std::vector<std::string>& c){return Bolsa3B2::Unir(c);}
static std::string Texto(int n){return std::to_string(n);}
static long long Entero(const std::string& s,const std::string& d){
    if(s.empty())throw std::runtime_error("3D5: entero vacio: "+d);
    size_t z=0; long long n=0;
    try{n=std::stoll(s,&z);}catch(...){throw std::runtime_error("3D5: numero invalido: "+d);}
    if(z!=s.size()||n<0)throw std::runtime_error("3D5: entero no valido: "+d);
    return n;
}
static std::ofstream Abrir(const std::string& d,const std::string& n) {
    std::ofstream o(Ruta(d,n).c_str(),std::ios::binary|std::ios::trunc);
    if(!o)throw std::runtime_error("3D5: imposible crear "+n);
    return o;
}
static std::vector<std::string> Leer(const std::string& d,const std::string& n) {
    std::ifstream f(Ruta(d,n).c_str(),std::ios::binary);
    if(!f)throw std::runtime_error("3D5: no se encuentra "+n);
    std::vector<std::string> v;std::string linea;
    while(std::getline(f,linea)){
        if(!linea.empty()&&linea.back()=='\r')linea.pop_back();
        if(!linea.empty())v.push_back(linea);
    }
    if(v.empty())throw std::runtime_error("3D5: archivo vacio "+n);
    return v;
}
static void Escribir(const std::string& d,const std::string& n,const std::vector<std::string>& v){
    std::ofstream out=Abrir(d,n);
    for(size_t k=0;k<v.size();++k)out<<v[k]<<'\n';
    out.flush();if(!out)throw std::runtime_error("3D5: escritura incompleta "+n);
}
static std::map<int,const Bolsa3B1::CamionBActivo*> Indexar(
    const Bolsa3B1::FlotaEfectiva& flota,const Bolsa3B2::FlotaOperativa& fin){
    return Bolsa3C1::IndiceBolsas(fin,flota);
}
static bool EsBolsa(int id,const std::map<int,const Bolsa3B1::CamionBActivo*>& b){return b.count(id)>0;}
static int Id(const std::vector<std::string>& c,int columna,const std::string& nombre){
    if((size_t)columna>=c.size())throw std::runtime_error("3D5: columnas faltantes "+nombre);
    long long n=Entero(c[columna],nombre);
    if(n<1||n>2147483647LL)throw std::runtime_error("3D5: ID invalido "+nombre);
    return (int)n;
}
static void FormatoSimple(const std::string& src,const std::string& dst,
         const std::string& archivo,int idCol,
         const std::map<int,const Bolsa3B1::CamionBActivo*>& bolsas,
         const std::map<int,std::string>& cambios,bool sinCabecera=false) {
    std::vector<std::string> v=Leer(src,archivo);
    for(size_t i=sinCabecera?0:1;i<v.size();++i){
        std::vector<std::string> c=Partir(v[i]);
        if(!EsBolsa(Id(c,idCol,archivo),bolsas))continue;
        for(const auto& x:cambios){
            int col=x.first;
            if((size_t)col>=c.size())throw std::runtime_error("3D5: indice invalido "+archivo);
            c[col]=x.second;
        }
        v[i]=Unir(c);
    }
    Escribir(dst,archivo,v);
}
static std::string Llave(const std::vector<std::string>& c,int base){
    return c[base]+"\x1f"+c[base+1]+"\x1f"+c[base+2]+"\x1f"+c[base+3];
}
static void Detalle2(const std::string& src,const std::string& dst,
    const std::map<int,const Bolsa3B1::CamionBActivo*>& bolsas){
    const auto d3=Leer(src,"SalidaDetalle3.txt");
    const auto d2=Leer(src,"SalidaDetalle2.txt");
    const auto h3=Partir(d3[0]),h2=Partir(d2[0]);
    if(h3.size()<6||h2.size()!=h3.size()||h3[0]!="IdCamion"||h3[1]!="TipoViaje"||
       h2[0]!="TipoViaje"||h2[1]!="Material"||h2[2]!="CodeNdestino")
        throw std::runtime_error("3D5: esquemas de detalles incompatibles");
    const size_t n=h2.size()-5; // excluye columnas iniciales y terminador historico
    if(n==0)throw std::runtime_error("3D5: sin columnas de plantas");
    for(size_t j=0;j<n;++j)if(h2[j+4]!=h3[j+5])throw std::runtime_error("3D5: plantas D2/D3 no coinciden");
    typedef std::vector<long long> Vector;
    std::map<std::string,Vector> total,bolsa;
    for(size_t k=1;k<d3.size();++k){
        const auto c=Partir(d3[k]);
        if(c.size()!=h3.size())throw std::runtime_error("3D5: detalle3 columnas inesperadas");
        const std::string key=Llave(c,1);
        if(!total.count(key))total[key]=Vector(n,0);
        if(EsBolsa(Id(c,0,"Detalle3"),bolsas)&&!bolsa.count(key))bolsa[key]=Vector(n,0);
        for(size_t j=0;j<n;++j){
            const long long cajas=c[5+j].empty()?0:Entero(c[5+j],"Detalle3 cajas");
            total[key][j]+=cajas;
            if(EsBolsa(Id(c,0,"Detalle3"),bolsas))bolsa[key][j]+=cajas;
        }
    }
    std::vector<std::string> out(1,d2[0]);std::set<std::string> vistos;
    for(size_t k=1;k<d2.size();++k){
        const auto c=Partir(d2[k]);
        if(c.size()!=h2.size())throw std::runtime_error("3D5: D2 longitud inesperada");
        const std::string key=Llave(c,0);
        if(!vistos.insert(key).second)throw std::runtime_error("3D5: D2 llave duplicada");
        if(!total.count(key))throw std::runtime_error("3D5: D2 llave ausente en D3");
        Vector vals(n,0);
        for(size_t j=0;j<n;++j)vals[j]=c[j+4].empty()?0:Entero(c[j+4],"Detalle2 cajas");
        if(vals!=total[key])throw std::runtime_error("3D5: D2/D3 no concilian por producto/origen/destino");
        if(!bolsa.count(key)) {out.push_back(d2[k]);continue;}
        if(c[0]!="primario")throw std::runtime_error("3D5: BOLSA no proviene de primario en D2");
        const Vector& bg=bolsa[key];
        auto normal=c;
        bool positivo=false;
        for(size_t j=0;j<n;++j){
            const long long restante=vals[j]-bg[j];
            if(restante<0)throw std::runtime_error("3D5: BOLSA excede D2");
            normal[j+4]=restante?Texto((int)restante):"";
            positivo|=(restante>0);
        }
        if(positivo)out.push_back(Unir(normal));
        auto b=c;b[0]="BOLSA";
        for(size_t j=0;j<n;++j)b[j+4]=bg[j]?Texto((int)bg[j]):"";
        out.push_back(Unir(b));
    }
    if(vistos.size()!=total.size())throw std::runtime_error("3D5: D3 contiene claves no presentes en D2");
    Escribir(dst,"SalidaDetalle2.txt",out);
}
// 3D.5e: TTotal para camiones BOLSA: horas de viaje por cada tramo y
// tiempo de carga de cada planta, tal como Graph::Actualiza_tiempos_totales
// hace para los camiones primarios (sin agendamiento ni horario de descarga).
// Los viajes entre plantas pueden no estar en Edges, porque la ruta BOLSA
// es posterior a la heuristica; los tiempos se leen de dataTViajes del
// MISMO exportCPP, que tambien alimenta a los Edges normales.
static std::map<std::pair<std::string,std::string>,double> TiemposViajeExport(
       const ImportPython& datos) {
    const auto tabla=datos.obtenerMatriz("dataTViajes");
    if(tabla.empty())throw std::runtime_error("3D5e: no hay dataTViajes para TTotal BOLSA");
    std::map<std::pair<std::string,std::string>,double> t;
    for(const auto& fila:tabla) {
        if(fila.size()<3 || fila[0].empty() || fila[1].empty() || fila[2].empty())
            throw std::runtime_error("3D5e: fila dataTViajes incompleta");
        size_t fin=0;double valor=0;
        try{valor=std::stod(fila[2],&fin);}catch(...){
            throw std::runtime_error("3D5e: tiempo de viaje no numerico");
        }
        if(fin!=fila[2].size() || !std::isfinite(valor))
            throw std::runtime_error("3D5e: tiempo viaje invalido");
        auto clave=std::make_pair(fila[0],fila[1]);
        auto it=t.find(clave);
        // cargaVectores utiliza map::insert, de modo que la primera fila
        // del OD prevalece incluso si exportCPP contiene duplicados.
        // Repetir ese criterio evita introducir una regla temporal distinta.
        if(it==t.end()) t.insert(std::make_pair(clave,valor));
    }
    return t;
}
static std::string CodigoExternoNodo(const std::string& nodo) {
    if(nodo.size()<3 || (nodo.compare(0,2,"Pl") &&
                           nodo.compare(0,2,"Su") && nodo.compare(0,2,"Ve")))
        throw std::runtime_error("3D5e: nodo inesperado en ruta BOLSA: "+nodo);
    return nodo.substr(2);
}
static double CalcularTTotalBolsa(
    const Bolsa3B1::CamionBActivo& bolsa,
    const std::map<std::pair<std::string,std::string>,double>& tiempos,
    const std::vector<Node>& nodos) {
    const auto& plantas=bolsa.camion.visitaPropuesta;
    if(plantas.empty() || plantas.size()>4)
        throw std::runtime_error("3D5e: numero invalido de plantas BOLSA");
    std::map<std::string,double> horasCarga;
    // getTcarga historico no es const; consultar una copia sin modificar la red.
    for(const auto& nodo:nodos) {
        Node copia=nodo;
        if(copia.get_type()==1)horasCarga[copia.get_cod()]=copia.getTcarga();
    }
    double total=0;
    for(size_t i=0;i<plantas.size();++i) {
        auto hc=horasCarga.find(plantas[i]);
        if(hc==horasCarga.end() || !std::isfinite(hc->second) || hc->second<0)
            throw std::runtime_error("3D5e: tiempo de carga no disponible en "+plantas[i]);
        total+=hc->second;
        const std::string siguiente=(i+1<plantas.size()?plantas[i+1]:bolsa.camion.destino);
        const auto clave=std::make_pair(CodigoExternoNodo(plantas[i]),CodigoExternoNodo(siguiente));
        auto tv=tiempos.find(clave);
        if(tv==tiempos.end() || !std::isfinite(tv->second) || tv->second<=0)
            throw std::runtime_error("3D5e: falta dataTViajes para "+plantas[i]+" -> "+siguiente);
        total+=tv->second;
    }
    if(!std::isfinite(total)||total<=0)throw std::runtime_error("3D5e: TTotal BOLSA invalido");
    return total;
}
static std::string FormatoHoras(double horas){
    std::ostringstream out;out<<std::setprecision(12)<<horas;return out.str();
}
static void Carga(const std::string& src,const std::string& dst,
    const std::map<int,const Bolsa3B1::CamionBActivo*>& bolsas,
    const std::vector<Familia>& familias,
    const std::vector<Node>& nodos,const ImportPython& datos) {
    const auto v=Leer(src,"CargaCamiones.txt");
    if(v[0].find("IDcamion;Tipo;Clasificacion;Ruta;TTotal;P1C;P1F;P2C;P2F;#PtosCarga;Dummy;")!=0)
        throw std::runtime_error("3D5: encabezado carga base inesperado");
    std::vector<std::string> out(1,"IDcamion;Tipo;Clasificacion;Ruta;TTotal;P1C;P1F;P2C;P2F;P3C;P3F;P4C;P4F;#PtosCarga;Dummy;");
    std::set<int> ids;
    // Una sola lectura de los tiempos del mismo exportCPP de la corrida.
    const auto tiempos=TiemposViajeExport(datos);
    for(size_t i=1;i<v.size();++i){
        auto c=Partir(v[i]);
        if(c.size()!=14)throw std::runtime_error("3D5: CargaCamiones original no tiene 13 columnas");
        const int id=Id(c,0,"CargaCamiones");
        if(!ids.insert(id).second)throw std::runtime_error("3D5: camion duplicado en Carga");
        const auto it=bolsas.find(id);
        if(it==bolsas.end()){
            out.push_back(Unir(std::vector<std::string>{c[0],c[1],c[2],c[3],c[4],c[5],c[6],c[7],c[8],"","","","",c[9],c[10],""}));
            continue;
        }
        const auto& b=*it->second;
        const size_t n=b.camion.visitaPropuesta.size();
        if(n<1||n>4)throw std::runtime_error("3D5: BOLSA visita mas de 4 plantas: "+b.camion.tag);
        std::map<std::string,std::pair<int,int> > porPlanta;
        for(size_t j=0;j<b.camion.recogidas.size();++j){
            std::pair<int,int>& x=porPlanta[b.camion.recogidas[j].planta];
            if(Bolsa3B1::Congelado(b.camion.carga[j],familias))++x.first;
            else ++x.second;
        }
        std::vector<std::string> campos(16,"");
        campos[0]=c[0];campos[1]="26P";campos[2]="BOLSA";campos[3]=c[3];
        campos[4]=FormatoHoras(CalcularTTotalBolsa(b,tiempos,nodos));
        campos[13]=Texto((int)n);campos[14]=c[10];
        int cong=0,fres=0;
        for(size_t j=0;j<n;++j){
            const std::string& pl=b.camion.visitaPropuesta[j];
            auto e=porPlanta.find(pl);
            if(e==porPlanta.end())throw std::runtime_error("3D5: visita sin carga: "+pl);
            cong+=e->second.first;fres+=e->second.second;
            campos[5+2*j]=Texto(cong);campos[6+2*j]=Texto(fres);
            porPlanta.erase(e);
        }
        if(!porPlanta.empty()||cong+fres!=(int)b.camion.recogidas.size())
            throw std::runtime_error("3D5: no concilian cargas acumuladas BOLSA");
        if(campos[3]!=Bolsa3B2::Ruta(b))throw std::runtime_error("3D5: ruta bolsa incorrecta Carga");
        out.push_back(Unir(campos));
    }
    if(ids.size()==0||bolsas.size()==0)throw std::runtime_error("3D5: no hay flota");
    Escribir(dst,"CargaCamiones.txt",out);
}
static void Visitas(const std::string& src,const std::string& dst,
    const std::map<int,const Bolsa3B1::CamionBActivo*>& bolsas) {
    auto v=Leer(src,"IndicadorVisitaNodosPlanta.txt");
    if(v[0].find("IDcamion;Clasificación;Ruta;Planta1;PLanta2;#PtosCarga;")!=0)
        throw std::runtime_error("3D5: encabezado visitas inesperado");
    std::vector<std::string> out(1,"IDcamion;Clasificación;Ruta;Planta1;PLanta2;Planta3;Planta4;#PtosCarga;");
    for(size_t i=1;i<v.size();++i){
        auto c=Partir(v[i]);
        if(c.size()!=9)throw std::runtime_error("3D5: visitas 3D3 sin dos campos agregados");
        const int id=Id(c,0,"Visitas");
        std::vector<std::string> nuevo(9,"");
        nuevo[0]=c[0];nuevo[1]=c[1];nuevo[2]=c[2];
        nuevo[3]=c[3];nuevo[4]=c[4];nuevo[7]=c[5];
        auto it=bolsas.find(id);
        if(it!=bolsas.end()){
            const auto& b=*it->second;
            const auto& plantas=b.camion.visitaPropuesta;
            if(plantas.size()>4||plantas.empty())throw std::runtime_error("3D5: BOLSA >4 plantas en visitas");
            if(c[2]!=Bolsa3B2::Ruta(b)||c[3]!=plantas[0]||c[5]!=Texto((int)plantas.size()))
                throw std::runtime_error("3D5: visitas previas inconsistentes");
            nuevo[1]="BOLSA";
            for(size_t j=0;j<plantas.size();++j)nuevo[3+j]=plantas[j];
        }
        out.push_back(Unir(nuevo));
    }
    Escribir(dst,"IndicadorVisitaNodosPlanta.txt",out);
}
static void Infactibilidades(const std::string& raiz,const std::string& dst,
    const std::map<int,const Bolsa3B1::CamionBActivo*>& bolsas) {
    auto auditoria=Leer(raiz,"AUDIT_RUTAS_CAMIONES_BOLSA_ETAPA3B3.csv");
    const auto cab=Partir(auditoria[0]);
    if(cab.size()<9||cab[0]!="TagBolsa")throw std::runtime_error("3D5: auditoria termica no disponible");
    std::map<std::string,int> inversiones;
    for(size_t i=1;i<auditoria.size();++i){
        const auto c=Partir(auditoria[i]);
        if(c.size()<9)throw std::runtime_error("3D5: auditoria rutas truncada");
        inversiones[c[0]]=(int)Entero(c[8],"inversiones termicas");
    }
    std::ofstream out=Abrir(dst,"InfactibilidadesCamionesBolsa.txt");
    out<<"IdCamion;TipoCamion;Clasificacion;Ruta;TipoInfactibilidad;Observado;Referencia;Exceso;Unidad;Estado;\n";
    for(auto& it:bolsas){
        int id=it.first;const auto& b=*it.second;
        const int posiciones=(int)b.camion.recogidas.size()+b.dummies;
        const int excesop=std::max(0,posiciones-BolsaEntradaV1::CAP_PALLETS_BOLSA_REFERENCIAL);
        const double excesok=std::max(0.0,b.camion.kilos-BolsaEntradaV1::CAP_KILOS_BOLSA_REFERENCIAL);
        if(inversiones.count(b.camion.tag)==0)throw std::runtime_error("3D5: falta termica de "+b.camion.tag);
        const int invers=inversiones.at(b.camion.tag);
        auto fila=[&](const std::string& tipo,const std::string& observado,const std::string& referencia,
                      const std::string& exceso,const std::string& unidades){
            out<<id<<";26P;BOLSA;"<<Bolsa3B2::Ruta(b)<<';'<<tipo<<';'<<observado<<';'
               <<referencia<<';'<<exceso<<';'<<unidades<<";ADVERTENCIA;\n";
        };
        if(excesop>0)fila("EXCESO_POSICIONES",Texto(posiciones),
             Texto(BolsaEntradaV1::CAP_PALLETS_BOLSA_REFERENCIAL),Texto(excesop),"posiciones");
        if(excesok>1e-6){
            std::ostringstream a,z,c;a<<std::fixed<<std::setprecision(3)<<b.camion.kilos;
            z<<std::fixed<<std::setprecision(3)<<BolsaEntradaV1::CAP_KILOS_BOLSA_REFERENCIAL;
            c<<std::fixed<<std::setprecision(3)<<excesok;
            fila("EXCESO_KILOS",a.str(),z.str(),c.str(),"kg");
        }
        if(invers>0)fila("INVERSIONES_TERMICAS_POTENCIALES",Texto(invers),"0",Texto(invers),"inversiones");
    }
    out.flush();if(!out)throw std::runtime_error("3D5: no se pudo cerrar infactibilidades");
}

// Control obligatorio del atributo Supermercado, ademas de la conciliacion
// historica de cajas sin Super. Para BOLSA se conserva el flujo agregado primario.
// No transforma la salida: aborta si el generador de venta-traslado omite S,
// mezcla grupos distintos o duplica cajas.
static void VerificarVentaSuperVsDetalle3(const std::string& d) {
    typedef std::tuple<std::string,std::string,std::string,std::string,std::string> Clave;
    std::map<Clave,long long> ventas,detalles;
    const auto v=Leer(d,"venta-traslado.txt");
    const auto h=Partir(v[0]);
    if(h.size()<7||h[0]!="Clasificacion"||h[4]!="Supermercado"||h[5]!="Ncajas")
        throw std::runtime_error("3D5: esquema venta-traslado no reconocido");
    for(size_t i=1;i<v.size();++i){
        const auto c=Partir(v[i]);
        if(c.size()!=h.size())throw std::runtime_error("3D5: venta columnas incorrectas");
        const std::string tipo=c[0]=="BOLSA"?"primario":c[0];
        if(tipo!="primario"&&tipo!="interplanta")throw std::runtime_error("3D5: tipo venta invalido");
        if(c[4]!="S"&&!c[4].empty())throw std::runtime_error("3D5: marca Super invalida en venta");
        ventas[Clave(tipo,c[1],c[2],c[3],c[4])]+=Entero(c[5],"venta cajas");
    }
    const auto r=Leer(d,"SalidaDetalle3.txt");
    const auto dh=Partir(r[0]);
    if(dh.size()<7||dh[0]!="IdCamion"||dh[1]!="TipoViaje"||dh[4]!="Super")
        throw std::runtime_error("3D5: esquema detalle3 no reconocido");
    for(size_t i=1;i<r.size();++i){
        const auto c=Partir(r[i]);
        if(c.size()!=dh.size())throw std::runtime_error("3D5: detalle3 columnas incorrectas");
        const std::string tipo=c[1]=="BOLSA"?"primario":c[1];
        if(tipo!="primario"&&tipo!="interplanta")throw std::runtime_error("3D5: tipo detalle3 invalido");
        if(c[4]!="S"&&!c[4].empty())throw std::runtime_error("3D5: marca Super invalida en detalle3");
        for(size_t j=5;j<c.size();++j){
            if(c[j].empty())continue;
            detalles[Clave(tipo,c[2],dh[j],c[3],c[4])]+=Entero(c[j],"detalle3 cajas");
        }
    }
    std::set<Clave> claves;
    for(const auto& x:ventas)claves.insert(x.first);
    for(const auto& x:detalles)claves.insert(x.first);
    for(const auto& k:claves){
        const long long vta=ventas[k],det=detalles[k];
        if(vta!=det){
            std::ostringstream msg;
            msg<<"3D5: Supermercado VENTA != DETALLE3: tipo="<<std::get<0>(k)
               <<" producto="<<std::get<1>(k)<<" origen="<<std::get<2>(k)
               <<" destino="<<std::get<3>(k)<<" Super="<<std::get<4>(k)
               <<" venta="<<vta<<" detalle="<<det;
            throw std::runtime_error(msg.str());
        }
    }
}

// Preservar cada fila tal cual y ordenar numericamente por CorrCamion.
static void OrdenarCabecera(const std::string& carpeta,size_t totalCamiones){
    const auto filas=Leer(carpeta,"transportes-cabecera.txt");
    const auto h=Partir(filas[0]);
    if(h.empty()||h[0]!="CorrCamion")throw std::runtime_error("3D5e: esquema cabecera inesperado");
    std::map<int,std::string> ordenadas;
    for(size_t i=1;i<filas.size();++i) {
        const auto c=Partir(filas[i]);
        if(c.size()!=h.size())throw std::runtime_error("3D5e: cabecera con columnas invalidas");
        const int id=Id(c,0,"transportes-cabecera");
        if(!ordenadas.insert(std::make_pair(id,filas[i])).second)
            throw std::runtime_error("3D5e: CorrCamion duplicado");
    }
    if(ordenadas.size()!=totalCamiones)throw std::runtime_error("3D5e: faltan camiones en cabecera");
    std::vector<std::string> salida(1,filas[0]);
    int esperado=1;
    for(const auto& registro:ordenadas){
        if(registro.first!=esperado++)throw std::runtime_error("3D5e: huecos en CorrCamion");
        salida.push_back(registro.second);
    }
    Escribir(carpeta,"transportes-cabecera.txt",salida);
}
// D3 tiene una fila por camion/producto y D2 agrega esos mismos registros.
// Agrupar D3 por el ORDEN EFECTIVO de las claves de D2, sin cambiar
// ninguna celda ni exigir igualdad de cantidad de filas.
static void OrdenarDetalle3ComoDetalle2(const std::string& carpeta){
    const auto d2=Leer(carpeta,"SalidaDetalle2.txt");
    const auto d3=Leer(carpeta,"SalidaDetalle3.txt");
    const auto h2=Partir(d2[0]),h3=Partir(d3[0]);
    if(h3.size()!=h2.size() || h2.size()<6 || h3[0]!="IdCamion")
        throw std::runtime_error("3D5e: esquemas D2/D3 incompatibles");
    for(size_t i=0;i+1<h2.size();++i)
        if(h2[i]!=h3[i+1])throw std::runtime_error("3D5e: encabezados D2/D3 diferentes");
    typedef std::vector<long long> Vector;
    struct Grupo {std::vector<std::string> filas;Vector cajas;};
    std::map<std::string,Grupo> grupos;
    const size_t n=h2.size()-5;
    for(size_t i=1;i<d3.size();++i){
        const auto c=Partir(d3[i]);
        if(c.size()!=h3.size())throw std::runtime_error("3D5e: D3 con ancho inesperado");
        (void)Id(c,0,"Detalle3");
        Grupo& grupo=grupos[Llave(c,1)];
        if(grupo.cajas.empty())grupo.cajas.assign(n,0);
        for(size_t j=0;j<n;++j)
            grupo.cajas[j]+=(c[j+5].empty()?0:Entero(c[j+5],"Detalle3 cajas"));
        grupo.filas.push_back(d3[i]);
    }
    std::set<std::string> vistas;
    std::vector<std::string> ordenadas(1,d3[0]);
    for(size_t i=1;i<d2.size();++i){
        const auto c=Partir(d2[i]);
        if(c.size()!=h2.size())throw std::runtime_error("3D5e: D2 con ancho inesperado");
        const auto llave=Llave(c,0);
        if(!vistas.insert(llave).second)throw std::runtime_error("3D5e: clave repetida en D2");
        const auto it=grupos.find(llave);
        if(it==grupos.end())throw std::runtime_error("3D5e: clave de D2 no figura en D3");
        Vector v(n,0);
        for(size_t j=0;j<n;++j)
            v[j]=c[j+4].empty()?0:Entero(c[j+4],"Detalle2 cajas");
        if(v!=it->second.cajas)throw std::runtime_error("3D5e: cajas D2/D3 diferentes en "+llave);
        ordenadas.insert(ordenadas.end(),it->second.filas.begin(),it->second.filas.end());
    }
    if(vistas.size()!=grupos.size() || ordenadas.size()!=d3.size())
        throw std::runtime_error("3D5e: desagregacion D2/D3 incompleta");
    Escribir(carpeta,"SalidaDetalle3.txt",ordenadas);
}
static void Produccion(const std::string& raiz,
    std::vector<Edge>& edges,const Bolsa3B1::FlotaEfectiva& flota,
    const std::vector<Familia>& familias,const std::vector<Node>& nodos,
    const ImportPython& datos){
    if(!flota.activa)return;
    const auto f=Bolsa3B2::Numerar(flota,edges);
    const auto bolsas=Indexar(flota,f);
    const auto archivos=Bolsa3D3::Archivos();
    // Solo publicar archivos finales si 3D3 paso sus verificaciones numericas.
    Bolsa3D3::VerificarJuego(raiz,flota,f);
    const std::string destino=Ruta(raiz,CARPETA);
    const std::string dir=Bolsa3D3::DirNuevo(raiz,"_STAGING_3D5_");
    std::set<std::string> especiales={"CargaCamiones.txt","IndicadorVisitaNodosPlanta.txt",
        "Rutas.txt","capacidades.txt","transportes-cabecera.txt","SalidaDetalle.txt",
        "SalidaDetalle2.txt","SalidaDetalle3.txt"};
    for(const auto& n:archivos)if(!especiales.count(n))Bolsa3C1::Copiar(Ruta(raiz,n),Ruta(dir,n));
    FormatoSimple(raiz,dir,"Rutas.txt",3,bolsas,{{2,"26P"},{9,"BOLSA"}},true);
    FormatoSimple(raiz,dir,"capacidades.txt",0,bolsas,{{1,"26P"},{2,"BOLSA"}});
    FormatoSimple(raiz,dir,"transportes-cabecera.txt",0,bolsas,{{1,"26P"},{3,"BOLSA"}});
    FormatoSimple(raiz,dir,"SalidaDetalle.txt",0,bolsas,{{1,"BOLSA"}});
    FormatoSimple(raiz,dir,"SalidaDetalle3.txt",0,bolsas,{{1,"BOLSA"}});
    Detalle2(raiz,dir,bolsas);
    Carga(raiz,dir,bolsas,familias,nodos,datos);
    Visitas(raiz,dir,bolsas);
    Infactibilidades(raiz,dir,bolsas);
    OrdenarCabecera(dir,(size_t)f.finales);
    OrdenarDetalle3ComoDetalle2(dir);
    for(const auto& n:archivos)(void)Bolsa3D3::Huella(Ruta(dir,n));
    (void)Bolsa3D3::Huella(Ruta(dir,"InfactibilidadesCamionesBolsa.txt"));
    Bolsa3D3::VerificarVentaVsDetalle3(dir);
    VerificarVentaSuperVsDetalle3(dir);
    // Toda la flota fisica y cada celda del detalle siguen conciliadas.
    if(Leer(dir,"transportes-cabecera.txt").size()!=size_t(f.finales+1))
        throw std::runtime_error("3D5: cabecera sin flota completa");
    if(Leer(dir,"CargaCamiones.txt").size()!=size_t(f.finales+1))
        throw std::runtime_error("3D5: carga sin flota completa");
    if(Leer(dir,"IndicadorVisitaNodosPlanta.txt").size()!=size_t(f.finales+1))
        throw std::runtime_error("3D5: visitas sin flota completa");
    // Al pasar todos los controles, promocionar los 28 archivos ya
    // comprobados en SALIDA_FINAL. Un marcador de sesion impide confundir
    // archivos parciales con una publicacion completa.
    std::vector<std::string> publicar=archivos;
    publicar.push_back("InfactibilidadesCamionesBolsa.txt");
    for(const auto& n:publicar) {
        if(!std::filesystem::is_regular_file(std::filesystem::path(Ruta(dir,n))))
            throw std::runtime_error("3D5: falta archivo validado "+n);
    }
    for(const auto& n:publicar) {
        const auto canonico=std::filesystem::path(Ruta(raiz,n));
        std::error_code ec;
        if(std::filesystem::exists(canonico,ec)) {
            if(!std::filesystem::remove(canonico,ec) || ec)
                throw std::runtime_error("3D5: no se puede reemplazar archivo canonico "+n);
        }
        std::filesystem::rename(std::filesystem::path(Ruta(dir,n)),canonico,ec);
        if(ec)throw std::runtime_error("3D5: no se pudo promocionar "+n+": "+ec.message());
    }
    std::cout<<"[BOLSA 3D5] 28 salidas validadas en SALIDA_FINAL; "
             <<"conciliacion de ventas, detalle y flota efectiva.\n";

}
} // namespace Bolsa3D5
#endif
