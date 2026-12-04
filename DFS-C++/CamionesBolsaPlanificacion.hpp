// AGROSUPER 3D.5g - consolidacion estructural de headers (sin cambios en la heuristica).
// Cada seccion conserva sus namespaces, rutinas y guardas de inclusion originales.
// No reordenar secciones: respetan el orden de dependencias de DFS.cpp.
#pragma once


// ========================================================================
// SECCION: CamionesBolsaEntradaV1.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_CAMIONES_BOLSA_ENTRADA_V1_HPP
#define AGROSUPER_CAMIONES_BOLSA_ENTRADA_V1_HPP

// Etapa 1: lectura y diagnostico de los camiones bolsa, sin modificar
// los camiones, pallets, flujos ni indicadores de la heuristica V5.5d2.
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include "importPython.h"

#include "AuditoriaSinArchivos.hpp"

namespace BolsaEntradaV1 {

// Parametros futuros. Estas capacidades son REFERENCIALES: la etapa de
// reemplazo podra sobrepasarlas y debera registrar un warning.
static const int CAP_PALLETS_BOLSA_REFERENCIAL = 26;
static const double CAP_KILOS_BOLSA_REFERENCIAL = 25000.0;
// Solo si "Se piden N" es mayor que uno: asignar congelado en pares
// antes de distribuir fresco. False conserva el orden de recogidas.
static const bool MULTIBOLSA_CONGELADO_PRIMERO = true;
// El nuevo exportCPP identifica las rutas FUENTE (una linea por ruta), pero
// no declara el numero de bolsas por destino. Por defecto, una por destino.
// Mantener la posibilidad ya implementada de repartir entre varias bolsas.
static const int BOLSAS_POR_DESTINO_EXPORT = 1;

struct RutaFuente {
    std::string destino, tipo, tipoCamion;
    std::vector<std::string> nodos;
    int cantidad;
};
struct Solicitud {
    std::string destino;
    double bolsasSolicitadas;
    std::vector<RutaFuente> rutas;
};
struct Resultado {
    bool archivoPresente;
    int solicitudes, rutas, warningsCajas, warningsPallets, warningsBase;
    Resultado() : archivoPresente(false), solicitudes(0), rutas(0),
        warningsCajas(0), warningsPallets(0), warningsBase(0) {}
};

static std::string Recortar(const std::string& texto) {
    const size_t a=texto.find_first_not_of(" \t\r\n");
    if(a==std::string::npos) return "";
    const size_t b=texto.find_last_not_of(" \t\r\n");
    return texto.substr(a,b-a+1);
}
static std::vector<std::string> Separar(const std::string& s, char sep) {
    std::vector<std::string> v;
    std::stringstream ss(s);
    std::string p;
    while(std::getline(ss,p,sep)) v.push_back(Recortar(p));
    return v;
}
static std::string NodoCanonico(std::string s) {
    s=Recortar(s);
    s.erase(std::remove(s.begin(),s.end(),'.'),s.end());
    return s;
}
static std::string RutaTexto(const std::vector<std::string>& v) {
    std::string s;
    for(size_t i=0;i<v.size();++i) {if(i) s+=" -> ";s+=v[i];}
    return s;
}
static std::string Clave(const std::string& nombre,
                         const std::vector<std::string>& indices) {
    std::string key=nombre+"[";
    for(size_t i=0;i<indices.size();++i) {if(i) key+=',';key+=NodoCanonico(indices[i]);}
    return key+"]";
}
static double Numero(const std::string& valor, const std::string& contexto) {
    size_t n=0;
    double d=0;
    try {d=std::stod(Recortar(valor),&n);} catch(...) {
        throw std::runtime_error("BOLSA ENTRADA: numero invalido en "+contexto+": "+valor);
    }
    if(n!=Recortar(valor).size() || !std::isfinite(d))
        throw std::runtime_error("BOLSA ENTRADA: numero invalido en "+contexto+": "+valor);
    return d;
}
static std::vector<Solicitud> LeerPlan(const std::string& archivo) {
    std::ifstream f(archivo.c_str());
    if(!f) throw std::runtime_error("BOLSA ENTRADA: no se pudo abrir "+archivo);
    std::vector<Solicitud> solicitudes;
    Solicitud actual;
    bool enGrupo=false;
    std::string linea;
    size_t nro=0;
    std::set<std::string> destinos;
    while(std::getline(f,linea)) {
        ++nro;linea=Recortar(linea);
        if(linea.empty() || linea.find("respCamionBolsa:")==0) continue;
        if(linea.find("Se piden ")==0) {
            if(enGrupo) throw std::runtime_error("BOLSA ENTRADA: grupo anterior sin cierre");
            const size_t a=linea.find(" en "), b=linea.find(" se tienen:");
            if(a==std::string::npos || b==std::string::npos || b<=a+4)
                throw std::runtime_error("BOLSA ENTRADA: cabecera no reconocida, linea "+std::to_string(nro));
            actual=Solicitud();
            actual.bolsasSolicitadas=Numero(linea.substr(9,a-9),"bolsas solicitadas");
            actual.destino=NodoCanonico(linea.substr(a+4,b-a-4));
            if(actual.bolsasSolicitadas<=0 ||
               std::floor(actual.bolsasSolicitadas)!=actual.bolsasSolicitadas ||
               actual.destino.empty() ||
               !destinos.insert(actual.destino).second)
                throw std::runtime_error("BOLSA ENTRADA: solicitud duplicada o invalida en linea "+std::to_string(nro));
            enGrupo=true;
        } else if(linea.find("Llevando en total")==0) {
            if(!enGrupo || actual.rutas.empty())
                throw std::runtime_error("BOLSA ENTRADA: grupo sin rutas, linea "+std::to_string(nro));
            solicitudes.push_back(actual);enGrupo=false;
        } else if(enGrupo) {
            const std::vector<std::string> partes=Separar(linea,',');
            if(partes.size()!=4 && partes.size()!=5)
                throw std::runtime_error("BOLSA ENTRADA: ruta no reconocida, linea "+std::to_string(nro));
            RutaFuente ruta;
            ruta.destino=actual.destino;
            ruta.tipo=(partes.size()==4?"y":"y2");
            ruta.tipoCamion=partes[partes.size()-2];
            const double n=Numero(partes.back(),"cantidad de camiones en ruta");
            if(n<1 || std::floor(n)!=n)
                throw std::runtime_error("BOLSA ENTRADA: cantidad de ruta invalida, linea "+std::to_string(nro));
            ruta.cantidad=(int)n;
            for(size_t k=0;k<partes.size()-2;++k) ruta.nodos.push_back(NodoCanonico(partes[k]));
            if(ruta.nodos.back()!=ruta.destino || ruta.nodos.front().empty())
                throw std::runtime_error("BOLSA ENTRADA: destino de ruta incompatible, linea "+std::to_string(nro));
            for(size_t k=0;k<actual.rutas.size();++k)
                if(actual.rutas[k].nodos==ruta.nodos)
                    throw std::runtime_error("BOLSA ENTRADA: ruta duplicada, linea "+std::to_string(nro));
            actual.rutas.push_back(ruta);
        } else {
            throw std::runtime_error("BOLSA ENTRADA: texto no reconocido, linea "+std::to_string(nro));
        }
    }
    if(enGrupo) throw std::runtime_error("BOLSA ENTRADA: ultimo grupo sin cierre");
    if(solicitudes.empty())
        throw std::runtime_error("BOLSA ENTRADA: no se reconocio ninguna solicitud en "+archivo);
    return solicitudes;
}

// Nuevo formato de entrada, incluido al final (o en cualquier posicion) de
// exportCPP.txt. Cada linea describe un camion FUENTE y su ruta y/y2:
// respCamionBolsa:DESTINO;PLANTA;[PLANTA2;]DESTINO;TIPO_CAMION;CANTIDAD
// El ultimo numero es la cantidad de camiones de esa ruta, NO el numero de
// camiones bolsa que reemplazan al grupo. Se agrupa por DESTINO.
static std::vector<Solicitud> LeerPlanExport(const ImportPython& datos) {
    std::vector<Solicitud> solicitudes;
    std::map<std::string,size_t> indiceDestino;
    std::set<std::string> rutasUsadas;
    size_t nro=0;
    for(const std::string& lineaOriginal:datos.lineas()) {
        ++nro;const std::string linea=Recortar(lineaOriginal);
        if(linea.compare(0,16,"respCamionBolsa:")!=0)continue;
        const std::vector<std::string> campos=Separar(linea.substr(16),';');
        if(campos.size()!=5 && campos.size()!=6)
            throw std::runtime_error("BOLSA ENTRADA: respCamionBolsa incompleto en linea "+std::to_string(nro));
        RutaFuente ruta;
        ruta.destino=NodoCanonico(campos[0]);
        ruta.tipoCamion=Recortar(campos[campos.size()-2]);
        const double cantidad=Numero(campos.back(),"respCamionBolsa linea "+std::to_string(nro));
        if(cantidad<1 || cantidad>100000 || std::floor(cantidad)!=cantidad ||
           ruta.destino.empty() || ruta.tipoCamion.empty())
            throw std::runtime_error("BOLSA ENTRADA: destino/tipo/cantidad invalida en linea "+std::to_string(nro));
        ruta.cantidad=(int)cantidad;
        for(size_t k=1;k+2<campos.size();++k)
            ruta.nodos.push_back(NodoCanonico(campos[k]));
        // No inventar alias: PlP32 y PlP032 son cadenas diferentes. Si el
        // exportador omite ceros, exigir que se corrija explicitamente.
        for(size_t k=0;k+1<ruta.nodos.size();++k)
            if(ruta.nodos[k].compare(0,3,"PlP")==0 && ruta.nodos[k].size()<6)
                throw std::runtime_error("BOLSA ENTRADA: codigo de planta abreviado '"+
                    ruta.nodos[k]+"' en exportCPP, linea "+std::to_string(nro)+
                    "; corregir origen antes de reemplazar camiones");
        ruta.tipo=(ruta.nodos.size()==2?"y":"y2");
        if(ruta.nodos.size()<2 || ruta.nodos.size()>3 ||
           ruta.nodos.front().empty() || ruta.nodos.back()!=ruta.destino)
            throw std::runtime_error("BOLSA ENTRADA: nodos de ruta invalidos en linea "+std::to_string(nro));
        if(ruta.nodos.size()==3 && ruta.nodos[0]==ruta.nodos[1])
            throw std::runtime_error("BOLSA ENTRADA: planta repetida en linea "+std::to_string(nro));
        const std::string clave=ruta.tipo+"|"+RutaTexto(ruta.nodos);
        if(!rutasUsadas.insert(clave).second)
            throw std::runtime_error("BOLSA ENTRADA: ruta duplicada en exportCPP: "+clave);
        std::map<std::string,size_t>::const_iterator it=indiceDestino.find(ruta.destino);
        if(it==indiceDestino.end()) {
            Solicitud solicitud;
            solicitud.destino=ruta.destino;
            solicitud.bolsasSolicitadas=BOLSAS_POR_DESTINO_EXPORT;
            solicitudes.push_back(solicitud);
            indiceDestino[ruta.destino]=solicitudes.size()-1;
            it=indiceDestino.find(ruta.destino);
        }
        solicitudes[it->second].rutas.push_back(ruta);
    }
    return solicitudes; // vector vacio: instancia sin camiones bolsa
}

struct Variable {
    std::string nombre, indice, linea;
    std::vector<std::string> tokens, nodos;
    double valor;
};
static bool ParsearVariable(const std::string& linea, Variable& v) {
    const size_t a=linea.find('"'), b=linea.find("\"",a==std::string::npos?0:a+1);
    if(a==std::string::npos || b==std::string::npos) return false;
    const std::string etiqueta=linea.substr(a+1,b-a-1);
    const size_t p=etiqueta.find('['),q=etiqueta.rfind(']');
    if(p==std::string::npos || q==std::string::npos || q<=p) return false;
    v.nombre=etiqueta.substr(0,p);v.indice=etiqueta.substr(p+1,q-p-1);
    v.tokens=Separar(v.indice,',');v.linea=linea;
    v.valor=Numero(linea.substr(b+1).substr(linea.substr(b+1).find(',')+1),etiqueta);
    v.nodos.clear();
    const bool cajas=(v.nombre=="qx" || v.nombre=="qx2" || v.nombre=="qxr" || v.nombre=="qxs");
    const bool pallets=(v.nombre=="qz" || v.nombre=="qz2" || v.nombre=="qzr" || v.nombre=="qzs" ||
                        v.nombre=="z" || v.nombre=="z2" || v.nombre=="zr" || v.nombre=="zs");
    if(cajas && v.tokens.size()>=4)
        for(size_t k=2;k<v.tokens.size();++k) v.nodos.push_back(NodoCanonico(v.tokens[k]));
    else if(pallets && v.tokens.size()>=3)
        for(size_t k=0;k+1<v.tokens.size();++k) v.nodos.push_back(NodoCanonico(v.tokens[k]));
    return true;
}
static std::string BasePallet(const std::string& nombre) {
    if(nombre=="qz") return "z";
    if(nombre=="qz2") return "z2";
    if(nombre=="qzr") return "zr";
    if(nombre=="qzs") return "zs";
    return "";
}
static std::string BaseCajas(const std::string& nombre) {
    if(nombre=="qx") return "x";
    if(nombre=="qx2") return "x2";
    if(nombre=="qxr") return "xr";
    if(nombre=="qxs") return "xs";
    return "";
}

static Resultado Ejecutar(const std::string& carpeta,
                          const std::string& csvCuad,
                          const std::string& csvOriginal,
                          const std::vector<Solicitud>& solicitudes,
                          bool conCuadratura) {
    Resultado res;
    if(solicitudes.empty()) {
        std::cout<<"[BOLSA ETAPA 1] Sin registros respCamionBolsa en exportCPP; "
                 <<"continua asignacion V5.5d2 sin plan bolsa.\n";
        return res;
    }
    res.archivoPresente=true;
    std::map<std::string,RutaFuente> rutas;
    Agrosuper::AuditoriaSinArchivos plan;
    if(!plan) throw std::runtime_error("BOLSA ENTRADA: no se pudo crear AUDIT_RUTAS_CAMIONES_BOLSA_ETAPA1.csv");
    plan<<"Destino;BolsasSolicitadas;TipoRuta;Ruta;TipoCamion;CantidadCamionesRuta\n";
    for(size_t i=0;i<solicitudes.size();++i) {
        ++res.solicitudes;
        for(size_t j=0;j<solicitudes[i].rutas.size();++j) {
            const RutaFuente& r=solicitudes[i].rutas[j];
            ++res.rutas;
            const std::string key=RutaTexto(r.nodos);
            if(!rutas.insert(std::make_pair(key,r)).second)
                throw std::runtime_error("BOLSA ENTRADA: ruta repetida entre solicitudes: "+key);
            plan<<r.destino<<';'<<solicitudes[i].bolsasSolicitadas<<';'<<r.tipo<<';'
                <<key<<';'<<r.tipoCamion<<';'<<r.cantidad<<'\n';
        }
    }
    std::map<std::string,double> originales;
    std::ifstream fBase(csvOriginal.c_str());
    if(!fBase) throw std::runtime_error("BOLSA ENTRADA: no se pudo abrir flujo original "+csvOriginal);
    std::string linea;
    while(std::getline(fBase,linea)) {
        Variable v;
        if(!ParsearVariable(linea,v)) continue;
        if(v.nombre=="z" || v.nombre=="z2" || v.nombre=="zr" || v.nombre=="zs" ||
           v.nombre=="x" || v.nombre=="x2" || v.nombre=="xr" || v.nombre=="xs")
            originales[Clave(v.nombre,v.tokens)]=v.valor;
    }

    if (conCuadratura) {
        std::ifstream fCuad(csvCuad.c_str());
        if (!fCuad) throw std::runtime_error("BOLSA ENTRADA: no se pudo abrir flujo de cuadratura " + csvCuad);
        Agrosuper::AuditoriaSinArchivos warn;
        if (!warn) throw std::runtime_error("BOLSA ENTRADA: no se pudo crear WARNING_CUADRATURA_CAMIONES_BOLSA.csv");
        warn << "Destino;TipoRuta;Ruta;Advertencia;VariableCuadratura;Indices;ValorCuadratura;VariableBase;ValorBase;Diferencia\n";
        warn << std::setprecision(12);
        while (std::getline(fCuad, linea)) {
            Variable v;
            if (!ParsearVariable(linea, v) || v.nodos.empty()) continue;
            const std::map<std::string, RutaFuente>::const_iterator it = rutas.find(RutaTexto(v.nodos));
            if (it == rutas.end()) continue; // Otras rutas no son camiones bolsa.
            const std::string base = BasePallet(v.nombre);
            if (base.empty()) {
                const std::string baseCajas = BaseCajas(v.nombre);
                if (baseCajas.empty()) continue;
                if (v.valor <= 1e-9) continue;
                // qx es carga de cuadratura, incluso cuando x original es positivo.
                ++res.warningsCajas;
                const std::map<std::string, double>::const_iterator o =
                    originales.find(Clave(baseCajas, v.tokens));
                warn << it->second.destino << ';' << it->second.tipo << ';' << it->first
                    << ";CAJAS_CUADRATURA;" << v.nombre << ';' << v.indice << ';'
                    << v.valor << ';' << baseCajas << ';';
                if (o == originales.end()) warn << "NA";
                else warn << o->second;
                warn << ';' << v.valor << '\n';
            }
            else {
                const std::string key = Clave(base, v.tokens);
                const std::map<std::string, double>::const_iterator o = originales.find(key);
                if (o == originales.end() && v.valor > 1e-9) {
                    // Nunca asumir que no encontrar z implica z=0.
                    ++res.warningsBase;
                    warn << it->second.destino << ';' << it->second.tipo << ';' << it->first
                        << ";BASE_NO_ENCONTRADA;" << v.nombre << ';' << v.indice << ';'
                        << v.valor << ';' << base << ";NA;NA\n";
                }
                else if (o != originales.end() && v.valor > o->second + 1e-9) {
                    ++res.warningsPallets;
                    warn << it->second.destino << ';' << it->second.tipo << ';' << it->first
                        << ";PALLETS_ADICIONALES_CUADRATURA;" << v.nombre << ';' << v.indice << ';'
                        << v.valor << ';' << base << ';' << o->second << ';'
                        << (v.valor - o->second) << '\n';
                }
            }
        }
    }
    std::cout<<"[BOLSA ETAPA 1] solicitudes="<<res.solicitudes
             <<" rutas="<<res.rutas<<" warnings_cajas="<<res.warningsCajas
             <<" warnings_pallets_adicionales="<<res.warningsPallets
             <<" referencias_base_ausentes="<<res.warningsBase<<".\n";
    if(res.warningsCajas || res.warningsPallets || res.warningsBase)
        std::cout<<"[BOLSA WARNING] Hay cuadratura o referencias faltantes en rutas a reemplazar. "
                 <<"Revisar WARNING_CUADRATURA_CAMIONES_BOLSA.csv.\n";
    std::cout<<"[BOLSA ETAPA 1] Diagnostico solamente: NO se alteraron camiones ni cargas.\n";
    return res;
}
} // namespace BolsaEntradaV1
#endif

