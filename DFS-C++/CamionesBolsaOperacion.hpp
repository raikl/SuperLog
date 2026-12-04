// AGROSUPER 3D.5g - consolidacion estructural de headers (sin cambios en la heuristica).
// Cada seccion conserva sus namespaces, rutinas y guardas de inclusion originales.
// No reordenar secciones: respetan el orden de dependencias de DFS.cpp.
#pragma once


// ========================================================================
// SECCION: CamionesBolsaRutasV3B3.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_CAMIONES_BOLSA_RUTAS_V3B3_HPP
#define AGROSUPER_CAMIONES_BOLSA_RUTAS_V3B3_HPP

// ETAPA 3B.3: orden de visita de MINIMO COSTO en dataCV, tarifa 26P.
// Solo cambia visitaPropuesta; jamas modifica las recogidas o asignaciones.
// Empates: menor inversion termica, luego PS antes PPS, luego orden entrada.
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>
#include "CamionesBolsaTarifas.hpp"

#include "AuditoriaSinArchivos.hpp"

namespace Bolsa3B3 {

static const size_t MAX_PARADAS_DP = 15;
static const size_t MAX_PARADAS_ENUMERACION = 7;
static const double EPS_COSTO = 1e-6;

struct Parada {
    std::string planta;
    size_t ordenEntrada;
    int congelados, frescos;
    bool tienePS, tienePPS;
    Parada() : ordenEntrada(0),congelados(0),frescos(0),
        tienePS(false),tienePPS(false) {}
    int Grupo() const {return tienePS?0:1;}
    std::string Tipo() const {return tienePS?(tienePPS?"PS_Y_PPS":"PS"):"PPS";}
};
struct Resultado {
    int camiones,paradas,conInversiones;
    long long inversionesAntes,inversionesDespues;
    double costoAntes,costoDespues;
    Resultado() : camiones(0),paradas(0),conInversiones(0),
        inversionesAntes(0),inversionesDespues(0),costoAntes(0),costoDespues(0) {}
};
struct Puntaje {
    double costo;
    long long termico,ps,estabilidad;
    Puntaje(double c=0,long long t=0,long long p=0,long long e=0)
      : costo(c),termico(t),ps(p),estabilidad(e) {}
};
static bool Mejor(const Puntaje& a,const Puntaje& b) {
    if(a.costo<b.costo-EPS_COSTO)return true;
    if(a.costo>b.costo+EPS_COSTO)return false;
    return std::make_tuple(a.termico,a.ps,a.estabilidad)<
           std::make_tuple(b.termico,b.ps,b.estabilidad);
}
static bool Mismo(const Puntaje& a,const Puntaje& b) {
    return std::fabs(a.costo-b.costo)<=EPS_COSTO &&
        a.termico==b.termico && a.ps==b.ps && a.estabilidad==b.estabilidad;
}
static long long Inversiones(const std::vector<Parada>& paradas) {
    long long frescosPrevios=0,inversiones=0;
    for(size_t i=0;i<paradas.size();++i) {
        inversiones+=frescosPrevios*paradas[i].congelados;
        frescosPrevios+=paradas[i].frescos;
    }
    return inversiones;
}
static std::string Ruta(const std::vector<Parada>& paradas,const std::string& destino) {
    std::string ruta;
    for(size_t i=0;i<paradas.size();++i) {
        if(!ruta.empty())ruta+='-';
        ruta+=paradas[i].planta;
    }
    if(!ruta.empty())ruta+='-';
    return ruta+destino;
}
static bool Evaluar(const std::vector<Parada>& paradas,const std::string& destino,
                    const BolsaTarifas::Tabla& tarifas,Puntaje& resultado) {
    resultado=Puntaje();
    long long frescos=0,pps=0;
    for(size_t j=0;j<paradas.size();++j) {
        resultado.termico+=frescos*paradas[j].congelados;
        if(paradas[j].Grupo()==0)resultado.ps+=pps;
        else ++pps;
        for(size_t k=0;k<j;++k)
            if(paradas[k].ordenEntrada>paradas[j].ordenEntrada)++resultado.estabilidad;
        frescos+=paradas[j].frescos;
        double precio=0;
        if(!BolsaTarifas::Precio(tarifas,paradas[j].planta,
                    j+1<paradas.size()?paradas[j+1].planta:destino,precio))return false;
        resultado.costo+=precio;
    }
    return !paradas.empty();
}
struct EstadoDP {
    bool valido;
    Puntaje puntaje;
    int anterior;
    EstadoDP() : valido(false),anterior(-1) {}
};

// Held-Karp: camino Hamiltoniano de menor costo, con origen libre y destino fijo.
// Los indicadores de desempate son aditivos al extender un prefijo del camino.
static std::vector<Parada> MinimoCosto(const std::vector<Parada>& paradas,
                const std::string& destino,const BolsaTarifas::Tabla& tarifas) {
    const size_t n=paradas.size();
    if(n==0 || n>MAX_PARADAS_DP)
        throw std::runtime_error("BOLSA 3B3: numero de paradas fuera del limite exacto (15)");
    const size_t estados=(size_t)1<<n,completo=estados-1;
    std::vector<EstadoDP> dp(estados*n);
    for(size_t i=0;i<n;++i) {
        EstadoDP& estado=dp[((size_t)1<<i)*n+i];
        estado.valido=true;
    }
    for(size_t mask=1;mask<estados;++mask) {
        long long frescos=0,pps=0;
        for(size_t i=0;i<n;++i)if(mask&((size_t)1<<i)) {
            frescos+=paradas[i].frescos;
            if(paradas[i].Grupo()==1)++pps;
        }
        for(size_t ultimo=0;ultimo<n;++ultimo) {
            if(!(mask&((size_t)1<<ultimo)))continue;
            const EstadoDP& actual=dp[mask*n+ultimo];
            if(!actual.valido)continue;
            for(size_t siguiente=0;siguiente<n;++siguiente) {
                if(mask&((size_t)1<<siguiente))continue;
                double costoArco=0;
                if(!BolsaTarifas::Precio(tarifas,paradas[ultimo].planta,
                                        paradas[siguiente].planta,costoArco))continue;
                Puntaje candidato=actual.puntaje;
                candidato.costo+=costoArco;
                candidato.termico+=frescos*paradas[siguiente].congelados;
                if(paradas[siguiente].Grupo()==0)candidato.ps+=pps;
                for(size_t i=0;i<n;++i)
                    if(mask&((size_t)1<<i))
                        if(paradas[i].ordenEntrada>paradas[siguiente].ordenEntrada)
                            ++candidato.estabilidad;
                EstadoDP& nuevo=dp[(mask|((size_t)1<<siguiente))*n+siguiente];
                if(!nuevo.valido || Mejor(candidato,nuevo.puntaje)) {
                    nuevo.valido=true;
                    nuevo.puntaje=candidato;
                    nuevo.anterior=(int)ultimo;
                }
            }
        }
    }
    bool hallado=false;
    Puntaje mejor;
    int ultimoMejor=-1;
    for(size_t ultimo=0;ultimo<n;++ultimo) {
        const EstadoDP& e=dp[completo*n+ultimo];
        if(!e.valido)continue;
        double costoArco=0;
        if(!BolsaTarifas::Precio(tarifas,paradas[ultimo].planta,destino,costoArco))continue;
        Puntaje candidato=e.puntaje;
        candidato.costo+=costoArco;
        if(!hallado || Mejor(candidato,mejor)) {
            hallado=true;mejor=candidato;ultimoMejor=(int)ultimo;
        }
    }
    if(!hallado)throw std::runtime_error(
        "BOLSA 3B3: no existe recorrido con tarifa 26P para todas las plantas hasta "+destino);
    std::vector<Parada> orden(n);
    size_t mask=completo;
    int ultimo=ultimoMejor;
    for(size_t pos=n;pos>0;--pos) {
        orden[pos-1]=paradas[(size_t)ultimo];
        const EstadoDP& e=dp[mask*n+(size_t)ultimo];
        const int anterior=e.anterior;
        mask^=((size_t)1<<ultimo);
        ultimo=anterior;
    }
    Puntaje validacion;
    if(!Evaluar(orden,destino,tarifas,validacion) || !Mismo(validacion,mejor))
        throw std::runtime_error("BOLSA 3B3: auditoria DP de costo minimo fallida");
    return orden;
}

static void AuditarAlternativas(std::ostream& salida,
             const Bolsa3B1::CamionBActivo& bolsa,
             const std::vector<Parada>& original,
             const std::vector<Parada>& elegida,
             const BolsaTarifas::Tabla& tarifas) {
    if(original.size()>MAX_PARADAS_ENUMERACION) {
        salida<<bolsa.camion.tag<<";;;;;;;SIN_ENUMERAR_MAS_DE_7_PARADAS\n";
        return;
    }
    std::vector<size_t> indices;
    for(size_t i=0;i<original.size();++i)indices.push_back(i);
    bool hallado=false;
    Puntaje mejor;
    do {
        std::vector<Parada> candidata;
        for(size_t j=0;j<indices.size();++j)candidata.push_back(original[indices[j]]);
        Puntaje puntaje;
        const bool precioDisponible=Evaluar(candidata,bolsa.camion.destino,tarifas,puntaje);
        if(precioDisponible && (!hallado || Mejor(puntaje,mejor))) {
            mejor=puntaje;hallado=true;
        }
        bool escogida=candidata.size()==elegida.size();
        for(size_t j=0;j<candidata.size() && escogida;++j)
            if(candidata[j].planta!=elegida[j].planta)escogida=false;
        salida<<bolsa.camion.tag<<';'<<Ruta(candidata,bolsa.camion.destino)<<';';
        if(precioDisponible)
            salida<<std::fixed<<std::setprecision(2)<<puntaje.costo<<';'
                  <<puntaje.termico<<';'<<puntaje.ps<<';'<<puntaje.estabilidad<<';';
        else salida<<"NA;;;;";
        salida<<(escogida?"SI":"NO")<<';'
              <<(precioDisponible?"EVALUADA":"SIN_TARIFA")<<'\n';
    } while(std::next_permutation(indices.begin(),indices.end()));
    Puntaje escogido;
    if(!hallado || !Evaluar(elegida,bolsa.camion.destino,tarifas,escogido) ||
       !Mismo(escogido,mejor))
        throw std::runtime_error("BOLSA 3B3: ruta propuesta no alcanza minimo lexicografico de costo");
}

static Resultado Proponer(const std::string& carpeta,
                         Bolsa3B1::FlotaEfectiva& flota,
                         const std::vector<Familia>& familias,
                         const ImportPython& datos) {
    Resultado res;
    if(!flota.activa)return res;
    const BolsaTarifas::Tabla tarifas=BolsaTarifas::Leer(datos);
    std::ofstream audit((carpeta+"/AUDIT_RUTAS_CAMIONES_BOLSA_ETAPA3B3.csv").c_str());
    Agrosuper::AuditoriaSinArchivos paradasCsv;
    Agrosuper::AuditoriaSinArchivos warnings;
    Agrosuper::AuditoriaSinArchivos alternativas;
    if(!audit || !paradasCsv || !warnings || !alternativas)
        throw std::runtime_error("BOLSA 3B3: no se pueden abrir auditorias de ruta");
    audit<<"TagBolsa;IdProvisional;Destino;PalletsReales;OrdenAnterior;"
            "OrdenPropuesto;Paradas;InversionesAntes;InversionesDespues;"
            "MejoraTermica;CostoAntes26P;CostoMinimo26P;Ahorro;Estado\n";
    paradasCsv<<"TagBolsa;IdProvisional;Destino;OrdenVisita;Planta;"
            "ClaseOrigen;PalletsCongelados;PalletsFrescos;"
            "FrescosPrevios;InversionesEnParada\n";
    warnings<<"TagBolsa;IdProvisional;Destino;Codigo;Inversiones;Detalle;Bloqueante\n";
    alternativas<<"TagBolsa;RutaCandidata;Costo26P;InversionesTermicas;"
                  "InversionesPS;CambiosOrdenEntrada;Elegida;Estado\n";

    for(size_t bi=0;bi<flota.camionesBolsa.size();++bi) {
        Bolsa3B1::CamionBActivo& bolsa=flota.camionesBolsa[bi];
        if(bolsa.camion.recogidas.size()+(size_t)bolsa.dummies!=bolsa.camion.carga.size())
            throw std::runtime_error("BOLSA 3B3: inventario de recogidas inconsistente");
        std::map<std::string,size_t> orden;
        for(size_t i=0;i<bolsa.camion.visitaPropuesta.size();++i)
            if(!orden.insert(std::make_pair(bolsa.camion.visitaPropuesta[i],i)).second)
                throw std::runtime_error("BOLSA 3B3: planta duplicada en ruta base");
        std::map<std::string,Parada> porPlanta;
        for(size_t i=0;i<bolsa.camion.recogidas.size();++i) {
            const Bolsa3A::Recogida& r=bolsa.camion.recogidas[i];
            const std::map<std::string,size_t>::const_iterator pos=orden.find(r.planta);
            if(pos==orden.end())throw std::runtime_error("BOLSA 3B3: planta de recogida ausente");
            Parada& p=porPlanta[r.planta];
            p.planta=r.planta;p.ordenEntrada=pos->second;
            if(r.tipoRuta=="y")p.tienePS=true;
            else if(r.tipoRuta=="y2")p.tienePPS=true;
            else throw std::runtime_error("BOLSA 3B3: tipo de ruta fuente inesperado");
            if(Bolsa3B1::Congelado(bolsa.camion.carga[i],familias))++p.congelados;
            else ++p.frescos;
        }
        if(porPlanta.empty())throw std::runtime_error("BOLSA 3B3: bolsa sin recogidas");
        std::vector<Parada> anterior;
        for(size_t i=0;i<bolsa.camion.visitaPropuesta.size();++i) {
            const std::map<std::string,Parada>::const_iterator it=
                porPlanta.find(bolsa.camion.visitaPropuesta[i]);
            if(it!=porPlanta.end())anterior.push_back(it->second);
        }
        if(anterior.size()!=porPlanta.size())
            throw std::runtime_error("BOLSA 3B3: faltan paradas del camion");
        const std::vector<Parada> propuesta=MinimoCosto(anterior,bolsa.camion.destino,tarifas);
        AuditarAlternativas(alternativas,bolsa,anterior,propuesta,tarifas);
        Puntaje previo,nuevo;
        const bool validoAnterior=Evaluar(anterior,bolsa.camion.destino,tarifas,previo);
        if(!Evaluar(propuesta,bolsa.camion.destino,tarifas,nuevo))
            throw std::runtime_error("BOLSA 3B3: sin tarifa para ruta final");
        if(validoAnterior && nuevo.costo>previo.costo+EPS_COSTO)
            throw std::runtime_error("BOLSA 3B3: costo final mayor que el anterior");
        bolsa.camion.visitaPropuesta.clear();
        for(size_t i=0;i<propuesta.size();++i)
            bolsa.camion.visitaPropuesta.push_back(propuesta[i].planta);
        const long long antes=Inversiones(anterior),despues=Inversiones(propuesta);
        audit<<bolsa.camion.tag<<';'<<bolsa.idProvisional<<';'
             <<bolsa.camion.destino<<';'<<bolsa.camion.recogidas.size()<<';'
             <<Ruta(anterior,bolsa.camion.destino)<<';'
             <<Ruta(propuesta,bolsa.camion.destino)<<';'
             <<propuesta.size()<<';'<<antes<<';'<<despues<<';'<<(antes-despues)<<';';
        if(validoAnterior)audit<<std::fixed<<std::setprecision(2)<<previo.costo;
        else audit<<"NA";
        audit<<';'<<std::fixed<<std::setprecision(2)<<nuevo.costo<<';';
        if(validoAnterior)audit<<previo.costo-nuevo.costo;
        else audit<<"NA";
        audit<<";OPTIMO_COSTO_26P\n";
        long long frescosPrevios=0;
        for(size_t i=0;i<propuesta.size();++i) {
            const Parada& p=propuesta[i];
            paradasCsv<<bolsa.camion.tag<<';'<<bolsa.idProvisional<<';'
                <<bolsa.camion.destino<<';'<<(i+1)<<';'<<p.planta<<';'
                <<p.Tipo()<<';'<<p.congelados<<';'<<p.frescos<<';'
                <<frescosPrevios<<';'<<(frescosPrevios*p.congelados)<<'\n';
            frescosPrevios+=p.frescos;
        }
        if(despues>0) {
            warnings<<bolsa.camion.tag<<';'<<bolsa.idProvisional<<';'
                <<bolsa.camion.destino<<";INVERSION_TERMICA_POTENCIAL;"<<despues
                <<";Ruta de costo minimo: fresco antes de congelado posterior, no bloqueante;NO\n";
            ++res.conInversiones;
        }
        res.inversionesAntes+=antes;res.inversionesDespues+=despues;
        if(validoAnterior)res.costoAntes+=previo.costo;
        res.costoDespues+=nuevo.costo;
        res.paradas+=(int)propuesta.size();++res.camiones;
    }
    std::cout<<"[BOLSA 3B3] camiones="<<res.camiones<<" paradas="<<res.paradas
             <<" costo_26P_antes="<<res.costoAntes<<" minimo="<<res.costoDespues
             <<" inversiones_termicas="<<res.inversionesAntes<<" -> "
             <<res.inversionesDespues<<"; solo cambia recorrido propuesto.\n";
    return res;
}

} // namespace Bolsa3B3
#endif

