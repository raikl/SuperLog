// AGROSUPER 3D.5g - consolidacion estructural de headers (sin cambios en la heuristica).
// Cada seccion conserva sus namespaces, rutinas y guardas de inclusion originales.
// No reordenar secciones: respetan el orden de dependencias de DFS.cpp.
#pragma once


// ========================================================================
// SECCION: AuditFactibilidadV54c.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_AUDIT_FACTIBILIDAD_V54C_HPP
#define AGROSUPER_AUDIT_FACTIBILIDAD_V54C_HPP
// Etapa V5.4c: instrumentacion exclusivamente observacional.
// NO modifica carga, peso almacenado, decisiones, capacidades o estructura.
// Los chequeos en camiones con continuacion usan las copias del arco correspondiente.
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <stdexcept>

namespace V54c {
struct RegistroCamion {
    std::string etapa, clase, errores;
    int arco, subgrupo, idcam, previo, siguiente;
    int n, congelados, frescos, dummy, minC, maxC, capP, frescoHeredado;
    double pesoCalculado, capK;
};
struct RegistroPallet {
    std::string etapa, clase, errores;
    int arco, subgrupo, camion, pallet, familia, bunches, dummy;
    double ocupacion, pesoGuardado, pesoRecalculado;
};
struct RegistroR4 {
    int arco, camion, previo, idpallet, familia, congeladoNuevo;
    int congeladosAntes, frescosAntes, dummyAntes, congeladosDespues;
    int frescoHeredado, limiteMin, limiteMax, posicionesDespues;
    std::string diagnostico;
};
struct RegistroTramo {
    int arco, previo, camion, frescosPrev, congeladosPrev, frescoHeredado;
    int frescosFaltantes, congeladosNuevos;
    std::string clase, diagnostico;
};
struct Diario {
    std::vector<RegistroTramo> tramos;
    std::vector<RegistroCamion> camiones;
    std::vector<RegistroPallet> pallets;
    std::vector<RegistroR4> r4;
};
inline Diario& diario() { static Diario d; return d; }
inline void anotar(std::string& out, const std::string& error) {
    if(!out.empty()) out += "|";
    out += error;
}
inline void RegistrarPallet(const std::string& etapa, const std::string& clase,
                           int arco,int subgrupo, int idCam, Pallet& p,
                           std::vector<Producto>& prod, std::vector<Familia>& familias) {
    RegistroPallet r;
    r.etapa=etapa; r.clase=clase; r.arco=arco; r.subgrupo=subgrupo;
    r.camion=idCam; r.pallet=p.getid_pallet(); r.familia=p.familia;
    r.bunches=(int)p.BC.size(); r.dummy=(r.pallet==-100);
    r.ocupacion=p.ocupacion; r.pesoGuardado=p.peso; r.pesoRecalculado=0;
    if(p.familia<0 || p.familia>=(int)familias.size()) anotar(r.errores,"FAMILIA_INDICE_INVALIDO");
    if(r.dummy) {
        if(!p.BC.empty() || std::fabs(p.peso)>1e-8 || std::fabs(p.ocupacion)>1e-8) {
            anotar(r.errores,"DUMMY_CON_CAJAS_O_PESO");
            std::ostringstream err;
            err << "V5.5d0d ERROR FATAL: dummy -100 con carga; etapa=" << etapa
                << " arco=" << arco << " camion=" << idCam;
            throw std::runtime_error(err.str());
        }
    } else {
        if(p.BC.empty()) anotar(r.errores,"PALLET_SIN_BUNCH");
        if(!std::isfinite(p.ocupacion) || p.ocupacion>1.000001 || p.ocupacion < -0.000001)
            anotar(r.errores,"OCUPACION_ESTANDAR_FUERA_RANGO");
        // V5.5d2 CPP_GUARD: recomputar ocupacion REAL, independientemente
        // del cache p.ocupacion, en cada checkpoint intermedio y final.
        double ocupacionProductoDestino=0.0;
        bool cppFatal=false;
        for(size_t k=0;k<p.BC.size();++k) {
            int idp=p.BC[k].get_idP();
            if(idp<0 || idp>=(int)prod.size()) {
                anotar(r.errores,"PRODUCTO_INDICE_INVALIDO");
                continue;
            }
            if(prod[idp].get_familia()!=p.familia) anotar(r.errores,"FAMILIA_BUNCH_DISTINTA");
            if(!std::isfinite(p.BC[k].getCajas()) || p.BC[k].getCajas() < -1e-7)
                anotar(r.errores,"CANTIDAD_INVALIDA");
            r.pesoRecalculado+=p.BC[k].Peso_bunch(prod);
            const std::string& dest=p.BC[k].getDestinoAnticipado();
            if(dest.empty() && !prod[idp].cajasPalletDest.empty()) {
                anotar(r.errores,"CPP_DESTINO_NO_RESUELTO");
                cppFatal=true;
            }
            const double cpp=prod[idp].get_CajasPallet(dest);
            if(!std::isfinite(cpp) || cpp <= 0 || !std::isfinite(p.BC[k].getCajas())) {
                anotar(r.errores,"CPP_INVALIDO");
                cppFatal=true;
            } else ocupacionProductoDestino+=p.BC[k].getCajas()/cpp;
        }
        if(!std::isfinite(ocupacionProductoDestino) || ocupacionProductoDestino>1.000001 || ocupacionProductoDestino < -0.000001) {
            anotar(r.errores,"CPP_SOBREOCUPACION_REAL");
            cppFatal=true;
        }
        if(!std::isfinite(p.ocupacion) || std::fabs(ocupacionProductoDestino-p.ocupacion)>0.000001) {
            anotar(r.errores,"CPP_CACHE_OCUPACION_INCONSISTENTE");
            cppFatal=true;
        }
        if(cppFatal) {
            std::ostringstream err;
            err << "V5.5d2 CPP ERROR FATAL: " << r.errores
                << " etapa=" << etapa << " arco=" << arco << " camion=" << idCam
                << " pallet=" << r.pallet << " recalculado=" << ocupacionProductoDestino
                << " cache=" << p.ocupacion;
            throw std::runtime_error(err.str());
        }
        if(std::fabs(r.pesoRecalculado-r.pesoGuardado)>std::max(0.01, std::fabs(r.pesoRecalculado)*1e-6))
            anotar(r.errores,"PESO_PALLET_NO_CONCILIA");
    }
    diario().pallets.push_back(r);
}
inline void RegistrarCamiones(const std::string& etapa,const std::string& clase,
                             int arco,int subgrupo,std::vector<Camion>& camiones,
                             std::vector<Producto>& prod,std::vector<Familia>& familias) {
    for(size_t i=0;i<camiones.size();++i) {
        Camion& c=camiones[i];
        RegistroCamion r;
        r.etapa=etapa; r.clase=clase; r.arco=arco; r.subgrupo=subgrupo;
        r.idcam=c.get_idc(); r.previo=c.get_prev();r.siguiente=c.get_nxt();
        r.n=(int)c.carga.size(); r.congelados=0;r.frescos=0;r.dummy=0;
        r.minC=c.minPalletsC;r.maxC=c.maxPalletsC;r.capP=c.capacP;
        r.capK=c.capacK;r.pesoCalculado=0;r.frescoHeredado=c.Fresco1capa?1:0;
        for(size_t p=0;p<c.carga.size();++p) {
            Pallet& pal=c.carga[p];
            RegistrarPallet(etapa,clase,arco,subgrupo,r.idcam,pal,prod,familias);
            if(pal.familia>=0 && pal.familia<(int)familias.size()) {
                if(familias[pal.familia].congelado) ++r.congelados;
                else ++r.frescos;
            }
            if(pal.getid_pallet()==-100) ++r.dummy;
            r.pesoCalculado+=pal.peso;
        }
        if(r.n>r.capP) anotar(r.errores,"POSICIONES_EXCEDIDAS");
        if(r.pesoCalculado>r.capK+0.01) anotar(r.errores,"PESO_CAMION_EXCEDIDO");
        if(r.congelados % 2 != 0) anotar(r.errores,"CONGELADOS_IMPARES");
        if(r.congelados>0 && r.frescos>0 &&
           (r.congelados<r.minC || (r.maxC>=0 && r.congelados>r.maxC)))
            anotar(r.errores,"SEPARADOR_FUERA_DE_RANGO");
        diario().camiones.push_back(r);
    }
}
inline void RegistrarR4(int arco, Camion& c, Pallet& nuevo,
                        std::vector<Familia>& familias, int congeladosExtra=0, int posicionesExtra=0) {
    RegistroR4 r;
    r.arco=arco;r.camion=c.get_idc();r.previo=c.get_prev();r.idpallet=nuevo.getid_pallet();
    r.familia=nuevo.familia;r.congeladoNuevo=(nuevo.familia>=0 && nuevo.familia<(int)familias.size() && familias[nuevo.familia].congelado)?1:0;
    r.congeladosAntes=0;r.frescosAntes=0;r.dummyAntes=0;
    for(size_t k=0;k<c.carga.size();++k) {
        Pallet& p=c.carga[k];
        if(p.familia>=0 && p.familia<(int)familias.size()) {
            if(familias[p.familia].congelado)++r.congeladosAntes;
            else ++r.frescosAntes;
        }
        if(p.getid_pallet()==-100)++r.dummyAntes;
    }
    r.congeladosDespues=r.congeladosAntes+r.congeladoNuevo+congeladosExtra;
    r.frescoHeredado=c.Fresco1capa?1:0;
    r.limiteMin=c.minPalletsC;r.limiteMax=c.maxPalletsC;
    r.posicionesDespues=(int)c.carga.size()+1+posicionesExtra;
    if(r.congeladoNuevo && r.frescoHeredado) anotar(r.diagnostico,"FRESCO_HEREDADO_CONGELADO_NUEVO");
    if(r.congeladoNuevo && c.get_prev()!=-1 && r.frescosAntes>0) anotar(r.diagnostico,"FRESCO_ACTUAL_CONGELADO_NUEVO");
    if(r.congeladosDespues%2!=0) anotar(r.diagnostico,"CONGELADOS_IMPARES_POST_R4");
    int frescosDespues=r.frescosAntes+(r.congeladoNuevo?0:1);
    if(r.congeladosDespues>0 && frescosDespues>0 &&
       (r.congeladosDespues<r.limiteMin || (r.limiteMax>=0 && r.congeladosDespues>r.limiteMax)))
       anotar(r.diagnostico,"SEPARADOR_INVALIDO_POST_R4");
    if(r.posicionesDespues>c.capacP) anotar(r.diagnostico,"POSICIONES_EXCEDIDAS_POST_R4");
    diario().r4.push_back(r);
}
inline Camion* BuscarCamionOrigen(std::vector<Edge>& edges,int prev,int camion) {
    if(prev<0 || prev>=(int)edges.size()) return NULL;
    for(size_t k=0;k<edges[prev].CamionesD.size();++k)
        if(edges[prev].CamionesD[k].get_idc()==camion) return &edges[prev].CamionesD[k];
    for(size_t i=0;i<edges[prev].Camiones2.size();++i)
        for(size_t j=0;j<edges[prev].Camiones2[i].size();++j)
            if(edges[prev].Camiones2[i][j].get_idc()==camion) return &edges[prev].Camiones2[i][j];
    for(size_t i=0;i<edges[prev].CamionesS.size();++i)
        for(size_t j=0;j<edges[prev].CamionesS[i].size();++j)
            if(edges[prev].CamionesS[i][j].get_idc()==camion) return &edges[prev].CamionesS[i][j];
    return NULL;
}
inline void RegistrarTramo(std::vector<Edge>& edges, std::vector<Node>& nodos,
                          int arco, const std::string& clase,
                          std::vector<Camion>& camiones,std::vector<Familia>& familias) {
    for(size_t i=0;i<camiones.size();++i) {
        Camion& despues=camiones[i];
        int prev=despues.get_prev();
        // Solo continuidad fisica de CAMION en planta intermedia; no transferencias xr entre camiones.
        if(prev<0 || prev>=(int)edges.size() ||
           nodos[edges[prev].w()].get_type()!=1 ||
           nodos[edges[arco].v()].get_type()!=1 ||
           edges[prev].w()!=edges[arco].v()) continue;
        RegistroTramo r;
        r.arco=arco;r.previo=prev;r.camion=despues.get_idc();
        r.clase=clase;r.frescosPrev=0;r.congeladosPrev=0;r.frescoHeredado=despues.Fresco1capa?1:0;
        r.frescosFaltantes=0;r.congeladosNuevos=0;
        Camion* antes=BuscarCamionOrigen(edges,prev,r.camion);
        if(!antes) {anotar(r.diagnostico,"CAMION_PREDECESOR_NO_ENCONTRADO");diario().tramos.push_back(r);continue;}
        std::set<int> frescosPrevId;
        std::set<int> congPrevId;
        for(size_t k=0;k<antes->carga.size();++k) {
            Pallet& p=antes->carga[k];
            if(p.familia<0 || p.familia>=(int)familias.size()) continue;
            if(familias[p.familia].congelado) {
                ++r.congeladosPrev;
                if(p.getid_pallet()!=-100) congPrevId.insert(p.getid_pallet());
            } else {
                ++r.frescosPrev;
                frescosPrevId.insert(p.getid_pallet());
            }
        }
        const bool veniaMixto=r.frescosPrev>0 && r.congeladosPrev>0;
        if(veniaMixto && !r.frescoHeredado) anotar(r.diagnostico,"FRESCO_HEREDADO_NO_MARCADO");
        std::set<int> presentesF;
        for(size_t k=0;k<despues.carga.size();++k) {
            Pallet& p=despues.carga[k];
            if(p.familia<0 || p.familia>=(int)familias.size()) continue;
            if(familias[p.familia].congelado) {
                if(veniaMixto && p.getid_pallet()!=-100 && !congPrevId.count(p.getid_pallet()))
                    ++r.congeladosNuevos;
            } else presentesF.insert(p.getid_pallet());
        }
        if(veniaMixto) {
            for(std::set<int>::const_iterator it=frescosPrevId.begin();it!=frescosPrevId.end();++it)
                if(!presentesF.count(*it)) ++r.frescosFaltantes;
            if(r.congeladosNuevos>0) anotar(r.diagnostico,"CONGELADO_NUEVO_CON_MIXTO_HEREDADO");
            if(r.frescosFaltantes>0) anotar(r.diagnostico,"FRESCO_HEREDADO_RETIRADO");
        }
        diario().tramos.push_back(r);
    }
}
inline void RegistrarFinal(std::vector<Edge>& edges,std::vector<Node>& nodos,std::vector<Producto>& prod,std::vector<Familia>& familias) {
    for(size_t e=0;e<edges.size();++e) {
        RegistrarCamiones("FINAL","D",(int)e,-1,edges[e].CamionesD,prod,familias);
        RegistrarTramo(edges,nodos,(int)e,"D",edges[e].CamionesD,familias);
        for(size_t j=0;j<edges[e].Camiones2.size();++j)
            { RegistrarCamiones("FINAL","x2",(int)e,(int)j,edges[e].Camiones2[j],prod,familias);
              RegistrarTramo(edges,nodos,(int)e,"x2",edges[e].Camiones2[j],familias); }
        for(size_t j=0;j<edges[e].CamionesS.size();++j)
            { RegistrarCamiones("FINAL","xs",(int)e,(int)j,edges[e].CamionesS[j],prod,familias);
              RegistrarTramo(edges,nodos,(int)e,"xs",edges[e].CamionesS[j],familias); }
    }
}
inline std::string Etiqueta(const std::string& x) {return x.empty()?"OK":x;}
inline void Guardar(const std::string& ruta) {
    Diario& d=diario();
    {std::ofstream f((ruta+"/AUDIT_CAMIONES_FACTIBILIDAD_V54c.csv").c_str(),std::ios::trunc);
     f<<"etapa;clase;arco;subgrupo;camion;prev_edge;next_edge;posiciones;congelados;frescos;dummy;minCong;maxCong;capP;frescoHeredado;peso;capK;resultado\n";
     f<<std::setprecision(12);
     for(size_t i=0;i<d.camiones.size();++i){const RegistroCamion& r=d.camiones[i];
        f<<r.etapa<<';'<<r.clase<<';'<<r.arco<<';'<<r.subgrupo<<';'<<r.idcam<<';'<<r.previo<<';'<<r.siguiente<<';'
        <<r.n<<';'<<r.congelados<<';'<<r.frescos<<';'<<r.dummy<<';'<<r.minC<<';'<<r.maxC<<';'<<r.capP<<';'<<r.frescoHeredado<<';'<<r.pesoCalculado<<';'<<r.capK<<';'<<Etiqueta(r.errores)<<'\n';}}
    {std::ofstream f((ruta+"/AUDIT_PALLETS_FACTIBILIDAD_V54c.csv").c_str(),std::ios::trunc);
     f<<"etapa;clase;arco;subgrupo;camion;pallet;familia;bunches;dummy;ocupacion;pesoGuardado;pesoRecalculado;resultado\n";
     f<<std::setprecision(12);
     for(size_t i=0;i<d.pallets.size();++i){const RegistroPallet& r=d.pallets[i];
        f<<r.etapa<<';'<<r.clase<<';'<<r.arco<<';'<<r.subgrupo<<';'<<r.camion<<';'<<r.pallet<<';'<<r.familia<<';'<<r.bunches<<';'<<r.dummy<<';'<<r.ocupacion<<';'<<r.pesoGuardado<<';'<<r.pesoRecalculado<<';'<<Etiqueta(r.errores)<<'\n';}}
    {std::ofstream f((ruta+"/AUDIT_HUB_CONTINUIDAD_V54c.csv").c_str(),std::ios::trunc);
     f<<"arco;arcoAnterior;camion;clase;frescosAntes;congeladosAntes;frescoHeredado;frescosHeredadosAusentes;congeladosNuevos;resultado\n";
     for(size_t i=0;i<d.tramos.size();++i){const RegistroTramo& r=d.tramos[i];
        f<<r.arco<<';'<<r.previo<<';'<<r.camion<<';'<<r.clase<<';'<<r.frescosPrev<<';'<<r.congeladosPrev<<';'<<r.frescoHeredado<<';'<<r.frescosFaltantes<<';'<<r.congeladosNuevos<<';'<<Etiqueta(r.diagnostico)<<'\n';}}
    {std::ofstream f((ruta+"/AUDIT_R4_TERMICO_V54c.csv").c_str(),std::ios::trunc);
     f<<"arco;camion;prev_edge;palletNuevo;familia;congeladoNuevo;congeladosAntes;frescosAntes;dummyAntes;congeladosDespues;frescoHeredado;minCong;maxCong;posicionesDespues;resultado\n";
     for(size_t i=0;i<d.r4.size();++i){const RegistroR4& r=d.r4[i];
        f<<r.arco<<';'<<r.camion<<';'<<r.previo<<';'<<r.idpallet<<';'<<r.familia<<';'<<r.congeladoNuevo<<';'
        <<r.congeladosAntes<<';'<<r.frescosAntes<<';'<<r.dummyAntes<<';'<<r.congeladosDespues<<';'<<r.frescoHeredado<<';'
        <<r.limiteMin<<';'<<r.limiteMax<<';'<<r.posicionesDespues<<';'<<Etiqueta(r.diagnostico)<<'\n';}}
}
}
#endif