// ========================================================================
// SECCION: AuditPlanCamionesBolsaV2.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_AUDIT_PLAN_CAMIONES_BOLSA_V2_HPP
#define AGROSUPER_AUDIT_PLAN_CAMIONES_BOLSA_V2_HPP

// ETAPA 2: inventario observacional de los camiones por reemplazar.
// No modifica ninguna instancia de Edge, Camion, Pallet ni Bunch_cajas.
// Se incluye despues de CargaDatos.h y CamionesBolsaEntradaV1.hpp.
#include <map>
#include <set>
#include <sstream>
#include <vector>
#include <fstream>
#include <iomanip>
#include <cmath>

#include "AuditoriaSinArchivos.hpp"

namespace BolsaPlanV2 {

struct Referencia {
    Camion* primero;
    Camion* segundo;
    int arcoPrimero, arcoSegundo;
    std::string tipo, ruta;
    Referencia(Camion* c, Camion* s, int a, int b,
               const std::string& t, const std::string& r)
       : primero(c), segundo(s), arcoPrimero(a), arcoSegundo(b), tipo(t), ruta(r) {}
};

struct Resumen {
    bool activo;
    int rutas, identificadas, errores, palletsInventariados, palletsModificados;
    Resumen() : activo(false), rutas(0), identificadas(0), errores(0),
                palletsInventariados(0), palletsModificados(0) {}
};

struct DatosPallet {
    Pallet* original;
    double cajasOriginales, cajasCuadratura, kilosDesdeBunches;
    DatosPallet() : original(NULL), cajasOriginales(0),
                    cajasCuadratura(0), kilosDesdeBunches(0) {}
};

static DatosPallet ResumirPallet(Pallet& p, std::vector<Producto>& prod) {
    DatosPallet r;
    r.original=&p;
    for(size_t i=0;i<p.BC.size();++i) {
        Bunch_cajas& b=p.BC[i];
        if(b.getCUAD()) r.cajasCuadratura += b.getCajas();
        else r.cajasOriginales += b.getCajas();
        r.kilosDesdeBunches += b.Peso_bunch(prod);
    }
    return r;
}

static void CatalogarPallets(Camion& camion, std::map<int,DatosPallet>& salida,
                            std::vector<Producto>& prod, int& duplicados,
                            int& pesoInconsistente, int& dummies,
                            int& dummiesInvalidos) {
    for(size_t i=0;i<camion.carga.size();++i) {
        Pallet& p=camion.carga[i];
        // -100 es una posicion dummy deliberada y puede aparecer varias
        // veces en el mismo camion. No es un pallet fisico transportado.
        if(p.getid_pallet()==-100) {
            ++dummies;
            if(!p.BC.empty() || std::fabs(p.peso)>1e-8 ||
               std::fabs(p.ocupacion)>1e-8)
                ++dummiesInvalidos;
            continue;
        }
        const DatosPallet registro=ResumirPallet(p,prod);
        if(!salida.insert(std::make_pair(p.getid_pallet(),registro)).second)
            ++duplicados;
        const double tolerancia=1e-6*std::max(1.0,std::fabs(p.peso));
        if(std::fabs(p.peso-registro.kilosDesdeBunches)>tolerancia)
            ++pesoInconsistente;
    }
}

static std::map<std::string,std::vector<Referencia> > Indexar(
      std::vector<Edge>& edges, std::vector<Node>& nodes) {
    std::map<std::string,std::vector<Referencia> > indice;
    for(size_t e=0;e<edges.size();++e) {
        const int origen=nodes[edges[e].v()].get_type();
        const int destino=nodes[edges[e].w()].get_type();
        const std::string nodoOrigen=BolsaEntradaV1::NodoCanonico(nodes[edges[e].v()].get_cod());
        const std::string nodoDestino=BolsaEntradaV1::NodoCanonico(nodes[edges[e].w()].get_cod());
        if(origen==1 && destino==2) {
            const std::string ruta=nodoOrigen+" -> "+nodoDestino;
            for(size_t c=0;c<edges[e].CamionesD.size();++c) {
                Camion& camion=edges[e].CamionesD[c];
                indice["y|"+ruta].push_back(Referencia(&camion,NULL,(int)e,-1,"y",ruta));
            }
        }
        if(origen==1 && destino==1) {
            for(size_t g=0;g<edges[e].Camiones2.size();++g)
                for(size_t c=0;c<edges[e].Camiones2[g].size();++c) {
                    Camion& camion=edges[e].Camiones2[g][c];
                    const int segundo=camion.get_nxt();
                    if(segundo<0 || segundo>=(int)edges.size()) continue;
                    const std::string nodoFinal=BolsaEntradaV1::NodoCanonico(
                        nodes[edges[segundo].w()].get_cod());
                    const std::string ruta=nodoOrigen+" -> "+nodoDestino+" -> "+nodoFinal;
                    Camion* copiaSegundo=NULL;
                    for(size_t g2=0;g2<edges[segundo].Camiones2.size();++g2)
                        for(size_t c2=0;c2<edges[segundo].Camiones2[g2].size();++c2) {
                            Camion& candidato=edges[segundo].Camiones2[g2][c2];
                            if(candidato.get_idc()==camion.get_idc()) {
                                if(copiaSegundo==NULL) copiaSegundo=&candidato;
                                else copiaSegundo=NULL; // doble copia: se detectara al validar
                            }
                        }
                    indice["y2|"+ruta].push_back(
                        Referencia(&camion,copiaSegundo,(int)e,segundo,"y2",ruta));
                }
        }
    }
    return indice;
}

static std::string Estado(const std::vector<std::string>& motivos) {
    if(motivos.empty()) return "OK";
    std::string s="REVISAR:";
    for(size_t i=0;i<motivos.size();++i) {if(i) s+='|';s+=motivos[i];}
    return s;
}

static Resumen Auditar(const std::string& carpeta, std::vector<Edge>& edges,
                      std::vector<Node>& nodes, std::vector<Producto>& prod,
                      const std::vector<BolsaEntradaV1::Solicitud>& solicitudes) {
    Resumen res;
    if(solicitudes.empty())return res;
    res.activo=true;
    const std::map<std::string,std::vector<Referencia> > indice=Indexar(edges,nodes);
    Agrosuper::AuditoriaSinArchivos plan;
    Agrosuper::AuditoriaSinArchivos pallet;
    if(!plan || !pallet)
        throw std::runtime_error("BOLSA ETAPA 2: no se pudieron crear archivos de auditoria");
    plan<<"Destino;TipoRuta;Ruta;TipoCamionEsperado;Coincidencias;IdCamion;TipoCamionReal;"
          "Arco1;Arco2;PalletsTramo1;PalletsTramo2;PalletsFisicosUnicos;"
          "DummiesVaciosTramo1;DummiesVaciosTramo2;"
          "PalletsNuevosEnPlanta2;PalletsNoContinuan;PalletsConCambioContenido;"
          "CajasTramo1;CajasTramo2;CajasOriginalesFinal;CajasCuadraturaFinal;"
          "KilosTramo1;KilosTramo2;PalletsMixtosOriginalCuadratura;Estado\n";
    pallet<<"Destino;TipoRuta;Ruta;IdCamion;IdPallet;PlantaCargaPallet;"
            "EnTramo1;EnTramo2;CajasTramo1;CajasTramo2;"
            "CajasOriginalesFinal;CajasCuadraturaFinal;KilosTramo1;KilosTramo2;"
            "Familia;DestinoFinalAnticipado;EstadoDestino;EstadoPallet\n";
    plan<<std::setprecision(12);pallet<<std::setprecision(12);
    std::set<int> idsUsados;

    for(size_t s=0;s<solicitudes.size();++s)
        for(size_t rr=0;rr<solicitudes[s].rutas.size();++rr) {
            const BolsaEntradaV1::RutaFuente& ruta=solicitudes[s].rutas[rr];
            ++res.rutas;
            const std::string rutaTexto=BolsaEntradaV1::RutaTexto(ruta.nodos);
            const std::string clave=ruta.tipo+"|"+rutaTexto;
            const std::map<std::string,std::vector<Referencia> >::const_iterator it=indice.find(clave);
            const size_t encontrados=(it==indice.end()?0:it->second.size());
            std::vector<std::string> motivos;
            if(encontrados!=(size_t)ruta.cantidad)
                motivos.push_back("NUMERO_CAMIONES_DISTINTO");
            if(encontrados==0) motivos.push_back("SIN_COINCIDENCIA");
            // Si la variable y/y2 indica 2, identificar y auditar AMBOS
            // camiones fuente de esa ruta. Nunca elegir solo el primero.
            if(encontrados!=(size_t)ruta.cantidad || encontrados==0) {
                ++res.errores;
                plan<<ruta.destino<<';'<<ruta.tipo<<';'<<rutaTexto<<';'
                    <<ruta.tipoCamion<<';'<<encontrados<<";;;-1;-1;"
                    <<"0;0;0;0;0;0;0;0;0;0;0;0;0;0;0;"<<Estado(motivos)<<'\n';
                continue;
            }

            for(size_t rrFuente=0;rrFuente<it->second.size();++rrFuente) {
            const Referencia& ref=it->second[rrFuente];
            std::vector<std::string> motivos;
            Camion& c1=*ref.primero;
            Camion* c2=(ruta.tipo=="y"?ref.primero:ref.segundo);
            const int id=c1.get_idc();
            ++res.identificadas;
            if(!idsUsados.insert(id).second) motivos.push_back("ID_FISICO_REUTILIZADO");
            if(c1.get_stype()!=ruta.tipoCamion) motivos.push_back("TIPO_CAMION_DISTINTO");
            if(c1.ClasifCamion!="primario") motivos.push_back("CLASIFICACION_NO_PRIMARIO");
            if(c2==NULL) motivos.push_back("FALTA_SEGUNDO_TRAMO");
            if(ruta.tipo=="y2" && c2!=NULL && c2->get_stype()!=c1.get_stype())
                motivos.push_back("TIPO_DIFIERE_ENTRE_TRAMOS");

            std::map<int,DatosPallet> p1,p2;
            int duplicados=0, pesoInconsistente=0;
            int dummy1=0,dummy2=0,dummiesInvalidos=0;
            CatalogarPallets(c1,p1,prod,duplicados,pesoInconsistente,dummy1,dummiesInvalidos);
            if(c2!=NULL) {
                if(c2==&c1) {p2=p1;dummy2=dummy1;}
                else CatalogarPallets(*c2,p2,prod,duplicados,pesoInconsistente,dummy2,dummiesInvalidos);
            }
            if(duplicados) motivos.push_back("ID_PALLET_DUPLICADO_EN_TRAMO");
            if(dummiesInvalidos) motivos.push_back("DUMMY_MENOS100_NO_VACIO");
            if(pesoInconsistente) motivos.push_back("PESO_PALLET_INCONSISTENTE");
            std::set<int> todos;
            for(std::map<int,DatosPallet>::iterator x=p1.begin();x!=p1.end();++x) todos.insert(x->first);
            for(std::map<int,DatosPallet>::iterator x=p2.begin();x!=p2.end();++x) todos.insert(x->first);

            double cajas1=0,cajas2=0,orig2=0,cuad2,kilos1=0,kilos2=0;
            cuad2=0;
            int nuevos=0,noContinuan=0,modificados=0,mixtos=0;
            for(std::set<int>::const_iterator pit=todos.begin();pit!=todos.end();++pit) {
                std::map<int,DatosPallet>::iterator a=p1.find(*pit),b=p2.find(*pit);
                const bool tiene1=a!=p1.end(), tiene2=b!=p2.end();
                const DatosPallet* d1=tiene1?&a->second:NULL;
                const DatosPallet* d2=tiene2?&b->second:NULL;
                const double cj1=tiene1?(d1->cajasOriginales+d1->cajasCuadratura):0;
                const double cj2=tiene2?(d2->cajasOriginales+d2->cajasCuadratura):0;
                const double kg1=tiene1?d1->kilosDesdeBunches:0;
                const double kg2=tiene2?d2->kilosDesdeBunches:0;
                cajas1+=cj1;cajas2+=cj2;kilos1+=kg1;kilos2+=kg2;
                if(tiene2) {
                    orig2+=d2->cajasOriginales;cuad2+=d2->cajasCuadratura;
                    if(d2->cajasOriginales>1e-9 && d2->cajasCuadratura>1e-9) ++mixtos;
                }
                if(!tiene1 && tiene2) ++nuevos;
                if(tiene1 && !tiene2) ++noContinuan;
                std::string estado="SIN_CAMBIO";
                if(!tiene1) estado="NUEVO_EN_PLANTA2";
                else if(!tiene2) estado="NO_CONTINUA_A_DESTINO";
                else if(std::fabs(cj1-cj2)>1e-7 || std::fabs(kg1-kg2)>1e-5) {
                    estado="CONTENIDO_MODIFICADO_EN_PLANTA2";
                    ++modificados;
                }
                if(tiene1 && tiene2 && d1->original->familia!=d2->original->familia) {
                    motivos.push_back("FAMILIA_PALLET_CAMBIO");estado+="|FAMILIA_CAMBIO";
                }
                Pallet* final=tiene2?d2->original:d1->original;
                const std::string cargaEn=(tiene1?ruta.nodos.front():
                                                (ruta.nodos.size()>2?ruta.nodos[1]:ruta.nodos.front()));
                pallet<<ruta.destino<<';'<<ruta.tipo<<';'<<rutaTexto<<';'<<id<<';'
                      <<*pit<<';'<<cargaEn<<';'<<(tiene1?1:0)<<';'<<(tiene2?1:0)<<';'
                      <<cj1<<';'<<cj2<<';'
                      <<(tiene2?d2->cajasOriginales:0)<<';'
                      <<(tiene2?d2->cajasCuadratura:0)<<';'
                      <<kg1<<';'<<kg2<<';'<<final->familia<<';'
                      <<final->getDestinoAnticipado()<<';'
                      <<final->getEstadoDestinoAnticipado()<<';'<<estado<<'\n';
                ++res.palletsInventariados;
            }
            res.palletsModificados+=modificados;
            if(noContinuan) motivos.push_back("PALLETS_DESAPARECEN_EN_SEGUNDO_TRAMO");
            if((int)p1.size()+dummy1!=c1.nPallets()) motivos.push_back("CONTEO_TRAMO1_INCONSISTENTE");
            if(c2!=NULL && (int)p2.size()+dummy2!=c2->nPallets())
                motivos.push_back("CONTEO_TRAMO2_INCONSISTENTE");
            if(!motivos.empty()) ++res.errores;
            plan<<ruta.destino<<';'<<ruta.tipo<<';'<<rutaTexto<<';'<<ruta.tipoCamion<<';'
                <<encontrados<<';'<<id<<';'<<c1.get_stype()<<';'
                <<ref.arcoPrimero<<';'<<ref.arcoSegundo<<';'
                <<p1.size()<<';'<<p2.size()<<';'<<todos.size()<<';'
                <<dummy1<<';'<<dummy2<<';'
                <<nuevos<<';'<<noContinuan<<';'<<modificados<<';'
                <<cajas1<<';'<<cajas2<<';'<<orig2<<';'<<cuad2<<';'
                <<kilos1<<';'<<kilos2<<';'<<mixtos<<';'<<Estado(motivos)<<'\n';
            }
        }
    std::cout<<"[BOLSA ETAPA 2] rutas="<<res.rutas<<" camiones_identificados="<<res.identificadas
             <<" pallets_fisicos_inventariados="<<res.palletsInventariados
             <<" pallets_con_cambio_en_planta2="<<res.palletsModificados
             <<" rutas_para_revisar="<<res.errores<<".\n";
    if(res.errores)
        std::cout<<"[BOLSA ETAPA 2 WARNING] Revisar AUDIT_PLAN_CAMIONES_BOLSA.csv antes de consolidar.\n";
    std::cout<<"[BOLSA ETAPA 2] Auditoria observacional. Sin cambios en la flota.\n";
    return res;
}
} // namespace BolsaPlanV2
#endif

