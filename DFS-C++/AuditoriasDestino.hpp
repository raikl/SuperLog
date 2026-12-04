// AGROSUPER 3D.5g - consolidacion estructural de headers (sin cambios en la heuristica).
// Cada seccion conserva sus namespaces, rutinas y guardas de inclusion originales.
// No reordenar secciones: respetan el orden de dependencias de DFS.cpp.
#pragma once


// ========================================================================
// SECCION: DebugDestinoPallet.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef DEBUG_DESTINO_PALLET_HPP
#define DEBUG_DESTINO_PALLET_HPP

#include "Graph_structDFS.hpp"
#include <set>
#include <fstream>

inline string TrazaArcosDestinoPallet(const vector<int>& arcos)
{
    stringstream ss;
    for(unsigned int i=0; i<arcos.size(); ++i)
    {
        if(i) ss << ">";
        ss << arcos[i];
    }
    return ss.str();
}

inline void AuditaPalletDestinoFila(ofstream& out,
                                    int edgeId,
                                    Pallet& pallet,
                                    vector<Edge>& Edges,
                                    vector<Node>& Nodes,
                                    vector<Producto>& Prod,
                                    const string& origenEstructura)
{
    DestinoFinalPalletInfo info = ResolverDestinoFinalPallet(edgeId, pallet, Edges, Nodes);

    if(pallet.BC.empty())
    {
        out << edgeId << ";" << pallet.getid_pallet() << ";" << origenEstructura << ";"
            << pallet.get_prev_edge() << ";" << pallet.get_next_edge() << ";" << pallet.get_descarga() << ";"
            << (info.ok ? "OK" : "ERROR") << ";" << info.codigo_interno << ";" << info.clave_destino << ";"
            << TrazaArcosDestinoPallet(info.arcos_recorridos) << ";" << info.error
            << ";SIN_PRODUCTO;;;;\n";
        return;
    }

    for(unsigned int b=0; b<pallet.BC.size(); ++b)
    {
        int idProd = pallet.BC[b].get_idP();
        string codProd = (idProd >= 0 && idProd < (int)Prod.size()) ? Prod[idProd].get_code() : "ID_INVALIDO";
        double cppBase = (idProd >= 0 && idProd < (int)Prod.size()) ? Prod[idProd].get_CajasPallet() : -1;
        double cppDest = (idProd >= 0 && idProd < (int)Prod.size() && info.ok)
                       ? Prod[idProd].get_CajasPallet(info.clave_destino) : -1;
        bool excepcion = (idProd >= 0 && idProd < (int)Prod.size() && info.ok)
                       ? Prod[idProd].tiene_CajasPalletDestino(info.clave_destino) : false;

        out << edgeId << ";" << pallet.getid_pallet() << ";" << origenEstructura << ";"
            << pallet.get_prev_edge() << ";" << pallet.get_next_edge() << ";" << pallet.get_descarga() << ";"
            << (info.ok ? "OK" : "ERROR") << ";" << info.codigo_interno << ";" << info.clave_destino << ";"
            << TrazaArcosDestinoPallet(info.arcos_recorridos) << ";" << info.error << ";"
            << codProd << ";" << pallet.BC[b].getCajas() << ";" << cppBase << ";" << cppDest << ";"
            << (excepcion ? 1 : 0) << "\n";
    }
}

inline void AuditaDestinosPalletCSV(const string& archivo,
                                    vector<Edge>& Edges,
                                    vector<Node>& Nodes,
                                    vector<Producto>& Prod)
{
    ofstream out(archivo.c_str());
    out << "edge;pallet;estructura;prev_edge;next_edge;descarga;estado_destino;destino_interno;destino_clave;traza_arcos;error;producto;cajas;cpp_base;cpp_destino;usa_excepcion\n";

    // Evita repetir un mismo pallet dentro de la misma estructura de un arco.
    set<string> vistos;
    auto emitir = [&](int e, Pallet& p, const string& est)
    {
        string key = to_string(e) + "|" + to_string(p.getid_pallet()) + "|" + est;
        if(vistos.insert(key).second)
            AuditaPalletDestinoFila(out, e, p, Edges, Nodes, Prod, est);
    };

    for(unsigned int e=0; e<Edges.size(); ++e)
    {
        for(unsigned int i=0; i<Edges[e].CargaD.size(); ++i)
            for(unsigned int j=0; j<Edges[e].CargaD[i].size(); ++j)
                emitir((int)e, Edges[e].CargaD[i][j], "CargaD");

        for(unsigned int i=0; i<Edges[e].Carga2.size(); ++i)
            for(unsigned int j=0; j<Edges[e].Carga2[i].size(); ++j)
                for(unsigned int k=0; k<Edges[e].Carga2[i][j].size(); ++k)
                    emitir((int)e, Edges[e].Carga2[i][j][k], "Carga2");

        for(unsigned int i=0; i<Edges[e].CargaR.size(); ++i)
            for(unsigned int j=0; j<Edges[e].CargaR[i].size(); ++j)
                for(unsigned int k=0; k<Edges[e].CargaR[i][j].size(); ++k)
                    emitir((int)e, Edges[e].CargaR[i][j][k], "CargaR");

        for(unsigned int i=0; i<Edges[e].CargaS.size(); ++i)
            for(unsigned int j=0; j<Edges[e].CargaS[i].size(); ++j)
                for(unsigned int k=0; k<Edges[e].CargaS[i][j].size(); ++k)
                    emitir((int)e, Edges[e].CargaS[i][j][k], "CargaS");
    }
}