// ========================================================================
// SECCION: AuditCapacidadDestinoV55a.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_AUDIT_CAPACIDAD_DESTINO_V55A_HPP
#define AGROSUPER_AUDIT_CAPACIDAD_DESTINO_V55A_HPP
// Independent READ-ONLY audit: effective CPP is resolved separately for every
// bunch, even when the pallet contains different products or destinations.
// This reads Carga structures without touching placements or weight caches.
#include <fstream>
#include <iomanip>
#include <cmath>
#include <string>
#include <vector>
namespace V55a {
struct Conteo {int pallets,bunches,excepciones,excesos,sinDestino,ocupacionDistinta;
    Conteo():pallets(0),bunches(0),excepciones(0),excesos(0),sinDestino(0),ocupacionDistinta(0){}
};
inline void PalletCSV(std::ofstream& f, Conteo& c, int edge, const std::string& clase,
                     int subgrupo, Pallet& p, std::vector<Producto>& prod) {
    if(p.getid_pallet() == -100 || p.BC.empty()) return;
    ++c.pallets;
    double ocupacion=0;
    for(size_t i=0;i<p.BC.size();++i) {
        Bunch_cajas& b=p.BC[i];
        int id=b.get_idP();
        if(id<0 || id>=(int)prod.size()) continue;
        ++c.bunches;
        Producto& pr=prod[id];
        const std::string& destino=b.getDestinoAnticipado();
        double stdcpp=pr.get_CajasPallet();
        double efcpp=pr.get_CajasPallet(destino);
        bool especial=pr.tiene_CajasPalletDestino(destino);
        if(especial)++c.excepciones;
        if(destino.empty() && !pr.cajasPalletDest.empty()) ++c.sinDestino;
        double fraccion=efcpp>0 ? b.getCajas()/efcpp : -1;
        ocupacion+=fraccion;
        f<<edge<<';'<<clase<<';'<<subgrupo<<';'<<p.getid_pallet()<<';'<<i<<';'
         <<pr.get_code()<<';'<<destino<<';'<<b.getCajas()<<';'
         <<stdcpp<<';'<<efcpp<<';'<<(especial?1:0)<<';'<<fraccion<<';'
         <<p.ocupacion<<';'<<(destino.empty() && !pr.cajasPalletDest.empty()?"ALERTA_DESTINO_SIN_RESOLVER":"OK")<<'\n';
    }
    if(ocupacion>1.000001 || ocupacion < -0.000001 || !std::isfinite(ocupacion)) ++c.excesos;
    if(std::fabs(ocupacion-p.ocupacion)>0.000001) ++c.ocupacionDistinta;
}
inline Conteo Guardar(const std::string& carpeta, std::vector<Edge>& edges,
                     std::vector<Producto>& prod) {
    std::ofstream f(carpeta+"/AUDIT_CAPACIDADES_DESTINO_V55a.csv");
    f<<"arco;clase;subgrupo;pallet;indice_bunch;producto;destino_final;cajas;"
     <<"cpp_estandar;cpp_aplicado;excepcion;ocupacion_bunch;ocupacion_pallet;estado_destino\n";
    f<<std::setprecision(12);
    Conteo c;
    for(size_t e=0;e<edges.size();++e) {
        Edge& ar=edges[e];
        for(size_t fam=0;fam<ar.CargaD.size();++fam)
            for(size_t p=0;p<ar.CargaD[fam].size();++p)
                PalletCSV(f,c,(int)e,"CargaD",-1,ar.CargaD[fam][p],prod);
        for(size_t k=0;k<ar.Carga2.size();++k)
            for(size_t fam=0;fam<ar.Carga2[k].size();++fam)
                for(size_t p=0;p<ar.Carga2[k][fam].size();++p)
                    PalletCSV(f,c,(int)e,"Carga2",(int)k,ar.Carga2[k][fam][p],prod);
        for(size_t k=0;k<ar.CargaR.size();++k)
            for(size_t fam=0;fam<ar.CargaR[k].size();++fam)
                for(size_t p=0;p<ar.CargaR[k][fam].size();++p)
                    PalletCSV(f,c,(int)e,"CargaR",(int)k,ar.CargaR[k][fam][p],prod);
        for(size_t k=0;k<ar.CargaS.size();++k)
            for(size_t fam=0;fam<ar.CargaS[k].size();++fam)
                for(size_t p=0;p<ar.CargaS[k][fam].size();++p)
                    PalletCSV(f,c,(int)e,"CargaS",(int)k,ar.CargaS[k][fam][p],prod);
    }
    return c;
}
}
#endif