// ========================================================================
// SECCION: CamionesBolsaSombraV3A.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_CAMIONES_BOLSA_SOMBRA_V3A_HPP
#define AGROSUPER_CAMIONES_BOLSA_SOMBRA_V3A_HPP

// ETAPA 3A: flota CamionesB en sombra, independiente de CamionesD/2/S.
// No borra ni altera los camiones, pallets, arcos, indicadores o exportaciones.
// Se incluye DESPUES de AuditPlanCamionesBolsaV2.hpp.
#include <map>
#include <set>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "AuditoriaSinArchivos.hpp"

namespace Bolsa3A {

struct Recogida {
    int idPallet, idCamionFuente;
    std::string planta, ruta, tipoRuta;
    bool presenteEnTramoInicial;
    double cajasOriginales, cajasCuadratura, kilos;
    Recogida() : idPallet(-1), idCamionFuente(-1),
       presenteEnTramoInicial(false), cajasOriginales(0),
       cajasCuadratura(0), kilos(0) {}
};

// Camion fisico multiorigen: no hereda de Camion, que representa UN arco.
// Los Pallet son COPIAS de las cargas finales de los camiones fuente y
// mantienen sus metadatos originales hasta el reemplazo efectivo (Etapa 3B).
struct CamionB {
    std::string tag, destino;
    std::vector<std::string> visitaPropuesta;
    std::vector<int> idsCamionesFuente;
    std::vector<Pallet> carga;
    std::vector<Recogida> recogidas;
    std::vector<std::string> errores;
    double cajasOriginales, cajasCuadratura, kilos;
    int palletsMixtos;
    CamionB() : cajasOriginales(0), cajasCuadratura(0),
        kilos(0), palletsMixtos(0) {}
};

struct Resultado {
    bool activo;
    int camiones, fuentes, pallets, errores, warnings;
    Resultado() : activo(false), camiones(0), fuentes(0),
        pallets(0), errores(0), warnings(0) {}
};

static void AnotarError(CamionB& bolsa, const std::string& error) {
    if(std::find(bolsa.errores.begin(),bolsa.errores.end(),error)==bolsa.errores.end())
        bolsa.errores.push_back(error);
}
static void AgregarVisita(CamionB& bolsa, const std::string& planta) {
    if(std::find(bolsa.visitaPropuesta.begin(),bolsa.visitaPropuesta.end(),planta)
       ==bolsa.visitaPropuesta.end()) bolsa.visitaPropuesta.push_back(planta);
}
static std::string Unir(const std::vector<std::string>& valores, const std::string& sep) {
    std::string resultado;
    for(size_t i=0;i<valores.size();++i) {
        if(i) resultado+=sep;
        resultado+=valores[i];
    }
    return resultado;
}
static std::string UnirIds(const std::vector<int>& ids) {
    std::ostringstream s;
    for(size_t i=0;i<ids.size();++i) {if(i)s<<',';s<<ids[i];}
    return s.str();
}
static bool PreferirRutaSolo(const BolsaEntradaV1::RutaFuente* a,
                            const BolsaEntradaV1::RutaFuente* b) {
    if(a->tipo=="y" && b->tipo!="y") return true;
    if(a->tipo!="y" && b->tipo=="y") return false;
    return false; // stable_sort conserva el orden de input en igual clase
}
static void EmitirWarning(std::ostream& f, Resultado& res,
                          const CamionB& bolsa, const std::string& codigo,
                          double observado, double referencia, double exceso,
                          const std::string& detalle, bool bloqueante) {
    // Detalles legibles pero seguros para el CSV delimitado por punto y coma.
    std::string textoSeguro=detalle;
    for(size_t i=0;i<textoSeguro.size();++i)
        if(textoSeguro[i]==';') textoSeguro[i]=',';
        else if(textoSeguro[i]=='\n' || textoSeguro[i]=='\r') textoSeguro[i]=' ';
    f<<bolsa.tag<<';'<<bolsa.destino<<';'<<codigo<<';'
     <<observado<<';'<<referencia<<';'<<exceso<<';'
     <<textoSeguro<<';'<<(bloqueante?"SI":"NO")<<'\n';
    ++res.warnings;
}

static Resultado Construir(const std::string& carpeta, std::vector<Edge>& edges,
                          std::vector<Node>& nodes, std::vector<Producto>& productos,
                          std::vector<CamionB>& CamionesB,
                          const std::vector<BolsaEntradaV1::Solicitud>& solicitudes) {
    Resultado res;
    if(solicitudes.empty())return res;
    res.activo=true;
    if(!CamionesB.empty())
        throw std::runtime_error("BOLSA 3A: CamionesB debe comenzar vacio");
    const std::map<std::string,std::vector<BolsaPlanV2::Referencia> > indice=
        BolsaPlanV2::Indexar(edges,nodes);

    Agrosuper::AuditoriaSinArchivos audit;
    Agrosuper::AuditoriaSinArchivos recogidas;
    Agrosuper::AuditoriaSinArchivos warnings;
    if(!audit || !recogidas || !warnings)
        throw std::runtime_error("BOLSA 3A: no se pudieron crear los archivos CSV");
    audit<<"TagBolsa;Destino;VisitaPlantasPropuesta;IdsCamionesFuente;"
           "CamionesFuente;PalletsFisicos;CajasOriginales;CajasCuadratura;"
           "PalletsMixtosOriginalCuadratura;PesoKg;ReferenciaPallets;"
           "ExcesoPallets;ReferenciaPesoKg;ExcesoPesoKg;Estado\n";
    recogidas<<"TagBolsa;Destino;IdCamionFuente;TipoRutaFuente;RutaFuente;"
               "PlantaRecogida;IdPallet;PresenteEnPrimerTramo;"
               "Familia;CajasOriginales;CajasCuadratura;PesoKg;"
               "EstadoDestinoAnticipado;DestinoAnticipado\n";
    warnings<<"TagBolsa;Destino;Codigo;ValorObservado;ValorReferencial;"
              "Exceso;Detalle;Bloqueante\n";
    audit<<std::setprecision(12);
    recogidas<<std::setprecision(12);
    warnings<<std::setprecision(12);
    std::set<int> idsCamionesGlobales;
    std::set<int> idsPalletGlobales;

    for(size_t s=0;s<solicitudes.size();++s) {
        const BolsaEntradaV1::Solicitud& solicitud=solicitudes[s];
        CamionB bolsa;
        bolsa.destino=solicitud.destino;
        bolsa.tag="BOLSA_"+solicitud.destino; // identificacion provisional, NO numeracion SAP
        // La Etapa 3A es un inventario AGREGADO por destino. La Etapa 3B.1
        // divide ese inventario en N camiones bolsa, si el input pide N>1.
        std::vector<const BolsaEntradaV1::RutaFuente*> rutas;
        for(size_t r=0;r<solicitud.rutas.size();++r)
            rutas.push_back(&solicitud.rutas[r]);
        std::stable_sort(rutas.begin(),rutas.end(),PreferirRutaSolo);
        std::set<int> idsPalletBolsa;

        for(size_t r=0;r<rutas.size();++r) {
            const BolsaEntradaV1::RutaFuente& ruta=*rutas[r];
            // Preferencia blanda de visita: solo primero, luego ruta y2.
            // No restringe el orden de carga futuro ni representa descargas.
            for(size_t v=0;v+1<ruta.nodos.size();++v)
                AgregarVisita(bolsa,ruta.nodos[v]);

            const std::string clave=ruta.tipo+"|"+BolsaEntradaV1::RutaTexto(ruta.nodos);
            const std::map<std::string,std::vector<BolsaPlanV2::Referencia> >::const_iterator
                it=indice.find(clave);
            const size_t encontrados=(it==indice.end()?0:it->second.size());
            if(encontrados!=(size_t)ruta.cantidad || encontrados==0) {
                AnotarError(bolsa,"RUTA_NO_IDENTIFICADA_UNIVOCAMENTE");
                continue;
            }
            for(size_t rrFuente=0;rrFuente<it->second.size();++rrFuente) {
            const BolsaPlanV2::Referencia& ref=it->second[rrFuente];
            Camion* primero=ref.primero;
            Camion* final=(ruta.tipo=="y"?primero:ref.segundo);
            if(!primero || !final) {
                AnotarError(bolsa,"CAMION_SIN_TRAMO_FINAL");
                continue;
            }
            const int idFuente=primero->get_idc();
            if(!idsCamionesGlobales.insert(idFuente).second)
                AnotarError(bolsa,"CAMION_FUENTE_DUPLICADO_EN_PLAN");
            if(primero->get_stype()!=ruta.tipoCamion ||
               final->get_stype()!=ruta.tipoCamion ||
               primero->ClasifCamion!="primario")
                AnotarError(bolsa,"TIPO_O_CLASIFICACION_FUENTE_INCONSISTENTE");
            bolsa.idsCamionesFuente.push_back(idFuente);
            ++res.fuentes;

            std::map<int,BolsaPlanV2::DatosPallet> inicial, finalMapa;
            int duplicados=0, pesoInconsistente=0, dummyIni=0,dummyFinal=0,dummyNoVacio=0;
            BolsaPlanV2::CatalogarPallets(*primero,inicial,productos,
                duplicados,pesoInconsistente,dummyIni,dummyNoVacio);
            if(final==primero) {finalMapa=inicial;dummyFinal=dummyIni;}
            else BolsaPlanV2::CatalogarPallets(*final,finalMapa,productos,
                duplicados,pesoInconsistente,dummyFinal,dummyNoVacio);
            if(duplicados || pesoInconsistente || dummyNoVacio ||
               (int)inicial.size()+dummyIni!=primero->nPallets() ||
               (int)finalMapa.size()+dummyFinal!=final->nPallets())
                AnotarError(bolsa,"FUENTE_PALLETS_O_DUMMY_INVALIDO");

            for(std::map<int,BolsaPlanV2::DatosPallet>::const_iterator
                a=inicial.begin();a!=inicial.end();++a) {
                const std::map<int,BolsaPlanV2::DatosPallet>::const_iterator
                    b=finalMapa.find(a->first);
                if(b==finalMapa.end()) {
                    AnotarError(bolsa,"PALLET_DESAPARECE_ENTRE_TRAMOS");
                    continue;
                }
                const double cajasIni=a->second.cajasOriginales+a->second.cajasCuadratura;
                const double cajasFin=b->second.cajasOriginales+b->second.cajasCuadratura;
                if(std::fabs(cajasIni-cajasFin)>1e-7 ||
                   std::fabs(a->second.kilosDesdeBunches-b->second.kilosDesdeBunches)>1e-5 ||
                   a->second.original->familia!=b->second.original->familia)
                    AnotarError(bolsa,"PALLET_CAMBIA_ENTRE_TRAMOS");
            }
            for(std::map<int,BolsaPlanV2::DatosPallet>::const_iterator
                b=finalMapa.begin();b!=finalMapa.end();++b) {
                const int idPallet=b->first;
                Pallet& p=*b->second.original;
                if(!idsPalletBolsa.insert(idPallet).second ||
                   !idsPalletGlobales.insert(idPallet).second) {
                    AnotarError(bolsa,"ID_PALLET_DUPLICADO_ENTRE_CAMIONES");
                    continue; // no duplicar fisicamente el pallet
                }
                if(p.getEstadoDestinoAnticipado()!="UNICO" ||
                   (solicitud.destino.size()>2 &&
                    solicitud.destino.substr(0,2)=="Su" &&
                    p.getDestinoAnticipado()!=solicitud.destino.substr(2)))
                    AnotarError(bolsa,"DESTINO_PALLET_DIFERENTE");
                Recogida pickup;
                pickup.idPallet=idPallet;
                pickup.idCamionFuente=idFuente;
                pickup.tipoRuta=ruta.tipo;
                pickup.ruta=BolsaEntradaV1::RutaTexto(ruta.nodos);
                pickup.presenteEnTramoInicial=(inicial.find(idPallet)!=inicial.end());
                pickup.planta=(pickup.presenteEnTramoInicial || ruta.nodos.size()<3)
                    ?ruta.nodos.front():ruta.nodos[1];
                pickup.cajasOriginales=b->second.cajasOriginales;
                pickup.cajasCuadratura=b->second.cajasCuadratura;
                pickup.kilos=b->second.kilosDesdeBunches;
                bolsa.cajasOriginales+=pickup.cajasOriginales;
                bolsa.cajasCuadratura+=pickup.cajasCuadratura;
                bolsa.kilos+=pickup.kilos;
                if(pickup.cajasOriginales>0 && pickup.cajasCuadratura>0)
                    ++bolsa.palletsMixtos;
                // El pallet se COPIA; no se modifica el camion ni el pallet fuente.
                bolsa.carga.push_back(p);
                bolsa.recogidas.push_back(pickup);
                recogidas<<bolsa.tag<<';'<<bolsa.destino<<';'<<idFuente<<';'
                    <<ruta.tipo<<';'<<pickup.ruta<<';'<<pickup.planta<<';'
                    <<idPallet<<';'<<(pickup.presenteEnTramoInicial?1:0)<<';'
                    <<p.familia<<';'<<pickup.cajasOriginales<<';'
                    <<pickup.cajasCuadratura<<';'<<pickup.kilos<<';'
                    <<p.getEstadoDestinoAnticipado()<<';'
                    <<p.getDestinoAnticipado()<<'\n';
            }
            }
        }
        const int nPallets=(int)bolsa.carga.size();
        // 3A es un agregado por destino. Si el plan pide N>1, comparar
        // contra N referencias; los excesos POR CAMION se verifican en 3B1.
        const int referenciaP=(int)solicitud.bolsasSolicitadas*
            BolsaEntradaV1::CAP_PALLETS_BOLSA_REFERENCIAL;
        const double referenciaK=solicitud.bolsasSolicitadas*
            BolsaEntradaV1::CAP_KILOS_BOLSA_REFERENCIAL;
        const int excesoP=std::max(0,nPallets-referenciaP);
        const double excesoK=std::max(0.0,bolsa.kilos-referenciaK);
        if(bolsa.cajasCuadratura>0)
            EmitirWarning(warnings,res,bolsa,"CUADRATURA_EN_CARGA",
                bolsa.cajasCuadratura,0,bolsa.cajasCuadratura,
                "Se conserva toda la cuadratura; no impide asignar",false);
        if(excesoP>0)
            EmitirWarning(warnings,res,bolsa,"EXCESO_PALLETS_REFERENCIAL",
                nPallets,referenciaP,excesoP,
                "Capacidad referencial; no impide asignar",false);
        if(excesoK>1e-6)
            EmitirWarning(warnings,res,bolsa,"EXCESO_PESO_REFERENCIAL",
                bolsa.kilos,referenciaK,excesoK,
                "Capacidad referencial; no impide asignar",false);
        for(size_t e=0;e<bolsa.errores.size();++e)
            EmitirWarning(warnings,res,bolsa,bolsa.errores[e],0,0,0,
                "Inconsistencia de identidad/trazabilidad; revisar antes de 3B",true);
        const std::string estado=bolsa.errores.empty()?"OK":"REVISAR";
        if(estado!="OK") ++res.errores;
        audit<<bolsa.tag<<';'<<bolsa.destino<<';'
            <<Unir(bolsa.visitaPropuesta," -> ")<<" -> "<<bolsa.destino<<';'
            <<UnirIds(bolsa.idsCamionesFuente)<<';'
            <<bolsa.idsCamionesFuente.size()<<';'
            <<nPallets<<';'<<bolsa.cajasOriginales<<';'
            <<bolsa.cajasCuadratura<<';'<<bolsa.palletsMixtos<<';'
            <<bolsa.kilos<<';'<<referenciaP
            <<';'<<excesoP<<';'<<referenciaK
            <<';'<<excesoK<<';'<<estado<<'\n';
        res.pallets+=nPallets;
        CamionesB.push_back(bolsa);
        ++res.camiones;
    }
    std::cout<<"[BOLSA ETAPA 3A] CamionesB_sombra="<<res.camiones
             <<" fuentes="<<res.fuentes<<" pallets_fisicos="<<res.pallets
             <<" warnings="<<res.warnings<<" camiones_para_revisar="<<res.errores
             <<". No se modifica la flota original.\n";
    return res;
}

} // namespace Bolsa3A
#endif