#endif

// ========================================================================
// SECCION: AuditDestinoAnticipadoV54a.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
// V5.4a_DESTINO_ANTICIPADO_DEBUG
// Instrumentacion SOLO lectura. No modifica Edge, Pallet, Bunch_cajas, GRASP, camiones o recuperacion.
#ifndef AUDIT_DESTINO_ANTICIPADO_V54A_HPP
#define AUDIT_DESTINO_ANTICIPADO_V54A_HPP
#include <map>
#include <set>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

namespace V54a {
struct Destino {
    bool ok = false;
    string interno, clave, error, traza;
};
struct Registro {
    int edge = -1, indice_ep = -1, prev = -1, next = -1, descarga = -1;
    string tipo, clase, producto;
    double cajas = 0;
    Destino destino;
};
struct Snapshot {
    vector<Registro> registros;
    map<string, vector<size_t> > por_contexto;
};
inline string Clase(const string& t) {
    if(t == "qx") return "x";
    if(t == "qx2") return "x2";
    if(t == "qxr") return "xr";
    if(t == "qxs") return "xs";
    return t;
}
inline bool EsFlujo(const string& t) {
    string c = Clase(t);
    return c=="x" || c=="x2" || c=="xr" || c=="xs";
}
inline string Contexto(int e, const string& clase, const string& producto,
                      int prev, int next, int descarga) {
    ostringstream s;
    s << e << '|' << clase << '|' << producto << '|' << prev << '|' << next << '|' << descarga;
    return s.str();
}
inline string ToStringPath(const vector<int>& path) {
    ostringstream o;
    for(size_t i=0; i<path.size(); ++i) {
        if(i) o << ">";
        o << path[i];
    }
    return o.str();
}
inline Destino ResolverAntes(int e, const Edge_parts& ep,
                            vector<Edge>& edges, vector<Node>& nodes) {
    Destino out;
    const string tipo = Clase(ep.type);
    if(!EsFlujo(tipo)) {out.error="TIPO_NO_CAJAS"; return out;}
    if(tipo=="x" && ep.id_predec>=0) {out.error="X_DIRECTO_CON_PREDEC";return out;}
    set<int> visitados;
    vector<int> recorrido;
    int actual=e;
    // Usa el siguiente arco como INDICE, nunca como codigo del destino.
    // La informacion se lee de los Edge_parts ya enlazados por Actualiza_arcos_compuestos.
    // Por diseno es observacional; el punto de descarga manda sobre la ruta del camion.
    for(size_t it=0; it<=edges.size(); ++it) {
        if(actual<0 || actual >= (int)edges.size()) {out.error="ARCO_FUERA_DE_RANGO";break;}
        if(!visitados.insert(actual).second) {out.error="CICLO";break;}
        recorrido.push_back(actual);
        int destinoNodo=edges[actual].w();
        if(destinoNodo<0 || destinoNodo >= (int)nodes.size()) {out.error="NODO_FUERA_DE_RANGO";break;}
        bool esSucursal = nodes[destinoNodo].get_type()==2;
        int siguiente=-1;
        if(it==0) siguiente=ep.id_sucesor;
        else {
            // Se llego al segundo arco. Si termina en sucursal, su nodo es
            // el destino; si es otra planta, no inventar un enlace nuevo.
            siguiente=-1;
        }
        // xs con descarga=2 nacido en primer arco necesita continuar.
        // En el segundo arco (id_predec>=0) el sucesor -1 si es valido.
        if(tipo=="xs" && ep.descarga==2 && it==0 && ep.id_predec<0 && siguiente==-1) {
            out.error="DESCARGA2_SIN_SUCC";
            break;
        }
        if(ep.descarga==1 && it==0) {
            if(!esSucursal) {out.error="DESCARGA1_EN_NODO_NO_DESTINO";break;}
            out.ok=true;
        } else if(esSucursal && !(ep.descarga==2 && it==0 && siguiente>=0)) {
            out.ok=true;
        }
        if(out.ok) {
            out.interno=nodes[destinoNodo].get_cod();
            out.clave=ClaveDestinoCajasPallet(nodes[destinoNodo]);
            break;
        }
        if(siguiente==-1) {
            out.error=(it>0 ? "CONTINUACION_MULTITRAMO_NO_RESUELTA" :
                       (esSucursal ? "DESCARGA2_SIN_SUCC" : "TERMINA_EN_PLANTA"));
            break;
        }
        if(siguiente<0 || siguiente>=(int)edges.size()) {out.error="SUCC_FUERA_DE_RANGO";break;}
        if(edges[siguiente].v()!=destinoNodo) {out.error="SIN_CONTINUIDAD_NODOS";break;}
        // Comprobacion opcional de correspondencia de Edge_parts.
        // id_ep puede ser -1 en ciertos flujos, por lo que se informa separadamente.
        // No se cambia el destino por ese motivo.
        actual=siguiente;
    }
    out.traza=ToStringPath(recorrido);
    if(!out.ok && out.error.empty()) out.error="EXCEDE_MAX_ARCOS";
    return out;
}
inline void Agregar(Snapshot& s, int e, const vector<Edge_parts>& partes,
                    vector<Edge>& edges, vector<Node>& nodes) {
    for(size_t j=0; j<partes.size(); ++j) {
        const Edge_parts& ep=partes[j];
        if(!EsFlujo(ep.type)) continue;
        Registro r;
        r.edge=e; r.indice_ep=(int)j; r.prev=ep.id_predec;
        r.next=ep.id_sucesor; r.descarga=ep.descarga;
        r.tipo=ep.type; r.clase=Clase(ep.type); r.producto=ep.atributo;
        r.cajas=ep.amount;
        r.destino=ResolverAntes(e,ep,edges,nodes);
        const size_t id=s.registros.size();
        s.registros.push_back(r);
        s.por_contexto[Contexto(e,r.clase,r.producto,r.prev,r.next,r.descarga)].push_back(id);
    }
}
inline Snapshot CapturarAntes(vector<Edge>& edges, vector<Node>& nodes) {
    Snapshot s;
    for(size_t e=0; e<edges.size(); ++e) {
        Agregar(s,(int)e,edges[e].x,edges,nodes);
        Agregar(s,(int)e,edges[e].x2,edges,nodes);
        Agregar(s,(int)e,edges[e].xr,edges,nodes);
        Agregar(s,(int)e,edges[e].xs,edges,nodes);
    }
    return s;
}
inline void GuardarAntes(const string& filename, const Snapshot& s) {
    ofstream f(filename.c_str());
    f << "edge;indice_ep;tipo;clase;producto;cajas;prev_edge;next_edge;descarga;fase;estado;destino_interno;destino_clave;traza_arcos;error\n";
    for(size_t i=0; i<s.registros.size(); ++i) {
        const Registro& r=s.registros[i];
        f << r.edge << ';' << r.indice_ep << ';' << r.tipo << ';' << r.clase << ';'
          << r.producto << ';' << r.cajas << ';' << r.prev << ';' << r.next << ';'
          << r.descarga << ';' << (r.prev<0?"FORMACION":"CONTINUACION") << ';'
          << (r.destino.ok?"OK":"ERROR") << ';' << r.destino.interno << ';'
          << r.destino.clave << ';' << r.destino.traza << ';' << r.destino.error << '\n';
    }
}
struct Conteo {
    long registros = 0, ok=0, diferentes=0, ambiguos=0, sin_match=0, error=0, mixtos=0, indeterminados=0;
};
inline void CompararPallet(ofstream& out, ofstream& mixtos,
                         int e, const string& origen, Pallet& p,
                         const Snapshot& s, vector<Edge>& edges,
                         vector<Node>& nodes, vector<Producto>& productos,
                         Conteo& n) {
    // Solo formacion fisica: copias posteriores a otro arco NO generan otro pallet.
    if(p.get_prev_edge()>=0 || p.BC.empty() || p.getid_pallet()<0) return;
    DestinoFinalPalletInfo post=ResolverDestinoFinalPallet(e,p,edges,nodes);
    set<string> destinos;
    int err=0, amb=0;
    for(size_t b=0; b<p.BC.size(); ++b) {
        Bunch_cajas& bc=p.BC[b];
        int ip=bc.get_idP();
        string producto=(ip>=0 && ip<(int)productos.size())?productos[ip].get_code():"ID_INVALIDO";
        string tipo=bc.getTipoOriginal();
        string clase=Clase(tipo);
        if(clase!="x" && clase!="x2" && clase!="xr" && clase!="xs") {
            if(origen=="CargaD") clase="x";
            else if(origen=="Carga2") clase="x2";
            else if(origen=="CargaR") clase="xr";
            else if(origen=="CargaS") clase="xs";
        }
        string key=Contexto(e,clase,producto,p.get_prev_edge(),p.get_next_edge(),bc.get_descarga());
        map<string,vector<size_t> >::const_iterator it=s.por_contexto.find(key);
        set<string> preClaves;
        string preEstado="SIN_MATCH", preInterno, preClave, traza, errPre;
        int coincidentes=0;
        if(it!=s.por_contexto.end()) {
            coincidentes=(int)it->second.size();
            for(size_t j=0; j<it->second.size(); ++j) {
                const Registro& r=s.registros[it->second[j]];
                if(r.destino.ok) preClaves.insert(r.destino.clave);
                else errPre=r.destino.error;
            }
            if(preClaves.size()==1 && errPre.empty()) {
                preEstado="OK";
                preClave=*preClaves.begin();
                for(size_t j=0;j<it->second.size();++j) {
                    const Registro& r=s.registros[it->second[j]];
                    preInterno=r.destino.interno;
                    traza=r.destino.traza;
                    break;
                }
                destinos.insert(preClave);
            } else if(preClaves.size()>1 || (!preClaves.empty() && !errPre.empty())) {
                preEstado="AMBIGUO"; ++amb;
            } else {preEstado="ERROR"; ++err;}
        }
        string veredicto;
        if(!post.ok) veredicto="ERROR_POST";
        else if(preEstado=="SIN_MATCH") veredicto="SIN_MATCH";
        else if(preEstado=="AMBIGUO") veredicto="AMBIGUO";
        else if(preEstado=="ERROR") veredicto="ERROR_PRE";
        else if(preClave!=post.clave_destino) veredicto="DIFERENTE";
        else veredicto="OK";
        ++n.registros;
        if(veredicto=="OK") ++n.ok;
        else if(veredicto=="DIFERENTE") ++n.diferentes;
        else if(veredicto=="AMBIGUO") ++n.ambiguos;
        else if(veredicto=="SIN_MATCH") ++n.sin_match;
        else ++n.error;
        out << e << ';' << p.getid_pallet() << ';' << origen << ';' << b << ';'
            << tipo << ';' << clase << ';' << producto << ';' << bc.getCajas() << ';'
            << p.get_prev_edge() << ';' << p.get_next_edge() << ';' << bc.get_descarga() << ';'
            << coincidentes << ';' << preEstado << ';' << preInterno << ';' << preClave << ';'
            << traza << ';' << errPre << ';' << (post.ok?"OK":"ERROR") << ';'
            << post.codigo_interno << ';' << post.clave_destino << ';'
            << TrazaArcosDestinoPallet(post.arcos_recorridos) << ';' << post.error << ';'
            << veredicto << '\n';
    }
    string estado=(destinos.size()>1)?"MIXTO_CONFIRMADO":
                  ((amb>0 || err>0)?"INDETERMINADO": "SIN_EVIDENCIA_MIXTO");
    if(estado=="MIXTO_CONFIRMADO") ++n.mixtos;
    if(estado=="INDETERMINADO") ++n.indeterminados;
    mixtos << e << ';' << p.getid_pallet() << ';' << origen << ';' << p.BC.size() << ';'
           << destinos.size() << ';' << estado << ';' << (post.ok?post.clave_destino:"") << '\n';
}
inline Conteo GuardarComparacion(const string& salida, const string& archivoMixtos,
                        const Snapshot& snap, vector<Edge>& edges,
                        vector<Node>& nodes, vector<Producto>& productos) {
    ofstream out(salida.c_str()), mixtos(archivoMixtos.c_str());
    out << "edge;pallet;estructura;indice_bunch;tipo_original;clase;producto;cajas;prev_edge;next_edge;descarga;coincidencias_ep;estado_pre;destino_pre_interno;destino_pre_clave;traza_pre;error_pre;estado_post;destino_post_interno;destino_post_clave;traza_post;error_post;comparacion\n";
    mixtos << "edge;pallet;estructura;numero_bunches;destinos_pre_distintos;estado;destino_post\n";
    Conteo n;
    for(size_t e=0;e<edges.size();++e) {
        Edge& ed=edges[e];
        for(size_t i=0;i<ed.CargaD.size();++i)
            for(size_t j=0;j<ed.CargaD[i].size();++j)
                CompararPallet(out,mixtos,(int)e,"CargaD",ed.CargaD[i][j],snap,edges,nodes,productos,n);
        for(size_t i=0;i<ed.Carga2.size();++i)
            for(size_t j=0;j<ed.Carga2[i].size();++j)
                for(size_t k=0;k<ed.Carga2[i][j].size();++k)
                    CompararPallet(out,mixtos,(int)e,"Carga2",ed.Carga2[i][j][k],snap,edges,nodes,productos,n);
        for(size_t i=0;i<ed.CargaR.size();++i)
            for(size_t j=0;j<ed.CargaR[i].size();++j)
                for(size_t k=0;k<ed.CargaR[i][j].size();++k)
                    CompararPallet(out,mixtos,(int)e,"CargaR",ed.CargaR[i][j][k],snap,edges,nodes,productos,n);
        for(size_t i=0;i<ed.CargaS.size();++i)
            for(size_t j=0;j<ed.CargaS[i].size();++j)
                for(size_t k=0;k<ed.CargaS[i][j].size();++k)
                    CompararPallet(out,mixtos,(int)e,"CargaS",ed.CargaS[i][j][k],snap,edges,nodes,productos,n);
    }
    return n;
}
} // namespace V54a
#endif