// ========================================================================
// SECCION: CamionesBolsaSalidasV3B2.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_CAMIONES_BOLSA_SALIDAS_V3B2_HPP
#define AGROSUPER_CAMIONES_BOLSA_SALIDAS_V3B2_HPP

// ETAPA 3B.2 (primer corte auditable): materializar una flota operativa con
// IDs finales y construir salidas FISICAS candidatas, sin alterar los flujos
// de demanda ni publicar un juego SAP parcialmente consistente.
// Los archivos canonicos siguen siendo los de la corrida base hasta que se
// integren itinerarios, costos y TODOS los indicadores.
#include <map>
#include <set>
#include <vector>
#include <tuple>
#include <string>
#include <sstream>
#include <fstream>
#include <stdexcept>
#include <iomanip>
#include <algorithm>
#include <cmath>

namespace Bolsa3B2 {

struct FlotaOperativa {
    std::map<int,int> renumeracion; // ID fuente que PERMANECE -> ID final
    std::map<int,int> bolsas;       // ID provisional -> ID final
    std::map<int,std::string> tags; // ID final -> tag bolsa
    int originales, retirados, incorporados, finales;
    FlotaOperativa() : originales(0), retirados(0), incorporados(0), finales(0) {}
    int IdFinal(int original) const {
        std::map<int,int>::const_iterator it=renumeracion.find(original);
        if(it==renumeracion.end()) throw std::runtime_error("BOLSA 3B2: ID no vigente: "+std::to_string(original));
        return it->second;
    }
};

static FlotaOperativa Numerar(const Bolsa3B1::FlotaEfectiva& vista,
                             std::vector<Edge>& edges) {
    FlotaOperativa f;
    std::map<int,int> presentes;
    Bolsa3B1::InventariarCamiones(edges,presentes);
    f.originales=(int)presentes.size();
    f.retirados=(int)vista.fuentesRetiradas.size();
    f.incorporados=(int)vista.camionesBolsa.size();
    int correlativo=0;
    for(std::map<int,int>::const_iterator it=presentes.begin();it!=presentes.end();++it)
        if(!vista.CamionFuenteRetirado(it->first))
            f.renumeracion[it->first]=++correlativo;
    for(size_t i=0;i<vista.camionesBolsa.size();++i) {
        const Bolsa3B1::CamionBActivo& b=vista.camionesBolsa[i];
        const int nuevo=++correlativo;
        f.bolsas[b.idProvisional]=nuevo;
        f.tags[nuevo]=b.camion.tag;
    }
    f.finales=correlativo;
    if(f.originales-f.retirados+f.incorporados!=f.finales ||
       f.finales!=vista.camionesDespues)
        throw std::runtime_error("BOLSA 3B2: no concilia la numeracion final");
    return f;
}

static std::vector<std::string> Partir(const std::string& linea) {
    std::vector<std::string> v;
    std::string token;
    std::istringstream is(linea);
    while(std::getline(is,token,';')) {
        if(!token.empty() && token[token.size()-1]=='\r')token.erase(token.size()-1);
        v.push_back(token);
    }
    if(!linea.empty() && linea[linea.size()-1]==';')v.push_back("");
    return v;
}

static std::string Unir(const std::vector<std::string>& v) {
    std::ostringstream s;
    for(size_t i=0;i<v.size();++i) {if(i)s<<';';s<<v[i];}
    return s.str();
}

static bool Entero(const std::string& x,int& valor) {
    if(x.empty())return false;
    char* fin=NULL;
    long v=std::strtol(x.c_str(),&fin,10);
    if(!fin || *fin!='\0' || v<0 || v>2147483647L)return false;
    valor=(int)v;
    return true;
}

typedef std::tuple<std::string,std::string,std::string,std::string,std::string> ClaveBalance;
typedef std::tuple<int,std::string,std::string,std::string,std::string> ClaveFila;

static void SumarBalance(std::map<ClaveBalance,long long>& total,
        const std::string& clase,const std::string& prod,
        const std::string& destino,const std::string& super,
        const std::string& planta,long long cajas) {
    total[ClaveBalance(clase,prod,destino,super,planta)]+=cajas;
}

static std::string FormatearClave(const ClaveBalance& x) {
    return std::get<0>(x)+"/"+std::get<1>(x)+"/"+std::get<2>(x)+"/"+
           std::get<3>(x)+"/"+std::get<4>(x);
}

static std::string Ruta(const Bolsa3B1::CamionBActivo& b) {
    std::string r;
    for(size_t i=0;i<b.camion.visitaPropuesta.size();++i) {
        if(!r.empty())r+="-";
        r+=b.camion.visitaPropuesta[i];
    }
    if(!r.empty())r+="-";
    return r+b.camion.destino;
}

static void VistaCabecera(const std::string& raiz,
        const FlotaOperativa& f,const Bolsa3B1::FlotaEfectiva& vista) {
    std::ifstream in((raiz+"/transportes-cabecera.txt").c_str());
    std::ofstream out((raiz+"/PREVIEW_transportes-cabecera_3B2.txt").c_str());
    if(!in || !out)throw std::runtime_error("BOLSA 3B2: cabecera no disponible");
    std::string linea;
    if(!std::getline(in,linea))throw std::runtime_error("BOLSA 3B2: cabecera vacia");
    out<<linea<<'\n';
    int conservados=0;
    while(std::getline(in,linea)) {
        const std::vector<std::string> c=Partir(linea);
        int id;
        if(c.size()<5 || !Entero(c[0],id))throw std::runtime_error("BOLSA 3B2: cabecera invalida");
        if(vista.CamionFuenteRetirado(id))continue;
        std::vector<std::string> r=c;
        r[0]=std::to_string(f.IdFinal(id));
        out<<Unir(r)<<'\n';
        ++conservados;
    }
    for(size_t i=0;i<vista.camionesBolsa.size();++i) {
        const Bolsa3B1::CamionBActivo& b=vista.camionesBolsa[i];
        out<<f.bolsas.find(b.idProvisional)->second<<";BOLSA;"
           <<(b.requiereSeparador?"S":"")<<";primario;"
           <<Ruta(b)<<";\n";
    }
    if(conservados!=(int)f.renumeracion.size())
        throw std::runtime_error("BOLSA 3B2: cabecera fisica no concilia");
}

static void VistaDetalle(const std::string& raiz,
        const FlotaOperativa& f,const Bolsa3B1::FlotaEfectiva& vista,
        std::vector<Producto>& productos) {
    std::ifstream in((raiz+"/SalidaDetalle.txt").c_str());
    std::ofstream out((raiz+"/PREVIEW_SalidaDetalle_3B2.txt").c_str());
    if(!in || !out)throw std::runtime_error("BOLSA 3B2: salida detalle no disponible");
    std::string linea;
    if(!std::getline(in,linea))throw std::runtime_error("BOLSA 3B2: detalle vacio");
    out<<linea<<'\n';
    while(std::getline(in,linea)) {
        if(linea.empty())continue;
        std::vector<std::string> c=Partir(linea);
        int id;
        if(c.size()<10 || !Entero(c[0],id))
            throw std::runtime_error("BOLSA 3B2: fila SalidaDetalle invalida");
        if(vista.CamionFuenteRetirado(id))continue;
        c[0]=std::to_string(f.IdFinal(id));
        out<<Unir(c)<<'\n';
    }
    for(size_t i=0;i<vista.camionesBolsa.size();++i) {
        const Bolsa3B1::CamionBActivo& b=vista.camionesBolsa[i];
        const int id=f.bolsas.find(b.idProvisional)->second;
        for(size_t j=0;j<b.camion.recogidas.size();++j) {
            const Bolsa3A::Recogida& r=b.camion.recogidas[j];
            Pallet p=b.camion.carga[j];
            for(size_t k=0;k<p.BC.size();++k) {
                Bunch_cajas& bc=p.BC[k];
                if(bc.getCajas()<=0)continue;
                out<<id<<";primario;"<<p.getid_pallet()<<';'
                   <<bc.getProduct(productos)<<';'<<r.planta<<';'
                   <<b.camion.destino<<';'<<(bc.getSuper()?"S":"")<<';'
                   <<bc.getCajas()<<';'<<b.camion.destino<<';'
                   <<(bc.getCUAD()?"SI":"NO")<<";\n";
            }
        }
    }
}

static void VistaCarga(const std::string& raiz,
        const FlotaOperativa& f,const Bolsa3B1::FlotaEfectiva& vista,
        const std::vector<Familia>& fa) {
    std::ifstream in((raiz+"/CargaCamiones.txt").c_str());
    std::ofstream out((raiz+"/PREVIEW_CargaCamiones_3B2.txt").c_str());
    if(!in || !out)throw std::runtime_error("BOLSA 3B2: carga camiones no disponible");
    std::string linea;
    if(!std::getline(in,linea))throw std::runtime_error("BOLSA 3B2: carga vacia");
    // Columna nueva SOLO en preview: los CamionesB pueden visitar >2 plantas.
    out<<linea.substr(0,linea.find_last_not_of("\r\n")+1)
       <<"DetalleParadasCarga;TagBolsa;\n";
    while(std::getline(in,linea)) {
        if(linea.empty())continue;
        std::vector<std::string> c=Partir(linea);
        int id;
        if(c.size()<11 || !Entero(c[0],id))
            throw std::runtime_error("BOLSA 3B2: CargaCamiones invalido");
        if(vista.CamionFuenteRetirado(id))continue;
        c[0]=std::to_string(f.IdFinal(id));
        out<<Unir(c)<<";;\n";
    }
    for(size_t i=0;i<vista.camionesBolsa.size();++i) {
        const Bolsa3B1::CamionBActivo& b=vista.camionesBolsa[i];
        const int id=f.bolsas.find(b.idProvisional)->second;
        std::map<std::string,std::pair<int,int> > porPlanta;
        for(size_t j=0;j<b.camion.recogidas.size();++j) {
            const bool congelado=Bolsa3B1::Congelado(b.camion.carga[j],fa);
            std::pair<int,int>& v=porPlanta[b.camion.recogidas[j].planta];
            if(congelado)++v.first;
            else ++v.second;
        }
        std::ostringstream detalle;
        int paradas=0;
        for(size_t j=0;j<b.camion.visitaPropuesta.size();++j) {
            const std::string& planta=b.camion.visitaPropuesta[j];
            const std::map<std::string,std::pair<int,int> >::const_iterator it=porPlanta.find(planta);
            if(it==porPlanta.end())continue;
            if(paradas)detalle<<'|';
            detalle<<planta<<" C="<<it->second.first<<" F="<<it->second.second;
            ++paradas;
        }
        if(paradas!=(int)porPlanta.size())
            throw std::runtime_error("BOLSA 3B2: falta una planta en secuencia de recoleccion");
        std::vector<std::pair<int,int> > cargas;
        for(size_t j=0;j<b.camion.visitaPropuesta.size();++j) {
            const std::map<std::string,std::pair<int,int> >::const_iterator it=
                porPlanta.find(b.camion.visitaPropuesta[j]);
            if(it!=porPlanta.end())cargas.push_back(it->second);
        }
        if(cargas.empty())throw std::runtime_error("BOLSA 3B2: bolsa sin pickup");
        out<<id<<";BOLSA;primario;"<<Ruta(b)<<";;"
           <<cargas[0].first<<';'<<cargas[0].second<<';';
        if(cargas.size()>1)out<<cargas[1].first<<';'<<cargas[1].second;
        else out<<';';
        out<<';'<<paradas<<';'<<(b.dummies?1:0)<<';'
           <<detalle.str()<<';'<<b.camion.tag<<";\n";
    }
}

static void VistaDetalle3(const std::string& raiz,
        const FlotaOperativa& f,const Bolsa3B1::FlotaEfectiva& vista,
        std::vector<Producto>& productos) {
    std::ifstream in((raiz+"/SalidaDetalle3.txt").c_str());
    std::ofstream out((raiz+"/PREVIEW_SalidaDetalle3_3B2.txt").c_str());
    std::ofstream auditoria((raiz+"/AUDIT_BALANCE_SALIDADETALLE3_3B2.csv").c_str());
    if(!in || !out || !auditoria)throw std::runtime_error("BOLSA 3B2: detalle3 no disponible");
    std::string linea;
    if(!std::getline(in,linea))throw std::runtime_error("BOLSA 3B2: detalle3 vacio");
    // Conservar el encabezado: el bucle de lectura reutiliza "linea" y,
    // al llegar al EOF, puede dejarla vacia en distintas bibliotecas C++.
    const std::string encabezado=linea;
    const std::vector<std::string> cab=Partir(linea);
    if(cab.size()<6 || cab[0]!="IdCamion" || cab[1]!="TipoViaje")
        throw std::runtime_error("BOLSA 3B2: columnas detalle3 inesperadas");
    std::map<std::string,size_t> plantaCol;
    for(size_t i=5;i<cab.size();++i)if(!cab[i].empty())plantaCol[cab[i]]=i;
    if(plantaCol.empty())throw std::runtime_error("BOLSA 3B2: no hay columnas de plantas");
    std::map<ClaveBalance,long long> antes,despues;
    std::map<ClaveFila,std::map<std::string,long long> > filas;
    size_t filasFuente=0;
    while(std::getline(in,linea)) {
        if(linea.empty())continue;
        const std::vector<std::string> c=Partir(linea);
        int id;
        if(c.size()<cab.size() || !Entero(c[0],id))
            throw std::runtime_error("BOLSA 3B2: fila detalle3 invalida");
        const bool fuente=vista.CamionFuenteRetirado(id);
        if(fuente)++filasFuente;
        for(std::map<std::string,size_t>::const_iterator it=plantaCol.begin();it!=plantaCol.end();++it) {
            const std::string& valor=c[it->second];
            if(valor.empty())continue;
            int cajas=0;
            if(!Entero(valor,cajas))throw std::runtime_error("BOLSA 3B2: cajas no enteras");
            if(cajas<=0)continue;
            SumarBalance(antes,c[1],c[2],c[3],c[4],it->first,cajas);
            if(fuente)continue;
            SumarBalance(despues,c[1],c[2],c[3],c[4],it->first,cajas);
            filas[ClaveFila(f.IdFinal(id),c[1],c[2],c[3],c[4])][it->first]+=cajas;
        }
    }
    for(size_t i=0;i<vista.camionesBolsa.size();++i) {
        const Bolsa3B1::CamionBActivo& b=vista.camionesBolsa[i];
        const int id=f.bolsas.find(b.idProvisional)->second;
        for(size_t j=0;j<b.camion.recogidas.size();++j) {
            const Bolsa3A::Recogida& recogida=b.camion.recogidas[j];
            if(plantaCol.count(recogida.planta)==0)
                throw std::runtime_error("BOLSA 3B2: planta no incluida en Detalle3: "+recogida.planta);
            Pallet p=b.camion.carga[j];
            if(p.getid_pallet()!=recogida.idPallet)
                throw std::runtime_error("BOLSA 3B2: inventario pickup no coincide");
            for(size_t k=0;k<p.BC.size();++k) {
                Bunch_cajas& bc=p.BC[k];
                const long long cajas=bc.getCajas();
                if(cajas<=0)continue;
                const std::string super=bc.getSuper()?"S":"";
                const std::string prod=bc.getProduct(productos);
                SumarBalance(despues,"primario",prod,b.camion.destino,super,recogida.planta,cajas);
                filas[ClaveFila(id,"primario",prod,b.camion.destino,super)][recogida.planta]+=cajas;
            }
        }
    }
    auditoria<<"TipoViaje;Material;Destino;Super;Planta;Antes;Despues;Diferencia;Estado\n";
    std::set<ClaveBalance> claves;
    for(std::map<ClaveBalance,long long>::const_iterator it=antes.begin();it!=antes.end();++it)claves.insert(it->first);
    for(std::map<ClaveBalance,long long>::const_iterator it=despues.begin();it!=despues.end();++it)claves.insert(it->first);
    size_t desajustes=0;
    for(std::set<ClaveBalance>::const_iterator it=claves.begin();it!=claves.end();++it) {
        const long long x=antes[*it],y=despues[*it];
        const bool ok=x==y;
        if(!ok)++desajustes;
        auditoria<<std::get<0>(*it)<<';'<<std::get<1>(*it)<<';'
                 <<std::get<2>(*it)<<';'<<std::get<3>(*it)<<';'
                 <<std::get<4>(*it)<<';'<<x<<';'<<y<<';'<<(y-x)
                 <<';'<<(ok?"OK":"ERROR")<<'\n';
    }
    if(desajustes)throw std::runtime_error("BOLSA 3B2: SalidaDetalle3 no conserva "+
        std::to_string(desajustes)+" combinaciones origen/producto/destino (ver AUDIT_BALANCE...)");
    out<<encabezado<<'\n';
    for(std::map<ClaveFila,std::map<std::string,long long> >::const_iterator it=filas.begin();it!=filas.end();++it) {
        out<<std::get<0>(it->first)<<';'<<std::get<1>(it->first)<<';'
           <<std::get<2>(it->first)<<';'<<std::get<3>(it->first)<<';'
           <<std::get<4>(it->first);
        for(size_t col=5;col<cab.size();++col) {
            out<<';';
            const std::map<std::string,long long>::const_iterator p=it->second.find(cab[col]);
            if(p!=it->second.end() && p->second>0)out<<p->second;
        }
        out<<'\n';
    }
    std::cout<<"[BOLSA 3B2] Detalle3 PREVIEW conciliado: "<<claves.size()
             <<" combinaciones; "<<filasFuente<<" filas de fuentes retiradas.\n";
}

static void GuardarMapa(const std::string& raiz,const FlotaOperativa& f,
                       const Bolsa3B1::FlotaEfectiva& vista) {
    std::ofstream out((raiz+"/AUDIT_RENUMERACION_CAMIONES_BOLSA_3B2.csv").c_str());
    if(!out)throw std::runtime_error("BOLSA 3B2: no se puede crear mapeo");
    out<<"IDOriginal;IDFinal;Tipo;TagBolsa;Estado\n";
    for(std::map<int,int>::const_iterator it=f.renumeracion.begin();it!=f.renumeracion.end();++it)
        out<<it->first<<';'<<it->second<<";NORMAL;;CONSERVADO\n";
    for(std::set<int>::const_iterator it=vista.fuentesRetiradas.begin();it!=vista.fuentesRetiradas.end();++it)
        out<<*it<<";;FUENTE_BOLSA;;RETIRADO\n";
    for(std::map<int,int>::const_iterator it=f.bolsas.begin();it!=f.bolsas.end();++it)
        out<<it->first<<';'<<it->second<<";BOLSA;"<<f.tags.find(it->second)->second<<";NUEVO\n";
}

static void GenerarPreview(const std::string& raiz,std::vector<Edge>& edges,
       std::vector<Producto>& productos,const std::vector<Familia>& fa,
       const Bolsa3B1::FlotaEfectiva& vista) {
    if(!vista.activa)return;
    const FlotaOperativa flota=Numerar(vista,edges);
    GuardarMapa(raiz,flota,vista);
    VistaCabecera(raiz,flota,vista);
    VistaDetalle(raiz,flota,vista,productos);
    VistaDetalle3(raiz,flota,vista,productos);
    VistaCarga(raiz,flota,vista,fa);
    // Los esquemas historicos de CargaCamiones solo distinguen dos paradas.
    // La vista extendida prueba los recorridos multiorigen explicitamente.
    // El itinerario temporal/costos se incorporan al compromiso definitivo.
    std::ofstream estado((raiz+"/AUDIT_ETAPA3B2_ESTADO.csv").c_str());
    if(!estado)throw std::runtime_error("BOLSA 3B2: no se pudo crear estado");
    estado<<"Indicador;Valor;Estado\n"
          <<"CamionesAntes;"<<flota.originales<<";OK\n"
          <<"CamionesRetirados;"<<flota.retirados<<";OK\n"
          <<"CamionesBolsaNuevos;"<<flota.incorporados<<";OK\n"
          <<"CamionesFinales;"<<flota.finales<<";OK\n"
          <<"RenumeracionFisica;SI;PREVIEW\n"
          <<"SaldoDetalle3;CONSERVADO;OK\n"
          <<"TransportesCabecera;PREVIEW;PENDIENTE_COMMIT\n"
          <<"SalidaDetalle;PREVIEW;PENDIENTE_COMMIT\n"
          <<"CargaCamiones;PREVIEW_EXTENDIDO;PENDIENTE_COMMIT\n"
          <<"HorariosCostosIndicadores;NO_RECALCULADOS;PENDIENTE\n"
          <<"ArchivosCanonicos;SIN_CAMBIOS;OK\n";
    std::cout<<"[BOLSA ETAPA 3B2] Flota operativa candidata "<<flota.finales
             <<" camiones. Salidas PREVIEW; los SAP originales no se reemplazan aun.\n";
}

} // namespace Bolsa3B2
#endif