// ========================================================================
// SECCION: AuditFragmentacionV55b.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_AUDIT_FRAGMENTACION_V55B_HPP
#define AGROSUPER_AUDIT_FRAGMENTACION_V55B_HPP
// V5.5b SOLO DIAGNOSTICO. No se escribe sobre cargas, pallets, camiones ni RNG.
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <vector>
#include <string>
#include <tuple>
#include <algorithm>
#include <cmath>

namespace V55b {
struct Grupo {
    int producto, cuadratura;
    std::string destino;
    Grupo(int p=-1,const std::string& d="",int q=0):producto(p),cuadratura(q),destino(d){}
    bool operator<(const Grupo& o)const {return std::tie(producto,destino,cuadratura)<std::tie(o.producto,o.destino,o.cuadratura);}
};
struct Celda {
    std::string etapa,clase;
    int arco,subgrupo,camion,pallet,previo,siguiente;
    Grupo g;
    double cajas;
    long long origen;
};
struct Rescate {
    int arco;std::string etapa,producto,destino;int cuadratura;
    double pendienteAntes,pendienteDespues,cajasAntes,cajasDespues;
    int palletsAntes,palletsDespues;
};
struct Fuente {
    std::map<Grupo,double> cajas;
    bool operator<(const Fuente& o)const {return cajas<o.cajas;}
};
struct Diario {
    std::vector<Celda> celdas;
    std::vector<Rescate> rescates;
    std::map<int,std::map<int,std::map<Grupo,double> > > formacion;
};
inline Diario& diario(){static Diario d;return d;}
inline void Reset(){diario()=Diario();}
inline bool ProductoValido(int prod,size_t n){return prod>=0 && (size_t)prod<n;}
inline void RegistraPallet(const std::string& fase,const std::string& clase,
                          int arco,int subgrupo,int camion,Pallet& p,
                          std::vector<Producto>& prods) {
    int idp=p.getid_pallet();
    if(idp<0) return; // -100 es posicion, no carga comercial
    for(size_t k=0;k<p.BC.size();++k) {
        Bunch_cajas& b=p.BC[k];
        if(b.getCajas()<=0 || !ProductoValido(b.get_idP(),prods.size())) continue;
        Celda r;
        r.etapa=fase;r.clase=clase;r.arco=arco;r.subgrupo=subgrupo;
        r.camion=camion;r.pallet=idp;r.previo=p.get_prev_edge();r.siguiente=p.get_next_edge();
        r.g=Grupo(b.get_idP(),b.getDestinoAnticipado(),b.getCUAD());
        r.cajas=b.getCajas();r.origen=b.getOrigenEdgePart();
        diario().celdas.push_back(r);
    }
}
inline void RegistrarPallets(const std::string& etapa,const std::string& clase,
                             int arco,int subgrupo,std::vector<std::vector<Pallet> >& pallets,
                             std::vector<Producto>& prod,bool esFormacion=false) {
    for(size_t f=0;f<pallets.size();++f)
       for(size_t j=0;j<pallets[f].size();++j) {
         Pallet& p=pallets[f][j];
         RegistraPallet(etapa,clase,arco,subgrupo,-1,p,prod);
         if(esFormacion && clase=="x_CargaD") {
            for(size_t b=0;b<p.BC.size();++b) {
               Bunch_cajas& bc=p.BC[b];
               if(p.getid_pallet()>=0 && bc.getCajas()>0)
                   diario().formacion[arco][p.getid_pallet()][Grupo(bc.get_idP(),bc.getDestinoAnticipado(),bc.getCUAD())]+=bc.getCajas();
            }
         }
       }
}
inline void RegistrarCamiones(const std::string& etapa,const std::string& clase,
                              int arco,std::vector<Camion>& cams,std::vector<Producto>& prod) {
    for(size_t c=0;c<cams.size();++c)
       for(size_t j=0;j<cams[c].carga.size();++j)
           RegistraPallet(etapa,clase,arco,-1,cams[c].get_idc(),cams[c].carga[j],prod);
}
inline void FotoPS(const std::string& etapa,int arco,std::vector<Camion>& prim,
                   std::vector<Camion>& x2,std::vector<Producto>& prod) {
    RegistrarCamiones(etapa,"CAMION_D",arco,prim,prod);
    RegistrarCamiones(etapa,"CAMION_X2_CONSOLIDADO",arco,x2,prod);
}
struct Resumen {double cajas;std::set<int> pallets;Resumen():cajas(0) {}};
inline Resumen ResumenGrupo(int idProd,const std::string& destino,int cuad,
                           std::vector<Camion>& prim,std::vector<Camion>& cons) {
    Resumen r;
    std::vector<Camion>* v[2]={&prim,&cons};
    for(int s=0;s<2;++s)
      for(size_t c=0;c<v[s]->size();++c)
        for(size_t p=0;p<(*v[s])[c].carga.size();++p) {
          Pallet& pal=(*v[s])[c].carga[p];
          for(size_t b=0;b<pal.BC.size();++b) {
            Bunch_cajas& bc=pal.BC[b];
            if(bc.get_idP()==idProd && bc.getDestinoAnticipado()==destino && bc.getCUAD()==cuad){
                 r.cajas+=bc.getCajas();r.pallets.insert(pal.getid_pallet());
            }
          }
        }
    return r;
}
inline void RegistrarRescate(int arco,const std::string& fase,
                            int prod,const std::string& codigo,const std::string& destino,int cuad,
                            double restoAntes,double restoDespues,
                            const Resumen& antes,const Resumen& despues) {
   Rescate r;
   r.arco=arco;r.etapa=fase;r.producto=codigo;r.destino=destino;r.cuadratura=cuad;
   r.pendienteAntes=restoAntes;r.pendienteDespues=restoDespues;
   r.cajasAntes=antes.cajas;r.cajasDespues=despues.cajas;
   r.palletsAntes=(int)antes.pallets.size();r.palletsDespues=(int)despues.pallets.size();
   diario().rescates.push_back(r);
}
struct ClaveEtapa {
    std::string etapa,clase;int arco;Grupo g;
    bool operator<(const ClaveEtapa& o)const {
       return std::tie(etapa,clase,arco,g)<std::tie(o.etapa,o.clase,o.arco,o.g);
    }
};
inline void Guardar(const std::string& carpeta,const std::vector<Producto>& prod,
                   std::vector<Edge>& edges,std::vector<Node>& nodos) {
    Diario& d=diario();
    const std::string pre=carpeta+"/";
    std::ofstream detalle((pre+"AUDIT_FRAGMENTACION_DETALLE_V55b.csv").c_str());
    detalle<<"etapa;clase;arco;subgrupo;camion;pallet;prev_edge;next_edge;producto;destino_final;cuadratura;cajas;origen_edge_part;arco_terminal\n";
    detalle<<std::setprecision(12);
    std::map<ClaveEtapa,Resumen> res;
    std::map<std::tuple<std::string,int,int,Grupo>,double> estructuraVsCam;
    std::set<std::tuple<std::string,int,int,Grupo> > verEtapa;
    for(size_t i=0;i<d.celdas.size();++i) {
        const Celda& r=d.celdas[i];
        bool terminal=(r.arco>=0 && (size_t)r.arco<edges.size() &&
                       nodos[edges[r.arco].w()].get_type()==2);
        std::string p=(ProductoValido(r.g.producto,prod.size())?
                         const_cast<Producto&>(prod[r.g.producto]).get_code():"INVALIDO");
        detalle<<r.etapa<<';'<<r.clase<<';'<<r.arco<<';'<<r.subgrupo<<';'<<r.camion<<';'<<r.pallet<<';'<<r.previo<<';'<<r.siguiente<<';'
               <<p<<';'<<r.g.destino<<';'<<r.g.cuadratura<<';'<<r.cajas<<';'<<r.origen<<';'<<(terminal?1:0)<<'\n';
        ClaveEtapa k={r.etapa,r.clase,r.arco,r.g};
        res[k].cajas+=r.cajas;
        res[k].pallets.insert(r.pallet);
    }
    std::ofstream agr((pre+"AUDIT_FRAGMENTACION_ETAPAS_V55b.csv").c_str());
    agr<<"etapa;clase;arco;producto;destino_final;cuadratura;cajas;pallets;fragmentacion_adicional\n";
    agr<<std::setprecision(12);
    for(std::map<ClaveEtapa,Resumen>::const_iterator it=res.begin();it!=res.end();++it) {
        const ClaveEtapa& k=it->first;const Resumen& v=it->second;
        std::string p=(ProductoValido(k.g.producto,prod.size())?
                        const_cast<Producto&>(prod[k.g.producto]).get_code():"INVALIDO");
        agr<<k.etapa<<';'<<k.clase<<';'<<k.arco<<';'<<p<<';'<<k.g.destino<<';'<<k.g.cuadratura<<';'
           <<v.cajas<<';'<<v.pallets.size()<<';'<<(v.pallets.empty()?0:v.pallets.size()-1)<<'\n';
    }
    std::ofstream rec((pre+"AUDIT_RECUPERACIONES_V55b.csv").c_str());
    rec<<"arco;etapa;producto;destino_final;cuadratura;pendiente_antes;pendiente_despues;cajas_camiones_antes;cajas_camiones_despues;pallets_antes;pallets_despues;variacion_cajas;variacion_pallets\n";
    rec<<std::setprecision(12);
    for(size_t i=0;i<d.rescates.size();++i){const Rescate& r=d.rescates[i];
       rec<<r.arco<<';'<<r.etapa<<';'<<r.producto<<';'<<r.destino<<';'<<r.cuadratura<<';'
          <<r.pendienteAntes<<';'<<r.pendienteDespues<<';'<<r.cajasAntes<<';'<<r.cajasDespues<<';'
          <<r.palletsAntes<<';'<<r.palletsDespues<<';'<<(r.cajasDespues-r.cajasAntes)<<';'<<(r.palletsDespues-r.palletsAntes)<<'\n';
    }
    // Comparacion READ-ONLY entre la composicion original de CargaD y las copias
    // en camiones. NO es una conciliacion contable completa: desarme y R0 pueden
    // cambiar legitimamente la carga. Se identifica el punto exacto del cambio.
    std::ofstream conc((pre+"AUDIT_CONCILIACION_ETAPAS_V55b.csv").c_str());
    conc<<"etapa;arco;pallet;producto;destino_final;cuadratura;cajas_formacion;cajas_camion;diferencia;estado\n";
    conc<<std::setprecision(12);
    typedef std::tuple<std::string,int,int,Grupo> CK;
    std::map<CK,double> camiones;
    std::set<std::pair<std::string,int> > fases;
    for(size_t i=0;i<d.celdas.size();++i) {
       const Celda& r=d.celdas[i];
       if(r.clase!="CAMION_D")continue;
       camiones[CK(r.etapa,r.arco,r.pallet,r.g)]+=r.cajas;
       fases.insert(std::make_pair(r.etapa,r.arco));
    }
    // Aun en casos sin carga, conservar la fase marcada como fotografia.
    for(std::map<int,std::map<int,std::map<Grupo,double> > >::const_iterator a=d.formacion.begin();a!=d.formacion.end();++a) {
        const char* estados[]={"POST_CARGA","PRE_RESCATE","POST_RESCATE","POST_D2","POST_R0"};
        for(size_t s=0;s<5;++s) {
          std::string fase(estados[s]);
          for(std::map<int,std::map<Grupo,double> >::const_iterator pal=a->second.begin();pal!=a->second.end();++pal) {
             for(std::map<Grupo,double>::const_iterator g=pal->second.begin();g!=pal->second.end();++g) {
                CK key(fase,a->first,pal->first,g->first);
                double n=camiones[key], diff=n-g->second;
                std::string producto=ProductoValido(g->first.producto,prod.size())?const_cast<Producto&>(prod[g->first.producto]).get_code():"INVALIDO";
                conc<<fase<<';'<<a->first<<';'<<pal->first<<';'<<producto<<';'<<g->first.destino<<';'<<g->first.cuadratura<<';'
                    <<g->second<<';'<<n<<';'<<diff<<';'<<(std::fabs(diff)<1e-8?"IGUAL":"DIFERENCIA_REVISAR_FASE")<<'\n';
             }
          }
        }
    }
    // Cantidades residuales despues de desarme no se imputan aqui: consultar
    // AUDIT_BALANCE_ORIGENES_V54b y los registros de estado de los pallets.
}
} // namespace V55b
#endif