// ========================================================================
// SECCION: AuditPropagacionV54b.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AUDIT_PROPAGACION_V54B_HPP
#define AUDIT_PROPAGACION_V54B_HPP
// V5.4b: diagnostico, sin recalcular capacidades ni prohibir composiciones mixtas.
#include <iomanip>
#include <cmath>
namespace V54b {
inline vector<Edge_parts>& PartesDeClase(Edge& ed, const string& clase) {
    if(clase=="x") return ed.x;
    if(clase=="x2") return ed.x2;
    if(clase=="xr") return ed.xr;
    return ed.xs;
}
inline void EtiquetarEdgeParts(vector<Edge>& edges, const V54a::Snapshot& snap) {
    for(size_t i=0; i<snap.registros.size(); ++i) {
        const V54a::Registro& r=snap.registros[i];
        vector<Edge_parts>& vec=PartesDeClase(edges[r.edge],r.clase);
        if(r.indice_ep>=0 && r.indice_ep<(int)vec.size() && vec[r.indice_ep].type==r.tipo) {
            vec[r.indice_ep].origen_edge_part=(long long)i;
            if(r.destino.ok) vec[r.indice_ep].destino_final_anticipado=r.destino.clave;
        }
    }
}
struct Totales {
    long pallets=0,bunches=0, origen_unico=0, origen_multiple=0, origen_desconocido=0;
    long destino_unico=0, destino_mixto=0, destino_incompleto=0;
    long coincidencias=0, diferencias=0, cuadra_tipo=0, errores_identidad=0, origen_no_conciliado=0;
    long pallets_finales=0, bunches_finales=0, errores_carga_final=0;
    double cajas_demanda=0, cajas_cuadratura=0;
};

// V5.5d2 balance real: CargaD/Carga2/CargaR/CargaS son estructuras de
// FORMACION, no un inventario de entregas. Un pallet puede retirarse de un
// camion y permanecer en Carga; contarlo junto con SOB duplica sus cajas.
// Las entregas se observan en los camiones de arcos que terminan en cliente.
struct CandidatoEntrega {
    Pallet* pallet;
    int arco, camion;
    string clase;
};
inline void AgregarCandidatosEntrega(map<int,vector<CandidatoEntrega> >& porPallet,
                                    vector<Camion>& camiones, int arco,
                                    const string& clase) {
    for(size_t c=0;c<camiones.size();++c)
        for(size_t k=0;k<camiones[c].carga.size();++k) {
            Pallet& p=camiones[c].carga[k];
            if(p.getid_pallet()<0 || p.BC.empty()) continue; // dummy -100
            CandidatoEntrega r={&p,arco,camiones[c].get_idc(),clase};
            porPallet[p.getid_pallet()].push_back(r);
        }
}

inline map<long long,double> CajasEntregadasPorOrigen(
    const string& carpeta,const V54a::Snapshot& snap,
    vector<Edge>& edges,vector<Node>& nodos,vector<Producto>& productos,
    Totales& t,set<int>* idsPalletEntregados=NULL) {
    ofstream out((carpeta+"/AUDIT_PALLETS_FINALES_BALANCE_V55d2.csv").c_str());
    out<<"arco;camion;clase;pallet;prev_edge;next_edge;id_origen;producto;cajas;destino;estado\n";
    out<<setprecision(12);
    map<int,vector<CandidatoEntrega> > porPallet;
    for(size_t e=0;e<edges.size();++e) {
        if(nodos[edges[e].w()].get_type()!=2) continue;
        AgregarCandidatosEntrega(porPallet,edges[e].CamionesD,(int)e,"D");
        for(size_t i=0;i<edges[e].Camiones2.size();++i)
            AgregarCandidatosEntrega(porPallet,edges[e].Camiones2[i],(int)e,"X2");
        for(size_t i=0;i<edges[e].CamionesS.size();++i)
            AgregarCandidatosEntrega(porPallet,edges[e].CamionesS[i],(int)e,"XS");
    }
    map<long long,double> entregadas;
    double originalFinal=0,cuadraturaFinal=0;
    for(map<int,vector<CandidatoEntrega> >::iterator it=porPallet.begin();
        it!=porPallet.end();++it) {
        vector<CandidatoEntrega>& v=it->second;
        int ultimo=-1;
        bool rutaValida=true;
        set<int> arcosVistos;
        for(size_t i=0;i<v.size();++i)
            if(!arcosVistos.insert(v[i].arco).second) rutaValida=false;
        // En P-S-S la misma carga aparece en dos arcos terminales: solo
        // considerar la ultima representacion del pallet. Si se descarga en
        // el primero, no existe sucesora y se conserva esa representacion.
        for(size_t i=0;i<v.size();++i) {
            bool tieneSucesora=false;
            for(size_t j=0;j<v.size();++j)if(i!=j &&
                v[i].pallet->get_next_edge()==v[j].arco) {
                tieneSucesora=true;
                if(v[j].pallet->get_prev_edge()!=v[i].arco)
                    rutaValida=false;
            }
            if(!tieneSucesora) {
                if(ultimo>=0) rutaValida=false;
                ultimo=(int)i;
            }
        }
        // No se admite escoger arbitrariamente entre copias sin ruta
        // demostrada, ni una cadena ciclica o con arcos faltantes.
        if(ultimo<0) rutaValida=false;
        for(size_t i=0;i<v.size() && rutaValida;++i) {
            set<int> recorrido;
            int pos=(int)i;
            while(pos!=ultimo) {
                if(!recorrido.insert(pos).second) {rutaValida=false;break;}
                int proximo=v[pos].pallet->get_next_edge();
                int sucesor=-1;
                for(size_t j=0;j<v.size();++j)
                    if(v[j].arco==proximo) sucesor=(int)j;
                if(sucesor<0) {rutaValida=false;break;}
                pos=sucesor;
            }
        }
        if(!rutaValida) {
            ++t.errores_carga_final;
            out<<"-1;-1;RUTA_AMBIGUA;"<<it->first
               <<";-1;-1;-1;;0;;RUTA_MULTITRAMO_NO_CERTIFICADA\n";
            continue;
        }
        const CandidatoEntrega& r=v[(size_t)ultimo];
        Pallet& p=*r.pallet;
        ++t.pallets_finales;
        if(idsPalletEntregados) idsPalletEntregados->insert(p.getid_pallet());
        set<string> destinos;
        for(size_t j=0;j<p.BC.size();++j) {
            Bunch_cajas& bc=p.BC[j];
            if(bc.getCajas()<=0) continue;
            ++t.bunches_finales;
            const long long id=bc.getOrigenEdgePart();
            const string destino=bc.getDestinoAnticipado();
            const int producto=bc.get_idP();
            const string codProducto=(producto>=0 && producto<(int)productos.size())?
                                      productos[producto].get_code():"INVALIDO";
            if(!destino.empty()) destinos.insert(destino);
            string estado="OK";
            if(id<0 || id>=(long long)snap.registros.size() ||
               producto<0 || producto>=(int)productos.size())
                estado="ORIGEN_O_PRODUCTO_INVALIDO";
            else {
                const V54a::Registro& origen=snap.registros[(size_t)id];
                if(origen.prev>=0 || origen.producto!=codProducto ||
                   origen.tipo!=bc.getTipoOriginal() ||
                   ((!origen.tipo.empty() && origen.tipo[0]=='q')!=bc.CUAD) ||
                   origen.destino.clave!=destino)
                    estado="IDENTIDAD_O_DESTINO_DISTINTO";
            }
            if(estado!="OK") ++t.errores_carga_final;
            if(id>=0 && id<(long long)snap.registros.size())
                entregadas[id]+=bc.getCajas();
            if(bc.CUAD) cuadraturaFinal+=bc.getCajas();
            else originalFinal+=bc.getCajas();
            out<<r.arco<<';'<<r.camion<<';'<<r.clase<<';'<<p.getid_pallet()<<';'
               <<p.get_prev_edge()<<';'<<p.get_next_edge()<<';'<<id<<';'
               <<codProducto<<';'<<bc.getCajas()<<';'<<destino<<';'<<estado<<'\n';
        }
        if(destinos.size()>1) ++t.errores_carga_final;
    }
    t.cajas_demanda=originalFinal;
    t.cajas_cuadratura=cuadraturaFinal;
    return entregadas;
}
inline void PalletAuditar(ofstream& f, ofstream& g, int arco, const string& clase,
                         Pallet& p, const V54a::Snapshot& snap, vector<Producto>& prod,
                         Totales& t, set<string>& vistos,
                         map<long long,double>& fisicosExactos) {
    if(p.getid_pallet()<0 || p.get_prev_edge()>=0 || p.BC.empty())return;
    // En un mismo arco los pallets aparecen en Carga y camiones; usar solamente Carga.
    ostringstream ky;ky<<arco<<'|'<<p.getid_pallet();
    if(!vistos.insert(ky.str()).second) return;
    ++t.pallets;
    set<string> destinos;
    int indet=0;
    double original=0,cuad=0;
    for(size_t b=0;b<p.BC.size();++b) {
        Bunch_cajas& bc=p.BC[b];
        ++t.bunches;
        long long id=bc.getOrigenEdgePart();
        const string& destino=bc.getDestinoAnticipado();
        if(destino.empty()) ++indet; else destinos.insert(destino);
        if(id>=0){++t.origen_unico;fisicosExactos[id]+=bc.getCajas();}
        else if(id==-2)++t.origen_multiple; else ++t.origen_desconocido;
        bool esQ=bc.CUAD;
        if(esQ){cuad+=bc.getCajas();t.cajas_cuadratura+=bc.getCajas();}
        else {original+=bc.getCajas();t.cajas_demanda+=bc.getCajas();}
        string estado="NO_ATRIBUIBLE",tipoEP="",destEP="";
        if(id>=0) {
            if(id<(long long)snap.registros.size()) {
                const V54a::Registro& r=snap.registros[(size_t)id];
                tipoEP=r.tipo;destEP=r.destino.clave;
                if((!tipoEP.empty() && tipoEP[0]=='q')!=esQ) {estado="CUAD_DISTINTO";++t.cuadra_tipo;}
                else if(destino!=destEP) {estado="DESTINO_DISTINTO";++t.diferencias;}
                else {estado="OK";++t.coincidencias;}
            } else {estado="ID_FUERA_RANGO";++t.errores_identidad;}
        } else if(id==-2)estado="ORIGEN_MULTIPLE";
        g<<arco<<';'<<clase<<';'<<p.getid_pallet()<<';'<<b<<';'
         <<(bc.CUAD?"CUADRATURA":"DEMANDA")<<';'<<bc.getTipoOriginal()<<';'
         <<(bc.get_idP()>=0 && bc.get_idP()<(int)prod.size()?prod[bc.get_idP()].get_code():"INVALIDO")<<';'
         <<bc.getCajas()<<';'<<id<<';'<<tipoEP<<';'
         <<destino<<';'<<destEP<<';'<<estado<<'\n';
    }
    const string est=destinos.size()>1?"MIXTO":indet?"INCOMPLETO":"UNICO";
    if(est=="MIXTO")++t.destino_mixto;
    else if(est=="INCOMPLETO")++t.destino_incompleto;
    else ++t.destino_unico;
    f<<arco<<';'<<clase<<';'<<p.getid_pallet()<<';'<<p.BC.size()<<';'<<est<<';';
    bool first=true;
    for(set<string>::const_iterator it=destinos.begin();it!=destinos.end();++it){if(!first)f<<'|';f<<*it;first=false;}
    f<<';'<<original<<';'<<cuad<<';'<<indet<<'\n';
}
inline Totales Guardar(const string& carpeta, const V54a::Snapshot& snap,
                      vector<Edge>& edges, vector<Node>& nodos, vector<Producto>& prod,
                      const vector<Edge_parts>& sobrantes,
                      vector<Pallet>& sobrantesPallet) {
    ofstream f((carpeta+"/AUDIT_PROPAGACION_PALLETS_V54b.csv").c_str());
    ofstream g((carpeta+"/AUDIT_PROPAGACION_BUNCHES_V54b.csv").c_str());
    ofstream h((carpeta+"/AUDIT_CONSERVACION_TIPOS_V54b.csv").c_str());
    f<<"edge;clase;pallet_id;cantidad_bunch;estado_destino;destinos;cajas_demanda;cajas_cuadratura;destinos_no_identificados\n";
    g<<"edge;clase;pallet_id;bunch_idx;clasificacion;tipo_original;producto;cajas;origen_edge_part;tipo_origen;destino_propagado;destino_origen;estado_origen\n";
    Totales t;set<string> vistos;
    map<long long,double> formadosExactos;
    for(size_t e=0;e<edges.size();++e){
        Edge& ed=edges[e];
        for(size_t i=0;i<ed.CargaD.size();++i)for(size_t j=0;j<ed.CargaD[i].size();++j)
            PalletAuditar(f,g,(int)e,"CargaD",ed.CargaD[i][j],snap,prod,t,vistos,formadosExactos);
        for(size_t i=0;i<ed.Carga2.size();++i)for(size_t j=0;j<ed.Carga2[i].size();++j)for(size_t k=0;k<ed.Carga2[i][j].size();++k)
            PalletAuditar(f,g,(int)e,"Carga2",ed.Carga2[i][j][k],snap,prod,t,vistos,formadosExactos);
        for(size_t i=0;i<ed.CargaR.size();++i)for(size_t j=0;j<ed.CargaR[i].size();++j)for(size_t k=0;k<ed.CargaR[i][j].size();++k)
            PalletAuditar(f,g,(int)e,"CargaR",ed.CargaR[i][j][k],snap,prod,t,vistos,formadosExactos);
        for(size_t i=0;i<ed.CargaS.size();++i)for(size_t j=0;j<ed.CargaS[i].size();++j)for(size_t k=0;k<ed.CargaS[i][j].size();++k)
            PalletAuditar(f,g,(int)e,"CargaS",ed.CargaS[i][j][k],snap,prod,t,vistos,formadosExactos);
    }
    set<int> idsPalletEntregados;
    map<long long,double> fisicosExactos=CajasEntregadasPorOrigen(
        carpeta,snap,edges,nodos,prod,t,&idsPalletEntregados);
    double entradaO=0,entradaQ=0,remanenteO=0,remanenteQ=0;
    for(size_t i=0;i<snap.registros.size();++i){
        const V54a::Registro& r=snap.registros[i];
        if(r.prev>=0)continue; // No contar 2 veces el mismo flujo multitramos.
        if(!r.tipo.empty()&&r.tipo[0]=='q')entradaQ+=r.cajas;else entradaO+=r.cajas;
    }
    for(size_t i=0;i<sobrantes.size();++i){
        if(!sobrantes[i].type.empty()&&sobrantes[i].type[0]=='q')remanenteQ+=sobrantes[i].amount;
        else remanenteO+=sobrantes[i].amount;
    }
    // Un pallet no cargado tambien es inventario pendiente. Al contabilizar
    // solo camiones finales es obligatorio sumar estos SOBP a los sobrantes.
    ofstream auditSOBP((carpeta+"/AUDIT_SOBRANTES_PALLETS_BALANCE_V55d2.csv").c_str());
    auditSOBP<<"pallet;origen_edge_part;producto;tipo;cajas;destino;estado\n";
    auditSOBP<<setprecision(12);
    set<int> idsPalletSobrantes;
    map<long long,double> sobPalletExacto;
    for(size_t i=0;i<sobrantesPallet.size();++i) {
        Pallet& p=sobrantesPallet[i];
        if(p.BC.empty())continue;
        if(p.getid_pallet()<0 || !idsPalletSobrantes.insert(p.getid_pallet()).second ||
           idsPalletEntregados.count(p.getid_pallet())) ++t.errores_carga_final;
        for(size_t b=0;b<p.BC.size();++b) {
            Bunch_cajas& bc=p.BC[b];
            if(bc.getCajas()<=0)continue;
            long long id=bc.getOrigenEdgePart();
            int idProd=bc.get_idP();
            string codigo=(idProd>=0 && idProd<(int)prod.size())?
                          prod[idProd].get_code():"INVALIDO";
            string estado="OK";
            if(id<0 || id>=(long long)snap.registros.size() ||
               idProd<0 || idProd>=(int)prod.size())
                estado="ORIGEN_O_PRODUCTO_INVALIDO";
            else {
                const V54a::Registro& r=snap.registros[(size_t)id];
                if(r.prev>=0 || r.producto!=codigo ||
                   r.tipo!=bc.getTipoOriginal() ||
                   ((!r.tipo.empty()&&r.tipo[0]=='q')!=bc.CUAD) ||
                   r.destino.clave!=bc.getDestinoAnticipado())
                    estado="IDENTIDAD_O_DESTINO_DISTINTO";
            }
            if(estado!="OK") ++t.errores_carga_final;
            if(id>=0 && id<(long long)snap.registros.size())
                sobPalletExacto[id]+=bc.getCajas();
            if(bc.CUAD)remanenteQ+=bc.getCajas();
            else remanenteO+=bc.getCajas();
            auditSOBP<<p.getid_pallet()<<';'<<id<<';'<<codigo<<';'
                     <<bc.getTipoOriginal()<<';'<<bc.getCajas()<<';'
                     <<bc.getDestinoAnticipado()<<';'<<estado<<'\n';
        }
    }
    h<<"tipo;entrada_primer_arco;cajas_pallets_fisicos;cajas_sobrantes;diferencia_sin_ajuste;interpretacion\n";
    h<<"DEMANDA;"<<entradaO<<';'<<t.cajas_demanda<<';'<<remanenteO<<';'<<(entradaO-t.cajas_demanda-remanenteO)<<";DIAGNOSTICO_NO_ES_CONSERVACION_GLOBAL_DE_TRANSPORTE\n";
    h<<"CUADRATURA;"<<entradaQ<<';'<<t.cajas_cuadratura<<';'<<remanenteQ<<';'<<(entradaQ-t.cajas_cuadratura-remanenteQ)<<";DIAGNOSTICO_NO_ES_CONSERVACION_GLOBAL_DE_TRANSPORTE\n";
    // Cuadratura y demanda mantienen el clasificador original en Bunch_cajas.
    // Conciliacion por ID: nunca imputar cajas de origen multiple a un ID arbitrario.
    ofstream balance((carpeta+"/AUDIT_BALANCE_ORIGENES_V54b.csv").c_str());
    balance << "id_origen;edge;tipo;producto;fase;cajas_entrada;cajas_pallets_exacto;cajas_sobrantes_exacto;diferencia;estado\n";
    map<long long,double> sobExacto;
    for(size_t i=0;i<sobrantes.size();++i)if(sobrantes[i].origen_edge_part>=0)
        sobExacto[sobrantes[i].origen_edge_part]+=sobrantes[i].amount;
    for(map<long long,double>::const_iterator it=sobPalletExacto.begin();
        it!=sobPalletExacto.end();++it)
        sobExacto[it->first]+=it->second;
    for(size_t i=0;i<snap.registros.size();++i) {
        const V54a::Registro& r=snap.registros[i];
        if(r.prev>=0)continue;
        double carg=fisicosExactos[(long long)i], resto=sobExacto[(long long)i];
        double delta=r.cajas-carg-resto;
        string estado=fabs(delta)<1e-7?"CONCILIADO":(delta<0?"EXCESO":"NO_CONCILIADO");
        if(estado!="CONCILIADO") ++t.origen_no_conciliado;
        balance<<i<<';'<<r.edge<<';'<<r.tipo<<';'<<r.producto<<";FORMACION;"
               <<r.cajas<<';'<<carg<<';'<<resto<<';'<<delta<<';'<<estado<<'\n';
    }
    h<<"CONTADOR;pallets;"<<t.pallets<<";;;\n";
    h<<"CONTADOR;bunches;"<<t.bunches<<";;;\n";
    h<<"CONTADOR;origen_exacto;"<<t.origen_unico<<";;;\n";
    h<<"CONTADOR;origen_multiple;"<<t.origen_multiple<<";;;\n";
    h<<"CONTADOR;origen_indeterminado;"<<t.origen_desconocido<<";;;\n";
    h<<"CONTADOR;destino_unico;"<<t.destino_unico<<";;;\n";
    h<<"CONTADOR;destino_mixto;"<<t.destino_mixto<<";;;\n";
    h<<"CONTADOR;destino_incompleto;"<<t.destino_incompleto<<";;;\n";
    h<<"CONTADOR;identidad_coincidente;"<<t.coincidencias<<";;;\n";
    h<<"CONTADOR;identidad_destino_distinto;"<<t.diferencias<<";;;\n";
    h<<"CONTADOR;identidad_CUAD_distinto;"<<t.cuadra_tipo<<";;;\n";
    h<<"CONTADOR;pallets_finales;"<<t.pallets_finales<<";;;\n";
    h<<"CONTADOR;bunches_finales;"<<t.bunches_finales<<";;;\n";
    h<<"CONTADOR;errores_carga_final;"<<t.errores_carga_final<<";;;\n";
    return t;
}
}
#endif