// ========================================================================
// SECCION: CamionesBolsaCierreV3C1.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_CAMIONES_BOLSA_CIERRE_V3C1_HPP
#define AGROSUPER_CAMIONES_BOLSA_CIERRE_V3C1_HPP

// ETAPA 3C.1. Juego operacional CANDIDATO, aislado de los nombres canonicos.
// No se publican horarios, costos ni indicadores anteriores al reemplazo.
// La identidad del camion fisico se valida en cuatro archivos relacionados.
#include <filesystem>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>


#include "RutasArchivosSinCarpetas.hpp"

namespace Bolsa3C1 {

static void CrearDirectorio(const std::string& dir) {
    // Alias de etapa por prefijo de archivo. No crear carpeta fisica.
    RutasArchivosSinCarpetas::VerificarEtapa(dir);
}

static void Copiar(const std::string& origen,const std::string& destino) {
    std::ifstream in(origen.c_str(),std::ios::binary);
    if(!in)throw std::runtime_error("BOLSA 3C1: no se puede abrir archivo de ORIGEN: "+origen);
    std::ofstream out(destino.c_str(),std::ios::binary|std::ios::trunc);
    if(!out)throw std::runtime_error("BOLSA 3C1: no se puede crear archivo de DESTINO: "+destino);
    out<<in.rdbuf();
    out.flush();
    if(!out)throw std::runtime_error("BOLSA 3C1: error al escribir archivo de DESTINO: "+destino);
}

static int Id(const std::vector<std::string>& c,const char* archivo) {
    int id=-1;
    if(c.empty() || !Bolsa3B2::Entero(c[0],id) || id<=0)
        throw std::runtime_error(std::string("BOLSA 3C1: ID invalido en ")+archivo);
    return id;
}

static long long Cajas(const std::string& x,const char* archivo) {
    int v=0;
    if(!Bolsa3B2::Entero(x,v))
        throw std::runtime_error(std::string("BOLSA 3C1: cajas invalidas en ")+archivo);
    return v;
}

static std::map<int,const Bolsa3B1::CamionBActivo*> IndiceBolsas(
    const Bolsa3B2::FlotaOperativa& f,const Bolsa3B1::FlotaEfectiva& vista) {
    std::map<int,const Bolsa3B1::CamionBActivo*> bolsas;
    for(size_t i=0;i<vista.camionesBolsa.size();++i) {
        const Bolsa3B1::CamionBActivo& b=vista.camionesBolsa[i];
        const std::map<int,int>::const_iterator id=f.bolsas.find(b.idProvisional);
        if(id==f.bolsas.end() || !bolsas.insert(std::make_pair(id->second,&b)).second)
            throw std::runtime_error("BOLSA 3C1: identificador bolsa duplicado");
    }
    return bolsas;
}

static std::set<int> VerificarFlota(const std::string& dir,
    const Bolsa3B2::FlotaOperativa& f,
    const std::map<int,const Bolsa3B1::CamionBActivo*>& bolsas,
    const std::string& archivo,bool cabecera) {
    std::ifstream in((RutasArchivosSinCarpetas::Archivo(dir,archivo)).c_str());
    std::string linea;
    if(!in || !std::getline(in,linea))
        throw std::runtime_error("BOLSA 3C1: archivo fisico vacio: "+archivo);
    if(cabecera && linea.find("CorrCamion;TipoCamion;")!=0)
        throw std::runtime_error("BOLSA 3C1: cabecera transportes inesperada");
    if(!cabecera && linea.find("IDcamion;Tipo;")!=0)
        throw std::runtime_error("BOLSA 3C1: encabezado CargaCamiones inesperado");
    std::set<int> ids;
    int cantidadBolsa=0;
    while(std::getline(in,linea)) {
        if(linea.empty())continue;
        const std::vector<std::string> c=Bolsa3B2::Partir(linea);
        if(c.size()<(cabecera?5u:13u))
            throw std::runtime_error("BOLSA 3C1: columnas insuficientes en "+archivo);
        const int id=Id(c,archivo.c_str());
        if(id>f.finales || !ids.insert(id).second)
            throw std::runtime_error("BOLSA 3C1: ID fuera de flota o repetido en "+archivo);
        const std::map<int,const Bolsa3B1::CamionBActivo*>::const_iterator it=bolsas.find(id);
        const bool esBolsa=it!=bolsas.end();
        if((c[1]=="BOLSA")!=esBolsa)
            throw std::runtime_error("BOLSA 3C1: tipo de camion incorrecto en "+archivo);
        if(!esBolsa)continue;
        ++cantidadBolsa;
        const Bolsa3B1::CamionBActivo& b=*it->second;
        const std::string ruta=Bolsa3B2::Ruta(b);
        if((cabecera?c[4]:c[3])!=ruta)
            throw std::runtime_error("BOLSA 3C1: recorrido inconsistente: "+b.camion.tag);
        if(cabecera) {
            if(c[2]!=(b.requiereSeparador?"S":""))
                throw std::runtime_error("BOLSA 3C1: separador inconsistente: "+b.camion.tag);
        } else {
            int paradas=-1,dummies=-1;
            if(!Bolsa3B2::Entero(c[9],paradas) || !Bolsa3B2::Entero(c[10],dummies)
                || paradas!=(int)b.camion.visitaPropuesta.size() || dummies!=b.dummies
                || c[12]!=b.camion.tag)
                throw std::runtime_error("BOLSA 3C1: carga/paradas/dummy/tag inconsistentes: "+b.camion.tag);
        }
    }
    if((int)ids.size()!=f.finales || cantidadBolsa!=(int)bolsas.size())
        throw std::runtime_error("BOLSA 3C1: faltan camiones en "+archivo);
    for(int id=1;id<=f.finales;++id)
        if(ids.count(id)==0)throw std::runtime_error("BOLSA 3C1: numeracion no consecutiva");
    return ids;
}

// Conciliacion en memoria. Nunca se escribe auditoria en rutas de etapa
// que son prefijos de archivo (no carpetas fisicas).
static void VerificarCajas(const std::string& dir,
    const std::set<int>& ids,
    const std::map<int,const Bolsa3B1::CamionBActivo*>& bolsas) {
    std::map<int,long long> detalle,detalle3,original,cuadratura;
    {
        std::ifstream in((RutasArchivosSinCarpetas::Archivo(dir,"SalidaDetalle.txt")).c_str());
        std::string linea;
        if(!in || !std::getline(in,linea) || linea.find("IdCamion;")!=0)
            throw std::runtime_error("BOLSA 3C1: SalidaDetalle no disponible");
        while(std::getline(in,linea)) {
            if(linea.empty())continue;
            const std::vector<std::string> c=Bolsa3B2::Partir(linea);
            if(c.size()<10)throw std::runtime_error("BOLSA 3C1: columnas SalidaDetalle");
            const int id=Id(c,"SalidaDetalle");
            if(ids.count(id)==0)throw std::runtime_error("BOLSA 3C1: detalle con camion inexistente");
            const long long cajas=Cajas(c[7],"SalidaDetalle");
            detalle[id]+=cajas;
            if(bolsas.count(id)) {
                if(c[9]=="SI")cuadratura[id]+=cajas;
                else if(c[9]=="NO")original[id]+=cajas;
                else throw std::runtime_error("BOLSA 3C1: cuadratura no clasificada");
            }
        }
    }
    {
        std::ifstream in((RutasArchivosSinCarpetas::Archivo(dir,"SalidaDetalle3.txt")).c_str());
        std::string linea;
        if(!in || !std::getline(in,linea) || linea.find("IdCamion;TipoViaje;")!=0)
            throw std::runtime_error("BOLSA 3C1: SalidaDetalle3 no disponible");
        const size_t columnas=Bolsa3B2::Partir(linea).size();
        while(std::getline(in,linea)) {
            if(linea.empty())continue;
            const std::vector<std::string> c=Bolsa3B2::Partir(linea);
            if(c.size()<columnas)throw std::runtime_error("BOLSA 3C1: columnas SalidaDetalle3");
            const int id=Id(c,"SalidaDetalle3");
            if(ids.count(id)==0)throw std::runtime_error("BOLSA 3C1: detalle3 con camion inexistente");
            for(size_t j=5;j<columnas;++j)
                if(!c[j].empty())detalle3[id]+=Cajas(c[j],"SalidaDetalle3");
        }
    }
    for(std::map<int,const Bolsa3B1::CamionBActivo*>::const_iterator it=bolsas.begin();it!=bolsas.end();++it) {
        const int id=it->first;
        const Bolsa3B1::CamionBActivo& b=*it->second;
        const bool ok=std::fabs((double)original[id]-b.camion.cajasOriginales)<1e-6 &&
            std::fabs((double)cuadratura[id]-b.camion.cajasCuadratura)<1e-6 &&
            detalle[id]==detalle3[id] &&
            std::fabs((double)detalle[id]-(b.camion.cajasOriginales+b.camion.cajasCuadratura))<1e-6;
        if(!ok)throw std::runtime_error("BOLSA 3C1: cajas de camion bolsa no concilian: "+b.camion.tag);
    }
    // La exportacion historica puede contar pallets en distintos tramos
    // de manera diferente; NO se equiparan indiscriminadamente los totales
    // de SalidaDetalle y SalidaDetalle3 para camiones normales.
}

static void Preparar(const std::string& raiz,std::vector<Edge>& edges,
                     const Bolsa3B1::FlotaEfectiva& vista) {
    if(!vista.activa)return;
    const Bolsa3B2::FlotaOperativa f=Bolsa3B2::Numerar(vista,edges);
    const std::map<int,const Bolsa3B1::CamionBActivo*> bolsas=IndiceBolsas(f,vista);
    const std::string dir=RutasArchivosSinCarpetas::Etapa(raiz,"SALIDAS_BOLSA_ETAPA3C1");
    CrearDirectorio(dir);
    Copiar(raiz+"/PREVIEW_transportes-cabecera_3B2.txt",RutasArchivosSinCarpetas::Archivo(dir,"transportes-cabecera.txt"));
    Copiar(raiz+"/PREVIEW_CargaCamiones_3B2.txt",RutasArchivosSinCarpetas::Archivo(dir,"CargaCamiones.txt"));
    Copiar(raiz+"/PREVIEW_SalidaDetalle_3B2.txt",RutasArchivosSinCarpetas::Archivo(dir,"SalidaDetalle.txt"));
    Copiar(raiz+"/PREVIEW_SalidaDetalle3_3B2.txt",RutasArchivosSinCarpetas::Archivo(dir,"SalidaDetalle3.txt"));
    // Estos dos archivos no contienen identificadores fisicos de camion;
    // su demanda queda invariante con el reemplazo.
    Copiar(raiz+"/SalidaDetalle2.txt",RutasArchivosSinCarpetas::Archivo(dir,"SalidaDetalle2.txt"));
    Copiar(raiz+"/venta-traslado.txt",RutasArchivosSinCarpetas::Archivo(dir,"venta-traslado.txt"));
    const std::set<int> ids=VerificarFlota(dir,f,bolsas,"transportes-cabecera.txt",true);
    if(VerificarFlota(dir,f,bolsas,"CargaCamiones.txt",false)!=ids)
        throw std::runtime_error("BOLSA 3C1: cabecera y carga muestran flotas diferentes");
    VerificarCajas(dir,ids,bolsas);
    std::cout<<"[BOLSA ETAPA 3C1] "<<f.finales<<" camiones, "<<bolsas.size()
             <<" bolsas; seis archivos candidatos y auditoria OK."
             <<" Canonicos sin cambios.\n";
}

} // namespace Bolsa3C1
#endif