// ========================================================================
// SECCION: CamionesBolsaReemplazoV3B1.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_CAMIONES_BOLSA_REEMPLAZO_V3B1_HPP
#define AGROSUPER_CAMIONES_BOLSA_REEMPLAZO_V3B1_HPP

// ETAPA 3B.1: formar la VISTA FISICA EFECTIVA, excluyendo por ID los
// camiones fuente y agregando los CamionesB. Todavia NO altera Edge ni
// las salidas operacionales: el compromiso en exportadores es Etapa 3B.2.
// Esto evita producir archivos parcialmente actualizados durante las pruebas.
#include <map>
#include <set>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <limits>
#include <cmath>
#include <stdexcept>
#include <algorithm>

#include "AuditoriaSinArchivos.hpp"

namespace Bolsa3B1 {

struct CamionBActivo {
    Bolsa3A::CamionB camion;
    int idProvisional, ordinal, cantidadCongelados, cantidadFrescos, dummies;
    bool requiereSeparador;
    CamionBActivo() : idProvisional(-1), ordinal(0), cantidadCongelados(0),
        cantidadFrescos(0), dummies(0), requiereSeparador(false) {}
};

struct FlotaEfectiva {
    bool activa;
    std::set<int> fuentesRetiradas;
    std::vector<CamionBActivo> camionesBolsa;
    int camionesAntes, camionesDespues, palletsReales, dummies;
    double cajasOriginales, cajasCuadratura, kilos;
    FlotaEfectiva() : activa(false), camionesAntes(0), camionesDespues(0),
        palletsReales(0), dummies(0), cajasOriginales(0),
        cajasCuadratura(0), kilos(0) {}
    bool CamionFuenteRetirado(int id) const {
        return fuentesRetiradas.count(id)!=0;
    }
};

struct Unidad {
    std::vector<size_t> indices;
    bool congelado;
    double kilos;
    Unidad(bool fr=false) : congelado(fr), kilos(0) {}
};

static bool Congelado(const Pallet& p, const std::vector<Familia>& fa) {
    if(p.familia<0 || (size_t)p.familia>=fa.size())
        throw std::runtime_error("BOLSA 3B1: familia invalida en pallet");
    return fa[p.familia].congelado;
}

static void InventariarCamiones(std::vector<Edge>& edges,
                                std::map<int,int>& copias) {
    // El mismo y2 aparece en DOS arcos pero corresponde a UN camion fisico.
    for(size_t e=0;e<edges.size();++e) {
        Edge& edge=edges[e];
        for(size_t i=0;i<edge.CamionesD.size();++i)
            ++copias[edge.CamionesD[i].get_idc()];
        for(size_t j=0;j<edge.Camiones2.size();++j)
            for(size_t i=0;i<edge.Camiones2[j].size();++i)
                ++copias[edge.Camiones2[j][i].get_idc()];
        for(size_t j=0;j<edge.CamionesS.size();++j)
            for(size_t i=0;i<edge.CamionesS[j].size();++i)
                ++copias[edge.CamionesS[j][i].get_idc()];
    }
}

static std::vector<Unidad> PrepararUnidades(const Bolsa3A::CamionB& agregado,
       const std::vector<Familia>& fa, bool congeladoPrimero) {
    std::vector<Unidad> unidades;
    if(!congeladoPrimero) {
        for(size_t i=0;i<agregado.carga.size();++i) {
            Unidad u(Congelado(agregado.carga[i],fa));
            u.indices.push_back(i);
            u.kilos=agregado.recogidas[i].kilos;
            unidades.push_back(u);
        }
        return unidades;
    }
    std::vector<size_t> indicesCong, indicesFres;
    for(size_t i=0;i<agregado.carga.size();++i)
        if(Congelado(agregado.carga[i],fa)) indicesCong.push_back(i);
        else indicesFres.push_back(i);
    // Los congelados viajan en pares de posiciones; si queda un real impar,
    // se reserva posteriormente un dummy -100 vacio en ese mismo camion.
    for(size_t i=0;i<indicesCong.size();i+=2) {
        Unidad u(true);
        u.indices.push_back(indicesCong[i]);
        if(i+1<indicesCong.size()) u.indices.push_back(indicesCong[i+1]);
        for(size_t j=0;j<u.indices.size();++j)
            u.kilos+=agregado.recogidas[u.indices[j]].kilos;
        unidades.push_back(u);
    }
    for(size_t i=0;i<indicesFres.size();++i) {
        Unidad u(false);
        u.indices.push_back(indicesFres[i]);
        u.kilos=agregado.recogidas[indicesFres[i]].kilos;
        unidades.push_back(u);
    }
    return unidades;
}

static size_t ElegirCamion(const Unidad& u,
                          const std::vector<CamionBActivo>& camiones,
                          size_t unidadesRestantes) {
    size_t vacios=0;
    for(size_t i=0;i<camiones.size();++i)
        if(camiones[i].camion.recogidas.empty()) ++vacios;
    if(unidadesRestantes<=vacios) {
        for(size_t i=0;i<camiones.size();++i)
            if(camiones[i].camion.recogidas.empty()) return i;
    }
    double mejor=std::numeric_limits<double>::infinity();
    size_t elegido=0;
    for(size_t i=0;i<camiones.size();++i) {
        const CamionBActivo& c=camiones[i];
        const int masPos=(int)u.indices.size()+
                         ((u.congelado && u.indices.size()%2)?1:0);
        const int actual=(int)c.camion.carga.size();
        const double excesoP=std::max(0,actual+masPos-
            BolsaEntradaV1::CAP_PALLETS_BOLSA_REFERENCIAL);
        const double excesoK=std::max(0.0,c.camion.kilos+u.kilos-
            BolsaEntradaV1::CAP_KILOS_BOLSA_REFERENCIAL);
        const bool otro=u.congelado ? c.cantidadFrescos>0 : c.cantidadCongelados>0;
        const bool mismo=u.congelado ? c.cantidadCongelados>0 : c.cantidadFrescos>0;
        // Primero minimizar exceso referencial si es evitable; despues
        // evitar mezcla termica; luego concentrar el mismo tipo termico.
        const double puntaje=excesoP*1000000.0+excesoK*100.0+
            (otro?1000.0:0.0)-(mismo?10.0:0.0)+actual*0.01;
        if(puntaje<mejor-1e-8) {mejor=puntaje;elegido=i;}
    }
    return elegido;
}

static void AgregarUnidad(CamionBActivo& destino, const Bolsa3A::CamionB& origen,
                          const Unidad& unidad) {
    for(size_t j=0;j<unidad.indices.size();++j) {
        const size_t ix=unidad.indices[j];
        Pallet p=origen.carga[ix];
        p.set_camion(destino.idProvisional);
        destino.camion.carga.push_back(p);
        const Bolsa3A::Recogida& r=origen.recogidas[ix];
        destino.camion.recogidas.push_back(r);
        destino.camion.cajasOriginales+=r.cajasOriginales;
        destino.camion.cajasCuadratura+=r.cajasCuadratura;
        destino.camion.kilos+=r.kilos;
        if(r.cajasOriginales>1e-9 && r.cajasCuadratura>1e-9)
            ++destino.camion.palletsMixtos;
        if(std::find(destino.camion.idsCamionesFuente.begin(),
                     destino.camion.idsCamionesFuente.end(),r.idCamionFuente)
           ==destino.camion.idsCamionesFuente.end())
            destino.camion.idsCamionesFuente.push_back(r.idCamionFuente);
        if(unidad.congelado) ++destino.cantidadCongelados;
        else ++destino.cantidadFrescos;
    }
}

static void CompletarTermica(CamionBActivo& b, const std::vector<Familia>& fa) {
    b.requiereSeparador=b.cantidadCongelados>0 && b.cantidadFrescos>0;
    if(b.cantidadCongelados%2) {
        if(fa.size()<=4 || !fa[4].congelado)
            throw std::runtime_error("BOLSA 3B1: familia dummy 4 no congelada");
        Pallet dummy(-100,4,-1,-1,-1);
        dummy.set_camion(b.idProvisional);
        b.camion.carga.push_back(dummy);
        ++b.dummies;
    }
    if((b.cantidadCongelados+b.dummies)%2)
        throw std::runtime_error("BOLSA 3B1: pares congelados no conciliados");
    if(b.camion.recogidas.empty())
        throw std::runtime_error("BOLSA 3B1: bolsa solicitada sin carga");
}

static void Warning(std::ostream& f, const CamionBActivo& b,
                    const std::string& codigo, double observado,
                    double limite, double exceso) {
    f<<b.camion.tag<<';'<<b.camion.destino<<';'<<codigo<<';'
     <<observado<<';'<<limite<<';'<<exceso<<";NO\n";
}

static FlotaEfectiva Preparar(const std::string& carpeta,
       std::vector<Edge>& edges, std::vector<Producto>& productos,
       const std::vector<Familia>& fa,
       const std::vector<Bolsa3A::CamionB>& sombras,
       const std::vector<BolsaEntradaV1::Solicitud>& solicitudes) {
    FlotaEfectiva flota;
    if(sombras.empty()) return flota;
    flota.activa=true;
    std::map<std::string,const Bolsa3A::CamionB*> agrupadas;
    for(size_t i=0;i<sombras.size();++i) {
        if(!sombras[i].errores.empty() || !agrupadas.insert(
             std::make_pair(sombras[i].destino,&sombras[i])).second)
            throw std::runtime_error("BOLSA 3B1: sombra 3A invalida o duplicada");
    }
    if(agrupadas.size()!=solicitudes.size())
        throw std::runtime_error("BOLSA 3B1: destinos incompletos en sombra 3A");
    std::map<int,int> copias;
    InventariarCamiones(edges,copias);
    flota.camionesAntes=(int)copias.size();
    int siguienteId=copias.empty()?1:copias.rbegin()->first+1;
    std::set<int> idsPalletOrigen, idsPalletFinal;
    double originalesAntes=0,cuadraturaAntes=0,pesoAntes=0;

    for(size_t s=0;s<solicitudes.size();++s) {
        const BolsaEntradaV1::Solicitud& pedido=solicitudes[s];
        const std::map<std::string,const Bolsa3A::CamionB*>::const_iterator it=
            agrupadas.find(pedido.destino);
        if(it==agrupadas.end()) throw std::runtime_error("BOLSA 3B1: falta destino");
        const Bolsa3A::CamionB& agregado=*it->second;
        const int n=(int)pedido.bolsasSolicitadas;
        if(n<=0 || pedido.bolsasSolicitadas!=n ||
           agregado.carga.size()!=agregado.recogidas.size())
            throw std::runtime_error("BOLSA 3B1: cantidad o inventario invalido");
        const bool repartirCongelado=(n>1 && BolsaEntradaV1::MULTIBOLSA_CONGELADO_PRIMERO);
        const std::vector<Unidad> unidades=PrepararUnidades(agregado,fa,repartirCongelado);
        if(unidades.size()<(size_t)n)
            throw std::runtime_error("BOLSA 3B1: N camiones mayor que unidades sin romper pares congelados");
        const size_t comienzo=flota.camionesBolsa.size();
        for(int i=0;i<n;++i) {
            CamionBActivo b;
            b.idProvisional=siguienteId++;
            b.ordinal=i+1;
            b.camion.destino=pedido.destino;
            b.camion.visitaPropuesta=agregado.visitaPropuesta;
            std::ostringstream tag;
            tag<<"BOLSA_"<<pedido.destino<<"_"<<std::setfill('0')<<std::setw(2)<<(i+1);
            b.camion.tag=tag.str();
            flota.camionesBolsa.push_back(b);
        }
        for(size_t u=0;u<unidades.size();++u) {
            std::vector<CamionBActivo> opciones(
                flota.camionesBolsa.begin()+comienzo,flota.camionesBolsa.end());
            const size_t elegido=ElegirCamion(unidades[u],opciones,unidades.size()-u);
            AgregarUnidad(flota.camionesBolsa[comienzo+elegido],agregado,unidades[u]);
        }
        for(size_t j=0;j<agregado.recogidas.size();++j) {
            const Bolsa3A::Recogida& r=agregado.recogidas[j];
            const int idP=agregado.carga[j].getid_pallet();
            if(idP<0 || !idsPalletOrigen.insert(idP).second)
                throw std::runtime_error("BOLSA 3B1: ID pallet fuente repetido o dummy real");
            if(copias.find(r.idCamionFuente)==copias.end())
                throw std::runtime_error("BOLSA 3B1: camion fuente inexistente");
            const int esperadas=(r.tipoRuta=="y2"?2:1);
            if(copias[r.idCamionFuente]!=esperadas)
                throw std::runtime_error("BOLSA 3B1: copias de camion fuente no concilian");
            flota.fuentesRetiradas.insert(r.idCamionFuente);
            originalesAntes+=r.cajasOriginales;
            cuadraturaAntes+=r.cajasCuadratura;
            pesoAntes+=r.kilos;
        }
        // Un camion fuente sin pallets reales tambien debe salir del conteo.
        for(size_t j=0;j<agregado.idsCamionesFuente.size();++j) {
            const int id=agregado.idsCamionesFuente[j];
            if(copias.find(id)==copias.end())
                throw std::runtime_error("BOLSA 3B1: fuente sin carga inexistente");
            flota.fuentesRetiradas.insert(id);
        }
    }
    for(size_t i=0;i<flota.camionesBolsa.size();++i) {
        CamionBActivo& b=flota.camionesBolsa[i];
        CompletarTermica(b,fa);
        for(size_t j=0;j<b.camion.carga.size();++j) {
            Pallet& pallet=b.camion.carga[j];
            if(pallet.getid_pallet()==-100) {
                if(!pallet.BC.empty() || std::fabs(pallet.peso)>1e-8 ||
                   std::fabs(pallet.ocupacion)>1e-8)
                    throw std::runtime_error("BOLSA 3B1: dummy con carga");
                continue;
            }
            if(!idsPalletFinal.insert(pallet.getid_pallet()).second)
                throw std::runtime_error("BOLSA 3B1: pallet duplicado en flota efectiva");
        }
        double orig=0,cuad=0,kg=0;
        for(size_t j=0;j<b.camion.recogidas.size();++j) {
            Pallet& pallet=b.camion.carga[j];
            const BolsaPlanV2::DatosPallet recalculado=
                BolsaPlanV2::ResumirPallet(pallet,productos);
            if(pallet.getid_pallet()!=b.camion.recogidas[j].idPallet ||
               std::fabs(recalculado.cajasOriginales-
                         b.camion.recogidas[j].cajasOriginales)>1e-7 ||
               std::fabs(recalculado.cajasCuadratura-
                         b.camion.recogidas[j].cajasCuadratura)>1e-7 ||
               std::fabs(recalculado.kilosDesdeBunches-
                         b.camion.recogidas[j].kilos)>1e-5)
                throw std::runtime_error("BOLSA 3B1: contenido del pallet no conservado");
            orig+=b.camion.recogidas[j].cajasOriginales;
            cuad+=b.camion.recogidas[j].cajasCuadratura;
            kg+=b.camion.recogidas[j].kilos;
        }
        if(std::fabs(orig-b.camion.cajasOriginales)>1e-7 ||
           std::fabs(cuad-b.camion.cajasCuadratura)>1e-7 ||
           std::fabs(kg-b.camion.kilos)>1e-5)
            throw std::runtime_error("BOLSA 3B1: balance interno camion B fallido");
        flota.cajasOriginales+=orig;
        flota.cajasCuadratura+=cuad;
        flota.kilos+=kg;
        flota.palletsReales+=(int)b.camion.recogidas.size();
        flota.dummies+=b.dummies;
    }
    if(idsPalletOrigen!=idsPalletFinal ||
       std::fabs(originalesAntes-flota.cajasOriginales)>1e-7 ||
       std::fabs(cuadraturaAntes-flota.cajasCuadratura)>1e-7 ||
       std::fabs(pesoAntes-flota.kilos)>1e-5)
        throw std::runtime_error("BOLSA 3B1: conservacion fuente a bolsa fallida");
    flota.camionesDespues=flota.camionesAntes-(int)flota.fuentesRetiradas.size()+
                          (int)flota.camionesBolsa.size();

    // La flota efectiva se audita por separado de Edge. Sus exportadores
    // se integraran TODOS juntos en 3B.2 para no mezclar estados.
    Agrosuper::AuditoriaSinArchivos out;
    Agrosuper::AuditoriaSinArchivos w;
    Agrosuper::AuditoriaSinArchivos f;
    if(!out || !w || !f)
        throw std::runtime_error("BOLSA 3B1: no se pudieron crear auditorias");
    out<<"TagBolsa;IdProvisional;Destino;IndiceDestino;Fuentes;PalletsReales;"
          "CongeladosReales;FrescosReales;Dummies;PosicionesTotales;Separador;"
          "CajasOriginales;CajasCuadratura;PalletsMixtos;Kilos;ExcesoPallets;"
          "ExcesoKilos;Estado\n";
    w<<"TagBolsa;Destino;Codigo;ValorObservado;ValorReferencial;Exceso;Bloqueante\n";
    out<<std::setprecision(12);w<<std::setprecision(12);
    for(size_t i=0;i<flota.camionesBolsa.size();++i) {
        const CamionBActivo& b=flota.camionesBolsa[i];
        const int posiciones=(int)b.camion.carga.size();
        const int excesoP=std::max(0,posiciones-BolsaEntradaV1::CAP_PALLETS_BOLSA_REFERENCIAL);
        const double excesoK=std::max(0.0,b.camion.kilos-BolsaEntradaV1::CAP_KILOS_BOLSA_REFERENCIAL);
        std::ostringstream ids;
        for(size_t j=0;j<b.camion.idsCamionesFuente.size();++j) {
            if(j)ids<<',';
            ids<<b.camion.idsCamionesFuente[j];
        }
        out<<b.camion.tag<<';'<<b.idProvisional<<';'<<b.camion.destino<<';'
           <<b.ordinal<<';'<<ids.str()<<';'<<b.camion.recogidas.size()<<';'
           <<b.cantidadCongelados<<';'<<b.cantidadFrescos<<';'<<b.dummies<<';'
           <<posiciones<<';'<<(b.requiereSeparador?"SI":"NO")<<';'
           <<b.camion.cajasOriginales<<';'<<b.camion.cajasCuadratura<<';'
           <<b.camion.palletsMixtos<<';'<<b.camion.kilos<<';'
           <<excesoP<<';'<<excesoK<<";OK\n";
        if(b.camion.cajasCuadratura>1e-9)
            Warning(w,b,"CUADRATURA_EN_CARGA",b.camion.cajasCuadratura,0,
                    b.camion.cajasCuadratura);
        if(excesoP>0)
            Warning(w,b,"EXCESO_PALLETS_REFERENCIAL",posiciones,
                    BolsaEntradaV1::CAP_PALLETS_BOLSA_REFERENCIAL,excesoP);
        if(excesoK>1e-7)
            Warning(w,b,"EXCESO_PESO_REFERENCIAL",b.camion.kilos,
                    BolsaEntradaV1::CAP_KILOS_BOLSA_REFERENCIAL,excesoK);
    }
    f<<"CamionesFisicosAntes;CamionesFuenteRetirados;CamionesBolsaAgregados;"
         "CamionesFisicosDespues;PalletsRealesConservados;DummiesNuevos;"
         "CajasOriginalesConservadas;CajasCuadraturaConservadas;KilosConservados;"
         "MutacionEdge;Estado\n";
    f<<std::setprecision(12)<<flota.camionesAntes<<';'
     <<flota.fuentesRetiradas.size()<<';'<<flota.camionesBolsa.size()<<';'
     <<flota.camionesDespues<<';'<<flota.palletsReales<<';'<<flota.dummies<<';'
     <<flota.cajasOriginales<<';'<<flota.cajasCuadratura<<';'<<flota.kilos
     <<";NO;OK\n";
    std::cout<<"[BOLSA ETAPA 3B1] flota efectiva: "<<flota.camionesAntes<<" - "
             <<flota.fuentesRetiradas.size()<<" + "<<flota.camionesBolsa.size()
             <<" = "<<flota.camionesDespues<<" camiones fisicos; "
             <<flota.palletsReales<<" pallets reales y "<<flota.dummies
             <<" dummies vacios. Edge y archivos SAP aun sin modificar.\n";
    return flota;
}

} // namespace Bolsa3B1
#endif