// ========================================================================
// SECCION: CamionesBolsaIndicadoresV3C2.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_CAMIONES_BOLSA_INDICADORES_V3C2_HPP
#define AGROSUPER_CAMIONES_BOLSA_INDICADORES_V3C2_HPP

// 3C.2: indicadores sobre la flota FISICA tras sustituir los camiones fuente.
// No modifica Edge, las variables MIP, la carga ni el agendamiento. Se publica
// exclusivamente en una carpeta candidata, despues de las verificaciones 3C1.
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>
#include "CamionesBolsaTarifas.hpp"

#include "RutasArchivosSinCarpetas.hpp"

#include "AuditoriaSinArchivos.hpp"

namespace Bolsa3C2 {

// PARAMETROS: la tarifa (por tramo) y las cotas referenciales de la bolsa
// son decisiones independientes. 26P puede cambiarse sin editar paths.h.
static const char* const TARIFA_CAMION_BOLSA = BolsaTarifas::TIPO_BOLSA;
static const char* const CARPETA_CANDIDATA = "SALIDAS_BOLSA_ETAPA3C2";
static const double EPS = 1e-5;

struct Valores {
    double costo, kg, pallets, capacidadKg, capacidadPallets;
    int pasos;
    Valores() : costo(0),kg(0),pallets(0),capacidadKg(0),capacidadPallets(0),pasos(0) {}
    void Agregar(const Valores& x) {
        costo+=x.costo;kg+=x.kg;pallets+=x.pallets;
        capacidadKg+=x.capacidadKg;capacidadPallets+=x.capacidadPallets;
        pasos+=x.pasos;
    }
};
struct Arco {
    Valores primario, interplanta;
    int tipoOrigen, tipoDestino;
    Arco() : tipoOrigen(-1),tipoDestino(-1) {}
    Valores Total() const {Valores v=primario;v.Agregar(interplanta);return v;}
};
typedef std::pair<std::string,std::string> ClaveArco;
typedef std::tuple<std::string,std::string,bool> ClaveServicio;
typedef BolsaTarifas::Clave ClaveTarifa;

struct Vista {
    std::map<ClaveArco,Arco> arcos;
    std::vector<ClaveArco> orden;
    std::set<int> camionesConservados;
    std::map<ClaveServicio,double> despachado;
    std::map<ClaveServicio,double> registrado;
    double costoBolsa,kgFinalBolsa,cajasDespachadas;
    int tramosBolsa,avisosServicio;
    Vista() : costoBolsa(0),kgFinalBolsa(0),cajasDespachadas(0),
              tramosBolsa(0),avisosServicio(0) {}
};

static std::string Ruta(const std::string& dir,const std::string& archivo) {
    return RutasArchivosSinCarpetas::Archivo(dir,archivo);
}
static std::ofstream Abrir(const std::string& dir,const std::string& nombre) {
    std::ofstream out(Ruta(dir,nombre).c_str());
    if(!out)throw std::runtime_error("BOLSA 3C2: no se pudo abrir "+nombre);
    out<<std::fixed;
    return out;
}
static double Division(double a,double b) {return b>EPS?a/b:0.0;}
static void Razon(std::ostream& out,double a,double b) {
    if(b>EPS)out<<std::setprecision(3)<<a/b;
    else out<<"--";
    out<<';';
}
static const std::string Archivos[16] = {
    "IndicadorCostosDistribucion.txt", "IndicadorCostosDistribucionInterplanta.txt",
    "IndicadorCostosDistribucionPrimario.txt", "IndicadorInFullKilos.txt",
    "IndicadorInFullKilosInterplanta.txt", "IndicadorInFullKilosPrimario.txt",
    "IndicadorInFullPallets.txt", "IndicadorInFullPalletsInterplanta.txt",
    "IndicadorInFullPalletsPrimario.txt", "IndicadorInNivelServicio.txt",
    "IndicadorInNivelServicioNodo.txt", "IndicadorRatioCostosKilos.txt",
    "IndicadorVisitaNodosPlanta.txt", "IndicadorCargaNodosPlanta.txt",
    "IndicadorCamionesNodosPlanta.txt", "IndicadoresGlobales.txt"
};

static void Insertar(Vista& vista,const ClaveArco& c,int tv,int tw,
                     const Valores& v,bool interplanta) {
    std::map<ClaveArco,Arco>::iterator it=vista.arcos.find(c);
    if(it==vista.arcos.end()) {
        vista.orden.push_back(c);
        it=vista.arcos.insert(std::make_pair(c,Arco())).first;
        it->second.tipoOrigen=tv;it->second.tipoDestino=tw;
    } else if(it->second.tipoOrigen!=tv || it->second.tipoDestino!=tw)
        throw std::runtime_error("BOLSA 3C2: clases incompatibles en arco "+c.first+"-"+c.second);
    if(interplanta)it->second.interplanta.Agregar(v);
    else it->second.primario.Agregar(v);
}

static std::map<ClaveTarifa,double> LeerTarifas(const ImportPython& datos) {
    return BolsaTarifas::Leer(datos);
}

static Valores TramoCamion(Camion& cam,Edge& edge,
                          std::vector<Producto>& productos) {
    Valores v;
    if(!edge.buscarCostT(cam.get_stype(),v.costo))
        throw std::runtime_error("BOLSA 3C2: falta tarifa camion "+cam.get_stype());
    v.capacidadKg=cam.capacK;v.capacidadPallets=cam.capacP;
    v.pasos=1;
    for(size_t p=0;p<cam.carga.size();++p) {
        Pallet& pal=cam.carga[p];
        pal.OcupPesoCuad(productos);
        v.kg+=pal.peso;
        v.pallets+=pal.ocupacion; // NO es numero de posiciones fisicas
    }
    return v;
}

static Vista ConstruirArcos(std::vector<Edge>& edges,
                          std::vector<Node>& nodes,
                          std::vector<Producto>& productos,
                          const Bolsa3B1::FlotaEfectiva& flota,
                          const Bolsa3B2::FlotaOperativa& final,
                          const std::string& raiz,
                          const ImportPython& datos) {
    Vista vista;
    const std::map<ClaveTarifa,double> tarifas=LeerTarifas(datos);
    // Las tarifas de bolsa pueden describir tramos fuera de los arcos MIP.
    // Por eso se consultan en dataCV y no en el indice de Edge.
    std::map<std::string,int> tipos;
    for(size_t n=0;n<nodes.size();++n)tipos[nodes[n].get_cod()]=nodes[n].get_type();
    std::set<std::pair<size_t,int> > vistos;
    for(size_t e=0;e<edges.size();++e) {
        Edge& arco=edges[e];
        const std::string origen=nodes[arco.v()].get_cod();
        const std::string destino=nodes[arco.w()].get_cod();
        const ClaveArco clave(origen,destino);
        const int tiposV=nodes[arco.v()].get_type(), tiposW=nodes[arco.w()].get_type();
        // Registrar el orden de arcos del codigo anterior, incluso si quedan
        // sin flota; solo se imprimiran aquellos con viajes efectivos.
        const Valores vacio;
        Insertar(vista,clave,tiposV,tiposW,vacio,false);
        for(size_t t=0;t<arco.CamionesD.size();++t) {
            Camion& cam=arco.CamionesD[t];
            if(flota.CamionFuenteRetirado(cam.get_idc()))continue;
            if(!vistos.insert(std::make_pair(e,cam.get_idc())).second)
                throw std::runtime_error("BOLSA 3C2: camion duplicado dentro de arco");
            vista.camionesConservados.insert(cam.get_idc());
            const bool inter=(tiposV==1 && tiposW==1);
            Insertar(vista,clave,tiposV,tiposW,TramoCamion(cam,arco,productos),inter);
        }
        for(size_t grupo=0;grupo<arco.Camiones2.size();++grupo)
            for(size_t t=0;t<arco.Camiones2[grupo].size();++t) {
                Camion& cam=arco.Camiones2[grupo][t];
                if(flota.CamionFuenteRetirado(cam.get_idc()))continue;
                if(!vistos.insert(std::make_pair(e,cam.get_idc())).second)
                    throw std::runtime_error("BOLSA 3C2: y2 duplicado dentro de arco");
                vista.camionesConservados.insert(cam.get_idc());
                Insertar(vista,clave,tiposV,tiposW,TramoCamion(cam,arco,productos),false);
            }
        for(size_t grupo=0;grupo<arco.CamionesS.size();++grupo)
            for(size_t t=0;t<arco.CamionesS[grupo].size();++t) {
                Camion& cam=arco.CamionesS[grupo][t];
                if(flota.CamionFuenteRetirado(cam.get_idc()))continue;
                if(!vistos.insert(std::make_pair(e,cam.get_idc())).second)
                    throw std::runtime_error("BOLSA 3C2: ys duplicado dentro de arco");
                vista.camionesConservados.insert(cam.get_idc());
                Insertar(vista,clave,tiposV,tiposW,TramoCamion(cam,arco,productos),false);
            }
    }
    if(vista.camionesConservados.size()!=final.renumeracion.size())
        throw std::runtime_error("BOLSA 3C2: flota conservada no coincide con 3B2");

    Agrosuper::AuditoriaSinArchivos audit;
    audit<<"CamionFinal;Tag;Tramo;Origen;Destino;PalletsRealesAcumulados;UsoPalletEquivalente;KilosAcumulados;CapacidadReferencialPallets;CapacidadReferencialKilos;Tarifa26P;Estado\n";
    for(size_t i=0;i<flota.camionesBolsa.size();++i) {
        const Bolsa3B1::CamionBActivo& b=flota.camionesBolsa[i];
        const int id=final.bolsas.at(b.idProvisional);
        const std::vector<std::string>& visitas=b.camion.visitaPropuesta;
        if(visitas.empty())throw std::runtime_error("BOLSA 3C2: bolsa sin visitas");
        std::set<size_t> recogidas;
        double kilos=0,equivalentes=0;
        for(size_t t=0;t<visitas.size();++t) {
            const std::string& origen=visitas[t];
            const std::string destino=(t+1<visitas.size()?visitas[t+1]:b.camion.destino);
            for(size_t j=0;j<b.camion.recogidas.size();++j) {
                if(b.camion.recogidas[j].planta!=origen)continue;
                if(!recogidas.insert(j).second)throw std::runtime_error("BOLSA 3C2: pickup duplicado");
                Pallet p=b.camion.carga[j];
                p.OcupPesoCuad(productos);
                kilos+=p.peso;equivalentes+=p.ocupacion;
            }
            if(recogidas.empty())throw std::runtime_error("BOLSA 3C2: tramo inicial vacio");
            const ClaveArco clave(origen,destino);
            if(origen.size()<3 || destino.size()<3)
                throw std::runtime_error("BOLSA 3C2: codigo de nodo invalido");
            const ClaveTarifa clavePrecio(origen.substr(2),destino.substr(2),TARIFA_CAMION_BOLSA);
            const std::map<ClaveTarifa,double>::const_iterator precio=tarifas.find(clavePrecio);
            if(precio==tarifas.end())
                throw std::runtime_error("BOLSA 3C2: falta tarifa "+std::string(TARIFA_CAMION_BOLSA)+
                                         " para bolsa "+origen+"-"+destino);
            Valores v;
            v.costo=precio->second;v.kg=kilos;v.pallets=equivalentes;
            v.capacidadKg=BolsaEntradaV1::CAP_KILOS_BOLSA_REFERENCIAL;
            v.capacidadPallets=BolsaEntradaV1::CAP_PALLETS_BOLSA_REFERENCIAL;
            v.pasos=1;
            if(tipos.count(origen)==0 || tipos.count(destino)==0 || tipos[origen]!=1)
                throw std::runtime_error("BOLSA 3C2: nodos de ruta de bolsa invalidos");
            // Todo recorrido de bolsa es primario, incluso las visitas p-p.
            Insertar(vista,clave,tipos[origen],tipos[destino],v,false);
            vista.costoBolsa+=v.costo;vista.tramosBolsa++;
            audit<<id<<';'<<b.camion.tag<<';'<<t+1<<';'<<origen<<';'<<destino<<';'
                 <<recogidas.size()<<';'<<std::setprecision(6)<<equivalentes<<';'
                 <<kilos<<';'<<v.capacidadPallets<<';'<<v.capacidadKg<<';'
                 <<std::setprecision(0)<<v.costo<<";OK\n";
        }
        if(recogidas.size()!=b.camion.recogidas.size() ||
           std::fabs(kilos-b.camion.kilos)>EPS)
            throw std::runtime_error("BOLSA 3C2: inventario recorrido no concilia "+b.camion.tag);
        vista.kgFinalBolsa+=kilos;
    }
    return vista;
}

struct Globales {
    double costo[3], usoK[3], capK[3], usoP[3], capP[3];
    double atendidas,demanda,visitas,rutas,entradaKg,salidaKg,entradaCam,salidaCam;
    Globales() : atendidas(0),demanda(0),visitas(0),rutas(0),
                 entradaKg(0),salidaKg(0),entradaCam(0),salidaCam(0) {
        for(int k=0;k<3;++k)costo[k]=usoK[k]=capK[k]=usoP[k]=capP[k]=0;
    }
};

static void IndicadoresArcos(const Vista& vista,const std::string& dir,
                             Globales& g) {
    std::ofstream costo[3] = {Abrir(dir,Archivos[0]),Abrir(dir,Archivos[1]),
                              Abrir(dir,Archivos[2])};
    std::ofstream kilos[3] = {Abrir(dir,Archivos[3]),Abrir(dir,Archivos[4]),
                              Abrir(dir,Archivos[5])};
    std::ofstream pallets[3] = {Abrir(dir,Archivos[6]),Abrir(dir,Archivos[7]),
                                Abrir(dir,Archivos[8])};
    const char* headerC="CodigoNodoOrigen;CodigoNodoDestino;Cvariable; \n";
    const char* headerK="CodigoNodoOrigen;CodigoNodoDestino;UsoKilos;CapacidadKilos;UsoKilos/CapacidadKilos;\n";
    const char* headerP="CodigoNodoOrigen;CodigoNodoDestino;UsoPallets;CapacidadPallets;UsoPallets/CapacidadPallets;\n";
    for(int i=0;i<3;++i){costo[i]<<headerC;kilos[i]<<headerK;pallets[i]<<headerP;}
    std::ofstream ratio=Abrir(dir,Archivos[11]);
    ratio<<"CodigoOrigen;CodigoDestino;CVar;Tkilos;CVar/Tkilos;\n";
    for(size_t i=0;i<vista.orden.size();++i) {
        const ClaveArco& clave=vista.orden[i];
        const Arco& a=vista.arcos.at(clave);
        const Valores v[3]={a.Total(),a.interplanta,a.primario};
        const bool esInter=(a.tipoOrigen==1 && a.tipoDestino==1);
        if(v[0].pasos==0)continue;
        for(int grupo=0;grupo<3;++grupo) {
            if(grupo==1 && !esInter)continue;
            const Valores& x=v[grupo];
            g.costo[grupo]+=x.costo;
            g.usoK[grupo]+=x.kg;g.capK[grupo]+=x.capacidadKg;
            g.usoP[grupo]+=x.pallets;g.capP[grupo]+=x.capacidadPallets;
            if(x.costo>0) costo[grupo]<<clave.first<<';'<<clave.second<<';'
                <<std::setprecision(0)<<x.costo<<";\n";
            kilos[grupo]<<clave.first<<';'<<clave.second<<';'
                <<std::setprecision(2)<<x.kg<<';'
                <<std::setprecision(0)<<x.capacidadKg<<';';
            Razon(kilos[grupo],x.kg,x.capacidadKg);kilos[grupo]<<'\n';
            pallets[grupo]<<clave.first<<';'<<clave.second<<';'
                <<std::setprecision(3)<<x.pallets<<';'
                <<std::setprecision(0)<<x.capacidadPallets<<';';
            Razon(pallets[grupo],x.pallets,x.capacidadPallets);pallets[grupo]<<'\n';
        }
        if(v[0].kg>EPS) {
            ratio<<clave.first<<';'<<clave.second<<';'
                 <<std::setprecision(0)<<v[0].costo<<';'
                 <<std::setprecision(3)<<v[0].kg<<';';
            Razon(ratio,v[0].costo,v[0].kg);ratio<<'\n';
        }
    }
    if(std::fabs(g.costo[0]-g.costo[1]-g.costo[2])>0.01 ||
       std::fabs(g.usoK[0]-g.usoK[1]-g.usoK[2])>EPS ||
       std::fabs(g.usoP[0]-g.usoP[1]-g.usoP[2])>EPS)
        throw std::runtime_error("BOLSA 3C2: primario e interplanta no suman total");
}

static void IndicadoresServicio(const std::string& dir,
                                const std::string& raiz,
                                std::vector<Node>& nodes,
                                Globales& g,Vista& vista) {
    std::ifstream detalle(Ruta(dir,"SalidaDetalle3.txt").c_str());
    std::string linea;
    if(!detalle || !std::getline(detalle,linea) ||
       linea.find("IdCamion;TipoViaje;")!=0)
        throw std::runtime_error("BOLSA 3C2: no se puede leer demanda efectiva");
    std::map<ClaveServicio,double> enviados;
    while(std::getline(detalle,linea)) {
        if(linea.empty())continue;
        const std::vector<std::string> campos=Bolsa3B2::Partir(linea);
        if(campos.size()<6)throw std::runtime_error("BOLSA 3C2: detalle3 truncado");
        if(campos[3].substr(0,2)!="Su" && campos[3].substr(0,2)!="Ve")continue;
        double cajas=0;
        for(size_t i=5;i<campos.size();++i) {
            if(campos[i].empty())continue;
            int n=0;
            if(!Bolsa3B2::Entero(campos[i],n))
                throw std::runtime_error("BOLSA 3C2: cajas invalidas en detalle3");
            cajas+=n;
        }
        enviados[ClaveServicio(campos[3],campos[2],campos[4]=="S")]+=cajas;
    }
    std::map<ClaveServicio,double> demandaPorClase;
    std::map<std::pair<std::string,std::string>,std::set<bool> > clases;
    for(size_t n=0;n<nodes.size();++n)if(nodes[n].get_type()==2)
        for(size_t j=0;j<nodes[n].demanda.size();++j) {
            const Prod_parts& d=nodes[n].demanda[j];
            demandaPorClase[ClaveServicio(nodes[n].get_cod(),d.Codigo,d.Supermercado)]+=d.amount;
            clases[std::make_pair(nodes[n].get_cod(),d.Codigo)].insert(d.Supermercado);
        }
    Agrosuper::AuditoriaSinArchivos avisos;
    avisos<<"Codigo;Nodo;Producto;Cajas;Detalle;Bloqueante\n";
    for(std::map<ClaveServicio,double>::const_iterator it=enviados.begin();it!=enviados.end();++it) {
        const std::string nodo=std::get<0>(it->first),prod=std::get<1>(it->first);
        ClaveServicio clave=it->first;
        if(demandaPorClase.count(clave)==0) {
            const std::pair<std::string,std::string> simplificada(nodo,prod);
            if(clases[simplificada].size()==1) {
                clave=ClaveServicio(nodo,prod,*clases[simplificada].begin());
                avisos<<"CLASIFICACION_SUPER_NO_COINCIDE;"<<nodo<<';'<<prod<<';'
                      <<it->second<<";despacho real reasignado a unica demanda del producto;NO\n";
                ++vista.avisosServicio;
            } else {
                avisos<<"DESPACHO_SIN_DEMANDA_UNIVOCA;"<<nodo<<';'<<prod<<';'
                      <<it->second<<";no se inventa clasificacion de servicio;NO\n";
                ++vista.avisosServicio;
                continue;
            }
        }
        vista.despachado[clave]+=it->second;
        vista.cajasDespachadas+=it->second;
    }
    std::ofstream archivo=Abrir(dir,Archivos[9]);
    std::ofstream nodoArchivo=Abrir(dir,Archivos[10]);
    archivo<<"CodigoNodo;;IDProducto;INCajas;DemandaCajas;INCajas/DemandaCajas;\n";
    nodoArchivo<<"CodigoNodo;INCajas;DemandaCajas;INCajas/DemandaCajas;\n";
    // Se conserva el orden original de nodos y productos, incluido el
    // indicador por nodo; la fuente de INCajas es la flota DESPACHADA.
    for(size_t n=0;n<nodes.size();++n)if(nodes[n].get_type()==2) {
        double atendidaNodo=0,demandaNodo=0;
        for(size_t j=0;j<nodes[n].demanda.size();++j) {
            const Prod_parts& d=nodes[n].demanda[j];
            const ClaveServicio clave(nodes[n].get_cod(),d.Codigo,d.Supermercado);
            const double cantidad=vista.despachado[clave];
            archivo<<nodes[n].get_cod()<<';'<<(d.Supermercado?"CCS":"")<<';'
                   <<d.Codigo<<';'<<std::setprecision(0)<<cantidad<<';'<<d.amount<<';';
            Razon(archivo,cantidad,d.amount);archivo<<'\n';
            if(d.amount>0) {atendidaNodo+=cantidad;demandaNodo+=d.amount;}
            vista.registrado[clave]+=cantidad;
        }
        nodoArchivo<<nodes[n].get_cod()<<';'<<std::setprecision(0)
                   <<atendidaNodo<<';'<<demandaNodo<<';';
        Razon(nodoArchivo,atendidaNodo,demandaNodo);nodoArchivo<<'\n';
        g.atendidas+=atendidaNodo;g.demanda+=demandaNodo;
    }
    if(std::fabs(vista.cajasDespachadas-g.atendidas)>EPS)
        throw std::runtime_error("BOLSA 3C2: cajas despachadas no concilian con nivel de servicio");
}

static void IndicadoresPlantas(const Vista& vista,const std::string& dir,
                               std::vector<Node>& nodes,Globales& g) {
    std::ofstream kilos=Abrir(dir,Archivos[13]);
    std::ofstream camiones=Abrir(dir,Archivos[14]);
    kilos<<"CodigoPlanta;OUTKilos;INKilos;\n";
    camiones<<"CodigoPLanta;OUTCamiones;INCamiones;\n";
    std::map<std::string,Valores> en,sale;
    for(size_t i=0;i<vista.orden.size();++i) {
        const ClaveArco& key=vista.orden[i];
        const Valores v=vista.arcos.at(key).Total();
        sale[key.first].Agregar(v);
        en[key.second].Agregar(v);
    }
    for(size_t n=0;n<nodes.size();++n)if(nodes[n].get_type()==1) {
        const std::string cod=nodes[n].get_cod();
        kilos<<cod<<';'<<std::setprecision(2)<<sale[cod].kg<<';'<<en[cod].kg<<";\n";
        camiones<<cod<<';'<<sale[cod].pasos<<';'<<en[cod].pasos<<";\n";
        g.salidaKg+=sale[cod].kg;g.entradaKg+=en[cod].kg;
        g.salidaCam+=sale[cod].pasos;g.entradaCam+=en[cod].pasos;
    }
}

static void IndicadorVisitas(const std::string& dir,const std::string& raiz,
                             const Bolsa3B1::FlotaEfectiva& flota,
                             const Bolsa3B2::FlotaOperativa& final,Globales& g) {
    std::ifstream origen(Ruta(raiz,Archivos[12]).c_str());
    std::string linea;
    if(!origen || !std::getline(origen,linea) || linea.find("IDcamion;")!=0)
        throw std::runtime_error("BOLSA 3C2: visitas originales no disponibles");
    std::ofstream out=Abrir(dir,Archivos[12]);
    out<<"IDcamion;Clasificación;Ruta;Planta1;PLanta2;#PtosCarga;DetalleParadas;TagBolsa;\n";
    std::set<int> ids;
    while(std::getline(origen,linea)) {
        if(linea.empty())continue;
        std::vector<std::string> c=Bolsa3B2::Partir(linea);
        int id=0,puntos=0;
        if(c.size()<6 || !Bolsa3B2::Entero(c[0],id) ||
           !Bolsa3B2::Entero(c[5],puntos))
            throw std::runtime_error("BOLSA 3C2: fila visitas original invalida");
        if(flota.CamionFuenteRetirado(id))continue;
        if(!ids.insert(id).second)throw std::runtime_error("BOLSA 3C2: visita de camion duplicada");
        c[0]=std::to_string(final.IdFinal(id));
        out<<Bolsa3B2::Unir(c)<<";;\n";
        g.rutas+=1;g.visitas+=puntos;
    }
    if(ids.size()!=final.renumeracion.size())
        throw std::runtime_error("BOLSA 3C2: visitas no cubren flota conservada");
    for(size_t i=0;i<flota.camionesBolsa.size();++i) {
        const Bolsa3B1::CamionBActivo& b=flota.camionesBolsa[i];
        const int id=final.bolsas.at(b.idProvisional);
        const size_t paradas=b.camion.visitaPropuesta.size();
        std::ostringstream detalle;
        for(size_t p=0;p<paradas;++p) {
            if(p)detalle<<'|';
            detalle<<b.camion.visitaPropuesta[p];
        }
        out<<id<<";BOLSA;"<<Bolsa3B2::Ruta(b)<<';'
           <<b.camion.visitaPropuesta.front()<<';'
           <<(paradas>1?b.camion.visitaPropuesta[1]:"")<<';'
           <<paradas<<';'<<detalle.str()<<';'<<b.camion.tag<<";\n";
        g.rutas+=1;g.visitas+=paradas;
    }
    if((int)g.rutas!=final.finales)
        throw std::runtime_error("BOLSA 3C2: rutas fisicas no concilian con flota final");
}

static void GlobalesArchivo(const std::string& dir,const Globales& g) {
    std::ofstream out=Abrir(dir,Archivos[15]);
    out<<"Indicadores globales;;;;\n;;;;\n";
    out<<"Costos Distribución Total;"<<std::setprecision(0)<<g.costo[0]<<";;($);\n";
    out<<"Costos Distribución Interplanta;"<<g.costo[1]<<";;($);\n";
    out<<"Costos Distribución Primario;"<<g.costo[2]<<";;($);\n";
    out<<"Porcentaje de utilización de transporte en kilos total;"
       <<std::setprecision(3)<<Division(g.usoK[0],g.capK[0])<<";;(%);\n";
    out<<"Porcentaje de utilización de transporte en kilos Interplanta;"
       <<Division(g.usoK[1],g.capK[1])<<";;(%);\n";
    out<<"Porcentaje de utilización de transporte en kilos primario;"
       <<Division(g.usoK[2],g.capK[2])<<";;(%);\n";
    out<<"Porcentaje de utilización de transporte en pallets total;"
       <<Division(g.usoP[0],g.capP[0])<<";;(%);\n";
    out<<"Porcentaje de utilización de transporte en pallets Interplanta;"
       <<Division(g.usoP[1],g.capP[1])<<";;(%);\n";
    out<<"Porcentaje de utilización de transporte en pallets primario;"
       <<Division(g.usoP[2],g.capP[2])<<";;(%);\n";
    out<<"Cumplimiento de la demanda;"<<Division(g.atendidas,g.demanda)<<";;(%);\n";
    out<<"Ratio Costo/Kilo;"<<Division(g.costo[0],g.usoK[0])<<";;($/Kilo);\n";
    out<<"VisitaNodosPlanta;"<<Division(g.visitas,g.rutas)<<";;(Paradas/Ruta);\n";
    out<<"CargaNodosPlanta(OUT-IN);"<<std::setprecision(0)<<g.salidaKg<<';'
       <<g.entradaKg<<";(Kilos);\n";
    out<<"CamionesNodosPlanta(OUT-IN);"<<g.salidaCam<<';'
       <<g.entradaCam<<";(Camiones);\n";
}

static std::map<std::string,std::vector<std::string> > LeerGlobales(const std::string& file) {
    std::ifstream in(file.c_str());
    std::string linea;
    if(!in)throw std::runtime_error("BOLSA 3C2: no se pueden leer indicadores "+file);
    std::map<std::string,std::vector<std::string> > res;
    while(std::getline(in,linea)) {
        if(linea.empty())continue;
        std::vector<std::string> campos=Bolsa3B2::Partir(linea);
        if(campos.size()>=2)res[campos[0]]=campos;
    }
    return res;
}

static double Decimal(const std::string& s) {
    if(s.empty())return 0;
    try{return std::stod(s);}catch(...){throw std::runtime_error("BOLSA 3C2: decimal invalido "+s);}
}

static void AuditarGlobales(const std::string& raiz,const std::string& dir,
                           const Globales& g,const Vista& vista,
                           const Bolsa3B2::FlotaOperativa& final) {
    const std::map<std::string,std::vector<std::string> > antes=
        LeerGlobales(Ruta(raiz,Archivos[15]));
    const std::map<std::string,std::vector<std::string> > despues=
        LeerGlobales(Ruta(dir,Archivos[15]));
    Agrosuper::AuditoriaSinArchivos out;
    out<<"Indicador;AntesModeloOriginal;DespuesFlotaEfectiva;Diferencia;Observacion\n";
    for(std::map<std::string,std::vector<std::string> >::const_iterator
        it=despues.begin();it!=despues.end();++it) {
        const std::map<std::string,std::vector<std::string> >::const_iterator prev=antes.find(it->first);
        if(it->first=="Indicadores globales" || it->first.empty())continue;
        if(prev==antes.end() || prev->second.size()<2)
            throw std::runtime_error("BOLSA 3C2: indicador historico no encontrado: "+it->first);
        for(int columna=1;columna<=2;++columna) {
            if(columna==2 && it->first.find("(OUT-IN)")==std::string::npos)continue;
            const std::string etiqueta=it->first+(columna==2?"[IN]":"");
            const double vAnterior=Decimal(prev->second[columna]);
            const double vNuevo=Decimal(it->second[columna]);
            out<<etiqueta<<';'<<std::setprecision(6)<<vAnterior<<';'<<vNuevo<<';'
               <<vNuevo-vAnterior<<';'
               <<(it->first=="Cumplimiento de la demanda"
                    ?"calculo desde cajas fisicas incluidas CCS y venta directa"
                    :"referencia por arcos/tramos fisicos, costos con tarifa 26P")<<'\n';
        }
    }
    out<<"CAMIONES_FISICOS_FINAL;"<<final.originales<<';'<<final.finales<<';'
       <<final.finales-final.originales<<";excluidos fuentes y agregadas bolsas\n";
    out<<"CAMIONES_BOLSA;0;"<<final.incorporados<<';'<<final.incorporados
       <<";un camion fisico por bolsa, aunque tenga varios arcos\n";
    out<<"TRAMOS_BOLSA;0;"<<vista.tramosBolsa<<';'<<vista.tramosBolsa
       <<";todos los tramos reales valorizados a 26P\n";
    out<<"COSTO_BOLSA_26P;0;"<<std::setprecision(0)<<vista.costoBolsa<<';'
       <<vista.costoBolsa<<";tarifa por tramo, ruta sujeta a cambio posterior\n";
    out<<"KILOS_FINALES_BOLSA;0;"<<std::setprecision(3)<<vista.kgFinalBolsa<<';'
       <<vista.kgFinalBolsa<<";una vez por camion, no por tramo\n";
    out<<"CLASIFICACIONES_SUPER_INCONSISTENTES;0;"<<vista.avisosServicio<<';'
       <<vista.avisosServicio<<";warnings no bloqueantes detallados por producto\n";
    if(std::fabs(g.costo[0]-g.costo[1]-g.costo[2])>0.01)
        throw std::runtime_error("BOLSA 3C2: reparto de costos imposible");
}

static void Preparar(const std::string& raiz,std::vector<Edge>& edges,
                     std::vector<Node>& nodes,std::vector<Producto>& productos,
                     const Bolsa3B1::FlotaEfectiva& flota,
                     const ImportPython& datos) {
    if(!flota.activa)return;
    const Bolsa3B2::FlotaOperativa final=Bolsa3B2::Numerar(flota,edges);
    const std::string dir=Ruta(raiz,CARPETA_CANDIDATA);
    Bolsa3C1::CrearDirectorio(dir);
    std::ofstream estado=Abrir(raiz,"AUDIT_ETAPA3C2_ESTADO.csv");
    estado<<"Control;Resultado;Estado\nProceso;EN_CURSO;NO_PUBLICAR\n";
    estado.flush();
    const std::string anterior=Ruta(raiz,"SALIDAS_BOLSA_ETAPA3C1");
    const char* fisicos[]={"transportes-cabecera.txt","CargaCamiones.txt",
       "SalidaDetalle.txt","SalidaDetalle3.txt","SalidaDetalle2.txt","venta-traslado.txt"};
    for(size_t i=0;i<6;++i)
        Bolsa3C1::Copiar(Ruta(anterior,fisicos[i]),Ruta(dir,fisicos[i]));
    Vista vista=ConstruirArcos(edges,nodes,productos,flota,final,raiz,datos);
    Globales g;
    IndicadoresArcos(vista,dir,g);
    IndicadoresServicio(dir,raiz,nodes,g,vista);
    IndicadorVisitas(dir,raiz,flota,final,g);
    IndicadoresPlantas(vista,dir,nodes,g);
    GlobalesArchivo(dir,g);
    AuditarGlobales(raiz,dir,g,vista,final);
    estado.close();
    estado=Abrir(raiz,"AUDIT_ETAPA3C2_ESTADO.csv");
    estado<<"Control;Resultado;Estado\n"
          <<"Proceso;INDICADORES_FLOTA_FISICA_CANDIDATOS;OK\n"
          <<"CamionesAntes;"<<final.originales<<";OK\n"
          <<"CamionesRetirados;"<<final.retirados<<";OK\n"
          <<"CamionesBolsaNuevos;"<<final.incorporados<<";OK\n"
          <<"CamionesFinales;"<<final.finales<<";OK\n"
          <<"ArchivosCandidatos;22;OK\n"
          <<"Indicadores;16;RECALCULADOS_CARGA_EFECTIVA\n"
          <<"TarifaBolsas;"<<TARIFA_CAMION_BOLSA<<";PARAMETRO_REFERENCIAL\n"
          <<"Servicio;"<<g.atendidas<<";DESPACHADO_REAL\n"
          <<"RutasCostos;"<<vista.tramosBolsa<<";SEGMENTOS_FISICOS\n"
          <<"Agendamiento;PROCESO_POSTERIOR;FUERA_DE_ALCANCE\n"
          <<"ArchivosCanonicos;SIN_CAMBIOS;OK\n";
    std::cout<<"[BOLSA ETAPA 3C2] Flota fisica "<<final.finales
             <<" camiones; tarifa bolsa "<<TARIFA_CAMION_BOLSA
             <<"; 16 indicadores candidatos (22 archivos), "
             <<vista.tramosBolsa<<" tramos bolsa, "<<vista.avisosServicio
             <<" avisos de clasificacion. Canonicos intactos.\n";
}

} // namespace Bolsa3C2
#endif
