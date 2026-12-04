// Reporting.cpp: define el punto de entrada de la aplicación de consola.
//

#include "CargaDatos.h"

#include "AuditoriasDestino.hpp"
#include "AuditoriasHeuristica.hpp"
#include "ControlesHeuristica.hpp"
#include "CamionesBolsaPlanificacion.hpp"
#include "CamionesBolsaOperacion.hpp"
#include "CamionesBolsaPublicacion.hpp"
#include "SalidaFinal.hpp"
#include <chrono>



// crea un set con las plantas
set<string> CreaSetPlantas(vector <Node>& Nodes)
{
    set<string> ss;
    for(unsigned int k=0; k<Nodes.size(); k++)
    {
//        cout << "Nodo: " << Nodes[k].get_cod() << "  type: " << Nodes[k].get_type() << endl;
        if(Nodes[k].get_type() == 1)
            ss.insert(Nodes[k].get_cod());
    }
    return(ss);
}

// V5.5d2 TRACE: provenance-preserving closure for bunches removed during
// pallet reduction and not reloaded. These boxes are residuals, not new loads.
namespace V55d2Trace {
struct Registro {int arco_desarme, arco_origen; long long id; string tipo, producto, destino, operacion; double cajas;};
static vector<Registro>& Registros() {static vector<Registro> registros;return registros;}
static const Edge_parts* BuscarOrigen(const vector<Edge>& edges, long long id,
                                      int& arcoOrigen) {
    const Edge_parts* found=NULL;
    for(size_t e=0;e<edges.size();++e) {
        const vector<Edge_parts>* grupos[]={&edges[e].x,&edges[e].x2,&edges[e].xr,&edges[e].xs};
        for(size_t g=0;g<4;++g)
            for(size_t k=0;k<grupos[g]->size();++k) {
                const Edge_parts& ep=(*grupos[g])[k];
                if(ep.origen_edge_part!=id) continue;
                if(found!=NULL)
                    throw runtime_error("TRAZA ERROR FATAL: ID de origen duplicado al conservar desarme");
                found=&ep; arcoOrigen=(int)e;
            }
    }
    return found;
}
static void Conservar(int arco, const string& etapa, const vector<Bunch_cajas>& retiradas,
                     const vector<Edge>& edges, vector<Producto>& productos,
                     vector<Edge_parts>& sobrantes) {
    for(size_t k=0;k<retiradas.size();++k) {
        Bunch_cajas bc=retiradas[k];
        if(bc.getCajas()<=1e-9) continue;
        const long long id=bc.getOrigenEdgePart();
        int arcoOrigen=-1;
        if(id<0)
            throw runtime_error("TRAZA ERROR FATAL: bunch retirado sin ID de origen unico");
        const Edge_parts* origen=BuscarOrigen(edges,id,arcoOrigen);
        if(!origen)
            throw runtime_error("TRAZA ERROR FATAL: no existe Edge_parts de origen para bunch retirado");
        int idp=bc.get_idP();
        if(idp<0 || idp>=(int)productos.size())
            throw runtime_error("TRAZA ERROR FATAL: producto invalido de bunch retirado");
        if(origen->atributo!=productos[idp].get_code() ||
           origen->type!=bc.getTipoOriginal() ||
           (!origen->type.empty() && (origen->type[0]=='q')!=bc.CUAD) ||
           origen->destino_final_anticipado!=bc.getDestinoAnticipado())
            throw runtime_error("TRAZA ERROR FATAL: metadatos de origen incompatibles en desarme");
        Edge_parts ep=*origen; // preserve type, OD, classification and exact identity
        ep.amount=bc.getCajas();
        ep.frescura=bc.getFrescura();
        ep.SuperMercado=bc.getSuper();
        ep.descarga=bc.get_descarga();
        ep.CajasPorPallet=productos[idp].get_CajasPallet(ep.destino_final_anticipado);
        sobrantes.push_back(ep);
        Registros().push_back({arco,arcoOrigen,id,ep.type,ep.atributo,
                                ep.destino_final_anticipado,etapa,ep.amount});
    }
}
static void Guardar(const string& carpeta) {
    ofstream out((carpeta+"/AUDIT_SOBRANTES_DESARME_TRAZA_V55d2.csv").c_str());
    out<<"arco_desarme;arco_origen;id_origen;tipo;producto;destino;etapa;cajas_sobrantes\n";
    out<<setprecision(12);
    const vector<Registro>& r=Registros();
    for(size_t i=0;i<r.size();++i)
        out<<r[i].arco_desarme<<';'<<r[i].arco_origen<<';'<<r[i].id<<';'
           <<r[i].tipo<<';'<<r[i].producto<<';'<<r[i].destino<<';'
           <<r[i].operacion<<';'<<r[i].cajas<<'\n';
}
} // namespace V55d2Trace

// Auditar formaciones antes de LoadCamionesEdge: los checkpoints sobre
// camiones no detectan un pallet que quedo fuera de carga en una etapa previa.
static void ExigirCPPFormacionV55d2(const string& etapa, int arco,
                                   vector<vector<Pallet>>& carga,
                                   vector<Producto>& productos, vector<Familia>& familias) {
    for(size_t f=0;f<carga.size();++f)
        for(size_t k=0;k<carga[f].size();++k)
            if(!carga[f][k].BC.empty())
                V54c::RegistrarPallet(etapa,"FORMACION",arco,-1,-1,carga[f][k],productos,familias);
}

// Silencia los mensajes tecnicos de certificacion DESPUES del ultimo arco.
// No silencia std::cerr: un error fatal siempre sera visible en consola.
// El destructor restaura stdout incluso ante una excepcion.
class ConsolaProduccionSilenciosa {
    struct BufferNulo : public std::streambuf {
        int overflow(int c) override {return traits_type::not_eof(c);}
    } buffer;
    std::streambuf* original=nullptr;
public:
    void Activar() {if(!original)original=std::cout.rdbuf(&buffer);}
    void Restaurar() {if(original){std::cout.rdbuf(original);original=nullptr;}}
    ~ConsolaProduccionSilenciosa(){Restaurar();}
};

// ============================================================
// LOG BASICO DE VERSION LIMPIA 05F
// ============================================================
static bool EsTipoCajasLogLimpioV9(const string& tipo)
{
    return tipo == "x" || tipo == "qx" || tipo == "x2" || tipo == "qx2" ||
           tipo == "xr" || tipo == "qxr" || tipo == "xs" || tipo == "qxs";
}

static string ClaseFlujoLogLimpioV9(const string& tipo)
{
    if(tipo == "qx") return "x";
    if(tipo == "qx2") return "x2";
    if(tipo == "qxr") return "xr";
    if(tipo == "qxs") return "xs";
    return tipo;
}

static string TipoOriginalBunchLogLimpioV9(Bunch_cajas& bc, const string& flujo_base)
{
    string tipo = bc.getTipoOriginal();
    if(tipo.empty() || tipo == "NA")
        tipo = (bc.getCUAD() == 1 ? "q" : "") + flujo_base;
    return tipo;
}

static string KeyFragLogLimpioV9(int edge_id, const string& clase, const string& producto,
                                 int prev_edge, int next_edge, int descarga)
{
    stringstream ss;
    ss << edge_id << "|" << clase << "|" << producto << "|"
       << prev_edge << "|" << next_edge << "|" << descarga;
    return ss.str();
}

static bool ArcoProcesableLogLimpioV9(Edge& e, vector<Node>& Nodes)
{
    bool pp = (Nodes[e.v()].get_type() == 1 && Nodes[e.w()].get_type() == 1);
    bool ps = (Nodes[e.v()].get_type() == 1 && Nodes[e.w()].get_type() == 2);
    bool tieneFlujo = (e.x.size() > 0 || e.x2.size() > 0 || e.xr.size() > 0 || e.xs.size() > 0);
    return (pp || ps) && tieneFlujo;
}

static int CuentaArcosProcesablesLogLimpioV9(vector<Edge>& Edges, vector<Node>& Nodes)
{
    int total = 0;
    for(unsigned int i=0; i<Edges.size(); i++)
        if(ArcoProcesableLogLimpioV9(Edges[i], Nodes))
            ++total;
    return total;
}

static string TiposArcoLogLimpioV9(Edge& e)
{
    vector<string> tipos;
    if(e.x.size() > 0) tipos.push_back("x");
    if(e.xr.size() > 0) tipos.push_back("xr");
    if(e.x2.size() > 0) tipos.push_back("x2");
    if(e.xs.size() > 0) tipos.push_back("xs");
    if(tipos.empty()) return "sin_flujo";
    string out;
    for(unsigned int i=0; i<tipos.size(); i++)
    {
        if(i>0) out += "+";
        out += tipos[i];
    }
    return out;
}

static bool BuscaPreSucesorLogLimpioV9(vector<Edge_parts>& partes, int& pre, int& suc)
{
    for(unsigned int i=0; i<partes.size(); i++)
    {
        if(partes[i].id_predec >= 0) pre = partes[i].id_predec;
        if(partes[i].id_sucesor >= 0) suc = partes[i].id_sucesor;
        if(pre >= 0 || suc >= 0) return true;
    }
    return false;
}

static string RutaArcoLogLimpioV9(int edgeIndex, vector<Edge>& Edges, vector<Node>& Nodes)
{
    int pre = -1;
    int suc = -1;
    BuscaPreSucesorLogLimpioV9(Edges[edgeIndex].x2, pre, suc);
    BuscaPreSucesorLogLimpioV9(Edges[edgeIndex].xr, pre, suc);
    BuscaPreSucesorLogLimpioV9(Edges[edgeIndex].xs, pre, suc);

    string origen = Nodes[Edges[edgeIndex].v()].get_cod();
    string destino = Nodes[Edges[edgeIndex].w()].get_cod();
    string ruta = origen + " -> " + destino;

    if(pre >= 0 && pre < (int)Edges.size())
        ruta = Nodes[Edges[pre].v()].get_cod() + " -> " + ruta;
    if(suc >= 0 && suc < (int)Edges.size())
        ruta = ruta + " -> " + Nodes[Edges[suc].w()].get_cod();
    return ruta;
}

static void LogInicioLimpioV9(vector<Edge>& Edges, vector<Node>& Nodes)
{
    const GraspPPEstrictaConfig& cfg = ConfigGraspPPEstricta();
    cout << "Iniciando heuristica 05F Producto-Primero-Estricta-GRASP Global" << endl;
    cout << "Config GRASP: ITER_MIN=" << cfg.iter_min
         << ", ITER_MAX=" << cfg.iter_max
         << ", ITER_BASE=" << cfg.iter_base
         << ", GRUPOS_POR_ITER=" << cfg.grupos_por_iter
         << ", RCL=" << cfg.rcl << endl;
    cout << "Total arcos MIP: " << CuentaArcosProcesablesLogLimpioV9(Edges, Nodes) << endl << endl;
}

static void LogAvanceArcoLimpioV9(int idx, int total, int edgeIndex,
                                  vector<Edge>& Edges, vector<Node>& Nodes)
{
    cout << "[" << idx << "/" << total << "] Procesando arco "
         << Edges[edgeIndex].getID() << ": "
         << RutaArcoLogLimpioV9(edgeIndex, Edges, Nodes)
         << " | tipo=" << TiposArcoLogLimpioV9(Edges[edgeIndex]) << endl;
}

static double CajasNoTransportadasLogLimpioV9(vector<Edge_parts>& SOB, vector<Pallet>& SOBP)
{
    double total = 0.0;
    for(unsigned int i=0; i<SOB.size(); i++)
        total += SOB[i].amount;
    for(unsigned int i=0; i<SOBP.size(); i++)
        total += SOBP[i].nCajas();
    return total;
}

static int PalletsFisicosNoCargadosLogLimpioV9(vector<Pallet>& SOBP)
{
    set<int> ids;
    for(unsigned int i=0; i<SOBP.size(); i++)
    {
        int idp = SOBP[i].getid_pallet();
        if(idp >= 0)
            ids.insert(idp);
    }
    return (int)ids.size();
}

struct FragResumenLogLimpioV9
{
    double cajas_mip;
    double pallets_equivalentes_destino;
    set<int> pallets;
    FragResumenLogLimpioV9(): cajas_mip(0), pallets_equivalentes_destino(0) {}
};

static void AgregaMIPFragLogLimpioV9(map<string, FragResumenLogLimpioV9>& frag,
                                     int edge_id, vector<Edge_parts>& partes, vector<Producto>& Prod)
{
    for(unsigned int i=0; i<partes.size(); i++)
    {
        Edge_parts& ep = partes[i];
        if(!EsTipoCajasLogLimpioV9(ep.type))
            continue;
        if(ep.id_predec >= 0)
            continue; // solo evento de formacion fisica
        string key = KeyFragLogLimpioV9(edge_id, ClaseFlujoLogLimpioV9(ep.type),
                                        ep.atributo, ep.id_predec, ep.id_sucesor,
                                        ep.descarga);
        frag[key].cajas_mip += ep.amount;
        int prodid=get_Prod_id(ep.atributo,Prod);
        if(prodid>=0) {
            const double cpp=Prod[prodid].get_CajasPallet(ep.destino_final_anticipado);
            if(cpp>0) frag[key].pallets_equivalentes_destino += ep.amount/cpp;
        }
    }
}

static void AgregaPalletFragLogLimpioV9(map<string, FragResumenLogLimpioV9>& frag,
                                        int edge_id, vector<vector<Pallet> >& carga,
                                        const string& flujo_base, vector<Producto>& Prod)
{
    for(unsigned int f=0; f<carga.size(); f++)
    {
        for(unsigned int p=0; p<carga[f].size(); p++)
        {
            Pallet& pallet = carga[f][p];
            if(pallet.get_prev_edge() >= 0)
                continue; // copias en arcos sucesores no son nueva formacion
            for(unsigned int b=0; b<pallet.BC.size(); b++)
            {
                Bunch_cajas& bc = pallet.BC[b];
                string tipo = TipoOriginalBunchLogLimpioV9(bc, flujo_base);
                if(!EsTipoCajasLogLimpioV9(tipo))
                    continue;
                string producto = bc.getProduct(Prod);
                string key = KeyFragLogLimpioV9(edge_id, ClaseFlujoLogLimpioV9(tipo), producto,
                                                pallet.get_prev_edge(), pallet.get_next_edge(),
                                                bc.get_descarga());
                frag[key].pallets.insert(pallet.getid_pallet());
            }
        }
    }
}

static void AgregaPalletFrag3DLogLimpioV9(map<string, FragResumenLogLimpioV9>& frag,
                                          int edge_id, vector<vector<vector<Pallet> > >& cargas,
                                          const string& flujo_base, vector<Producto>& Prod)
{
    for(unsigned int k=0; k<cargas.size(); k++)
        AgregaPalletFragLogLimpioV9(frag, edge_id, cargas[k], flujo_base, Prod);
}

static int ViolacionesFragmentacionEstrictaLogLimpioV9(vector<Edge>& Edges, vector<Producto>& Prod)
{
    map<string, FragResumenLogLimpioV9> frag;
    for(unsigned int e=0; e<Edges.size(); e++)
    {
        AgregaMIPFragLogLimpioV9(frag, (int)e, Edges[e].x, Prod);
        AgregaMIPFragLogLimpioV9(frag, (int)e, Edges[e].xr, Prod);
        AgregaMIPFragLogLimpioV9(frag, (int)e, Edges[e].x2, Prod);
        AgregaMIPFragLogLimpioV9(frag, (int)e, Edges[e].xs, Prod);

        AgregaPalletFragLogLimpioV9(frag, (int)e, Edges[e].CargaD, "x", Prod);
        AgregaPalletFrag3DLogLimpioV9(frag, (int)e, Edges[e].CargaR, "xr", Prod);
        AgregaPalletFrag3DLogLimpioV9(frag, (int)e, Edges[e].Carga2, "x2", Prod);
        AgregaPalletFrag3DLogLimpioV9(frag, (int)e, Edges[e].CargaS, "xs", Prod);
    }

    int violaciones = 0;
    const double EPS = 1e-9;
    for(map<string, FragResumenLogLimpioV9>::iterator it=frag.begin(); it!=frag.end(); ++it)
    {
        const string& key = it->first;
        FragResumenLogLimpioV9& fr = it->second;
        int usados = (int)fr.pallets.size();
        if(usados <= 1 || fr.cajas_mip <= EPS)
            continue;

        vector<string> partes;
        string token;
        stringstream ss(key);
        while(getline(ss, token, '|')) partes.push_back(token);
        if(partes.size() < 3) continue;
        int edge_id = atoi(partes[0].c_str());
        string producto = partes[2];
        int pid = get_Prod_id(producto, Prod);
        if(pid < 0 || edge_id < 0 || edge_id >= (int)Edges.size())
            continue;

        double capPesoKg = Factor * (double)Edges[edge_id].CapKilosTrucks();
        double capPeso = (Prod[pid].get_PesoCaja() > EPS) ? capPesoKg / Prod[pid].get_PesoCaja() : 1e30;
        if(cajas_enteras) capPeso = floor(capPeso + EPS);
        if(capPeso <= EPS) continue;
        // Cota volumen con capacidades (producto,destino), combinando
        // fracciones de pallet incluso si hay distintos destinos.
        double minPallets = max(fr.pallets_equivalentes_destino, fr.cajas_mip / capPeso);
        int minimo = (int)ceil(minPallets - EPS);
        if(usados > minimo)
            ++violaciones;
    }
    return violaciones;
}

static void LogFinLimpioV9(double segundos, vector<Edge>& Edges, vector<Producto>& Prod,
                           vector<Edge_parts>& SOB, vector<Pallet>& SOBP)
{
    double cajasNoTransportadas = CajasNoTransportadasLogLimpioV9(SOB, SOBP);
    int violaciones = ViolacionesFragmentacionEstrictaLogLimpioV9(Edges, Prod);
    int palletsNoCargados = PalletsFisicosNoCargadosLogLimpioV9(SOBP);

    cout << endl;
    cout << "Fin heuristica." << endl;
    cout << fixed << setprecision(2);
    cout << "Tiempo total: " << segundos << " s" << endl;
    cout << "Cajas fisicas no transportadas: " << cajasNoTransportadas << endl;
    cout << "Fragmentacion estricta: " << violaciones << endl;
    cout << "Pallets fisicos no cargados: " << palletsNoCargados << endl;
}

//************************** FUNCIONES PARA CARGAR CAMIONES, PRIMERO PRODUCTOS A PALLETS Y DESPUÉS PALLETS A CAMIONES ************************

void Cargando_pallets(Graph& G, vector<Edge>& Edges, vector <Node>& Nodes, vector<Producto>& Prod, vector<Edge_parts>& SOB, vector<Pallet>& SOBP, vector<Familia>& FA)
{
	int Cam = 0;
    vector<vector<Pallet>> CargaAux;
    bool cond = false;
    int PalletN = 1;
	for (unsigned int i = 0; i<Edges.size(); i++)
	{
        if((Edges[i].y.size()>0) || (cond))
        {
            vector<Camion> caux;
            Edges[i].cargaPalletsProductos(PalletN, Prod, Edges[i].x, Edges[i].z, Edges[i].CargaD,-1,-1,-1, SOB,FA);
            Edges[i].LoadCamionesEdge(Cam,caux,Edges[i].CamionesD, Edges[i].CargaD, CargaAux, Edges[i].y, Prod, Nodes, -1,-1,SOBP, false,FA);
            Cam += Edges[i].CamionesD.size();
        }
	}       // end for

}

//reduciendo pallets. Output son los pallets reducidos desde pp. En BCS quedan las cajas que se bajan
vector<Pallet> Reduciendo_pallets(int edge_id, double peso_a_reducir, vector<Pallet>& pp, vector<Bunch_cajas>& BCS, vector<Producto>& Prod)
{
  //  se trata de empezar a reducir a ls que tengan mayor cuadratura primero
    for(unsigned int k=0; k<pp.size(); k++)
        pp[k].OcupPesoCuad(Prod);
    sort(pp.begin(), pp.end(), &CompareCUAD);
    double faltante = peso_a_reducir;

    vector<Pallet> aux;
    aux.clear();
    BCS.clear();
    
    for(unsigned int k=0; k<pp.size(); k++)
    {
        pp[k].OcupPesoCuad(Prod);
        double UmbralPeso = F3*pp[k].peso;
        double targetR = pp[k].peso - UmbralPeso;
        if(faltante < UmbralPeso)
            targetR = pp[k].peso - faltante;

        pp[k].desarma_pallet2(targetR, BCS, Prod);
        aux.push_back(pp[k]);
        double reduccion = min(UmbralPeso,faltante);
        faltante -= reduccion;
        
        if(faltante <= 0)
            break;
    }
    return(aux);
}                   // end reduciendoPallets

void FindModifyPallet(int current_edge_id, Pallet PMod, vector<Edge>& Edges, vector<Producto>& Prod)
{
    for(unsigned pp=0; pp<Edges.size(); pp++)
    {
        for(unsigned int jj=0; jj<Edges[pp].CamionesD.size(); jj++)
        {
            for(unsigned int kk=0; kk<Edges[pp].CamionesD[jj].carga.size(); kk++)
            {
                if((Edges[pp].CamionesD[jj].carga[kk].getid_pallet() == PMod.getid_pallet())&&(current_edge_id != pp))
                {
                    Edges[pp].CamionesD[jj].carga[kk].BC = PMod.BC;
                    Edges[pp].CamionesD[jj].carga[kk].OcupPesoCuad(Prod);
                }
            }
        }
        
        for(unsigned int ii=0; ii<Edges[pp].Camiones2.size(); ii++)
        {
            for(unsigned int jj=0; jj<Edges[pp].Camiones2[ii].size(); jj++)
            {
                for(unsigned int kk=0; kk<Edges[pp].Camiones2[ii][jj].carga.size(); kk++)
                {
                    if((Edges[pp].Camiones2[ii][jj].carga[kk].getid_pallet() == PMod.getid_pallet())&&(current_edge_id != pp))
                    {
                        Edges[pp].Camiones2[ii][jj].carga[kk].BC = PMod.BC;
                        Edges[pp].Camiones2[ii][jj].carga[kk].OcupPesoCuad(Prod);
                    }
                }
            }
        }       // end for Camiones2
        
        for(unsigned int ii=0; ii<Edges[pp].CamionesS.size(); ii++)
        {
            for(unsigned int jj=0; jj<Edges[pp].CamionesS[ii].size(); jj++)
            {
                for(unsigned int kk=0; kk<Edges[pp].CamionesS[ii][jj].carga.size(); kk++)
                {
                    if((Edges[pp].CamionesS[ii][jj].carga[kk].getid_pallet() == PMod.getid_pallet())&&(current_edge_id != pp))
                    {
                        Edges[pp].CamionesS[ii][jj].carga[kk].BC = PMod.BC;
                        Edges[pp].CamionesS[ii][jj].carga[kk].OcupPesoCuad(Prod);
                    }
                }
            }
        }       // end for CamionesS

    }

}       //end función que modifica pallet

//si está en SOB, return1, si está en CamAux, return 2, si está en CamC, return 3
int FindPalletCamiones(int pallet_id, vector<Pallet> SOB, vector<Camion>& CamAux, vector<Camion>& CamC, int* pos1, int* pos2)
{
    for(unsigned m=0; m<SOB.size(); m++)
    {
        if(SOB[m].getid_pallet() == pallet_id)
        {
            *pos1 = m;
            *pos2 = -1;
            return(1);
        }
    }
    for(unsigned int i=0; i<CamAux.size(); i++)
    {
        for(unsigned int j=0; j<CamAux[i].carga.size(); j++)
        {
            if(CamAux[i].carga[j].getid_pallet() == pallet_id)
            {
                *pos1 = i;
                *pos2 = j;
                return(2);
            }
        }
    }
    for(unsigned int i=0; i<CamC.size(); i++)
    {
        for(unsigned int j=0; j<CamC[i].carga.size(); j++)
        {
            if(CamC[i].carga[j].getid_pallet() == pallet_id)
            {
                *pos1 = i;
                *pos2 = j;
                return(3);
            }
        }
    }
    return(-1);
}   //end FindPalletCamiones

void EjecutaReduccion(int edge_id, vector<Camion>& CamAux, vector<Camion>& CCons, vector<Pallet>& SOBPA3, vector<Pallet>& PalletsReducidos, vector<Bunch_cajas>& BCS, vector<Producto>& Prod, vector<Familia>& FA)
{
    double peso_total_abajo = 0;
    double peso_a_reducir = 0;
    bool cong = FA[SOBPA3[0].familia].congelado;
    for(unsigned int k=0; k<SOBPA3.size(); k++)
    {
        SOBPA3[k].OcupPesoCuad(Prod);
        peso_total_abajo += SOBPA3[k].peso;
    }
    
    if(SOBPA3.size() == 1)
        peso_a_reducir = F1*peso_total_abajo;
    else if(SOBPA3.size() > 1)
        peso_a_reducir = F2*peso_total_abajo;
    
    vector<Pallet> Aux;
    Aux.clear();
    for(unsigned m=0; m<SOBPA3.size(); m++)
        Aux.push_back(SOBPA3[m]);
    for(unsigned int ii=0; ii<CamAux.size();ii++)
    {
        for(unsigned int j=0; j<CamAux[ii].carga.size(); j++)
        {
            if(cong == FA[CamAux[ii].carga[j].familia].congelado)
                Aux.push_back(CamAux[ii].carga[j]);
        }
    }
    if(CCons.size()>0)
    {
        for(unsigned int ii=0; ii<CCons.size();ii++)
        {
            for(unsigned int j=0; j<CCons[ii].carga.size(); j++)
            {
                if(cong == FA[CCons[ii].carga[j].familia].congelado)
                    Aux.push_back(CCons[ii].carga[j]);
            }
        }
    }

    PalletsReducidos = Reduciendo_pallets(edge_id, peso_a_reducir, Aux, BCS, Prod);
    
    for(unsigned int m=0; m<PalletsReducidos.size(); m++)
    {
        int pos1, pos2;
        int tipoM = FindPalletCamiones(PalletsReducidos[m].getid_pallet(), SOBPA3, CamAux, CCons, &pos1, &pos2);
        if(tipoM == 1)
            SOBPA3[pos1] = PalletsReducidos[m];
        else if(tipoM == 2)
            CamAux[pos1].carga[pos2] = PalletsReducidos[m];
        else if(tipoM == 3)
            CCons[pos1].carga[pos2] = PalletsReducidos[m];
    }
}       //fin de reducción de pallets

void IterandoCargaSobrante(int edge_id, bool PP, vector<Camion>& CamAux, vector<Camion>& CCons, vector<Edge>& Edges, vector<Pallet>& SOBPI, vector<Pallet>& SOBPF, vector<Producto>& Prod, vector<Familia>& FA)
{
    
    for(unsigned int p=0; p<NITERSP; p++)
    {
        if(PP)
            Edges[edge_id].FixPalletsNoCargadosPP(CamAux, SOBPI, NOPTIONS, Prod, SOBPF, FA);
        else
            Edges[edge_id].FixPalletsNoCargadosPS(CamAux, CCons, SOBPI, NOPTIONS, Prod, SOBPF, FA);
                
        if(SOBPF.size() == 0)     // logré cargar el pallet correctamente
        {
            SOBPI.clear();
            break;
        }
        else
        {
            SOBPI.clear();
            for(unsigned int p=0; p<SOBPF.size(); p++)
                SOBPI.push_back(SOBPF[p]);
    
            SOBPF.clear();
        }       // end else
        
    }   // end for
    SOBPF = SOBPI;
    
}   // end function


// cargando sobrante, que no pude cargar en arcos directos (consolidación, es decir planta-planta, i es el id del edge
// sólo trata de cargar el primer elemento de sobrante SOBPA, si aparecen más los trata de cargar en una nueva llamada a la función
void Cargando_sobranteIND_PP(int i, vector<Camion>& CamAux, vector<Edge>& Edges, vector<Pallet>& SOBPA, vector<Pallet>& SOBPA3, vector<Producto>& Prod, vector<Familia>& FA, vector<Bunch_cajas>& BunchesRetiradosPP)
{
    vector<Pallet> SOBPA2;
    SOBPA2.clear();
    SOBPA2 = SOBPA;
//    SOBPA2.push_back(SOBPA[idSOB]);
    
    vector<Camion> CamAux2;
    CamAux2.clear();
    IterandoCargaSobrante(i, true, CamAux, CamAux2, Edges, SOBPA2, SOBPA3, Prod, FA);
    
    //hay que descargar algunas cajas
    if((SOBPA3.size()>0) && (COND_DESARMA))
    {
        vector<Bunch_cajas> BCS;
        BCS.clear();
        
        for(unsigned int p=0; p<NITERDES; p++)
        {
            CamAux2.clear();
            vector<Bunch_cajas> BCS_ITER;
            BCS_ITER.clear();
            vector<Pallet> PalletsReducidos;
            PalletsReducidos.clear();
            
            EjecutaReduccion(i, CamAux, CamAux2, SOBPA3, PalletsReducidos, BCS_ITER, Prod, FA);
            // Antes se perdian estos BCS al terminar la iteracion.
            BunchesRetiradosPP.insert(BunchesRetiradosPP.end(), BCS_ITER.begin(), BCS_ITER.end());
            BCS.insert(BCS.end(), BCS_ITER.begin(),BCS_ITER.end());
            
            vector<Pallet> SOBPA5;
            SOBPA5.clear();
            
            vector<Camion> CAuxF;
            CAuxF.clear();
            IterandoCargaSobrante(i, true, CamAux, CAuxF, Edges, SOBPA3, SOBPA5, Prod, FA);
         
            if(SOBPA5.size() == 0)     // logré cargar el pallet correctamente
            {
                SOBPA3.clear();
                break;
            }
            else
            {
                SOBPA3.clear();
                for(unsigned int p=0; p<SOBPA5.size(); p++)
                    SOBPA3.push_back(SOBPA5[p]);
        
                SOBPA5.clear();
            }       // end else

            //Ahora se reparan los mismos pallets en otros edges
            for(unsigned int mm=0; mm<PalletsReducidos.size(); mm++)
                FindModifyPallet(i, PalletsReducidos[mm], Edges, Prod);
        
        }   // end for niteraciones
    }       // end if chequeando si es necesario reducir cajas
    
}   // end fn cargando sobranteIND

// Devuelve true si el pallet ya contiene el producto indicado.
// Se usa en la recarga posterior al desarme para no crear nuevas
// apariciones producto-pallet que rompan la regla estricta global.
bool PalletContieneProductoRecargaV9(Pallet& P, int idProd)
{
    for(unsigned int b=0; b<P.BC.size(); b++)
    {
        if(P.BC[b].get_idP() == idProd)
            return true;
    }
    return false;
}

bool CheckLoadCamionVector(Bunch_cajas BC, vector<Camion>& CamAux, vector<Producto>& Prod, int* id_pallet)
{
    string ProdCODE = BC.getProduct(Prod);
    int id_prod = get_Prod_id(ProdCODE, Prod);
    if(id_prod < 0)
    {
        *id_pallet = -1;
        return(false);
    }

    int familiaCE = Prod[id_prod].get_familia();

    for(unsigned int j=0; j<CamAux.size(); j++)
    {
        for(unsigned int i=0; i<CamAux[j].carga.size(); i++)
        {
            if(CamAux[j].carga[i].getid_pallet() == -100) continue; // V5.5d0d
            bool Factible1 = (familiaCE == CamAux[j].carga[i].familia);
            bool Factible2 = !CamAux[j].sobreCargaK(BC.pesoBunch(Prod), Prod);
            bool Factible3 = (CamAux[j].carga[i].get_prev_edge() == -1)&&(CamAux[j].carga[i].get_next_edge() == -1);
            bool Factible4 = CamAux[j].carga[i].cargaExtra_pallet(BC,Prod);

            // CORRECCION 05F - ESTRICTEZ GLOBAL:
            // La etapa de desarme/recarga se ejecuta despues de armar pallets.
            // Si se permite recargar un Bunch_cajas en cualquier pallet de la misma
            // familia, se puede crear una nueva aparicion producto-pallet y romper
            // la regla producto-primero estricta.
            // Por eso, la recarga solo puede usar un pallet que YA contenia ese
            // mismo producto. Si no existe capacidad en esos pallets, las cajas
            // permanecen como sobrante en vez de inducir sobrefragmentacion.
            bool Factible5 = PalletContieneProductoRecargaV9(CamAux[j].carga[i], id_prod);
            
            if(Factible1 && Factible2 && Factible3 && Factible4 && Factible5)
            {
                CamAux[j].carga[i].BC.push_back(BC);
                CamAux[j].carga[i].OcupPesoCuad(Prod);
                *id_pallet = CamAux[j].carga[i].getid_pallet();
                CamAux[j].computePesoOcupacion();
                
                return(true);
            }
        }
    }       //end for
    *id_pallet = -1;
    return(false);
}

//recarga cajas que quedan abajo siempre y cuando sea factible hacerlo. Sólo recarga pallets que son directos, para no enturbiar asignaciones doble, así que esta fn es solo para carga en arcos PS
void RecargaBunchCajas(vector<Bunch_cajas>& CargaExtra, vector<Camion>& CamAux, vector<Camion>& CCons, vector<Edge>& Edges, vector<Producto>& Prod, vector<Bunch_cajas>& Sobrante, vector<int>& palletsR)
{
    Sobrante.clear();
    palletsR.clear();
    
    int cont=0;
    for(unsigned int k=0; k<CargaExtra.size(); k++)
    {
        if(CargaExtra[k].getCajas() > 0)
        {
            cont++;
            int id_pallet;
            bool cond = CheckLoadCamionVector(CargaExtra[k], CamAux, Prod, &id_pallet);
            
            if((!cond)&&(CCons.size()>0))
                cond = CheckLoadCamionVector(CargaExtra[k], CCons, Prod, &id_pallet);
            if(!cond)
                Sobrante.push_back(CargaExtra[k]);
            else
                palletsR.push_back(id_pallet);
        }
    }       // end for
}

// cargando sobrante, que no pude cargar en arcos directos (planta-sucursal), i es el id del edge
// sólo trata de cargar el primer elemento de sobrante SOBPA, si aparecen más los trata de cargar en una nueva llamada a la función
// considera además de los camiones directos, los camiones consolidados y los pallets que se cargan en esta planta, dejando invariantes los que vienen de una planta previa
void Cargando_sobranteIND_PS(int i, vector<Camion>& CamAux, vector<Camion>& CCons, vector<Edge>& Edges, vector<Pallet>& SOBPA, vector<Pallet>& SOBPA3, vector<Producto>& Prod, vector<Familia>& FA, vector<Bunch_cajas>& BunchesNoRecargadosR0)
{
    vector<Pallet> SOBPA2;
    SOBPA2.clear();
    SOBPA2 = SOBPA;
    
    IterandoCargaSobrante(i, false, CamAux, CCons, Edges, SOBPA2, SOBPA3, Prod, FA);
    
    //hay que descargar algunas cajas //CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCOMPLETARRRRRRRRRRRRRRRRRRRR
    if((SOBPA3.size()>0)&&(COND_DESARMA))
    {
        vector<Bunch_cajas> BCS;
        BCS.clear();
        
        for(unsigned int p=0; p<NITERDES; p++)
        {
            vector<Bunch_cajas> BCS_ITER;
            BCS_ITER.clear();
            vector<Pallet> PalletsReducidos;
            PalletsReducidos.clear();
            EjecutaReduccion(i, CamAux, CCons, SOBPA3, PalletsReducidos, BCS_ITER, Prod, FA);
            
            BCS.insert(BCS.end(), BCS_ITER.begin(),BCS_ITER.end());
            
            vector<Pallet> SOBPA5;
            SOBPA5.clear();
            
            vector<Camion> CAuxF;
            CAuxF.clear();
            IterandoCargaSobrante(i, false, CamAux, CCons, Edges, SOBPA3, SOBPA5, Prod, FA);
            
            if(SOBPA5.size() == 0)     // logré cargar el pallet correctamente
            {
                SOBPA3.clear();
                break;
            }
            else
            {
                SOBPA3.clear();
                for(unsigned int p=0; p<SOBPA5.size(); p++)
                    SOBPA3.push_back(SOBPA5[p]);
        
                SOBPA5.clear();
            }       // end else

            //Ahora se reparan los mismos pallets en otros edges
            for(unsigned int mm=0; mm<PalletsReducidos.size(); mm++)
                FindModifyPallet(i, PalletsReducidos[mm], Edges, Prod);
            
        }   // end for niteraciones

        //Ahora se trata de cargar los Bunch_Cajas resultantes en algún lugar factible
        vector<Bunch_cajas> BCS2;
        vector<int> PalletID;
        BCS2.clear();
        RecargaBunchCajas(BCS, CamAux, CCons, Edges, Prod, BCS2, PalletID);

        // V5.2: conservar los bunches no recargados hasta el cierre R0 estricto.
        // Se registran como sobrante final solo despues de darles la oportunidad
        // de volver a un pallet compatible que ya contenga el mismo producto.
        BunchesNoRecargadosR0.insert(BunchesNoRecargadosR0.end(),
                                      BCS2.begin(), BCS2.end());
    }       // end if chequeando si es necesario reducir cajas

}   // end fn cargando sobranteIND_PS

// ============================================================================
// RESCATE 05F HIBRIDO V4: maxima demanda real con fragmentacion minimizada despues.
// R1: mismo producto en pallet existente (estricto; demanda y cuadratura).
// R3: SOLO demanda real; pallet existente de la misma familia/contexto.
// R4: SOLO demanda real; pallet fisico adicional si cabe en camion compatible.
// D1: defragmentacion conservadora posterior, sin perder cajas ni crear pallets.
// La cuadratura es relleno: no puede crear nuevas apariciones ni pallets adicionales.
// R2 se ejecuta dentro de cargaPalletsProductos como reempaque estricto.
// ============================================================================

static bool EsCuadraturaEP05F(const Edge_parts& ep)
{
    return !ep.type.empty() && ep.type[0] == 'q';
}

static bool ContextoCompatiblePallet05F(Pallet& p, const Edge_parts& ep)
{
    if(p.getid_pallet() == -100) return false; // V5.5d0d: dummy no es pallet comercial
    return p.get_prev_edge() == ep.id_predec
        && p.get_next_edge() == ep.id_sucesor
        && p.get_descarga() == ep.descarga;
}

static bool PalletTieneProducto05F(Pallet& p, int idProd)
{
    if(p.getid_pallet() == -100) return false;
    for(unsigned int b=0; b<p.BC.size(); ++b)
        if(p.BC[b].get_idP() == idProd)
            return true;
    return false;
}

static bool ProductoPresenteContexto05F(vector<Camion>& camiones, const Edge_parts& ep,
                                         int idProd)
{
    for(unsigned int c=0; c<camiones.size(); ++c)
        for(unsigned int p=0; p<camiones[c].carga.size(); ++p)
            if(ContextoCompatiblePallet05F(camiones[c].carga[p], ep)
               && PalletTieneProducto05F(camiones[c].carga[p], idProd))
                return true;
    return false;
}

static void SincronizaPalletCarga05F(vector<vector<Pallet>>& cargaP, Pallet& mod)
{
    int fam = mod.familia;
    if(fam < 0 || fam >= (int)cargaP.size())
        return;
    for(unsigned int p=0; p<cargaP[fam].size(); ++p)
    {
        if(cargaP[fam][p].getid_pallet() == mod.getid_pallet())
        {
            cargaP[fam][p] = mod;
            return;
        }
    }
}

static double MaxCajasEnPalletCamion05F(Pallet& pallet, Camion& camion,
                                         int idProd, double solicitadas,
                                         vector<Producto>& Prod, const string& destino)
{
    if(pallet.getid_pallet() == -100) return 0;
    const double EPS = 1e-9;
    if(idProd < 0 || idProd >= (int)Prod.size() || solicitadas <= EPS)
        return 0;

    if(pallet.BC.size() > 0)
        pallet.OcupPesoCuad(Prod);
    else
    {
        pallet.ocupacion = 0;
        pallet.peso = 0;
    }
    camion.computePesoOcupacion();

    double cpp = Prod[idProd].get_CajasPallet(destino);
    double pesoCaja = Prod[idProd].get_PesoCaja();
    double porVolumen = (1.0 - pallet.ocupacion) * cpp;
    double porKilos = (pesoCaja > EPS) ? (camion.capacK - camion.peso) / pesoCaja : solicitadas;
    double maxCajas = min(solicitadas, min(porVolumen, porKilos));
    if(cajas_enteras)
        maxCajas = floor(maxCajas + EPS);
    if(maxCajas < EPS)
        return 0;
    return maxCajas;
}

static bool PalletTieneBunchCompatibleR0Desarme05F(Pallet& pallet,
                                                     Bunch_cajas& referencia)
{
    for(unsigned int b=0; b<pallet.BC.size(); ++b)
    {
        Bunch_cajas& existente = pallet.BC[b];
        if(existente.get_idP() == referencia.get_idP()
           && existente.getFrescura() == referencia.getFrescura()
           && existente.getSuper() == referencia.getSuper()
           && existente.get_descarga() == referencia.get_descarga()
           && existente.getTipoOriginal() == referencia.getTipoOriginal())
            return true;
    }
    return false;
}

// Exige un lote razonable cuando el rescate AGREGA una aparicion
// de producto en un pallet que todavia no lo contenia (R3), o crea
// un pallet nuevo (R4). No es una restriccion fisica adicional:
// es un criterio de ordenamiento configurable, expresado sobre el CPP
// producto-destino; el peso se valida por separado.
namespace V55d2Orden {
struct Rechazo {
    int arco;
    string operacion, producto, destino;
    double cajas_posibles, umbral, pendiente;
};
static vector<Rechazo>& Rechazos() { static vector<Rechazo> v; return v; }
static double CapacidadEfectiva(int idProd, const string& destino, vector<Producto>& prod) {
    const double EPS = 1e-9;
    if(destino.empty() && !prod[idProd].cajasPalletDest.empty())
        throw runtime_error("CPP ERROR FATAL: destino no resuelto en rescate conservador");
    double cpp=prod[idProd].get_CajasPallet(destino);
    double cap=cpp;
    if(cajas_enteras) cap=floor(cap+EPS);
    if(!isfinite(cap) || cap<=EPS) {
        throw runtime_error("CPP ERROR FATAL: capacidad efectiva invalida en rescate conservador");
    }
    return cap;
}
static bool Cumple(double cajas, double fraccion, int idProd,
                   const string& destino, vector<Producto>& prod) {
    if(!GraspPPEstrictaParametros::RESCATE_CONCENTRACION_CONTROLADA || fraccion<=0.0)
        return true;
    return V55d2Concentracion::Acepta(cajas,CapacidadEfectiva(idProd,destino,prod),fraccion,cajas_enteras);
}
static void Registrar(int arco, const string& operacion, const string& producto,
                     const string& destino, double cajas, double pendiente,
                     double fraccion, int idProd, vector<Producto>& prod) {
    double umbral=V55d2Concentracion::Umbral(CapacidadEfectiva(idProd,destino,prod),fraccion,cajas_enteras);
    Rechazo r={arco,operacion,producto,destino,cajas,umbral,pendiente};
    Rechazos().push_back(r);
}
static void Guardar(const string& ruta) {
    ofstream out((ruta+"/AUDIT_RESCATES_CONCENTRACION_V55d2.csv").c_str());
    out << "arco;operacion;producto;destino;cajas_factibles;umbral_cajas;pendiente_original\n";
    out << setprecision(12);
    for(size_t i=0;i<Rechazos().size();++i) {
        const Rechazo& r=Rechazos()[i];
        out << r.arco << ';' << r.operacion << ';' << r.producto << ';' << r.destino << ';'
            << r.cajas_posibles << ';' << r.umbral << ';' << r.pendiente << '\n';
    }
}
} // namespace V55d2Orden

static double InsertaEnPalletsExistentes05F(int edge_id, const string& contexto,
                                             Edge_parts& ep, vector<Camion>& camiones,
                                             vector<vector<Pallet>>& cargaP,
                                             vector<Producto>& Prod,
                                             bool exigeMismoProducto,
                                             const string& etapa,
                                             bool productoYaPresente,
                                             Bunch_cajas* referenciaBunch = NULL)
{
    (void)edge_id;
    (void)contexto;
    (void)etapa;
    (void)productoYaPresente;
    const double EPS = 1e-9;
    int idProd = get_Prod_id(ep.atributo, Prod);
    if(idProd < 0)
        return 0;
    int fam = Prod[idProd].get_familia();
    double totalInsertado = 0;

    for(unsigned int c=0; c<camiones.size() && ep.amount > EPS; ++c)
    {
        for(unsigned int p=0; p<camiones[c].carga.size() && ep.amount > EPS; ++p)
        {
            Pallet& pal = camiones[c].carga[p];
            if(pal.getid_pallet() == -100) continue; // R1/R3/R0 nunca usan dummy
            if(pal.familia != fam || !ContextoCompatiblePallet05F(pal, ep))
                continue;

            bool contiene = PalletTieneProducto05F(pal, idProd);
            if(exigeMismoProducto && !contiene)
                continue;
            if(referenciaBunch != NULL
               && !PalletTieneBunchCompatibleR0Desarme05F(pal, *referenciaBunch))
                continue;
            if(!exigeMismoProducto && contiene)
                continue; // R1 ya probo estos pallets

            double cargar = MaxCajasEnPalletCamion05F(pal, camiones[c], idProd, ep.amount, Prod, ep.destino_final_anticipado);
            if(cargar <= EPS)
                continue;
            if(!exigeMismoProducto &&
               !V55d2Orden::Cumple(cargar,
                   GraspPPEstrictaParametros::MIN_FRACCION_CPP_NUEVA_APARICION_R3,
                   idProd, ep.destino_final_anticipado, Prod))
            {
                V55d2Orden::Registrar(edge_id,"R3_NUEVA_APARICION",ep.atributo,
                   ep.destino_final_anticipado,cargar,ep.amount,
                   GraspPPEstrictaParametros::MIN_FRACCION_CPP_NUEVA_APARICION_R3,idProd,Prod);
                continue;
            }

            Bunch_cajas bc(Prod[idProd].getid(), cargar, ep.frescura, ep.SuperMercado,
                           EsCuadraturaEP05F(ep), ep.descarga, ep.type,
                           ep.destino_final_anticipado, ep.origen_edge_part);
            if(!pal.cargaExtra_pallet(bc, Prod))
                continue;
            if(camiones[c].sobreCargaK(bc.pesoBunch(Prod), Prod))
                continue;

            pal.BC.push_back(bc);
            pal.ActualizaDestinoAnticipado();
            pal.OcupPesoCuad(Prod);
            camiones[c].computePesoOcupacion();
            SincronizaPalletCarga05F(cargaP, pal);

            ep.amount -= cargar;
            if(ep.amount < EPS) ep.amount = 0;
            totalInsertado += cargar;
        }
    }
    return totalInsertado;
}

static double CreaPalletAdicionalEnCamiones05F(int edge_id, const string& contexto,
                                                Edge_parts& ep, vector<Camion>& camiones,
                                                vector<vector<Pallet>>& cargaP,
                                                vector<Producto>& Prod,
                                                vector<Familia>& FA,
                                                int& PalletN,
                                                bool productoYaPresente)
{
    (void)edge_id;
    (void)contexto;
    (void)productoYaPresente;
    const double EPS = 1e-9;
    int idProd = get_Prod_id(ep.atributo, Prod);
    if(idProd < 0)
        return 0;
    int fam = Prod[idProd].get_familia();
    if(fam < 0 || fam >= (int)FA.size() || fam >= (int)cargaP.size())
        return 0;

    double totalInsertado = 0;
    bool congelado = FA[fam].congelado;

    while(ep.amount > EPS)
    {
        int mejorCam = -1;
        double mejorCajas = 0;
        int mejorHolguraP = 1000000;
        bool mejorConDummy = false;
        double pesoCaja = Prod[idProd].get_PesoCaja();
        double cpp = Prod[idProd].get_CajasPallet(ep.destino_final_anticipado);

        for(unsigned int c=0; c<camiones.size(); ++c)
        {
            camiones[c].computePesoOcupacion();
            if(camiones[c].sobreCargaP(1))
                continue;

            // V5.5c: UN congelado solo rompe paridad; evaluar pareja real+dummy
            // como alternativa fisica completa, sin alterar aun el camion.
            bool conDummy = false;
            V54d::ControlR4 termico = V54d::EvaluarTermico(camiones[c], congelado, FA);
            if(!termico.valido) {
                if(congelado && termico.causa=="CONGELADOS_QUEDARIAN_IMPARES") {
                    // Evaluacion preliminar de las dos posiciones y del separador.
                    // El peso real se verificara con la cantidad finalmente elegida.
                    V55c::ControlPareja pareja = V55c::EvaluarPareja(camiones[c], 0, FA);
                    if(pareja.valido) conDummy=true;
                    else {
                        V55c::Registrar(edge_id,camiones[c],FA,pareja.causa);
                        V54d::RegistrarBloqueo(edge_id, camiones[c], congelado, termico);
                        continue;
                    }
                } else {
                    V54d::RegistrarBloqueo(edge_id, camiones[c], congelado, termico);
                    continue;
                }
            }

            double porKilos = (pesoCaja > EPS) ? (camiones[c].capacK - camiones[c].peso) / pesoCaja : ep.amount;
            double cargar = min(ep.amount, min(cpp, porKilos));
            if(cajas_enteras)
                cargar = floor(cargar + EPS);
            if(cargar <= EPS)
                continue;
            if(!V55d2Orden::Cumple(cargar,
                   GraspPPEstrictaParametros::MIN_FRACCION_CPP_PALLET_NUEVO_R4,
                   idProd, ep.destino_final_anticipado, Prod))
            {
                V55d2Orden::Registrar(edge_id,"R4_PALLET_ADICIONAL",ep.atributo,
                   ep.destino_final_anticipado,cargar,ep.amount,
                   GraspPPEstrictaParametros::MIN_FRACCION_CPP_PALLET_NUEVO_R4,idProd,Prod);
                continue;
            }

            double pesoExtra = cargar * pesoCaja;
            if(camiones[c].sobreCargaK(pesoExtra, Prod))
                continue;
            if(conDummy) {
                V55c::ControlPareja pareja = V55c::EvaluarPareja(camiones[c],pesoExtra,FA);
                if(!pareja.valido) {
                    V55c::Registrar(edge_id,camiones[c],FA,pareja.causa);
                    continue;
                }
            }

            int holguraP = camiones[c].capacP - camiones[c].nPallets();
            // Minimiza pallets adicionales: primero elegir el camion capaz de
            // llevar mas cajas en este nuevo pallet. A igualdad, completar el
            // camion que ya tiene menos posiciones libres.
            if(mejorCam < 0 || cargar > mejorCajas + EPS
               || (fabs(cargar - mejorCajas) <= EPS && holguraP < mejorHolguraP))
            {
                mejorCam = (int)c;
                mejorCajas = cargar;
                mejorHolguraP = holguraP;
                mejorConDummy = conDummy;
            }
        }

        if(mejorCam < 0 || mejorCajas <= EPS)
            break;

        Pallet nuevo(PalletN, fam, ep.id_predec, ep.id_sucesor, ep.descarga);
        Bunch_cajas bc(Prod[idProd].getid(), mejorCajas, ep.frescura, ep.SuperMercado,
                       EsCuadraturaEP05F(ep), ep.descarga, ep.type,
                           ep.destino_final_anticipado, ep.origen_edge_part);
        nuevo.BC.push_back(bc);
        nuevo.ActualizaDestinoAnticipado();
        nuevo.OcupPesoCuad(Prod);

        if(camiones[mejorCam].sobreCargaP(mejorConDummy ? 2 : 1)
           || camiones[mejorCam].sobreCargaK(nuevo.peso, Prod))
            break;

        // V5.5c: VALIDACION FINAL de la pareja completa ANTES del compromiso.
        // Nunca queda un estado parcial de congelados impares.
        if(mejorConDummy) {
            V55c::ControlPareja finalPareja=V55c::EvaluarPareja(camiones[mejorCam],nuevo.peso,FA);
            if(!finalPareja.valido) {
                V55c::Registrar(edge_id,camiones[mejorCam],FA,finalPareja.causa);
                break;
            }
        } else {
            V54d::ControlR4 controlFinal=V54d::EvaluarTermico(camiones[mejorCam],congelado,FA);
            if(!controlFinal.valido) {
                V54d::RegistrarBloqueo(edge_id,camiones[mejorCam],congelado,controlFinal);
                break;
            }
        }
        // Auditar las DOS posiciones cuando se usa dummy, no una insercion impar.
        V54c::RegistrarR4(edge_id, camiones[mejorCam], nuevo, FA,
                          mejorConDummy ? 1 : 0, mejorConDummy ? 1 : 0);
        // Preparar y verificar todo sobre una copia antes del compromiso.
        Camion camionDespues=camiones[mejorCam];
        if(mejorConDummy) {
            if(!V55c::ComprometerPareja(camionDespues,nuevo,FA)) {
                V55c::Registrar(edge_id,camiones[mejorCam],FA,"FALLO_COMPROMISO_PAREJA");
                break;
            }
        } else {
            nuevo.set_camion(camionDespues.get_idc());
            camionDespues.carga.push_back(nuevo);
            if(fam >= 0 && fam < (int)camionDespues.PalletsPorFamilia.size())
                camionDespues.PalletsPorFamilia[fam]++;
            camionDespues.computePesoOcupacion();
        }
        // El dummy NO se incorpora a cargaP: representacion historica.
        cargaP[fam].push_back(nuevo);
        if(mejorConDummy)
            V55c::Registrar(edge_id,camiones[mejorCam],FA,"ACEPTADO",
                           nuevo.getid_pallet(),mejorCajas,nuevo.peso);
        camiones[mejorCam]=camionDespues;

        ++PalletN;
        ep.amount -= mejorCajas;
        if(ep.amount < EPS) ep.amount = 0;
        totalInsertado += mejorCajas;
    }

    return totalInsertado;
}

// Defragmentacion conservadora: intenta eliminar una aparicion del producto
// moviendo TODO ese producto desde un pallet mixto hacia pallets del mismo
// camion/contexto que YA contienen el producto. No elimina cajas, no crea
// nuevas apariciones, no crea pallets y no deja un pallet fisico vacio.
static int DefragmentaProductoMismoCamion05F(int edge_id, const string& contexto,
                                              const Edge_parts& referencia, int idProd,
                                              vector<Camion>& camiones,
                                              vector<vector<Pallet>>& cargaP,
                                              vector<Producto>& Prod)
{
    (void)edge_id;
    (void)contexto;
    int reducciones = 0;
    bool mejora = true;
    while(mejora)
    {
        mejora = false;
        for(unsigned int c=0; c<camiones.size() && !mejora; ++c)
        {
            for(unsigned int d=0; d<camiones[c].carga.size() && !mejora; ++d)
            {
                Pallet& donorReal = camiones[c].carga[d];
                if(donorReal.getid_pallet() == -100) continue; // D1 tampoco mueve desde dummy
                if(!ContextoCompatiblePallet05F(donorReal, referencia)
                   || !PalletTieneProducto05F(donorReal, idProd))
                    continue;

                bool tieneOtroProducto = false;
                for(unsigned int b=0; b<donorReal.BC.size(); ++b)
                    if(donorReal.BC[b].get_idP() != idProd)
                        tieneOtroProducto = true;
                if(!tieneOtroProducto)
                    continue; // no vaciar un pallet fisico completo

                Camion trial = camiones[c];
                Pallet& donor = trial.carga[d];
                vector<int> borrar;
                bool factible = true;

                for(unsigned int b=0; b<donor.BC.size() && factible; ++b)
                {
                    if(donor.BC[b].get_idP() != idProd)
                        continue;

                    Bunch_cajas bc = donor.BC[b];
                    int destino = -1;
                    double mejorResidual = 1e100;
                    for(unsigned int t=0; t<trial.carga.size(); ++t)
                    {
                        if(t == d)
                            continue;
                        Pallet& target = trial.carga[t];
                        if(target.getid_pallet() == -100) continue; // D1 no mueve hacia dummy
                        if(!ContextoCompatiblePallet05F(target, referencia)
                           || !PalletTieneProducto05F(target, idProd))
                            continue;
                        if(!target.cargaExtra_pallet(bc, Prod))
                            continue;

                        target.OcupPesoCuad(Prod);
                        double residual = 1.0 - (target.ocupacion + bc.ocupBunch(Prod));
                        if(destino < 0 || residual < mejorResidual)
                        {
                            destino = (int)t;
                            mejorResidual = residual;
                        }
                    }

                    if(destino < 0)
                    {
                        factible = false;
                        break;
                    }

                    trial.carga[destino].BC.push_back(bc);
                    trial.carga[destino].OcupPesoCuad(Prod);
                    borrar.push_back((int)b);
                }

                if(!factible || borrar.empty())
                    continue;

                DeleteAllBunch(donor.BC, borrar);
                donor.OcupPesoCuad(Prod);
                trial.computePesoOcupacion();
                camiones[c] = trial;
                for(unsigned int p=0; p<camiones[c].carga.size(); ++p)
                    SincronizaPalletCarga05F(cargaP, camiones[c].carga[p]);

                ++reducciones;
                mejora = true;
            }
        }
    }
    return reducciones;
}


// ============================================================================
// D2 V5: defragmentacion local posterior a V4.
// D2A consolida una aparicion del producto objetivo entre camiones compatibles.
// D2B permite mover exactamente un bunch bloqueador completo y no fragmentante.
// Ninguna operacion pierde cajas, crea pallets/camiones o aumenta fragmentacion.
// ============================================================================
struct ContextoPalletD205F
{
    int prev_edge;
    int next_edge;
    int descarga;
    int familia;
};

struct LocPalletD205F
{
    bool consolidado;
    int camion;
    int pallet;
    LocPalletD205F(bool co=false, int c=-1, int p=-1)
        : consolidado(co), camion(c), pallet(p) {}
};

struct ResultadoMovimientoD205F
{
    int pallet_origen;
    int camion_origen;
    int pallet_destino;
    int camion_destino;
    double cajas;
    int exceso_antes;
    int exceso_despues;
    int producto_bloqueador;
    ResultadoMovimientoD205F()
        : pallet_origen(-1), camion_origen(-1), pallet_destino(-1),
          camion_destino(-1), cajas(0), exceso_antes(0), exceso_despues(0),
          producto_bloqueador(-1) {}
};

struct SnapshotCargaD205F
{
    double cajas_total;
    double cajas_demanda;
    double cajas_cuadratura;
    int pallets_fisicos;
    int camiones;
    map<int,double> cajas_por_producto;
    map<string,int> apariciones;
    SnapshotCargaD205F(): cajas_total(0), cajas_demanda(0), cajas_cuadratura(0),
                           pallets_fisicos(0), camiones(0) {}
};

static ContextoPalletD205F ContextoDePalletD205F(Pallet& p)
{
    ContextoPalletD205F ctx;
    ctx.prev_edge = p.get_prev_edge();
    ctx.next_edge = p.get_next_edge();
    ctx.descarga = p.get_descarga();
    ctx.familia = p.familia;
    return ctx;
}

static bool MismoContextoD205F(Pallet& p, const ContextoPalletD205F& ctx)
{
    return p.getid_pallet() != -100
        && p.get_prev_edge() == ctx.prev_edge
        && p.get_next_edge() == ctx.next_edge
        && p.get_descarga() == ctx.descarga
        && p.familia == ctx.familia;
}

static string ClaveAparicionD205F(int idProd, Pallet& p)
{
    stringstream ss;
    ss << idProd << "|" << p.get_prev_edge() << "|" << p.get_next_edge()
       << "|" << p.get_descarga() << "|" << p.familia;
    return ss.str();
}

static string ClaveGrupoD205F(int idProd, const ContextoPalletD205F& ctx)
{
    stringstream ss;
    ss << idProd << "|" << ctx.prev_edge << "|" << ctx.next_edge
       << "|" << ctx.descarga << "|" << ctx.familia;
    return ss.str();
}

static Camion& CamionLocD205F(vector<Camion>& primarios,
                              vector<Camion>& consolidados,
                              const LocPalletD205F& loc)
{
    return loc.consolidado ? consolidados[loc.camion] : primarios[loc.camion];
}

static Pallet& PalletLocD205F(vector<Camion>& primarios,
                              vector<Camion>& consolidados,
                              const LocPalletD205F& loc)
{
    Camion& cam = CamionLocD205F(primarios, consolidados, loc);
    return cam.carga[loc.pallet];
}

static void AgregaLocsD205F(vector<Camion>& cams, bool consolidado,
                            vector<LocPalletD205F>& out)
{
    for(unsigned int c=0; c<cams.size(); ++c)
        for(unsigned int p=0; p<cams[c].carga.size(); ++p)
            if(cams[c].carga[p].getid_pallet() != -100)
                out.push_back(LocPalletD205F(consolidado, (int)c, (int)p));
}

static vector<LocPalletD205F> LocsTodosPalletsD205F(vector<Camion>& primarios,
                                                     vector<Camion>& consolidados)
{
    vector<LocPalletD205F> out;
    AgregaLocsD205F(primarios, false, out);
    AgregaLocsD205F(consolidados, true, out);
    return out;
}

static set<int> IdsPalletsCargaD205F(vector<vector<Pallet>>& cargaP)
{
    set<int> ids;
    for(unsigned int f=0; f<cargaP.size(); ++f)
        for(unsigned int p=0; p<cargaP[f].size(); ++p)
            if(cargaP[f][p].getid_pallet() >= 0)
                ids.insert(cargaP[f][p].getid_pallet());
    return ids;
}

static bool PalletElegibleCargaD205F(Pallet& p, const set<int>* elegibles)
{
    if(p.getid_pallet() == -100) return false;
    return elegibles == NULL || elegibles->find(p.getid_pallet()) != elegibles->end();
}

static int CuentaAparicionesProductoD205F(vector<Camion>& primarios,
                                           vector<Camion>& consolidados,
                                           const ContextoPalletD205F& ctx,
                                           int idProd,
                                           const set<int>* elegibles = NULL)
{
    int n = 0;
    vector<LocPalletD205F> locs = LocsTodosPalletsD205F(primarios, consolidados);
    for(unsigned int i=0; i<locs.size(); ++i)
    {
        Pallet& p = PalletLocD205F(primarios, consolidados, locs[i]);
        if(PalletElegibleCargaD205F(p, elegibles)
           && MismoContextoD205F(p, ctx) && PalletTieneProducto05F(p, idProd))
            ++n;
    }
    return n;
}

static double CajasProductoContextoD205F(vector<Camion>& primarios,
                                          vector<Camion>& consolidados,
                                          const ContextoPalletD205F& ctx,
                                          int idProd,
                                          const set<int>* elegibles = NULL)
{
    double cajas = 0;
    vector<LocPalletD205F> locs = LocsTodosPalletsD205F(primarios, consolidados);
    for(unsigned int i=0; i<locs.size(); ++i)
    {
        Pallet& p = PalletLocD205F(primarios, consolidados, locs[i]);
        if(!PalletElegibleCargaD205F(p, elegibles) || !MismoContextoD205F(p, ctx))
            continue;
        for(unsigned int b=0; b<p.BC.size(); ++b)
            if(p.BC[b].get_idP() == idProd)
                cajas += p.BC[b].getCajas();
    }
    return cajas;
}

static int ExcesoProductoContextoD205F(vector<Camion>& primarios,
                                        vector<Camion>& consolidados,
                                        const ContextoPalletD205F& ctx,
                                        int idProd,
                                        vector<Producto>& Prod,
                                        const set<int>* elegibles = NULL)
{
    const double EPS = 1e-9;
    if(idProd < 0 || idProd >= (int)Prod.size())
        return 0;
    double cajas = CajasProductoContextoD205F(primarios, consolidados, ctx, idProd, elegibles);
    if(cajas <= EPS) return 0;
    double volumen=0;
    vector<LocPalletD205F> locs=LocsTodosPalletsD205F(primarios,consolidados);
    for(size_t i=0;i<locs.size();++i) {
        Pallet& pal=PalletLocD205F(primarios,consolidados,locs[i]);
        if(!PalletElegibleCargaD205F(pal,elegibles) || !MismoContextoD205F(pal,ctx)) continue;
        for(size_t b=0;b<pal.BC.size();++b) if(pal.BC[b].get_idP()==idProd)
            volumen+=pal.BC[b].ocupBunch(Prod);
    }
    int minimo = (int)ceil(volumen-EPS); // conservative lower bound
    int usados = CuentaAparicionesProductoD205F(primarios, consolidados, ctx, idProd, elegibles);
    return max(0, usados - minimo);
}

static SnapshotCargaD205F TomaSnapshotCargaD205F(vector<Camion>& primarios,
                                                  vector<Camion>& consolidados)
{
    SnapshotCargaD205F s;
    s.camiones = (int)primarios.size() + (int)consolidados.size();
    vector<LocPalletD205F> locs = LocsTodosPalletsD205F(primarios, consolidados);
    s.pallets_fisicos = (int)locs.size();
    for(unsigned int i=0; i<locs.size(); ++i)
    {
        Pallet& p = PalletLocD205F(primarios, consolidados, locs[i]);
        set<int> vistos;
        for(unsigned int b=0; b<p.BC.size(); ++b)
        {
            Bunch_cajas& bc = p.BC[b];
            double n = bc.getCajas();
            s.cajas_total += n;
            if(bc.getCUAD() == 1) s.cajas_cuadratura += n;
            else s.cajas_demanda += n;
            s.cajas_por_producto[bc.get_idP()] += n;
            if(vistos.insert(bc.get_idP()).second)
                s.apariciones[ClaveAparicionD205F(bc.get_idP(), p)]++;
        }
    }
    return s;
}

static bool IgualDoubleD205F(double a, double b)
{
    return fabs(a-b) <= 1e-7;
}

static bool SnapshotConservaCargaD205F(const SnapshotCargaD205F& antes,
                                        const SnapshotCargaD205F& despues)
{
    if(!IgualDoubleD205F(antes.cajas_total, despues.cajas_total)
       || !IgualDoubleD205F(antes.cajas_demanda, despues.cajas_demanda)
       || !IgualDoubleD205F(antes.cajas_cuadratura, despues.cajas_cuadratura)
       || despues.pallets_fisicos > antes.pallets_fisicos
       || despues.camiones != antes.camiones)
        return false;

    map<int,double> productos = antes.cajas_por_producto;
    for(map<int,double>::const_iterator it=despues.cajas_por_producto.begin();
        it!=despues.cajas_por_producto.end(); ++it)
        if(productos.find(it->first) == productos.end()) productos[it->first] = 0;
    for(map<int,double>::iterator it=productos.begin(); it!=productos.end(); ++it)
    {
        double a = 0, d = 0;
        map<int,double>::const_iterator ia = antes.cajas_por_producto.find(it->first);
        map<int,double>::const_iterator id = despues.cajas_por_producto.find(it->first);
        if(ia != antes.cajas_por_producto.end()) a = ia->second;
        if(id != despues.cajas_por_producto.end()) d = id->second;
        if(!IgualDoubleD205F(a,d)) return false;
    }

    for(map<string,int>::const_iterator it=despues.apariciones.begin();
        it!=despues.apariciones.end(); ++it)
    {
        int a = 0;
        map<string,int>::const_iterator ia = antes.apariciones.find(it->first);
        if(ia != antes.apariciones.end()) a = ia->second;
        if(it->second > a) return false;
    }
    return true;
}

static void RecalculaCamionesD205F(vector<Camion>& cams, vector<Producto>& Prod)
{
    for(unsigned int c=0; c<cams.size(); ++c)
    {
        for(unsigned int p=0; p<cams[c].carga.size(); ++p)
            if(cams[c].carga[p].getid_pallet() != -100 && !cams[c].carga[p].BC.empty())
                cams[c].carga[p].OcupPesoCuad(Prod);
        cams[c].computePesoOcupacion();
    }
}

static void SincronizaCargaCompletaD205F(vector<vector<Pallet>>& cargaP,
                                          vector<Camion>& primarios,
                                          vector<Camion>& consolidados)
{
    vector<LocPalletD205F> locs = LocsTodosPalletsD205F(primarios, consolidados);
    for(unsigned int i=0; i<locs.size(); ++i)
    {
        Pallet& p = PalletLocD205F(primarios, consolidados, locs[i]);
        SincronizaPalletCarga05F(cargaP, p);
    }
}

static bool PalletTieneOtroProductoD205F(Pallet& p, int idProd)
{
    for(unsigned int b=0; b<p.BC.size(); ++b)
        if(p.BC[b].get_idP() != idProd && p.BC[b].getCajas() > 1e-9)
            return true;
    return false;
}

static double CapacidadCajasDestinoD205F(Pallet& target, Camion& camion,
                                          int idProd, vector<Producto>& Prod, const string& destino)
{
    const double EPS = 1e-9;
    if(idProd < 0 || idProd >= (int)Prod.size()) return 0;
    target.OcupPesoCuad(Prod);
    camion.computePesoOcupacion();
    double cpp = Prod[idProd].get_CajasPallet(destino);
    double pesoCaja = Prod[idProd].get_PesoCaja();
    if(cpp <= EPS) return 0;
    double porVol = max(0.0, (1.0-target.ocupacion)*cpp);
    double porKg = porVol;
    if(pesoCaja > EPS)
        porKg = max(0.0, (camion.capacK-camion.peso)/pesoCaja);
    double n = min(porVol, porKg);
    if(cajas_enteras) n = floor(n + EPS);
    return max(0.0, n);
}

static bool InsertaBunchEnTargetsExistentesD205F(Bunch_cajas bc,
                                                  const ContextoPalletD205F& ctx,
                                                  int idProd,
                                                  vector<Camion>& primarios,
                                                  vector<Camion>& consolidados,
                                                  vector<Producto>& Prod,
                                                  const set<int>& elegibles,
                                                  int& primerPalletDestino,
                                                  int& primerCamionDestino)
{
    const double EPS = 1e-9;
    double restante = bc.getCajas();
    while(restante > EPS)
    {
        vector<LocPalletD205F> locs = LocsTodosPalletsD205F(primarios, consolidados);
        int mejor = -1;
        double mejorCarga = 0;
        double mejorResidual = 1e100;
        int mejorIdPallet = 1000000000;
        for(unsigned int i=0; i<locs.size(); ++i)
        {
            Pallet& p = PalletLocD205F(primarios, consolidados, locs[i]);
            if(!PalletElegibleCargaD205F(p, &elegibles)
               || !MismoContextoD205F(p, ctx) || !PalletTieneProducto05F(p, idProd))
                continue;
            Camion& cam = CamionLocD205F(primarios, consolidados, locs[i]);
            double cap = min(restante, CapacidadCajasDestinoD205F(p, cam, idProd, Prod, bc.getDestinoAnticipado()));
            if(cap <= EPS) continue;
            double cpp = Prod[idProd].get_CajasPallet(bc.getDestinoAnticipado());
            p.OcupPesoCuad(Prod);
            double residual = 1.0 - (p.ocupacion + cap/cpp);
            int idp = p.getid_pallet();
            if(mejor < 0 || cap > mejorCarga + EPS
               || (fabs(cap-mejorCarga)<=EPS && residual < mejorResidual-EPS)
               || (fabs(cap-mejorCarga)<=EPS && fabs(residual-mejorResidual)<=EPS && idp < mejorIdPallet))
            {
                mejor = (int)i;
                mejorCarga = cap;
                mejorResidual = residual;
                mejorIdPallet = idp;
            }
        }
        if(mejor < 0 || mejorCarga <= EPS)
            return false;

        LocPalletD205F loc = locs[mejor];
        Pallet& target = PalletLocD205F(primarios, consolidados, loc);
        Camion& cam = CamionLocD205F(primarios, consolidados, loc);
        Bunch_cajas pieza(idProd, mejorCarga, bc.getFrescura(), bc.getSuper(),
                           bc.getCUAD()==1, bc.get_descarga(), bc.getTipoOriginal(),
                           bc.getDestinoAnticipado(), bc.getOrigenEdgePart());
        pieza.CopiaTrazabilidadDe(bc);
        if(!target.cargaExtra_pallet(pieza, Prod)) return false;
        if(cam.sobreCargaK(pieza.pesoBunch(Prod), Prod)) return false;
        target.BC.push_back(pieza);
        target.OcupPesoCuad(Prod);
        cam.computePesoOcupacion();
        if(primerPalletDestino < 0)
        {
            primerPalletDestino = target.getid_pallet();
            primerCamionDestino = cam.get_idc();
        }
        restante -= mejorCarga;
        if(restante < EPS) restante = 0;
    }
    return true;
}

static bool IntentaD2AEnEstado05F(const ContextoPalletD205F& ctx, int idProd,
                                   vector<Camion>& primarios,
                                   vector<Camion>& consolidados,
                                   vector<Producto>& Prod,
                                   const set<int>& elegibles,
                                   ResultadoMovimientoD205F& mov)
{
    const double EPS = 1e-9;
    SnapshotCargaD205F base = TomaSnapshotCargaD205F(primarios, consolidados);
    int aparAntes = CuentaAparicionesProductoD205F(primarios, consolidados, ctx, idProd, &elegibles);
    if(aparAntes <= 1) return false;
    int excesoAntes = ExcesoProductoContextoD205F(primarios, consolidados, ctx, idProd, Prod, &elegibles);
    if(excesoAntes <= 0) return false;

    vector<LocPalletD205F> donors = LocsTodosPalletsD205F(primarios, consolidados);
    // Apariciones pequeñas primero: tienden a ser las más baratas de eliminar.
    for(unsigned int i=0; i<donors.size(); ++i)
        for(unsigned int j=i+1; j<donors.size(); ++j)
        {
            Pallet& pi = PalletLocD205F(primarios, consolidados, donors[i]);
            Pallet& pj = PalletLocD205F(primarios, consolidados, donors[j]);
            double ci=0,cj=0;
            for(unsigned int b=0;b<pi.BC.size();++b) if(pi.BC[b].get_idP()==idProd) ci+=pi.BC[b].getCajas();
            for(unsigned int b=0;b<pj.BC.size();++b) if(pj.BC[b].get_idP()==idProd) cj+=pj.BC[b].getCajas();
            if(cj < ci-EPS || (fabs(cj-ci)<=EPS && pj.getid_pallet()<pi.getid_pallet()))
                swap(donors[i], donors[j]);
        }

    for(unsigned int d=0; d<donors.size(); ++d)
    {
        Pallet& donorBase = PalletLocD205F(primarios, consolidados, donors[d]);
        if(!PalletElegibleCargaD205F(donorBase, &elegibles)
           || !MismoContextoD205F(donorBase, ctx)
           || !PalletTieneProducto05F(donorBase, idProd)
           || !PalletTieneOtroProductoD205F(donorBase, idProd))
            continue;

        vector<Camion> tp = primarios;
        vector<Camion> tc = consolidados;
        Pallet& donor = PalletLocD205F(tp, tc, donors[d]);
        Camion& camDonor = CamionLocD205F(tp, tc, donors[d]);
        vector<Bunch_cajas> mover;
        vector<Bunch_cajas> quedan;
        double cajasMover = 0;
        for(unsigned int b=0; b<donor.BC.size(); ++b)
        {
            if(donor.BC[b].get_idP() == idProd)
            {
                mover.push_back(donor.BC[b]);
                cajasMover += donor.BC[b].getCajas();
            }
            else quedan.push_back(donor.BC[b]);
        }
        if(mover.empty() || quedan.empty()) continue;

        int palOrigen = donor.getid_pallet();
        int camOrigen = camDonor.get_idc();
        donor.BC = quedan;
        donor.OcupPesoCuad(Prod);
        camDonor.computePesoOcupacion();

        int primerPalDestino=-1, primerCamDestino=-1;
        bool factible = true;
        for(unsigned int b=0; b<mover.size() && factible; ++b)
            factible = InsertaBunchEnTargetsExistentesD205F(mover[b], ctx, idProd,
                                                             tp, tc, Prod, elegibles,
                                                             primerPalDestino,
                                                             primerCamDestino);
        if(!factible) continue;
        RecalculaCamionesD205F(tp, Prod);
        RecalculaCamionesD205F(tc, Prod);
        SnapshotCargaD205F fin = TomaSnapshotCargaD205F(tp, tc);
        int aparDespues = CuentaAparicionesProductoD205F(tp, tc, ctx, idProd, &elegibles);
        int excesoDespues = ExcesoProductoContextoD205F(tp, tc, ctx, idProd, Prod, &elegibles);
        if(aparDespues >= aparAntes || excesoDespues >= excesoAntes
           || !SnapshotConservaCargaD205F(base, fin))
            continue;

        primarios.swap(tp);
        consolidados.swap(tc);
        mov.pallet_origen = palOrigen;
        mov.camion_origen = camOrigen;
        mov.pallet_destino = primerPalDestino;
        mov.camion_destino = primerCamDestino;
        mov.cajas = cajasMover;
        mov.exceso_antes = excesoAntes;
        mov.exceso_despues = excesoDespues;
        return true;
    }
    return false;
}

static bool IntentaD2ACruzado05F(int edge_id, const string& contextoLog,
                                  const ContextoPalletD205F& ctx, int idProd,
                                  vector<Camion>& primarios,
                                  vector<Camion>& consolidados,
                                  vector<vector<Pallet>>& cargaP,
                                  vector<Producto>& Prod)
{
    (void)edge_id;
    (void)contextoLog;
    set<int> elegibles = IdsPalletsCargaD205F(cargaP);
    ResultadoMovimientoD205F mov;
    if(!IntentaD2AEnEstado05F(ctx, idProd, primarios, consolidados, Prod, elegibles, mov))
        return false;
    SincronizaCargaCompletaD205F(cargaP, primarios, consolidados);
    return true;
}

struct BloqueadorCandidatoD205F
{
    LocPalletD205F receptor;
    int bunch;
    bool cuad;
    double cajas;
    int idProd;
};

static bool CompareBloqueadorD205F(const BloqueadorCandidatoD205F& a,
                                    const BloqueadorCandidatoD205F& b)
{
    if(a.cuad != b.cuad) return a.cuad > b.cuad;
    if(fabs(a.cajas-b.cajas) > 1e-9) return a.cajas < b.cajas;
    if(a.idProd != b.idProd) return a.idProd < b.idProd;
    if(a.receptor.consolidado != b.receptor.consolidado)
        return a.receptor.consolidado < b.receptor.consolidado;
    if(a.receptor.camion != b.receptor.camion) return a.receptor.camion < b.receptor.camion;
    return a.receptor.pallet < b.receptor.pallet;
}

static bool IntentaD2BUnBloqueador05F(int edge_id, const string& contextoLog,
                                       const ContextoPalletD205F& ctx, int idProd,
                                       vector<Camion>& primarios,
                                       vector<Camion>& consolidados,
                                       vector<vector<Pallet>>& cargaP,
                                       vector<Producto>& Prod)
{
    (void)edge_id;
    (void)contextoLog;
    const double EPS = 1e-9;
    set<int> elegibles = IdsPalletsCargaD205F(cargaP);
    SnapshotCargaD205F base = TomaSnapshotCargaD205F(primarios, consolidados);
    int aparAntes = CuentaAparicionesProductoD205F(primarios, consolidados, ctx, idProd, &elegibles);
    int excesoAntes = ExcesoProductoContextoD205F(primarios, consolidados, ctx, idProd, Prod, &elegibles);
    if(excesoAntes <= 0) return false;

    vector<BloqueadorCandidatoD205F> candidatos;
    vector<LocPalletD205F> locs = LocsTodosPalletsD205F(primarios, consolidados);
    for(unsigned int i=0; i<locs.size(); ++i)
    {
        Pallet& p = PalletLocD205F(primarios, consolidados, locs[i]);
        if(!PalletElegibleCargaD205F(p, &elegibles)
           || !MismoContextoD205F(p, ctx) || !PalletTieneProducto05F(p, idProd))
            continue;
        for(unsigned int b=0; b<p.BC.size(); ++b)
        {
            if(p.BC[b].get_idP() == idProd) continue;
            BloqueadorCandidatoD205F c;
            c.receptor = locs[i]; c.bunch = (int)b;
            c.cuad = p.BC[b].getCUAD()==1;
            c.cajas = p.BC[b].getCajas();
            c.idProd = p.BC[b].get_idP();
            candidatos.push_back(c);
        }
    }
    stable_sort(candidatos.begin(), candidatos.end(), CompareBloqueadorD205F);

    for(unsigned int q=0; q<candidatos.size(); ++q)
    {
        vector<Camion> tp = primarios;
        vector<Camion> tc = consolidados;
        Pallet& source = PalletLocD205F(tp, tc, candidatos[q].receptor);
        Camion& camSource = CamionLocD205F(tp, tc, candidatos[q].receptor);
        if(candidatos[q].bunch < 0 || candidatos[q].bunch >= (int)source.BC.size())
            continue;
        Bunch_cajas blocker = source.BC[candidatos[q].bunch];
        int idBlock = blocker.get_idP();

        vector<int> borrar(1, candidatos[q].bunch);
        DeleteAllBunch(source.BC, borrar);
        if(source.BC.empty())
            continue; // no vaciar un pallet fisico completo por D2B
        source.OcupPesoCuad(Prod);
        camSource.computePesoOcupacion();
        bool sourceSigueBlock = PalletTieneProducto05F(source, idBlock);

        vector<LocPalletD205F> dests = LocsTodosPalletsD205F(tp, tc);
        int mejor=-1;
        bool mejorYaContiene=false;
        double mejorResidual=1e100;
        int mejorId=1000000000;
        for(unsigned int i=0; i<dests.size(); ++i)
        {
            if(dests[i].consolidado==candidatos[q].receptor.consolidado
               && dests[i].camion==candidatos[q].receptor.camion
               && dests[i].pallet==candidatos[q].receptor.pallet)
                continue;
            Pallet& d = PalletLocD205F(tp, tc, dests[i]);
            if(!PalletElegibleCargaD205F(d, &elegibles) || !MismoContextoD205F(d, ctx)) continue;
            bool contiene = PalletTieneProducto05F(d, idBlock);
            if(!contiene && sourceSigueBlock) continue;
            if(!d.cargaExtra_pallet(blocker, Prod)) continue;
            Camion& camD = CamionLocD205F(tp, tc, dests[i]);
            if(camD.sobreCargaK(blocker.pesoBunch(Prod), Prod)) continue;
            d.OcupPesoCuad(Prod);
            double residual = 1.0 - (d.ocupacion + blocker.ocupBunch(Prod));
            int idp=d.getid_pallet();
            if(mejor<0 || (contiene && !mejorYaContiene)
               || (contiene==mejorYaContiene && residual<mejorResidual-EPS)
               || (contiene==mejorYaContiene && fabs(residual-mejorResidual)<=EPS && idp<mejorId))
            {
                mejor=(int)i; mejorYaContiene=contiene;
                mejorResidual=residual; mejorId=idp;
            }
        }
        if(mejor < 0) continue;

        LocPalletD205F locDest = dests[mejor];
        Pallet& dest = PalletLocD205F(tp, tc, locDest);
        Camion& camDest = CamionLocD205F(tp, tc, locDest);
        dest.BC.push_back(blocker);
        dest.OcupPesoCuad(Prod);
        camDest.computePesoOcupacion();
        RecalculaCamionesD205F(tp, Prod);
        RecalculaCamionesD205F(tc, Prod);
        SnapshotCargaD205F trasBloqueador = TomaSnapshotCargaD205F(tp, tc);
        if(!SnapshotConservaCargaD205F(base, trasBloqueador))
            continue;

        ResultadoMovimientoD205F movA;
        if(!IntentaD2AEnEstado05F(ctx, idProd, tp, tc, Prod, elegibles, movA))
            continue;
        SnapshotCargaD205F fin = TomaSnapshotCargaD205F(tp, tc);
        int aparDespues = CuentaAparicionesProductoD205F(tp, tc, ctx, idProd, &elegibles);
        int excesoDespues = ExcesoProductoContextoD205F(tp, tc, ctx, idProd, Prod, &elegibles);
        if(aparDespues >= aparAntes || excesoDespues >= excesoAntes
           || !SnapshotConservaCargaD205F(base, fin))
            continue;

        primarios.swap(tp);
        consolidados.swap(tc);
        SincronizaCargaCompletaD205F(cargaP, primarios, consolidados);
        return true;
    }
    return false;
}

struct GrupoD205F
{
    ContextoPalletD205F ctx;
    int idProd;
    double cajas;
    int exceso;
};

static bool CompareGrupoD205F(const GrupoD205F& a, const GrupoD205F& b)
{
    if(a.exceso != b.exceso) return a.exceso > b.exceso;
    if(fabs(a.cajas-b.cajas) > 1e-9) return a.cajas < b.cajas;
    if(a.idProd != b.idProd) return a.idProd < b.idProd;
    if(a.ctx.prev_edge != b.ctx.prev_edge) return a.ctx.prev_edge < b.ctx.prev_edge;
    if(a.ctx.next_edge != b.ctx.next_edge) return a.ctx.next_edge < b.ctx.next_edge;
    if(a.ctx.descarga != b.ctx.descarga) return a.ctx.descarga < b.ctx.descarga;
    return a.ctx.familia < b.ctx.familia;
}

static vector<GrupoD205F> ConstruyeGruposD205F(vector<Camion>& primarios,
                                                vector<Camion>& consolidados,
                                                vector<Producto>& Prod,
                                                const set<int>& elegibles)
{
    vector<GrupoD205F> grupos;
    set<string> vistos;
    vector<LocPalletD205F> locs = LocsTodosPalletsD205F(primarios, consolidados);
    for(unsigned int i=0; i<locs.size(); ++i)
    {
        Pallet& p = PalletLocD205F(primarios, consolidados, locs[i]);
        ContextoPalletD205F ctx = ContextoDePalletD205F(p);
        if(!PalletElegibleCargaD205F(p, &elegibles))
            continue;
        // En flujo directo x sólo la formación física (prev_edge < 0) cuenta
        // como fragmentación del arco actual. Copias provenientes de arcos
        // anteriores no se reempacan aquí.
        if(ctx.prev_edge >= 0)
            continue;
        set<int> prodEnPallet;
        for(unsigned int b=0; b<p.BC.size(); ++b)
            prodEnPallet.insert(p.BC[b].get_idP());
        for(set<int>::iterator it=prodEnPallet.begin(); it!=prodEnPallet.end(); ++it)
        {
            string key=ClaveGrupoD205F(*it,ctx);
            if(!vistos.insert(key).second) continue;
            GrupoD205F g;
            g.ctx=ctx; g.idProd=*it;
            g.cajas=CajasProductoContextoD205F(primarios,consolidados,ctx,*it,&elegibles);
            g.exceso=ExcesoProductoContextoD205F(primarios,consolidados,ctx,*it,Prod,&elegibles);
            if(g.exceso>0) grupos.push_back(g);
        }
    }
    stable_sort(grupos.begin(), grupos.end(), CompareGrupoD205F);
    return grupos;
}

static int EjecutaD2DefragmentacionLocal05F(int edge_id, const string& contextoLog,
                                             vector<Camion>& primarios,
                                             vector<Camion>& consolidados,
                                             vector<vector<Pallet>>& cargaP,
                                             vector<Producto>& Prod)
{
    int operaciones=0;
    set<int> elegibles = IdsPalletsCargaD205F(cargaP);
    while(true)
    {
        vector<GrupoD205F> grupos=ConstruyeGruposD205F(primarios,consolidados,Prod,elegibles);
        bool mejora=false;
        for(unsigned int g=0; g<grupos.size(); ++g)
        {
            if(IntentaD2ACruzado05F(edge_id,contextoLog,grupos[g].ctx,grupos[g].idProd,
                                    primarios,consolidados,cargaP,Prod))
            {
                ++operaciones; mejora=true; break;
            }
            if(IntentaD2BUnBloqueador05F(edge_id,contextoLog,grupos[g].ctx,grupos[g].idProd,
                                         primarios,consolidados,cargaP,Prod))
            {
                ++operaciones; mejora=true; break;
            }
        }
        if(!mejora) break;
    }
    return operaciones;
}

static void RescataSobrantesDirectos05F(int edge_id, const string& contexto,
                                         vector<Edge_parts>& sobrantes,
                                         vector<Camion>& camionesPrimarios,
                                         vector<Camion>& camionesConsolidados,
                                         vector<vector<Pallet>>& cargaP,
                                         vector<Producto>& Prod,
                                         vector<Familia>& FA,
                                         int& PalletN)
{
    const double EPS = 1e-9;
    if(sobrantes.empty())
        return;

    // Demanda real primero. La cuadratura nunca desplaza una caja de demanda.
    stable_sort(sobrantes.begin(), sobrantes.end(), [](const Edge_parts& a, const Edge_parts& b)
    {
        bool qa = EsCuadraturaEP05F(a);
        bool qb = EsCuadraturaEP05F(b);
        return qa < qb;
    });

    vector<Edge_parts> finales;
    for(unsigned int i=0; i<sobrantes.size(); ++i)
    {
        Edge_parts ep = sobrantes[i];
        if(ep.amount <= EPS)
            continue;

        int idProd = get_Prod_id(ep.atributo, Prod);
        if(idProd < 0)
        {
            finales.push_back(ep);
            continue;
        }

        bool presente = ProductoPresenteContexto05F(camionesPrimarios, ep, idProd)
                     || ProductoPresenteContexto05F(camionesConsolidados, ep, idProd);

        // V5.5b: fotografia antes de R1, exclusivamente observacional.
        V55b::Resumen antesR1=V55b::ResumenGrupo(idProd, ep.destino_final_anticipado,
                                EsCuadraturaEP05F(ep)?1:0,camionesPrimarios,camionesConsolidados);
        double pendienteR1=ep.amount;
        // R1_ESTRICTO: demanda y cuadratura pueden completar pallets que ya
        // contienen el producto porque esto no crea una nueva aparicion.
        InsertaEnPalletsExistentes05F(edge_id, contexto, ep, camionesPrimarios,
                                      cargaP, Prod, true, "R1_ESTRICTO", presente);
        if(ep.amount > EPS)
            InsertaEnPalletsExistentes05F(edge_id, contexto, ep, camionesConsolidados,
                                          cargaP, Prod, true, "R1_ESTRICTO", presente);

        V55b::RegistrarRescate(edge_id,"R1",idProd,Prod[idProd].get_code(),
             ep.destino_final_anticipado,EsCuadraturaEP05F(ep)?1:0,pendienteR1,ep.amount,
             antesR1,V55b::ResumenGrupo(idProd,ep.destino_final_anticipado,
                            EsCuadraturaEP05F(ep)?1:0,camionesPrimarios,camionesConsolidados));
        // La cuadratura es de baja prioridad: si no entro por R1, queda abajo.
        // Solo demanda original puede relajar fragmentacion o crear un pallet.
        if(!EsCuadraturaEP05F(ep))
        {
            V55b::Resumen antesR3=V55b::ResumenGrupo(idProd,ep.destino_final_anticipado,0,
                                                      camionesPrimarios,camionesConsolidados);
            double pendienteR3=ep.amount;
            // R3_RELAJADO: sin tope duro minimo+1. La prioridad es no perder
            // demanda real fisicamente cargable; la fragmentacion se reduce luego.
            if(ep.amount > EPS)
                InsertaEnPalletsExistentes05F(edge_id, contexto, ep, camionesPrimarios,
                                              cargaP, Prod, false, "R3_DEMANDA_RELAJADO", presente);
            if(ep.amount > EPS)
                InsertaEnPalletsExistentes05F(edge_id, contexto, ep, camionesConsolidados,
                                              cargaP, Prod, false, "R3_DEMANDA_RELAJADO", presente);

            V55b::RegistrarRescate(edge_id,"R3",idProd,Prod[idProd].get_code(),
                 ep.destino_final_anticipado,0,pendienteR3,ep.amount,antesR3,
                 V55b::ResumenGrupo(idProd,ep.destino_final_anticipado,0,camionesPrimarios,camionesConsolidados));
            presente = presente || ProductoPresenteContexto05F(camionesPrimarios, ep, idProd)
                                 || ProductoPresenteContexto05F(camionesConsolidados, ep, idProd);

            V55b::Resumen antesR4=V55b::ResumenGrupo(idProd,ep.destino_final_anticipado,0,
                                                      camionesPrimarios,camionesConsolidados);
            double pendienteR4=ep.amount;
            // R4_PALLET_ADICIONAL: solo demanda real, primero flota primaria.
            if(ep.amount > EPS)
                CreaPalletAdicionalEnCamiones05F(edge_id, contexto, ep, camionesPrimarios,
                                                 cargaP, Prod, FA, PalletN, presente);
            if(ep.amount > EPS)
                CreaPalletAdicionalEnCamiones05F(edge_id, contexto, ep, camionesConsolidados,
                                                 cargaP, Prod, FA, PalletN, presente);

            V55b::RegistrarRescate(edge_id,"R4",idProd,Prod[idProd].get_code(),
                 ep.destino_final_anticipado,0,pendienteR4,ep.amount,antesR4,
                 V55b::ResumenGrupo(idProd,ep.destino_final_anticipado,0,camionesPrimarios,camionesConsolidados));
            V55b::Resumen antesD1=V55b::ResumenGrupo(idProd,ep.destino_final_anticipado,0,
                                                      camionesPrimarios,camionesConsolidados);
            // D1 nunca sacrifica cajas: solo elimina apariciones que se pueden
            // consolidar dentro del mismo camion/contexto.
            DefragmentaProductoMismoCamion05F(edge_id, contexto, ep, idProd,
                                               camionesPrimarios, cargaP, Prod);
            DefragmentaProductoMismoCamion05F(edge_id, contexto, ep, idProd,
                                               camionesConsolidados, cargaP, Prod);
            V55b::RegistrarRescate(edge_id,"D1",idProd,Prod[idProd].get_code(),
                 ep.destino_final_anticipado,0,ep.amount,ep.amount,antesD1,
                 V55b::ResumenGrupo(idProd,ep.destino_final_anticipado,0,camionesPrimarios,camionesConsolidados));
        }

        if(ep.amount > EPS)
        {
            finales.push_back(ep);
        }
    }

    sobrantes.swap(finales);
}

// V5.1 R0_FINAL_ESTRICTO:
// Ultimo barrido posterior a D2. Solo rescata demanda original en pallets que
// YA contienen el mismo producto y contexto. No crea pallets, no abre nuevas
// apariciones y no toca cuadratura. Respeta simultaneamente volumen y kilos.
static double RescateFinalEstrictoR0_05F(int edge_id, const string& contexto,
                                          vector<Edge_parts>& sobrantes,
                                          vector<Camion>& camionesPrimarios,
                                          vector<Camion>& camionesConsolidados,
                                          vector<vector<Pallet>>& cargaP,
                                          vector<Producto>& Prod)
{
    const double EPS = 1e-9;
    double totalInsertado = 0;
    vector<Edge_parts> finales;

    for(unsigned int i=0; i<sobrantes.size(); ++i)
    {
        Edge_parts ep = sobrantes[i];
        if(ep.amount <= EPS)
            continue;

        if(EsCuadraturaEP05F(ep))
        {
            finales.push_back(ep);
            continue;
        }

        int idProd = get_Prod_id(ep.atributo, Prod);
        if(idProd < 0)
        {
            finales.push_back(ep);
            continue;
        }

        bool presente = ProductoPresenteContexto05F(camionesPrimarios, ep, idProd)
                     || ProductoPresenteContexto05F(camionesConsolidados, ep, idProd);

        if(presente)
        {
            totalInsertado += InsertaEnPalletsExistentes05F(
                edge_id, contexto, ep, camionesPrimarios, cargaP, Prod,
                true, "R0_FINAL_ESTRICTO", true);
            if(ep.amount > EPS)
                totalInsertado += InsertaEnPalletsExistentes05F(
                    edge_id, contexto, ep, camionesConsolidados, cargaP, Prod,
                    true, "R0_FINAL_ESTRICTO", true);
        }

        if(ep.amount > EPS)
            finales.push_back(ep);
    }

    sobrantes.swap(finales);
    return totalInsertado;
}

// V5.2 R0_FINAL_ESTRICTO_DESARME:
// Extiende el cierre estricto a demanda directa x retirada durante el desarme.
// Solo reinserta en pallets del mismo contexto que ya contengan un bunch
// compatible del mismo producto; no crea pallets ni nueva fragmentacion.
static double RescateFinalEstrictoR0Desarme05F(int edge_id, const string& contexto,
                                                vector<Bunch_cajas>& sobrantesDesarme,
                                                vector<Camion>& camionesPrimarios,
                                                vector<Camion>& camionesConsolidados,
                                                vector<vector<Pallet>>& cargaP,
                                                vector<Producto>& Prod)
{
    const double EPS = 1e-9;
    double totalInsertado = 0;
    vector<Bunch_cajas> finales;

    for(unsigned int i=0; i<sobrantesDesarme.size(); ++i)
    {
        Bunch_cajas bc = sobrantesDesarme[i];
        if(bc.getCajas() <= EPS)
            continue;

        if(bc.CUAD || bc.getTipoOriginal() != "x")
        {
            finales.push_back(bc);
            continue;
        }

        int idProd = bc.get_idP();
        if(idProd < 0 || idProd >= (int)Prod.size())
        {
            finales.push_back(bc);
            continue;
        }

        Edge_parts ep("x", Prod[idProd].get_code(), bc.getCajas(),
                      bc.getFrescura(), bc.getSuper(),
                      Prod[idProd].get_PesoCaja(), -1, -1, -1, -1,
                      bc.get_descarga(), Prod[idProd].get_CajasPallet(bc.getDestinoAnticipado()));

        ep.destino_final_anticipado=bc.getDestinoAnticipado();
        ep.origen_edge_part=bc.getOrigenEdgePart();
        bool presente = ProductoPresenteContexto05F(camionesPrimarios, ep, idProd)
                     || ProductoPresenteContexto05F(camionesConsolidados, ep, idProd);

        if(presente)
        {
            totalInsertado += InsertaEnPalletsExistentes05F(
                edge_id, contexto, ep, camionesPrimarios, cargaP, Prod,
                true, "R0_FINAL_ESTRICTO_DESARME", true, &bc);
            if(ep.amount > EPS)
                totalInsertado += InsertaEnPalletsExistentes05F(
                    edge_id, contexto, ep, camionesConsolidados, cargaP, Prod,
                    true, "R0_FINAL_ESTRICTO_DESARME", true, &bc);
        }

        if(ep.amount > EPS) {
            Bunch_cajas resto(idProd, ep.amount, bc.getFrescura(),
                              bc.getSuper(), bc.CUAD,
                              bc.get_descarga(), bc.getTipoOriginal(),
                              bc.getDestinoAnticipado(), bc.getOrigenEdgePart());
            resto.CopiaTrazabilidadDe(bc);
            finales.push_back(resto);
        }
    }

    sobrantesDesarme.swap(finales);
    return totalInsertado;
}

static void InicializaSemillaGlobalReproducible05F()
{
    srand(ConfigGraspPPEstricta().seed);
}

// función que realiza todo el proceso de carga: cajas a pallets y pallets a camiones
void Cargando_pallets2R(Graph& G, vector<Edge>& Edges, vector <Node>& Nodes, vector<Producto>& Prod, vector<Edge_parts>& SOB, vector<Pallet>& SOBP, vector<Familia>& FA, int* IdLastCamion)
{
    size_t NF = FA.size();
    int PalletN = 1;
    int CamN = 1;
    
    //mantiene los sobrantes por arco, se va borrando cada vez que se vueleve a cargar un arco
    vector<Edge_parts> SOBA;
    vector<Pallet> SOBPA;
    int totalArcosLog = CuentaArcosProcesablesLogLimpioV9(Edges, Nodes);
    int idxArcoLog = 0;
  
    for(unsigned int i=0; i<Edges.size(); i++)
    {
    // ++++++++++++++++registro primero todos los arcos que son Planta a Planta ++++++++++++++++++++++++++++++++++++
        if((Nodes[Edges[i].v()].get_type() == 1) && (Nodes[Edges[i].w()].get_type() == 1))
        {
            LogAvanceArcoLimpioV9(++idxArcoLog, totalArcosLog, (int)i, Edges, Nodes);
            // existe flujo en dos tramos y envuelve este movimiento planta a planta
            if(Edges[i].x2.size() > 0)
            {
                set<int> destinos;
                set<int>::iterator it;
                Edges[i].findDestinos(Edges[i].x2, destinos);
                
                Edges[i].Carga2.resize(Edges[i].Carga2.size() + destinos.size());
                Edges[i].Camiones2.resize(Edges[i].Camiones2.size() + destinos.size());
                for (it=destinos.begin(); it!=destinos.end(); ++it)
                {
                    long j = distance(destinos.begin(), it);
                    vector<Camion> caux;
                    vector<vector<Pallet>> CargaAux;
                
                    int LastPall = Edges[i].cargaPalletsProductos(PalletN, Prod, Edges[i].x2, Edges[i].z2, Edges[i].Carga2[j], -1, *it, -1, SOBA,FA);
                    ExigirCPPFormacionV55d2("PP_X2_FORMACION",(int)i,Edges[i].Carga2[j],Prod,FA);
                    SOB.insert(SOB.end(), SOBA.begin(), SOBA.end());
                    
                    int LastCam = Edges[i].LoadCamionesEdge(CamN,caux,Edges[i].Camiones2[j], Edges[i].Carga2[j], CargaAux, Edges[i].y2, Prod, Nodes, -1, *it,SOBPA, false,FA);
                    V54c::RegistrarCamiones("CARGA_INICIAL", "PP_x2", (int)i, (int)j, Edges[i].Camiones2[j], Prod, FA);
                    
                    vector<Pallet> SOBPA4;
                    SOBPA4.clear();
                    vector<Bunch_cajas> RetiradosDesarmePP;
                    if(SOBPA.size()>0)
                    {
                        vector<Pallet> SOBPA3;
                        SOBPA3.clear();
                            
                        Cargando_sobranteIND_PP(i,Edges[i].Camiones2[j],Edges,SOBPA,SOBPA3,Prod,FA,RetiradosDesarmePP);
                        SOBPA4.insert(SOBPA4.end(), SOBPA3.begin(), SOBPA3.end());
                    }
                    V55d2Trace::Conservar((int)i,"PP_x2",RetiradosDesarmePP,Edges,Prod,SOB);
                    V54c::RegistrarCamiones("PP_X2_POST_REPARACION","CPP_GUARD",(int)i,-1,Edges[i].Camiones2[j],Prod,FA);
                    SOBP.insert(SOBP.end(), SOBPA4.begin(), SOBPA4.end());

                    PalletN = LastPall;
                    CamN = LastCam;
                        
                    Edges[*it].Carga2.push_back(Edges[i].Carga2[j]);
                    for(unsigned int m=0; m<Edges[*it].Carga2.back().size(); m++)
                        for(unsigned int k=0; k<Edges[*it].Carga2.back()[m].size(); k++)
                            Edges[*it].Carga2.back()[m][k].change_adjacents(i,-1);
                        
                    Edges[*it].Camiones2.push_back(Edges[i].Camiones2[j]);
                    for(unsigned int m=0; m<Edges[*it].Camiones2.back().size(); m++)
                    {
                        Edges[*it].Camiones2.back()[m].change_adjacents(i,-1);
                        if(Edges[*it].Camiones2.back()[m].carga.size()>0)
                            for(unsigned int p=0; p<Edges[*it].Camiones2.back()[m].carga.size(); p++)
                                Edges[*it].Camiones2.back()[m].carga[p].change_adjacents(i,-1);
                                
                        Edges[*it].Camiones2.back()[m].Fresco1capa = TraeFresco(Edges[*it].Camiones2.back()[m],FA);
                    }
                    
                }   // end for destinos
 
            }       // chequeando size de x2

            // existe flujo en dos tramos y envuelve este movimiento planta a planta
            
             if(Edges[i].xr.size() > 0)
             {
                 set<int> destinosR;
                 set<int>::iterator itR;
                 Edges[i].findDestinos(Edges[i].xr, destinosR);
            
                 Edges[i].CargaR.resize(Edges[i].CargaR.size() + destinosR.size());
                 for (itR=destinosR.begin(); itR!=destinosR.end(); ++itR)
                 {
                     long j = distance(destinosR.begin(),itR);
                     vector<Camion> caux;
                     vector<vector<Pallet>> CargaAux;
                     
                     int LastPall = Edges[i].cargaPalletsProductos(PalletN, Prod, Edges[i].xr, Edges[i].zr, Edges[i].CargaR[j], -1, *itR,-1, SOBA,FA);
                    ExigirCPPFormacionV55d2("PP_XR_FORMACION",(int)i,Edges[i].CargaR[j],Prod,FA);
                     SOB.insert(SOB.end(), SOBA.begin(), SOBA.end());
                     PalletN = LastPall;
                     
            // copiando atributos en arco PLanta-Sucursal asociado
                    Edges[*itR].CargaR.push_back(Edges[i].CargaR[j]);
                    for(unsigned int l=0; l<Edges[*itR].CargaR.back().size(); l++)
                        for(unsigned int m=0; m<Edges[*itR].CargaR.back()[l].size(); m++)
                            Edges[*itR].CargaR.back()[l][m].change_adjacents(i,-1);
                     
                 }      // end for destinos
                 
                 //camiones de consolidacion
                 vector<vector<Pallet>> CargaConsolidada;
                 Edges[i].consolida_carga(Edges[i].CargaR, CargaConsolidada,NF);
                
                 vector<Camion> caux;
                 vector<vector<Pallet>> CargaAux;
                 int LastCam = Edges[i].LoadCamionesEdge(CamN,caux,Edges[i].CamionesD, CargaConsolidada, CargaAux, Edges[i].y, Prod, Nodes, -1, -1,SOBPA, true,FA);
                 V54c::RegistrarCamiones("CARGA_INICIAL", "PP_xr", (int)i, -1, Edges[i].CamionesD, Prod, FA);
                 
                 vector<Pallet> SOBPA4;
                 SOBPA4.clear();
                 vector<Bunch_cajas> RetiradosDesarmePP;
                 if(SOBPA.size()>0)
                 {
                    vector<Pallet> SOBPA3;
                    SOBPA3.clear();
                         
                    Cargando_sobranteIND_PP(i,Edges[i].CamionesD,Edges,SOBPA,SOBPA3,Prod,FA,RetiradosDesarmePP);
                    SOBPA4.insert(SOBPA4.end(), SOBPA3.begin(), SOBPA3.end());
                 }
                 V55d2Trace::Conservar((int)i,"PP_xr",RetiradosDesarmePP,Edges,Prod,SOB);
                    V54c::RegistrarCamiones("PP_XR_POST_REPARACION","CPP_GUARD",(int)i,-1,Edges[i].CamionesD,Prod,FA);
                    SOBP.insert(SOBP.end(), SOBPA4.begin(), SOBPA4.end());

                 CamN = LastCam;
    
             }       // chequeando size de xr
 
        }       // end if para pares que son planta a planta
        
    }           // end for recorrriendo todos los arcos
    
    // ++++++++++++++++ Ahora hago las asignaciones para los pares Planta - Sucursal +++++++++++++++++++++++++++++++++++++++++
    for(unsigned int i=0; i<Edges.size(); i++)
    {
        //planta a sucursal viajes normales
        if((Nodes[Edges[i].v()].get_type() == 1) && (Nodes[Edges[i].w()].get_type() == 2))
        {
            LogAvanceArcoLimpioV9(++idxArcoLog, totalArcosLog, (int)i, Edges, Nodes);
            //cargando pallets
            if((Edges[i].x.size()>0)||(Edges[i].x2.size()>0)||(Edges[i].xr.size()>0))
            {
                
                vector<Edge_parts> SobrantesDirectosX;
                if(Edges[i].x.size()>0)
                {
                    int LastPall = Edges[i].cargaPalletsProductos(PalletN, Prod, Edges[i].x, Edges[i].z, Edges[i].CargaD,-1,-1,-1, SobrantesDirectosX,FA);
                    ExigirCPPFormacionV55d2("PS_X_FORMACION",(int)i,Edges[i].CargaD,Prod,FA);
                    PalletN = LastPall;
                    V55b::RegistrarPallets("FORMACION","x_CargaD",(int)i,-1,Edges[i].CargaD,Prod,true);
                }
                
               //consolidando carga desde todo origen (xr), y camiones desde todo origen (y2)
                vector<vector<Pallet>> CargaConsolidadaPS;
                Edges[i].consolida_carga(Edges[i].CargaR, CargaConsolidadaPS,NF);
                
                vector<Camion> CamionesConsolidadosPS;
                Edges[i].consolida_camiones(Edges[i].Camiones2, CamionesConsolidadosPS);
                
                int LastCam = Edges[i].LoadCamionesEdge(CamN,CamionesConsolidadosPS,Edges[i].CamionesD, CargaConsolidadaPS, Edges[i].CargaD, Edges[i].y, Prod, Nodes, -1, -1,SOBPA, true,FA);
                V54c::RegistrarCamiones("CARGA_INICIAL", "PS_directo", (int)i, -1, Edges[i].CamionesD, Prod, FA);
                V54c::RegistrarCamiones("CARGA_INICIAL", "PS_consolidado_x2", (int)i, -1, CamionesConsolidadosPS, Prod, FA);
                V55b::FotoPS("POST_CARGA",(int)i,Edges[i].CamionesD,CamionesConsolidadosPS,Prod);
                
                vector<Pallet> SOBPA4;
                SOBPA4.clear();
                vector<Bunch_cajas> SobrantesDesarmePS;
                SobrantesDesarmePS.clear();
                if(SOBPA.size()>0)
                {
                    vector<Pallet> SOBPA3;
                    SOBPA3.clear();
                        
                    Cargando_sobranteIND_PS(i,Edges[i].CamionesD,CamionesConsolidadosPS,Edges,SOBPA,SOBPA3,Prod,FA,SobrantesDesarmePS);
                    SOBPA4.insert(SOBPA4.end(), SOBPA3.begin(), SOBPA3.end());
                }
                
                V55d0d::ExigirDummiesVacios((int)i,"PRE_RESCATE",Edges[i].CamionesD,CamionesConsolidadosPS);
                // V5.4c: foto de factibilidad posterior a carga y reparacion, previa a R1/R3/R4.
                V54c::RegistrarCamiones("PRE_RESCATE", "D", (int)i, -1, Edges[i].CamionesD, Prod, FA);
                V54c::RegistrarCamiones("PRE_RESCATE", "x2_CONSOLIDADO", (int)i, -1, CamionesConsolidadosPS, Prod, FA);
                V55b::FotoPS("PRE_RESCATE",(int)i,Edges[i].CamionesD,CamionesConsolidadosPS,Prod);
                // Rescate de cajas que el palletizado estricto dejo fuera en flujo x.
                // Se hace despues de conocer la carga real de camiones, para que R4
                // solo cree un pallet si existe posicion fisica y kilos disponibles.
                if(!SobrantesDirectosX.empty())
                {
                    RescataSobrantesDirectos05F((int)i, "x", SobrantesDirectosX,
                                                Edges[i].CamionesD, CamionesConsolidadosPS,
                                                Edges[i].CargaD, Prod, FA, PalletN);
                }

                V55d0d::ExigirDummiesVacios((int)i,"POST_RESCATE",Edges[i].CamionesD,CamionesConsolidadosPS);
                // V5.4c: se auditan estados resultantes de R1/R3/R4 sin alterarlos.
                V54c::RegistrarCamiones("POST_RESCATE", "D", (int)i, -1, Edges[i].CamionesD, Prod, FA);
                V54c::RegistrarCamiones("POST_RESCATE", "x2_CONSOLIDADO", (int)i, -1, CamionesConsolidadosPS, Prod, FA);
                V55b::FotoPS("POST_RESCATE",(int)i,Edges[i].CamionesD,CamionesConsolidadosPS,Prod);
                // D2 V5 se ejecuta aun cuando no hubo sobrantes: solo ordena la carga
                // ya aceptada y nunca participa en la decision de rescate.
                if(Edges[i].x.size()>0)
                    EjecutaD2DefragmentacionLocal05F((int)i, "x", Edges[i].CamionesD,
                                                      CamionesConsolidadosPS, Edges[i].CargaD, Prod);
                V55d0d::ExigirDummiesVacios((int)i,"POST_D2",Edges[i].CamionesD,CamionesConsolidadosPS);
                V54c::RegistrarCamiones("POST_D2","D",(int)i,-1,Edges[i].CamionesD,Prod,FA);
                V54c::RegistrarCamiones("POST_D2","CONSOLIDADO",(int)i,-1,CamionesConsolidadosPS,Prod,FA);
                V55b::FotoPS("POST_D2",(int)i,Edges[i].CamionesD,CamionesConsolidadosPS,Prod);

                // V5.1: cierre estricto posterior a D2 para aprovechar holgura
                // en pallets que ya contienen el mismo producto/contexto.
                if(!SobrantesDirectosX.empty())
                {
                    RescateFinalEstrictoR0_05F((int)i, "x", SobrantesDirectosX,
                                               Edges[i].CamionesD, CamionesConsolidadosPS,
                                               Edges[i].CargaD, Prod);
                    SOB.insert(SOB.end(), SobrantesDirectosX.begin(), SobrantesDirectosX.end());
                }

                // V5.2: mismo cierre estricto para demanda x retirada durante
                // DESARME_PS_NO_RECARGADO, sin crear pallets ni fragmentacion.
                if(!SobrantesDesarmePS.empty())
                    RescateFinalEstrictoR0Desarme05F((int)i, "x", SobrantesDesarmePS,
                                                     Edges[i].CamionesD, CamionesConsolidadosPS,
                                                     Edges[i].CargaD, Prod);
                // Balance exacto: los bunches que no se recargaron ni recuperaron
                // en R0 deben ir a SOB (incluyendo qx), con su origen intacto.
                V55d2Trace::Conservar((int)i,"PS_POST_R0",SobrantesDesarmePS,Edges,Prod,SOB);

                V55d0d::ExigirDummiesVacios((int)i,"POST_R0",Edges[i].CamionesD,CamionesConsolidadosPS);
                // V5.4c: estado post D2/R0 en el arco PS, antes de desconsolidar.
                V54c::RegistrarCamiones("POST_R0", "D", (int)i, -1, Edges[i].CamionesD, Prod, FA);
                V54c::RegistrarCamiones("POST_R0", "x2_CONSOLIDADO", (int)i, -1, CamionesConsolidadosPS, Prod, FA);
                V55b::FotoPS("POST_R0",(int)i,Edges[i].CamionesD,CamionesConsolidadosPS,Prod);
                SOBP.insert(SOBP.end(), SOBPA4.begin(), SOBPA4.end());
                
                CamN = LastCam;
                
                Edges[i].desconsolida_camiones(Edges[i].Camiones2,CamionesConsolidadosPS);
                
            }       // end if chequeando viajes normales
            
            // ahra chequeamos primeros arcos asociados a viajes combinados P-S-S
            if(Edges[i].xs.size()>0)
            {
                set<int> destinosS;
                set<int>::iterator itS;
                Edges[i].findDestinos(Edges[i].xs, destinosS);
                
                Edges[i].CargaS.resize(Edges[i].CargaS.size() + destinosS.size());
                Edges[i].CamionesS.resize(Edges[i].CamionesS.size() + destinosS.size());
                for (itS=destinosS.begin(); itS!=destinosS.end(); ++itS)
                {
                    long j = distance(destinosS.begin(), itS);
                    vector<Camion> caux;
                    vector<vector<Pallet>> CargaAux;
                    Edges[i].CargaS[j].clear();
                
                    int LastPall = Edges[i].cargaPalletsProductos(PalletN, Prod, Edges[i].xs, Edges[i].zs, Edges[i].CargaS[j], -1, *itS, 1, SOBA,FA);
                    ExigirCPPFormacionV55d2("PS_XS_1_FORMACION",(int)i,Edges[i].CargaS[j],Prod,FA);
                    SOB.insert(SOB.end(), SOBA.begin(), SOBA.end());
                    
                    //vector auxiliar para cargar los de segunda etapa
                    vector<vector<Pallet>> CargaDes;
                    CargaDes.clear();
                    
                    PalletN = LastPall;
                    LastPall = Edges[i].cargaPalletsProductos(PalletN, Prod, Edges[i].xs, Edges[i].zs, CargaDes, -1, *itS, 2, SOBA,FA);
                    ExigirCPPFormacionV55d2("PS_XS_2_FORMACION",(int)i,CargaDes,Prod,FA);
                    SOB.insert(SOB.end(), SOBA.begin(), SOBA.end());
                    
                    for(unsigned int m=0; m<CargaDes.size(); m++)
                    {
                        Edges[i].CargaS[j][m].insert(Edges[i].CargaS[j][m].end(), CargaDes[m].begin(), CargaDes[m].end());
                    }
 
                    int LastCam = Edges[i].LoadCamionesEdge(CamN,caux,Edges[i].CamionesS[j], Edges[i].CargaS[j], CargaAux, Edges[i].ys, Prod, Nodes, -1, *itS,SOBPA, false,FA);
                    V54c::RegistrarCamiones("CARGA_INICIAL", "PS_xs", (int)i, (int)j, Edges[i].CamionesS[j], Prod, FA);
        
                    vector<Pallet> SOBPA4;
                    SOBPA4.clear();
                    vector<Bunch_cajas> RetiradosDesarmePP;
                    if(SOBPA.size()>0)
                    {
                        vector<Pallet> SOBPA3;
                        SOBPA3.clear();
                            
                        Cargando_sobranteIND_PP(i,Edges[i].CamionesS[j],Edges,SOBPA,SOBPA3,Prod,FA,RetiradosDesarmePP);
                        SOBPA4.insert(SOBPA4.end(), SOBPA3.begin(), SOBPA3.end());
                    }
                    V55d2Trace::Conservar((int)i,"PP_xs",RetiradosDesarmePP,Edges,Prod,SOB);
                    V54c::RegistrarCamiones("PS_XS_POST_REPARACION","CPP_GUARD",(int)i,-1,Edges[i].CamionesS[j],Prod,FA);
                    SOBP.insert(SOBP.end(), SOBPA4.begin(), SOBPA4.end());

                    PalletN = LastPall;
                    CamN = LastCam;
                    
                    // copiando atributos en arco PLanta-Sucursal asociado
                        
                    Edges[*itS].CargaS.push_back(CargaDes);     //en el arco siguiente, sólo cargo los pallets que siguen
                    for(unsigned int m=0; m<Edges[*itS].CargaS.back().size(); m++)
                        for(unsigned int k=0; k<Edges[*itS].CargaS.back()[m].size(); k++)
                            Edges[*itS].CargaS.back()[m][k].change_adjacents(i,-1);
                        
                    Edges[*itS].CamionesS.push_back(Edges[i].CamionesS[j]);
                    for(unsigned int m=0; m<Edges[*itS].CamionesS.back().size(); m++)
                    {
                        Edges[*itS].CamionesS.back()[m].change_adjacents(i,-1);
                        if(Edges[*itS].CamionesS.back()[m].carga.size()>0)
                            for(unsigned int p=0; p<Edges[*itS].CamionesS.back()[m].carga.size(); p++)
                                Edges[*itS].CamionesS.back()[m].carga[p].change_adjacents(i,-1);
                                
                        Edges[*itS].CamionesS.back()[m].Fresco1capa = TraeFresco(Edges[*itS].CamionesS.back()[m],FA);
                        //ahora descargo los pallets que se bajan
                        for(unsigned int pp=0; pp< Edges[*itS].CamionesS.back().size(); pp++)
                        {
                            vector<int> indices_bajan;
                            for(unsigned int kk=0; kk<Edges[*itS].CamionesS.back()[pp].carga.size(); kk++)
                                if(Edges[*itS].CamionesS.back()[pp].carga[kk].get_descarga() == 1)
                                    indices_bajan.push_back(kk);
                            //actualizo pallets por familia
                            for(unsigned int k=0; k<indices_bajan.size(); k++)
                            {
                                int fam = Edges[*itS].CamionesS.back()[pp].carga[indices_bajan[k]].familia;
                                Edges[*itS].CamionesS.back()[pp].PalletsPorFamilia[fam]--;
                            }
                            DeleteAll(Edges[*itS].CamionesS.back()[pp].carga, indices_bajan);
                            indices_bajan.clear();
                            Edges[*itS].CamionesS.back()[pp].computePesoOcupacion();
                        }
                    }
         
                }   // end for destinos
            }
   
        }   // end if nodo planta - sucursal
        
    }       // end for edges

    *IdLastCamion = CamN - 1;
}       // end function Cargando_pallets2R

//*******++++*********++++++++++++++++++*************************************************

// FN PRELIMINAR PARA CALCULAR INDICADOR ASOCIADO A CARGAS DE CAMIONES EN NODOS INTERMEDIOS, true si camión es cargado en ambas plantas, false si se carga solo en la primera
bool Camion2(Camion CA, vector<Edge>& Edges)
{
    int ii,jj;
    int second_id = CA.get_nxt();
    if(second_id != -1)
    {
        Edges[second_id].searchCamion(CA.get_idc(), &ii, &jj);
        if(CA.carga.size() == Edges[second_id].Camiones2[ii][jj].carga.size())
        {
            int cond = 0;
            for(unsigned int k=0; k<CA.carga.size(); k++)
            {
                for(unsigned int j=0; j<Edges[second_id].Camiones2[ii][jj].carga.size(); j++)
                {
                    if(CA.carga[k].getid_pallet() == Edges[second_id].Camiones2[ii][jj].carga[j].getid_pallet())
                    {
                        cond ++;
                        break;
                    }
                }
            }
            if(cond == CA.carga.size())
                return(false);
        }
        else
            return(true);
    }
    return (false);
}

//function for printing the elements in a list
void showlist(list <int> g)
{
    list <int> :: iterator it;
    for(it = g.begin(); it != g.end(); ++it)
        cout << '\t' << *it;
    cout << '\n';
}

//function for printing the elements in a list
void showvec(vector <int> g)
{
    for(unsigned int i = 0; i < g.size(); ++i)
        cout << '\t' << g[i];
    cout << '\n';
}

void ProgramaItinerarioCamiones(Graph& G, vector<Edge>& Edges, vector <Node>& Nodes, int LastCamID)
{
    bool cond = true;
    vector<int> CamionesMarcados0;
    CamionesMarcados0.clear();
    vector<int> CamionesMarcados1;
    int cont =0;
    
    while(cond)
    {
        for(unsigned int kk=0; kk<Nodes.size(); kk++)
        {
            Nodes[kk].Schedule0.clear();
            Nodes[kk].Schedule1.clear();
            Nodes[kk].Schedule2.clear();
            Nodes[kk].Schedule3.clear();
        }
                
 //       showvec(CamionesMarcados0);
 //       showvec(CamionesMarcados1);
        
        CamionesMarcados1.clear();
    // seteando schedules de nodos sucursales
        for(unsigned int kk=0; kk<Nodes.size(); kk++)
            G.FillCamionesSucursal(kk,Edges,Nodes,CamionesMarcados0);
        G.AjustaItinerarios(Edges,Nodes);
            G.FillCamionesPlanta(Edges,Nodes);
            for(unsigned int pp=0; pp<Nodes.size(); pp++)
                Nodes[pp].OrdenaProgramaciones();
       
        //revisando programación y marcando nodos inadecuados
        
        for(unsigned int pp=1; pp<=LastCamID; pp++)
        {
            int pos;
            int PID = G.NodeID_planta1(pp, Edges, Nodes);
            int Sch = Nodes[PID].findCamionSchedule(pp,&pos);
                        
            if(Sch>=1)
                CamionesMarcados1.push_back(pp);
        }
        
        if(CamionesMarcados1.empty())
            break;
        
        CamionesMarcados0.insert(CamionesMarcados0.end(), CamionesMarcados1.begin(), CamionesMarcados1.end());
        
        cont++;
//        if((cont > 1)&&(CamionesMarcados.size() < 3))
        if(cont == NITERPROG)
            break;
       
    }       // end while
    //fixing the schedules de camiones que quedan marcados
    list <int> :: iterator it;
    for(unsigned int i = 0; i < CamionesMarcados1.size(); i++)
    {
        vector<int> camPos = G.NodesID(i, Edges, Nodes);
        int pos2;
        //se ajusta la planta inicial a la ventana de día 0
        int sch = Nodes[camPos[0]].findCamionSchedule(i, &pos2);
        if(sch == 1)
        {
            double DeltaT = Nodes[camPos[0]].Schedule1[pos2].programacion - Nodes[camPos[0]].getVentanaB();
            for(unsigned int j=0; j<camPos.size(); j++)
                Nodes[camPos[j]].Reasigna_schedule(DeltaT, *it);
        }
    }
    
    //finalmente programo los camiones alimentadores
    G.FillCamionesFeeder(Edges,Nodes);
    //ordenando itinerarios finales
    for(unsigned int pp=0; pp<Nodes.size(); pp++)
        Nodes[pp].OrdenaProgramaciones();
    
}       // end fn

struct ProductoCajasClasif
{
    string codigo_producto;      // codigo producto
    string clasificacion;        // primario o interplanta
    bool super;                 //true if super, false si no
    int ncajas;    // número de cajas para ese ítem
    vector<int> cam_id;     //para computar un tiempo
    int nioS;               // vale node_id nodo origen de bucn de producto
    int nidS;               //vale node_id destino de bunch de producto

    ProductoCajasClasif(string cp, string cl, bool sp, int nc, int cid, int nos, int nds): codigo_producto(cp), clasificacion(cl), super(sp), ncajas(nc), nioS(nos), nidS(nds) {cam_id.push_back(cid);}
    ProductoCajasClasif(string cp, string cl, bool sp, int nc, vector<int>& cam_idS, int nos, int nds): codigo_producto(cp), clasificacion(cl), super(sp), ncajas(nc), nioS(nos), nidS(nds) {cam_id = cam_idS;}
};

//encuentra el id del edge dados los nodos origen y destino
int edge_ID(string NO, string ND, vector<Edge>& Edges, vector<Node>& Nodes)
{
    for(unsigned int k=0; k<Edges.size(); k++)
    {
        if((Nodes[Edges[k].v()].get_cod() == NO)&&(Nodes[Edges[k].w()].get_cod() == ND))
            return(k);
    }
    return(-1);
}

vector<Pallet> DeltaDemanda(Camion& Cam21, Camion& Cam22, Graph& G, vector<Edge>& Edges, vector <Node>& Nodes)
{
    vector<Pallet> DeltaD;
    for(unsigned int k=0; k<Cam22.carga.size();k++)
    {
        bool cond = false;
        for(unsigned int j=0; j<Cam21.carga.size(); j++)
        {
            if(Cam22.carga[k].getid_pallet() == Cam21.carga[j].getid_pallet())
                cond = true;
        }
        if(!cond)
            DeltaD.push_back(Cam22.carga[k]);
    }
    return(DeltaD);
}       // end fn DeltaDemanda


//fn que entrega la desagregación de archivo SAP transportes detalle, para el delta demanda de los y2 en planta intermedia
vector<double> palletsPorSectorGeneric(vector<Pallet>& Pallets, vector<Familia>& FA, vector<Producto>& Prod)
{
    vector<double> Aux; //acá guardo la secuencia de pallets clasificados
    Aux.clear();
    for(unsigned int i=0; i<13; i++)
        Aux.push_back(0);
    for(unsigned int k=0; k<Pallets.size(); k++)
    {
        if(FA[Pallets[k].familia].congelado)       //se guarda en un orden
        {
            double PolloCongelado = Pallets[k].ParteSector("Pollo", Prod);
            double PavoCongelado = Pallets[k].ParteSector("Pavo", Prod);
            double CerdoCongelado = Pallets[k].ParteSector("Cerdo", Prod);
            double ElaboradoCongelado = Pallets[k].ParteSector("Elaborado", Prod);
            double HortalizasCongelado = Pallets[k].ParteSector("Hortalizas y Frutas", Prod);
            double SalmonCongelado = Pallets[k].ParteSector("Salmón", Prod);
            
            //ahora se van sumando en Aux
            Aux[0] += PolloCongelado;
            Aux[1] += CerdoCongelado;
            Aux[2] += ElaboradoCongelado;
            Aux[3] += SalmonCongelado;
            Aux[4] += PavoCongelado;
            Aux[5] += HortalizasCongelado;
        }
        else                            //frescos
        {
            double Cecina = Pallets[k].ParteSector("Cecina", Prod);
            double PolloFresco = Pallets[k].ParteSector("Pollo", Prod);
            double PavoFresco = Pallets[k].ParteSector("Pavo", Prod);
            double CerdoFresco = Pallets[k].ParteSector("Cerdo", Prod);
            double SalmonFresco = Pallets[k].ParteSector("Salmón", Prod);
            
            //ahora se van sumando en Aux
            Aux[6] += PolloFresco;
            Aux[7] += CerdoFresco;
            Aux[8] += PavoFresco;
            Aux[9] += Cecina;
            Aux[10] += SalmonFresco;
        }
    }       // end for
    
    return(Aux);
    
}   //end palletsPorSector

//fn que entrega la desagregación de archivo SAP transportes detalle, para el delta demanda de los y2 en planta intermedia
vector<double> kilosPorSectorGeneric(vector<Pallet>& Pallets, vector<Familia>& FA, vector<Producto>& Prod)
{
    vector<double> Aux; //acá guardo la secuencia de pallets clasificados
    Aux.clear();
    for(unsigned int i=0; i<13; i++)
        Aux.push_back(0);
    for(unsigned int k=0; k<Pallets.size(); k++)
    {
        if(FA[Pallets[k].familia].congelado)       //se guarda en un orden
        {
            double PolloCongelado = Pallets[k].ParteSectorKilos("Pollo", Prod);
            double PavoCongelado = Pallets[k].ParteSectorKilos("Pavo", Prod);
            double CerdoCongelado = Pallets[k].ParteSectorKilos("Cerdo", Prod);
            double ElaboradoCongelado = Pallets[k].ParteSectorKilos("Elaborado", Prod);
            double HortalizasCongelado = Pallets[k].ParteSectorKilos("Hortalizas y Frutas", Prod);
            double SalmonCongelado = Pallets[k].ParteSectorKilos("Salmón", Prod);
            
            //ahora se van sumando en Aux
            Aux[0] += PolloCongelado;
            Aux[1] += CerdoCongelado;
            Aux[2] += ElaboradoCongelado;
            Aux[3] += SalmonCongelado;
            Aux[4] += PavoCongelado;
            Aux[5] += HortalizasCongelado;
        }
        else                            //frescos
        {
            double Cecina = Pallets[k].ParteSectorKilos("Cecina", Prod);
            double PolloFresco = Pallets[k].ParteSectorKilos("Pollo", Prod);
            double PavoFresco = Pallets[k].ParteSectorKilos("Pavo", Prod);
            double CerdoFresco = Pallets[k].ParteSectorKilos("Cerdo", Prod);
            double SalmonFresco = Pallets[k].ParteSectorKilos("Salmón", Prod);
            
            //ahora se van sumando en Aux
            Aux[6] += PolloFresco;
            Aux[7] += CerdoFresco;
            Aux[8] += PavoFresco;
            Aux[9] += Cecina;
            Aux[10] += SalmonFresco;
        }
    }       // end for
    
    return(Aux);
    
}   //end palletsPorSector


void salidaTransporteDetalle(ofstream& SalidaDetalle, Graph& G, vector<Edge>& Edges, vector <Node>& Nodes, vector<Producto>& Prod, int lastCamID, vector<Familia>& FA)
{
    SalidaDetalle << "CorrCamion;Nodo;Fecha-HoraLlegada(segundos);Fecha-HoraSalida(segundos);NoEntregas;Po C;Cer C;El C;Sa C;Pa C;Ho C;Po F;Ce F;Pa F;Ce;Sa F;Vin;Vacun;" << endl;
    SalidaDetalle << setiosflags(ios_base::fixed);
    SalidaDetalle << setprecision(0);
    
    for(unsigned int i=1; i<=lastCamID; i++)
    {
        vector<int> NodosAsoc = G.NodesID(i,Edges,Nodes);
        for(unsigned int j=0; j<NodosAsoc.size(); j++)
        {
            int pos;
            int sch = Nodes[NodosAsoc[j]].findCamionSchedule(i, &pos);
            if(j==0)    //análisis PLanta 1
            {
                int pos1, pos2;
                int edge_id = edge_ID(Nodes[NodosAsoc[j]].get_cod(), Nodes[NodosAsoc[j+1]].get_cod(),Edges, Nodes);
                int LocCam = Edges[edge_id].searchCamionTotal(i, &pos1, &pos2);
                vector<double> DesagregacionPallets;
                
                //carga de este camión en planta1
                if(LocCam == 1) //está en CamionesD
                    DesagregacionPallets = Edges[edge_id].CamionesD[pos1].palletsPorSector(Edges[edge_id].CamionesD[pos1].carga, FA, Prod);
                else if(LocCam == 2) //está en Camiones2
                    DesagregacionPallets = Edges[edge_id].Camiones2[pos1][pos2].palletsPorSector(Edges[edge_id].Camiones2[pos1][pos2].carga, FA, Prod);
                else if(LocCam == 3) //está en CamionesS
                    DesagregacionPallets = Edges[edge_id].CamionesS[pos1][pos2].palletsPorSector(Edges[edge_id].CamionesS[pos1][pos2].carga,FA, Prod);
               
                time_t tinicio = 0;
                time_t tfinal = 0;
                //ahora obtengo los tiempos del schedule
                if(sch == 0)
                    tinicio = Nodes[NodosAsoc[j]].Schedule0[pos].programacion;
                else if(sch == 1)
                    tinicio = Nodes[NodosAsoc[j]].Schedule1[pos].programacion;
                else if(sch == 2)
                    tinicio = Nodes[NodosAsoc[j]].Schedule2[pos].programacion;
                else if(sch == 3)
                    tinicio = Nodes[NodosAsoc[j]].Schedule3[pos].programacion;
                
                tfinal = tinicio + Nodes[NodosAsoc[j]].getTcarga()*3600;
                SalidaDetalle << i << ";" << Nodes[NodosAsoc[j]].get_cod() << ";" << tinicio << ";" << tfinal << ";X;";
                for(unsigned int pp=0; pp<DesagregacionPallets.size(); pp++)
                {
                    SalidaDetalle << setprecision(1);
                    if(DesagregacionPallets[pp] > 0.0)
                        SalidaDetalle << DesagregacionPallets[pp] << ";";
                    else
                        SalidaDetalle << ";";       //  DUDA EN ESTE FORMATO PREGUNTAR A RAUL
                }
                SalidaDetalle << ";;" << endl;
            }   // end j==0 planta inicial de cualquier viaje
            else if((j==1)&&(NodosAsoc.size()==2))      //casi todos los casos
            {
                int pos1, pos2;
                int edge_id = edge_ID(Nodes[NodosAsoc[j-1]].get_cod(), Nodes[NodosAsoc[j]].get_cod(),Edges, Nodes);
                int LocCam = Edges[edge_id].searchCamionTotal(i, &pos1, &pos2);
               
                time_t tinicio = 0;
                time_t tfinal = 0;
                //ahora obtengo los tiempos del schedule
                if(sch == 0)
                    tinicio = Nodes[NodosAsoc[j]].Schedule0[pos].programacion;
                else if(sch == 1)
                    tinicio = Nodes[NodosAsoc[j]].Schedule1[pos].programacion;
                else if(sch == 2)
                    tinicio = Nodes[NodosAsoc[j]].Schedule2[pos].programacion;
                else if(sch == 3)
                    tinicio = Nodes[NodosAsoc[j]].Schedule3[pos].programacion;
                
                tfinal = tinicio + Nodes[NodosAsoc[j]].getTdescarga()*3600;
                SalidaDetalle << i << ";" << Nodes[NodosAsoc[j]].get_cod() << ";" << tinicio << ";" << tfinal << ";;;;;;;;;;;;;;" << endl;
            }
            else if((j==1)&&(NodosAsoc.size()==3))      //esto podría ser un Camiones2 o un CamionesS
            {
                int pos1, pos2, pos3, pos4;
                int edge_id1 = edge_ID(Nodes[NodosAsoc[j-1]].get_cod(), Nodes[NodosAsoc[j]].get_cod(),Edges, Nodes);
                int edge_id2 = edge_ID(Nodes[NodosAsoc[j]].get_cod(), Nodes[NodosAsoc[j+1]].get_cod(),Edges, Nodes);
                int LocCam1 = Edges[edge_id1].searchCamionTotal(i, &pos1, &pos2);
                int LocCam2 = Edges[edge_id2].searchCamionTotal(i, &pos3, &pos4);
            
                time_t tinicio = 0;
                time_t tfinal = 0;
                //ahora obtengo los tiempos del schedule
                if(sch == 0)
                    tinicio = Nodes[NodosAsoc[j]].Schedule0[pos].programacion;
                else if(sch == 1)
                    tinicio = Nodes[NodosAsoc[j]].Schedule1[pos].programacion;
                else if(sch == 2)
                    tinicio = Nodes[NodosAsoc[j]].Schedule2[pos].programacion;
                else if(sch == 3)
                    tinicio = Nodes[NodosAsoc[j]].Schedule3[pos].programacion;
                    
                double DeltaOper;
                if(Nodes[NodosAsoc[j]].get_type() == 1)
                    DeltaOper = Nodes[NodosAsoc[j]].getTcarga()*3600;
                else
                    DeltaOper = Nodes[NodosAsoc[j]].getTdescarga()*3600;
                tfinal = tinicio + DeltaOper;
                    
                    SalidaDetalle << setprecision(0);
                SalidaDetalle << i << ";" << Nodes[NodosAsoc[j]].get_cod() << ";" << tinicio << ";" << tfinal << ";";
                if(Nodes[NodosAsoc[j]].get_type() == 1)
                {
                  
                    vector<Pallet> DD = DeltaDemanda(Edges[edge_id1].Camiones2[pos1][pos2], Edges[edge_id2].Camiones2[pos3][pos4], G, Edges, Nodes);
                    vector<double> DesagregacionPallets = palletsPorSectorGeneric(DD, FA, Prod);
                   
                    SalidaDetalle << "X;";
                    for(unsigned int pp=0; pp<DesagregacionPallets.size(); pp++)
                    {
                        SalidaDetalle << setprecision(1);
                        if(DesagregacionPallets[pp] > 0.0)
                            SalidaDetalle << DesagregacionPallets[pp] << ";";
                        else
                            SalidaDetalle << ";";
                    }
                    SalidaDetalle << ";;" << endl;
                }
                else
                    SalidaDetalle << ";;;;;;;;;;;;;" << endl;     //  DUDA EN ESTE FORMATO PREGUNTAR A RAUL
            }
            else if(j==2)
            {
                int pos1, pos2;
                int edge_id = edge_ID(Nodes[NodosAsoc[j-1]].get_cod(), Nodes[NodosAsoc[j]].get_cod(),Edges, Nodes);
                int LocCam = Edges[edge_id].searchCamionTotal(i, &pos1, &pos2);
               
                time_t tinicio = 0;
                time_t tfinal = 0;
                //ahora obtengo los tiempos del schedule
                if(sch == 0)
                    tinicio = Nodes[NodosAsoc[j]].Schedule0[pos].programacion;
                else if(sch == 1)
                    tinicio = Nodes[NodosAsoc[j]].Schedule1[pos].programacion;
                else if(sch == 2)
                    tinicio = Nodes[NodosAsoc[j]].Schedule2[pos].programacion;
                else if(sch == 3)
                    tinicio = Nodes[NodosAsoc[j]].Schedule3[pos].programacion;
                
                tfinal = tinicio + Nodes[NodosAsoc[j]].getTdescarga()*3600;
                SalidaDetalle << i << ";" << Nodes[NodosAsoc[j]].get_cod() << ";" << tinicio << ";" << tfinal << ";;;;;;;;;;;;;;" << endl;
            }
            
        }   //end for recorriendo nodos asociados
        
    }   // end for recorriendo camiones
}

void salidaVentaTraslado(ofstream& SalidaVenta, Graph& G, vector<Edge>& Edges, vector <Node>& Nodes, vector<Producto>& Prod)
{
    SalidaVenta << "Clasificacion;Material;CodeNorigen;CodeNdestino;Supermercado;Ncajas;Suministro(solo para traslados);" << endl;
    SalidaVenta << setiosflags(ios_base::fixed);
    SalidaVenta << setprecision(0);
    
    //agregación final para diferentes tipos de camiones (CamionesD, Camiones2, CamionesS)
    vector<ProductoCajasClasif> PC2;
    PC2.clear();
    
    for(unsigned int i=0; i<Edges.size(); i++)
    {
        vector<ProductoCajasClasif> PC;
        vector<int> Cam_id;                 //camiones que llegan al destino asi
        PC.clear();
        Cam_id.clear();
        
        for(unsigned int j=0; j<Edges[i].CamionesD.size(); j++)
        {
            if((Nodes[Edges[i].v()].get_type() == 1)&&(Nodes[Edges[i].w()].get_type() == 1))    //camiones interplanta
            {
                for(unsigned int k=0; k<Edges[i].CamionesD[j].carga.size(); k++)
                {
                    for(unsigned int l=0; l<Edges[i].CamionesD[j].carga[k].BC.size(); l++)
                    {
                        string PrBunch = Edges[i].CamionesD[j].carga[k].BC[l].getProduct(Prod);
                        string Clasif = Edges[i].CamionesD[j].ClasifCamion;
  //                      bool super = Edges[i].CamionesD[j].carga[k].BC[l].getSuper();
                        bool super = false; //camiones interplanta no hay discriminación por super
                        bool cond = false;
                        
                        for(unsigned m=0; m<PC.size(); m++)
                        {
                            if((PC[m].codigo_producto == PrBunch)&&(PC[m].clasificacion == Clasif)&&(PC[m].nioS == Edges[i].v())&&(PC[m].nidS == Edges[i].w()))
                            {
                                cond = true;
                                PC[m].ncajas += Edges[i].CamionesD[j].carga[k].BC[l].getCajas();
                                PC[m].cam_id.push_back(Edges[i].CamionesD[j].get_idc());
                            }
                        }
                        if(!cond)
                            PC.push_back(ProductoCajasClasif(PrBunch,Clasif,super,Edges[i].CamionesD[j].carga[k].BC[l].getCajas(),Edges[i].CamionesD[j].get_idc(),Edges[i].v(), Edges[i].w()));
                   
                    }   // end for recorriendo BCs
        
                }       // end for recorriendo pallets
                
            }       // end if mirando camiones interplanta, genera par O-D de tipo P-S
            else if((Nodes[Edges[i].v()].get_type() == 1)&&(Nodes[Edges[i].w()].get_type() == 2))   //viajes directos
            {
                for(unsigned int k=0; k<Edges[i].CamionesD[j].carga.size(); k++)
                {
                    for(unsigned int l=0; l<Edges[i].CamionesD[j].carga[k].BC.size(); l++)
                    {
                        string PrBunch = Edges[i].CamionesD[j].carga[k].BC[l].getProduct(Prod);
                        string Clasif = Edges[i].CamionesD[j].ClasifCamion;
                        bool super = Edges[i].CamionesD[j].carga[k].BC[l].getSuper();
                        bool cond = false;
                        
                        for(unsigned m=0; m<PC.size(); m++)
                        {
                            if((PC[m].codigo_producto == PrBunch)&&(PC[m].clasificacion == Clasif)&&(PC[m].super == super)&&(PC[m].nioS == Edges[i].v())&&(PC[m].nidS == Edges[i].w()))
                            {
                                cond = true;
                                PC[m].ncajas += Edges[i].CamionesD[j].carga[k].BC[l].getCajas();
                                PC[m].cam_id.push_back(Edges[i].CamionesD[j].get_idc());
                            }
                        }
                        if(!cond)
                            PC.push_back(ProductoCajasClasif(PrBunch,Clasif,super,Edges[i].CamionesD[j].carga[k].BC[l].getCajas(),Edges[i].CamionesD[j].get_idc(),Edges[i].v(), Edges[i].w()));

                    }   // end for recorriendo BCs
                        
                }       // end for recorriendo pallets
            }   //end else if
            
        }           // end for CamionesD
        
        for(unsigned int j=0; j<Edges[i].Camiones2.size(); j++)
        {
            for(unsigned int s=0; s<Edges[i].Camiones2[j].size(); s++)
            {
                for(unsigned int k=0; k<Edges[i].Camiones2[j][s].carga.size(); k++)
                {
                    for(unsigned int l=0; l<Edges[i].Camiones2[j][s].carga[k].BC.size(); l++)
                    {
                        string PrBunch = Edges[i].Camiones2[j][s].carga[k].BC[l].getProduct(Prod);
                        string Clasif = Edges[i].Camiones2[j][s].ClasifCamion;
                        bool super = Edges[i].Camiones2[j][s].carga[k].BC[l].getSuper();
                        
                        int nSF = -1;
                        if((Nodes[Edges[i].v()].get_type() == 1)&&(Nodes[Edges[i].w()].get_type() == 1))
                        {
                            // La agregacion P-P conserva la regla contable 3D5
                            // con las 211 cajas recuperadas. La marca CCS se
                            // uniforma al escribir venta-traslado (no aqui).
                            super = false;
                            nSF = Edges[Edges[i].Camiones2[j][s].carga[k].get_next_edge()].w();
                            bool cond = false;
                            for(unsigned m=0; m<PC.size(); m++)
                            {
                                if((PC[m].codigo_producto == PrBunch)&&(PC[m].clasificacion == Clasif)&&(PC[m].nidS == nSF)&&(PC[m].nioS == Edges[i].v()))
                                {
                                    cond = true;
                                    PC[m].ncajas += Edges[i].Camiones2[j][s].carga[k].BC[l].getCajas();
                                    PC[m].cam_id.push_back(Edges[i].Camiones2[j][s].get_idc());
                                }
                            }
                            if(!cond)
                                PC.push_back(ProductoCajasClasif(PrBunch,Clasif,super,Edges[i].Camiones2[j][s].carga[k].BC[l].getCajas(), Edges[i].Camiones2[j][s].get_idc(),Edges[i].v(),nSF));
                        }   // end if P-P que genera par P-S
                        else if((Nodes[Edges[i].v()].get_type() == 1)&&(Nodes[Edges[i].w()].get_type() == 2))
                        {
                            nSF = Edges[i].w();
                            // Correccion V5.5d2: una carga pertenece a P2 si no venia
                            // en el tramo P1-P2 de ESTE camion (no basta prev_edge==-1).
                            // Coincide con DeltaDemY2() e IdentificaOrigenPorCamion().
                            if (!PalletContinuaEnMismoCamionY2V55d2(
                                    Edges, Edges[i].Camiones2[j][s],
                                    Edges[i].Camiones2[j][s].carga[k]))
                            {
                                bool cond = false;
                                for(unsigned m=0; m<PC.size(); m++)
                                {
                                    if((PC[m].codigo_producto == PrBunch)&&(PC[m].clasificacion == Clasif)&&(PC[m].super == super)&&(PC[m].nidS == nSF)&&(PC[m].nidS == nSF)&&(PC[m].nioS == Edges[i].v()))
                                    {
                                        cond = true;
                                        PC[m].ncajas += Edges[i].Camiones2[j][s].carga[k].BC[l].getCajas();
                                        PC[m].cam_id.push_back(Edges[i].Camiones2[j][s].get_idc());
                                    }
                                }
                                if(!cond)
                                    PC.push_back(ProductoCajasClasif(PrBunch,Clasif,super,Edges[i].Camiones2[j][s].carga[k].BC[l].getCajas(), Edges[i].Camiones2[j][s].get_idc(),Edges[i].v(),nSF));
                            }   //chequeando si este bunch es exclsivo de este arco o no
                            
                        }   // end else if P2-S que genera par P2-S
                    }   // end for checking BC
                   
                }       // end for checking carga
            }
        }           // end for Camiones2
        
        for(unsigned int j=0; j<Edges[i].CamionesS.size(); j++)
        {
            for(unsigned int s=0; s<Edges[i].CamionesS[j].size(); s++)
            {
                for(unsigned int k=0; k<Edges[i].CamionesS[j][s].carga.size(); k++)
                {
                    for(unsigned int l=0; l<Edges[i].CamionesS[j][s].carga[k].BC.size(); l++)
                    {
                        string PrBunch = Edges[i].CamionesS[j][s].carga[k].BC[l].getProduct(Prod);
                        string Clasif = Edges[i].CamionesS[j][s].ClasifCamion;
                        bool super = Edges[i].CamionesS[j][s].carga[k].BC[l].getSuper();
                        
                        int nSF = -1;
                        if((Nodes[Edges[i].v()].get_type() == 1)&&(Nodes[Edges[i].w()].get_type() == 2))
                        {
                            if(Edges[i].CamionesS[j][s].carga[k].get_descarga() == 1)
                            {
                                nSF = Edges[i].w();
                                bool cond = false;
                                for(unsigned m=0; m<PC.size(); m++)
                                {
                                    if((PC[m].codigo_producto == PrBunch)&&(PC[m].clasificacion == Clasif)&&(PC[m].super == super)&&(PC[m].nidS == nSF)&&(PC[m].nioS == Edges[i].v()))
                                    {
                                        cond = true;
                                        PC[m].ncajas += Edges[i].CamionesS[j][s].carga[k].BC[l].getCajas();
                                        PC[m].cam_id.push_back(Edges[i].CamionesS[j][s].get_idc());
                                    }
                                }
                                if(!cond)
                                    PC.push_back(ProductoCajasClasif(PrBunch,Clasif,super,Edges[i].CamionesS[j][s].carga[k].BC[l].getCajas(), Edges[i].CamionesS[j][s].get_idc(),Edges[i].v(),nSF));
                            }// DESCARGA EN S1
                            else if(Edges[i].CamionesS[j][s].carga[k].get_descarga()==2)
                            {
                                nSF = Edges[Edges[i].CamionesS[j][s].carga[k].get_next_edge()].w();
                                bool cond = false;
                                for(unsigned m=0; m<PC.size(); m++)
                                {
                                    if((PC[m].codigo_producto == PrBunch)&&(PC[m].clasificacion == Clasif)&&(PC[m].super == super)&&(PC[m].nidS == nSF)&&(nSF == Edges[i].v()))
                                    {
                                        cond = true;
                                        PC[m].ncajas += Edges[i].CamionesS[j][s].carga[k].BC[l].getCajas();
                                        PC[m].cam_id.push_back(Edges[i].CamionesS[j][s].get_idc());
                                    }
                                }
                                if(!cond)
                                    PC.push_back(ProductoCajasClasif(PrBunch,Clasif,super,Edges[i].CamionesS[j][s].carga[k].BC[l].getCajas(), Edges[i].CamionesS[j][s].get_idc(),Edges[i].v(),nSF));
                            }
                            
                        }   // end if P-S primer tramo y con eso construyo P-S1 y P-S2
                        
                    }   // end for checking BC
                }
            }       // end for checking carga
        }           // end for CamionesS
        
        PC2.insert(PC2.end(), PC.begin(), PC.end());
  
    }   // recorriendo Edges
    
    // última posible agregación
    vector<ProductoCajasClasif> PC3;
    PC3.clear();

     for(unsigned int p=0; p<PC2.size(); p++)
     {
         bool cond = false;
         bool condSuper1 = true;
         if((Nodes[PC2[p].nioS].get_type() == 1)&&(Nodes[PC2[p].nidS].get_type() == 1))
             condSuper1 = false;
             
         for(unsigned m=0; m<PC3.size(); m++)
         {
             bool condSuper2 = true;
                 if(PC2[p].super != PC3[m].super)
                     condSuper2 = false;
             
             bool condSuperF = condSuper1 && condSuper2;
             
             if((PC2[p].codigo_producto == PC3[m].codigo_producto)&&(PC2[p].clasificacion == PC3[m].clasificacion)&&(condSuperF)&&(PC2[p].nioS == PC3[m].nioS)&&(PC2[p].nidS == PC3[m].nidS))
             {
                 cond = true;
                 PC3[m].ncajas += PC2[p].ncajas;
                 PC3[m].cam_id.insert(PC3[m].cam_id.end(), PC2[p].cam_id.begin(), PC2[p].cam_id.end());
             }
         }
         if(!cond)
         {
             PC3.push_back(ProductoCajasClasif(PC2[p].codigo_producto,PC2[p].clasificacion,PC2[p].super,PC2[p].ncajas, PC2[p].cam_id,PC2[p].nioS, PC2[p].nidS));
         }
     }   //fin for última agregación
     
    
    // escribiendo summary para este arco
    for(unsigned int k=0; k<PC3.size(); k++)
    {
        time_t FechaSuministro = Nodes[PC3[k].nidS].TiempoCritico(PC3[k].cam_id);
        int eid = get_Edge_id(Nodes[PC3[k].nioS].get_cod(), Nodes[PC3[k].nidS].get_cod(), Edges, Nodes);
        // El origen contable del flujo puede ser una planta anterior a la
        // ultima planta de la ruta (P1-P2-S); no necesariamente existe un
        // arco directo origen-destino en la red operativa.
        // Evitar acceder a Edges[-1] si falta horario y no existe arco.
        if(FechaSuministro == 0) {
            if(eid < 0 || static_cast<size_t>(eid) >= Edges.size())
                throw runtime_error("VENTA_TRASLADO: sin horario ni arco directo para origen="
                    + Nodes[PC3[k].nioS].get_cod() + " destino="
                    + Nodes[PC3[k].nidS].get_cod()
                    + "; no se puede inferir el tiempo de suministro");
            FechaSuministro = Nodes[PC3[k].nioS].getMiddleVentana() + 3600*Edges[eid].getTViaje();
        }

        SalidaVenta << PC3[k].clasificacion << ";" << PC3[k].codigo_producto << ";" << Nodes[PC3[k].nioS].get_cod() << ";" << Nodes[PC3[k].nidS].get_cod() << ";";
        // La clasificacion supermercado se decide con el destino FINAL,
        // no con Edges[eid].w() (eid podria ser -1 en rutas P1-P2-S).
        const bool destinoSucursal = Nodes[PC3[k].nidS].get_type() == 2;
        const bool destinoCCS = Nodes[PC3[k].nidS].get_cod().find("CCS") != string::npos;
        if(destinoSucursal && (PC3[k].super || destinoCCS))
            SalidaVenta << "S;";
        else
            SalidaVenta << ";";
        SalidaVenta << PC3[k].ncajas << ";" << FechaSuministro << ";" << endl;
    }   // fin for escribiendo datos para este arco
    
}       //end SalidaVentaTraslado

void salidaTransportesCabecera(ofstream& SalidaCabecera, Graph& G, vector<Edge>& Edges, vector <Node>& Nodes, vector<Familia>& FA)
{
    // computamos Visita Nodos Pickup +++++++++++++++++++++++++++++++++++++++++++++++++++++
    
    SalidaCabecera << "CorrCamion;TipoCamion;Separador;Clasificacion;RutaDescargas;" << endl;
    SalidaCabecera << setiosflags(ios_base::fixed);
    SalidaCabecera << setprecision(0);

    for(unsigned int i=0; i<Edges.size(); i++)
    {
        if((Nodes[Edges[i].v()].get_type() == 1) && (Nodes[Edges[i].w()].get_type() == 1))
        {
            if(Edges[i].CamionesD.size()>0)
            {
                string ruta = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                for(unsigned int j=0; j<Edges[i].CamionesD.size(); j++)
                {
                    SalidaCabecera << Edges[i].CamionesD[j].get_idc() << ";" << Edges[i].CamionesD[j].get_stype() << ";";
                    if(Edges[i].CamionesD[j].separador(FA))
                        SalidaCabecera << "S;";
                    else
                        SalidaCabecera << ";";
                    SalidaCabecera << Edges[i].CamionesD[j].ClasifCamion << ";" << ruta << ";" << endl;
                }           // end for j
            }       // end if CamionesD
            
            // caso de Camiones2 (planta a planta) ++++++++++++++++++++++++++++++++++
            if(Edges[i].Camiones2.size() > 0)
            {
                string ruta = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                for(unsigned int j=0; j<Edges[i].Camiones2.size(); j++)
                {
                    if(Edges[i].Camiones2[j].size()>0)
                    {
                        for(unsigned int l=0; l<Edges[i].Camiones2[j].size(); l++)
                        {
                            int next_link_id = Edges[i].Camiones2[j][l].get_nxt();
                            string ruta_final = ruta + "-" + Nodes[Edges[next_link_id].w()].get_cod();
                            
                            SalidaCabecera << Edges[i].Camiones2[j][l].get_idc() << ";" << Edges[i].Camiones2[j][l].get_stype() << ";";
                            if(Edges[i].Camiones2[j][l].separador(FA))
                                SalidaCabecera << "S;";
                            else
                                SalidaCabecera << ";";
                            
                            SalidaCabecera << Edges[i].Camiones2[j][l].ClasifCamion << ";" << ruta_final << ";" << endl;
                            
                    
                        }       // end for l
                    }
                }           // end for j
            
            }   // end if para Camiones2 en arco Planta a planta
            
        }   // end if planta-planta

    }             // end for i recorriendo todos los arcos
    
    for(unsigned int i=0; i<Edges.size(); i++)
    {
        if((Nodes[Edges[i].v()].get_type() == 1) && (Nodes[Edges[i].w()].get_type() == 2))
        {
            if(Edges[i].CamionesD.size()>0)
            {
                string ruta = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                for(unsigned int j=0; j<Edges[i].CamionesD.size(); j++)
                {
                    SalidaCabecera << Edges[i].CamionesD[j].get_idc() << ";" << Edges[i].CamionesD[j].get_stype() << ";";
                    if(Edges[i].CamionesD[j].separador(FA))
                        SalidaCabecera << "S;";
                    else
                        SalidaCabecera << ";";
                    SalidaCabecera << Edges[i].CamionesD[j].ClasifCamion << ";" << ruta << ";" << endl;
                    
                }           // end for j
            }       // end if CamionesD
            
            // caso de CamionesS (planta a sucursal) ++++++++++++++++++++++++++++++++++
            if(Edges[i].CamionesS.size() > 0)
            {
                string ruta = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                for(unsigned int j=0; j<Edges[i].CamionesS.size(); j++)
                {
                    if(Edges[i].CamionesS[j].size()>0)
                    {
                        for(unsigned int l=0; l<Edges[i].CamionesS[j].size(); l++)
                        {
                            int next_link_id = Edges[i].CamionesS[j][l].get_nxt();
                            string ruta_final = ruta + "-" + Nodes[Edges[next_link_id].w()].get_cod();
                            
                            SalidaCabecera << Edges[i].CamionesS[j][l].get_idc() << ";" << Edges[i].CamionesS[j][l].get_stype() << ";";
                            if(Edges[i].CamionesS[j][l].separador(FA))
                                SalidaCabecera << "S;";
                            else
                                SalidaCabecera << ";";
                            SalidaCabecera << Edges[i].CamionesS[j][l].ClasifCamion << ";" << ruta_final << ";" << endl;

                        }       // end for l
                    }
                }           // end for j
            
            }   // end if para CamionesS en arco
            
        }   // end if
    }       // end fr recorriendo arcos
    
}   // end fn salidaTransportesCabecera

//función para estadísticas de Bonnie
void salida_capacidades(ofstream& SalidaCapac, Graph& G, vector<Edge>& Edges, vector <Node>& Nodes, vector<Producto>& Prod, vector<Familia>& FA)
{
    SalidaCapac << "idCamion;tipoCamion;tipoViaje;nodo;ruta;tiempoLlegada(segundos);tiempoSalida(segundos);separador;compartido;sector;estado;pallets;kilos;operacion;" << endl;
    SalidaCapac << setiosflags(ios_base::fixed);
    SalidaCapac << setprecision(0);
    
    for(unsigned int k=0; k<Nodes.size(); k++)
    {
 //       SalidaCapac << "Node: " << Nodes[k].get_cod() << endl;
        string ss = G.GetInOutCapacidades(k, Edges, Nodes, Prod, FA);
        SalidaCapac << ss;
    }
}       // end salida capacidades


struct duoSchedule
{
    string nid; time_t schedule;
    duoSchedule(string nd, time_t sch): nid(nd), schedule(sch) {}

    bool operator< (const duoSchedule &other) const {
        return schedule < other.schedule; }
};

int findEdge(string no, string nd, vector <Node>& Nodes, vector<Edge>& Edges)
{
    for(unsigned int i=0; i<Edges.size(); i++)
    {
        if((no == Nodes[Edges[i].v()].get_cod())&&(nd == Nodes[Edges[i].w()].get_cod()))
           return(i);
    }
           return(-1);
}

void salida_schedules(ofstream& SalidaSchedules, vector <Node>& Nodes, vector<Edge>& Edges, int lastCamionID)
{
    for(unsigned int i=0; i<lastCamionID; i++)
    {
        vector<duoSchedule> Times;
        Times.clear();
        SalidaSchedules << i+1 << ";";
        for(unsigned j=0; j<Nodes.size(); j++)
        {
            double TCD = -1;
            if(Nodes[j].get_type()==1)
                TCD = Nodes[j].getTcarga();
            else
                TCD = Nodes[j].getTdescarga();
            int pos;
            int sch = Nodes[j].findCamionSchedule(i+1, &pos);
            time_t tinicio = 0;
            time_t tfinal = 0;
            if(sch == 0)
                tinicio = Nodes[j].Schedule0[pos].programacion;
            else if(sch == 1)
                tinicio = Nodes[j].Schedule1[pos].programacion;
            else if(sch == 2)
                tinicio = Nodes[j].Schedule2[pos].programacion;
            else if(sch == 3)
                tinicio = Nodes[j].Schedule3[pos].programacion;
       
            tfinal = tinicio + TCD*3600;
            if(sch >=0)
            {
                SalidaSchedules << Nodes[j].get_cod() << ";" << tinicio << ";" << tfinal << ";;";
                Times.push_back(duoSchedule(Nodes[j].get_cod(),tinicio));
                Times.push_back(duoSchedule(Nodes[j].get_cod(),tfinal));
            }
        }
        sort(Times.begin(),Times.end());
        if(Times.size()==4)
        {
            time_t delta = Times[2].schedule - Times[1].schedule;
            SalidaSchedules << delta << ";;";
            int eid = findEdge(Times[1].nid, Times[2].nid, Nodes, Edges);
            if(eid >=0)
                SalidaSchedules << Edges[eid].getTViaje()*3600 << ";";
        }
        else if(Times.size()==6)
        {
            time_t delta1 = Times[2].schedule - Times[1].schedule;
            time_t delta2 = Times[4].schedule - Times[3].schedule;
            SalidaSchedules << delta1 << ";" << delta2 << ";;";
            int eid1 = findEdge(Times[1].nid, Times[2].nid, Nodes, Edges);
            int eid2 = findEdge(Times[3].nid, Times[4].nid, Nodes, Edges);
            if(eid1 >=0)
                SalidaSchedules << Edges[eid1].getTViaje()*3600 << ";";
            if(eid2 >=0)
                SalidaSchedules << Edges[eid2].getTViaje()*3600 << ";";
        }
        SalidaSchedules << endl;
    }
}

// FUNCIÓN QUE IMPRIME RESULTADOS DETALLADOS DE LA ASIGNACIÓN
void salida_detalle(ofstream& SalidaDetalle, Graph& G, vector<Edge>& Edges, vector <Node>& Nodes, vector<Producto>& Prod)
{
    SalidaDetalle << "IdCamion;Clasificacion;IdPallet;Material;CodeNorigen;CodeNdestino;Super;Ncajas;idNodo;Cuadratura;" << endl;
    SalidaDetalle << setiosflags(ios_base::fixed);
    SalidaDetalle << setprecision(0);
    for(unsigned int i=0; i<Edges.size(); i++)
    {
        if(Edges[i].CamionesD.size()>0)
        {
            for(unsigned int j=0; j<Edges[i].CamionesD.size(); j++)
            {
                if(Edges[i].CamionesD[j].carga.size() > 0)
                {
                    for(unsigned int k=0; k<Edges[i].CamionesD[j].carga.size(); k++)
                    {
                        if(Edges[i].CamionesD[j].carga[k].BC.size() > 0)
                        {
                            for(unsigned int l=0; l<Edges[i].CamionesD[j].carga[k].BC.size(); l++)
                            {
                                if(Edges[i].CamionesD[j].carga[k].BC[l].getCajas() > 0)
                                {
                                    SalidaDetalle << Edges[i].CamionesD[j].get_idc() << ";" << Edges[i].CamionesD[j].ClasifCamion << ";";
                                    SalidaDetalle << Edges[i].CamionesD[j].carga[k].getid_pallet() << ";" << Edges[i].CamionesD[j].carga[k].BC[l].getProduct(Prod) << ";";
                                    SalidaDetalle << Nodes[Edges[i].v()].get_cod() << ";" << Nodes[Edges[i].w()].get_cod() << ";";
                                    if((Edges[i].CamionesD[j].carga[k].BC[l].getSuper())&&(Nodes[Edges[i].w()].get_type() == 2))
                                        SalidaDetalle << "S;";
                                    else
                                        SalidaDetalle << ";";
                                    string NDP = Nodes[Edges[i].w()].get_cod();
                                    if(Edges[i].CamionesD[j].carga[k].get_next_edge() != -1)
                                        NDP = Nodes[Edges[Edges[i].CamionesD[j].carga[k].get_next_edge()].w()].get_cod();
                                    
                                    SalidaDetalle << Edges[i].CamionesD[j].carga[k].BC[l].getCajas() << ";" << NDP << ";";
                                    if(Edges[i].CamionesD[j].carga[k].BC[l].getCUAD() == 1)
                                        SalidaDetalle << "SI" << ";" << endl;
                                    else
                                        SalidaDetalle << "NO" << ";" << endl;
                                }
                             
                            }   // end for l
                        }
                        
                    }   // end for k
                }
                
            }   // end for j
        }       // end if CamionesD
        
        if(Edges[i].Camiones2.size()>0)
        {
            for(unsigned int j=0; j<Edges[i].Camiones2.size(); j++)
            {
                if(Edges[i].Camiones2[j].size() > 0)
                {
                    for(unsigned int p=0; p<Edges[i].Camiones2[j].size(); p++)
                    {
                        if(Edges[i].Camiones2[j][p].carga.size() > 0)
                        {
                            for(unsigned int k=0; k<Edges[i].Camiones2[j][p].carga.size(); k++)
                            {
                                if(Edges[i].Camiones2[j][p].carga[k].BC.size() > 0)
                                {
                                    for(unsigned int l=0; l<Edges[i].Camiones2[j][p].carga[k].BC.size(); l++)
                                    {
                                        if(Edges[i].Camiones2[j][p].carga[k].BC[l].getCajas() > 0)
                                        {
                                            SalidaDetalle << Edges[i].Camiones2[j][p].get_idc() << ";" << Edges[i].Camiones2[j][p].ClasifCamion << ";";
                                            SalidaDetalle << Edges[i].Camiones2[j][p].carga[k].getid_pallet() << ";" << Edges[i].Camiones2[j][p].carga[k].BC[l].getProduct(Prod) << ";";
                                            SalidaDetalle << Nodes[Edges[i].v()].get_cod() << ";" << Nodes[Edges[i].w()].get_cod() << ";";
                                            if((Edges[i].Camiones2[j][p].carga[k].BC[l].getSuper())&&(Nodes[Edges[i].w()].get_type() == 2))
                                                SalidaDetalle << "S;";
                                            else
                                                SalidaDetalle << ";";
                                            
                                            string NDP = Nodes[Edges[i].w()].get_cod();
                                            if(Edges[i].Camiones2[j][p].carga[k].get_next_edge() != -1)
                                                NDP = Nodes[Edges[Edges[i].Camiones2[j][p].carga[k].get_next_edge()].w()].get_cod();
                                            
                                            SalidaDetalle << Edges[i].Camiones2[j][p].carga[k].BC[l].getCajas() << ";" << NDP << ";";
                                            if(Edges[i].Camiones2[j][p].carga[k].BC[l].getCUAD() == 1)
                                                SalidaDetalle << "SI" << ";" << endl;
                                            else
                                                SalidaDetalle << "NO" << ";" << endl;
                                        }
                                     
                                    }   // end for l
                                }
                                
                            }   // end for k
                        }       // end if carga size
                    }       // end for p
                    
                }       // end if Camiones2[j]
                
            }   // end for j

        }       // end if Camiones2
        
        if(Edges[i].CamionesS.size()>0)
        {
            for(unsigned int j=0; j<Edges[i].CamionesS.size(); j++)
            {
                if(Edges[i].CamionesS[j].size() > 0)
                {
                    for(unsigned int p=0; p<Edges[i].CamionesS[j].size(); p++)
                    {
                        if(Edges[i].CamionesS[j][p].carga.size() > 0)
                        {
                            for(unsigned int k=0; k<Edges[i].CamionesS[j][p].carga.size(); k++)
                            {
                                if(Edges[i].CamionesS[j][p].carga[k].BC.size() > 0)
                                {
                                    for(unsigned int l=0; l<Edges[i].CamionesS[j][p].carga[k].BC.size(); l++)
                                    {
                                        if(Edges[i].CamionesS[j][p].carga[k].BC[l].getCajas() > 0)
                                        {
                                            SalidaDetalle << Edges[i].CamionesS[j][p].get_idc() << ";" << Edges[i].CamionesS[j][p].ClasifCamion << ";";
                                            SalidaDetalle << Edges[i].CamionesS[j][p].carga[k].getid_pallet() << ";" << Edges[i].CamionesS[j][p].carga[k].BC[l].getProduct(Prod) << ";";
                                            SalidaDetalle << Nodes[Edges[i].v()].get_cod() << ";" << Nodes[Edges[i].w()].get_cod() << ";";
                                            if((Edges[i].CamionesS[j][p].carga[k].BC[l].getSuper())&&(Nodes[Edges[i].w()].get_type() == 2))
                                                SalidaDetalle << "S;";
                                            else
                                                SalidaDetalle << ";";
                                            
                                            string NDP = Nodes[Edges[i].w()].get_cod();
                                            if(Edges[i].CamionesS[j][p].carga[k].get_next_edge() != -1)
                                                NDP = Nodes[Edges[Edges[i].CamionesS[j][p].carga[k].get_next_edge()].w()].get_cod();
                                            
                                            SalidaDetalle << Edges[i].CamionesS[j][p].carga[k].BC[l].getCajas() << ";" << NDP << ";";
                                            if(Edges[i].CamionesS[j][p].carga[k].BC[l].getCUAD() == 1)
                                                SalidaDetalle << "SI" << ";" << endl;
                                            else
                                                SalidaDetalle << "NO" << ";" << endl;
                                            
                                        }
                                     
                                    }   // end for l
                                }
                                
                            }   // end for k
                        }       // end if carga size
                    }       // end for p
                    
                }       // end if CamionesS[j]
                
            }   // end for j

        }       // end if CamionesS
        
    }   // end for i
    
}       // end salida_detalle

bool check_vector(vector<int>& pp)
{
    for(unsigned int k=0; k<pp.size(); k++)
    {
        if(pp[k] >= 1)
            return(true);
    }
    return(false);
}

string PrintMatriz(vector<vector<int>>& mat)
{
    stringstream s;
    for(unsigned int i=0; i<mat.size(); i++)
    {
        for(unsigned int j=0; j<mat[i].size(); j++)
        {
            s << mat[i][j] << ";";
        }
        s << endl;
    }
    return s.str();
}

//función que busca demanda
double Demanda(vector<Node>& Nodes, string CodeND, string CodProd, bool super)
{
    for(unsigned int i=0; i<Nodes.size(); i++)
    {
        for(unsigned int j=0; j<Nodes[i].demanda.size(); j++)
        {
            if((Nodes[i].demanda[j].Codigo == CodProd)&&(Nodes[i].get_cod() == CodeND)&&(Nodes[i].demanda[j].Supermercado==super))
                return(Nodes[i].demanda[j].amount);
        }
    }
    return(0);
}

struct trioCond
{
    string Nodo; string CodProd; string Cond;
    trioCond (string p1, string p2, string p3): Nodo(p1), CodProd(p2), Cond(p3) {}
};

void CheckCuad(vector<trioCond>& CuadOpcion, ifstream& inputa)
{
    vector<string> row;
    string line, topic;
    
    while (!inputa.eof())
    {
        row.clear();
        getline(inputa, line, '\n');

        if (!line.empty())
        {
            istringstream s(line);
            while (getline(s, topic, ';'))
                row.push_back(topic);
            
            CuadOpcion.push_back(trioCond(row[0],row[1],row[2]));
        }
    }
}       // end lectura archivo condatos SET

string PrintCuadCond(vector<trioCond>& CuadOpcion, string CodeNodo, string CondeProducto)
{
    for(unsigned int i=0; i<CuadOpcion.size(); i++)
    {
        if((CuadOpcion[i].CodProd == CondeProducto)&&(CuadOpcion[i].Nodo == CodeNodo))
            return(CuadOpcion[i].Cond);
    }
    return("NO ESTA");
}

//función que genera como output detalle2, con cajas por producto desde su origen
void salida_detalle2(ofstream& SalidaDetalle2, Graph& G, vector<Edge>& Edges, vector <Node>& Nodes, vector<Producto>& Prod)
{
    set<string> Plantas = CreaSetPlantas(Nodes);
    set<string>::iterator it;
    SalidaDetalle2 << "TipoViaje;Material;CodeNdestino;Super;";
    for(it = Plantas.begin(); it != Plantas.end(); ++it)
        SalidaDetalle2 << *it << ";";
    SalidaDetalle2 << endl;
    SalidaDetalle2 << setiosflags(ios_base::fixed);
    SalidaDetalle2 << setprecision(0);
    
    for(unsigned int k=0; k<Prod.size(); k++)
    {
        for(unsigned int p=0; p<Nodes.size(); p++)
        {
            bool TV;
            vector<vector<int>> Cajas = G.IdentificaOrigen(Prod[k].get_code(), Nodes[p].get_cod(), Plantas, Edges, Nodes, Prod, &TV);
            string tipoV;
            if(TV)
                tipoV = "primario";
            else
                tipoV = "interplanta";
            
            if(check_vector(Cajas[0]))  //no es supermercado
            {
                SalidaDetalle2 << tipoV << ";" << Prod[k].get_code() << ";" << Nodes[p].get_cod() << ";;";
                for(unsigned i=0; i<Cajas[0].size(); i++)
                {
                    if(Cajas[0][i] >= 1)
                        SalidaDetalle2 << Cajas[0][i] << ";";
                    else
                        SalidaDetalle2 << ";";
                }
                SalidaDetalle2 << endl;
            }   // end if no S
            if(check_vector(Cajas[1]))  //si es supermercado
            {
                SalidaDetalle2 << tipoV << ";" << Prod[k].get_code() << ";" << Nodes[p].get_cod() << ";S;";
                for(unsigned i=0; i<Cajas[1].size(); i++)
                {
                    if(Cajas[1][i] >= 1)
                        SalidaDetalle2 << Cajas[1][i] << ";";
                    else
                        SalidaDetalle2 << ";";
                }
                SalidaDetalle2 << endl;
            }   //end if si S
            
        }   // end for recorriendo nodos
    }       // end for recorriendo productos
    
}   // end fn


// SalidaDetalle3: filas desagregadas por camion, con las mismas columnas y
// reglas de origen que SalidaDetalle2. IdCamion va inmediatamente tras ultima planta.
void salida_detalle3(ofstream& SalidaDetalle3, Graph& G, vector<Edge>& Edges,
                     vector<Node>& Nodes, vector<Producto>& Prod)
{
    set<string> Plantas = CreaSetPlantas(Nodes);
    SalidaDetalle3 << "IdCamion;TipoViaje;Material;CodeNdestino;Super;";
    for (set<string>::iterator it = Plantas.begin(); it != Plantas.end(); ++it) {
        if (it != Plantas.begin()) SalidaDetalle3 << ";";
        SalidaDetalle3 << *it;
    }
    SalidaDetalle3 << "\n";
    SalidaDetalle3 << setiosflags(ios_base::fixed) << setprecision(0);

    for (size_t k = 0; k < Prod.size(); ++k) {
        for (size_t p = 0; p < Nodes.size(); ++p) {
            bool primario = false;
            map<int, vector<vector<int>>> porCamion = G.IdentificaOrigenPorCamion(
                Prod[k].get_code(), Nodes[p].get_cod(), Plantas, Edges, Nodes, Prod, &primario);

            // Reconciliacion obligatoria contra SalidaDetalle2 (no modifica su salida).
            bool tvReferencia = false;
            vector<vector<int>> referencia = G.IdentificaOrigen(
                Prod[k].get_code(), Nodes[p].get_cod(), Plantas, Edges, Nodes, Prod, &tvReferencia);
            vector<vector<int>> acumulado(2, vector<int>(Plantas.size(), 0));
            for (map<int, vector<vector<int>>>::const_iterator it = porCamion.begin();
                 it != porCamion.end(); ++it) {
                const vector<vector<int>>& cajas = it->second;
                for (size_t clase = 0; clase < 2; ++clase)
                    for (size_t col = 0; col < Plantas.size(); ++col)
                        acumulado[clase][col] += cajas[clase][col];
            }
            if (acumulado != referencia)
                throw runtime_error("SalidaDetalle3 ERROR: diferencia al agregar camiones, producto="
                    + Prod[k].get_code() + " destino=" + Nodes[p].get_cod());
            for (int clase = 0; clase < 2; ++clase) {
                for (map<int, vector<vector<int>>>::const_iterator it = porCamion.begin();
                     it != porCamion.end(); ++it) {
                    if (!std::any_of(it->second[clase].begin(), it->second[clase].end(),
                                     [](int cajas) { return cajas >= 1; })) continue;
                    SalidaDetalle3 << it->first << ";"
                                  << (primario ? "primario" : "interplanta") << ";"
                                  << Prod[k].get_code() << ";" << Nodes[p].get_cod()
                                  << ";" << (clase ? "S" : "") << ";";
                    for (size_t col = 0; col < Plantas.size(); ++col) {
                        if (col != 0) SalidaDetalle3 << ";";
                        if (it->second[clase][col] >= 1)
                            SalidaDetalle3 << it->second[clase][col];
                    }
                    SalidaDetalle3 << "\n";
                }
            }
        }
    }
}

// FUNCIÓN PARA VALIDAR INDICADORES (COMPARA COMPUTO AGREGADO CON COMPUTO A PARTIR DE LA ASIGNACION DE LA HEURÍSTICA

void check_indicadores(ofstream& SalidaCheck, Graph& G, vector<Edge>& Edges, vector <Node>& Nodes, vector<Producto>& Prod)
{
    SalidaCheck << "Porcentaje de utilización de transporte en kilos: CHECK" << endl;
    SalidaCheck << endl;
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if (Edges[k].fleet_size() > 0)
        {
            SalidaCheck << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << Edges[k].sumUsoX_camiones(Prod,"-1",1) << ";" << Edges[k].sumUsoX(Edges[k].x,Prod) + Edges[k].sumUsoX(Edges[k].x2,Prod) + Edges[k].sumUsoX(Edges[k].xr,Prod) + Edges[k].sumUsoX(Edges[k].xs,Prod) << ";" << Edges[k].sumYKilos_camiones(1) << ";" << Edges[k].sumYKilos(Edges[k].y) + Edges[k].sumYKilos(Edges[k].y2) + Edges[k].sumYKilos(Edges[k].ys) << ";" << endl;
        }
    }       // end for
    SalidaCheck << endl;
    SalidaCheck << "Porcentaje de utilización de transporte en Pallets: CHECK" << endl;
    SalidaCheck << endl;
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if (Edges[k].fleet_size() > 0)
        {
            SalidaCheck << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << Edges[k].sumUsoP_camiones(Prod,"-1",1) << ";" << Edges[k].sumUsoP(Edges[k].x,Prod) + Edges[k].sumUsoP(Edges[k].x2,Prod) + Edges[k].sumUsoP(Edges[k].xr,Prod) + Edges[k].sumUsoP(Edges[k].xs,Prod) << ";" << Edges[k].sumYPallets_camiones(1) << ";" << Edges[k].sumYPallets(Edges[k].y) + Edges[k].sumYPallets(Edges[k].y2) + Edges[k].sumYPallets(Edges[k].ys) << ";" << endl;
        }
    }       // end for
    SalidaCheck << endl;
    
    SalidaCheck << "Porcentaje de utilización de transporte en kilos Consolidacion: CHECK" << endl;
    SalidaCheck << endl;
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if ((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 1) && (Nodes[Edges[k].w()].get_type() == 1))
        {
            SalidaCheck << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << Edges[k].sumUsoX_camiones(Prod,"-1",2) << ";" <<  Edges[k].sumUsoX(Edges[k].xr,Prod) << ";" << Edges[k].sumYKilos_camiones(2) << ";" << Edges[k].sumYKilos(Edges[k].y) << ";" << endl;
        }
    }       // end for
    SalidaCheck << endl;
    SalidaCheck << "Porcentaje de utilización de transporte en Pallets Consolidación: CHECK" << endl;
    SalidaCheck << endl;
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if ((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 1) && (Nodes[Edges[k].w()].get_type() == 1))
        {
            SalidaCheck << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << Edges[k].sumUsoP_camiones(Prod,"-1",2) << ";" << Edges[k].sumUsoP(Edges[k].xr,Prod) << ";" << Edges[k].sumYPallets_camiones(2) << ";" << Edges[k].sumYPallets(Edges[k].y) << ";" << endl;
        }
    }       // end for
    SalidaCheck << endl;
    
    SalidaCheck << "Porcentaje de utilización de transporte en kilos i-j-k: CHECK" << endl;
    SalidaCheck << endl;
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if (Edges[k].fleet_size() > 0)
       // if ((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 1) && (Nodes[Edges[k].w()].get_type() == 1))
        {
            SalidaCheck << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << Edges[k].sumUsoX_camiones(Prod,"-1",3) << ";" <<  Edges[k].sumUsoX(Edges[k].x2,Prod) + Edges[k].sumUsoX(Edges[k].xs,Prod) << ";" << Edges[k].sumYKilos_camiones(3) << ";" << Edges[k].sumYKilos(Edges[k].y2) + Edges[k].sumYKilos(Edges[k].ys) << ";" << endl;
        }
    }       // end for
    SalidaCheck << endl;
    SalidaCheck << "Porcentaje de utilización de transporte en Pallets i-j-k: CHECK" << endl;
    SalidaCheck << endl;
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if (Edges[k].fleet_size() > 0)
//        if ((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 1) && (Nodes[Edges[k].w()].get_type() == 1))
        {
            SalidaCheck << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << Edges[k].sumUsoP_camiones(Prod,"-1",3) << ";" << Edges[k].sumUsoP(Edges[k].x2,Prod) + Edges[k].sumUsoP(Edges[k].xs,Prod) << ";" << Edges[k].sumYPallets_camiones(3) << ";" << Edges[k].sumYPallets(Edges[k].y2) + Edges[k].sumYPallets(Edges[k].ys) << ";" << endl;
        }
    }       // end for
    SalidaCheck << endl;
    
}           // end check_indicadores

// FUNCIÓN QUE CALCULA LOS DISTINTOS INDICADORES A PARTIR DE LA CARGA DE LOS CAMIONES

void compute_indicadores(ofstream& SalidaModelo1, ofstream& SalidaModelo2, ofstream& SalidaModelo3, ofstream& SalidaModelo4, ofstream& SalidaModelo5, ofstream& SalidaModelo6, ofstream& SalidaModelo7, ofstream& SalidaModelo8, ofstream& SalidaModelo9, ofstream& SalidaModelo10, ofstream& SalidaModelo11, ofstream& SalidaModelo12, ofstream& SalidaModelo13, ofstream& SalidaModelo14, ofstream& SalidaModelo15, ofstream& SalidaModelo16, Graph& G, vector<Edge>& Edges, vector <Node>& Nodes, vector<Producto>& Prod)
{
    // computamos Costos distribUcion Total +++++++++++++++++++++++++++++++++++++++++
 
    SalidaModelo1 << "CodigoNodoOrigen;CodigoNodoDestino;Cvariable; " << endl;
    SalidaModelo1 << setiosflags(ios_base::fixed);
    
    double CVTotal1 = 0;        // se computa indicador global 1
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if ((Edges[k].fleet_size() > 0))
        {
            double CVariable = Edges[k].sumCosto(Prod,Nodes,1);
            CVTotal1 += CVariable;
            if((CVariable - floor(CVariable)) == 0)
                SalidaModelo1 << setprecision(0);
            else
                SalidaModelo1 << setprecision(NDEC);
            if(CVariable > 0)
                SalidaModelo1 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << CVariable << ";" << endl;
        }
    }       // end for
    
    // computamos Costos distribUcion interplanta +++++++++++++++++++++++++++++++++++++++++
    SalidaModelo2 << "CodigoNodoOrigen;CodigoNodoDestino;Cvariable; " << endl;
    SalidaModelo2 << setiosflags(ios_base::fixed);
    double CVTotal2 = 0;        // se computa indicador global 2
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if ((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 1) && (Nodes[Edges[k].w()].get_type() == 1))
        {
            double CVariable = Edges[k].sumCosto(Prod,Nodes,2);
            CVTotal2 += CVariable;
            if((CVariable - floor(CVariable)) == 0)
                SalidaModelo2 << setprecision(0);
            else
                SalidaModelo2 << setprecision(NDEC);
            if(CVariable > 0)
                SalidaModelo2 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << CVariable << ";" << endl;
        }
    }       // end for

    // computamos Costos distribUcion transporte primario +++++++++++++++++++++++++++++++++++++++++
    SalidaModelo3 << "CodigoNodoOrigen;CodigoNodoDestino;Cvariable; " << endl;
    SalidaModelo3 << setiosflags(ios_base::fixed);
    double CVTotal3 = 0;        // se computa indicador global 3
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if ((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 1) && (Nodes[Edges[k].w()].get_type() == 1))
        {
            double CVariable = Edges[k].sumCosto(Prod,Nodes,3);
            CVTotal3 += CVariable;
            if((CVariable - floor(CVariable)) == 0)
                SalidaModelo3 << setprecision(0);
            else
                SalidaModelo3 << setprecision(NDEC);
            if(CVariable > 0)
                SalidaModelo3 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << CVariable << ";" << endl;
        }
        if ((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 1) && (Nodes[Edges[k].w()].get_type() == 2))
        {
            double CVariable = Edges[k].sumCosto(Prod,Nodes,1);
            CVTotal3 += CVariable;
            double Dif = CVariable - floor(CVariable);
            if(Dif == 0)
                SalidaModelo3 << setprecision(0);
            else
                SalidaModelo3 << setprecision(NDEC);
            if(CVariable > 0)
                SalidaModelo3 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << CVariable << ";" << endl;
        }
        
        if ((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 2) && (Nodes[Edges[k].w()].get_type() == 2))
        {
            double CVariable = Edges[k].sumCosto(Prod,Nodes,1);
            CVTotal3 += CVariable;
            double Dif = CVariable - floor(CVariable);
            if(Dif == 0)
                SalidaModelo3 << setprecision(0);
            else
                SalidaModelo3 << setprecision(NDEC);
            if(CVariable > 0)
                SalidaModelo3 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << CVariable << ";" << endl;
        }
        
    }       // end for

    // computamos Porcentaje de utilización en kilos +++++++++++++++++++++++++++++++++++++++++++++++++++++
    SalidaModelo4 << "CodigoNodoOrigen;CodigoNodoDestino;UsoKilos;CapacidadKilos;UsoKilos/CapacidadKilos;" << endl;
    SalidaModelo4 << setiosflags(ios_base::fixed);
    
    double SumXT = 0;
    double SumYT = 0;
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if (Edges[k].fleet_size() > 0)
        {
            SumXT += Edges[k].sumUsoX_camiones(Prod,"-1",1);
            SalidaModelo4 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << setprecision(NDEC2) << Edges[k].sumUsoX_camiones(Prod,"-1",1) << ";" << setprecision(0) << Edges[k].sumYKilos_camiones(1) << ";";
            if (Edges[k].sumYKilos_camiones(1) > 0)
            {
                SumYT += Edges[k].sumYKilos_camiones(1);
                SalidaModelo4 << setprecision(NDEC) << (double)Edges[k].sumUsoX_camiones(Prod,"-1",1) / (double)Edges[k].sumYKilos_camiones(1) << ";";
            }
            else
                SalidaModelo4 << "--;";
            SalidaModelo4 << endl;
        }
    }       // end for
    
    double IndicadorGlobal4 = (double) SumXT / (double) SumYT ;

    // computamos Porcentaje de utilización en kilos interplanta +++++++++++++++++++++++++++++++++++++++++++++++++++++
    SalidaModelo5 << "CodigoNodoOrigen;CodigoNodoDestino;UsoKilos;CapacidadKilos;UsoKilos/CapacidadKilos;" << endl;
    SalidaModelo5 << setiosflags(ios_base::fixed);
    
    double SumXI = 0;
    double SumYI = 0;
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 1) && (Nodes[Edges[k].w()].get_type() == 1))
        {
            SumXI += Edges[k].sumUsoX_camiones(Prod,"-1",2);
            SalidaModelo5 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << setprecision(NDEC2) << Edges[k].sumUsoX_camiones(Prod,"-1",2) << ";" << setprecision(0) << Edges[k].sumYKilos_camiones(2) << ";";
            if (Edges[k].sumYKilos_camiones(2) > 0)
            {
                SumYI += Edges[k].sumYKilos_camiones(2);
                SalidaModelo5 << setprecision(NDEC) << (double)Edges[k].sumUsoX_camiones(Prod,"-1",2) / (double)Edges[k].sumYKilos_camiones(2) << ";";
            }
            else
                SalidaModelo5 << "--;";
            SalidaModelo5 << endl;
        }
    }       // end for
 
    double IndicadorGlobal5 = (double) SumXI / (double) SumYI ;
    
    // computamos Porcentaje de utilización en kilos primario +++++++++++++++++++++++++++++++++++++++++++++++++++++
    SalidaModelo6 << "CodigoNodoOrigen;CodigoNodoDestino;UsoKilos;CapacidadKilos;UsoKilos/CapacidadKilos;" << endl;
    SalidaModelo6 << setiosflags(ios_base::fixed);
    
    double SumXp = 0;
    double SumYp = 0;
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 1) && (Nodes[Edges[k].w()].get_type() == 1))
        {
            SumXp += Edges[k].sumUsoX_camiones(Prod,"-1",3);
            SalidaModelo6 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << setprecision(NDEC2) << Edges[k].sumUsoX_camiones(Prod,"-1",3) << ";" << setprecision(0) << Edges[k].sumYKilos_camiones(3) << ";";
            if (Edges[k].sumYKilos_camiones(3) > 0)
            {
                SumYp += Edges[k].sumYKilos_camiones(3);
                SalidaModelo6 << setprecision(NDEC) << (double)Edges[k].sumUsoX_camiones(Prod,"-1",3) / (double)Edges[k].sumYKilos_camiones(3) << ";";
            }
            else
                SalidaModelo6 << "--;";
            SalidaModelo6 << endl;
        }
        if((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 1) && (Nodes[Edges[k].w()].get_type() == 2))
        {
            SumXp += Edges[k].sumUsoX_camiones(Prod,"-1",1);
            SalidaModelo6 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << setprecision(NDEC2) << Edges[k].sumUsoX_camiones(Prod,"-1",1) << ";" << setprecision(0) << Edges[k].sumYKilos_camiones(1) << ";";
            if (Edges[k].sumYKilos_camiones(1) > 0)
            {
                SumYp += Edges[k].sumYKilos_camiones(1);
                SalidaModelo6 << setprecision(NDEC) << (double)Edges[k].sumUsoX_camiones(Prod,"-1",1) / (double)Edges[k].sumYKilos_camiones(1) << ";";
            }
            else
                SalidaModelo6 << "--;";
            SalidaModelo6 << endl;
        }
        if((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 2) && (Nodes[Edges[k].w()].get_type() == 2))
        {
            SumXp += Edges[k].sumUsoX_camiones(Prod,"-1",1);
            SalidaModelo6 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << setprecision(NDEC2) << Edges[k].sumUsoX_camiones(Prod,"-1",1) << ";" << setprecision(0) << Edges[k].sumYKilos_camiones(1) << ";";
            if (Edges[k].sumYKilos_camiones(1) > 0)
            {
                SumYp += Edges[k].sumYKilos_camiones(1);
                SalidaModelo6 << setprecision(NDEC) << (double)Edges[k].sumUsoX_camiones(Prod,"-1",1) / (double)Edges[k].sumYKilos_camiones(1) << ";";
            }
            else
                SalidaModelo6 << "--;";
            SalidaModelo6 << endl;
        }
        
    }       // end for

    double IndicadorGlobal6 = (double) SumXp / (double) SumYp ;
    
    // computamos Porcentaje de utilización en pallets +++++++++++++++++++++++++++++++++++++++++++++++++++++
    SalidaModelo7 << "CodigoNodoOrigen;CodigoNodoDestino;UsoPallets;CapacidadPallets;UsoPallets/CapacidadPallets;" << endl;
    SalidaModelo7 << setiosflags(ios_base::fixed);

    double SumPT = 0;
    double SumYPT = 0;
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if (Edges[k].fleet_size() > 0)
        {
            SumPT += Edges[k].sumUsoP_camiones(Prod,"-1",1);
            if(Edges[k].sumUsoP_camiones(Prod,"-1",1) - floor(Edges[k].sumUsoP_camiones(Prod,"-1",1) > 0))
                SalidaModelo7 << setprecision(NDEC2);
            else
                SalidaModelo7 << setprecision(0);
            SalidaModelo7 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << Edges[k].sumUsoP_camiones(Prod,"-1",1) << ";" << setprecision(0) << Edges[k].sumYPallets_camiones(1) << ";";
            if (Edges[k].sumYPallets_camiones(1)  > 0)
            {
                SumYPT += Edges[k].sumYPallets_camiones(1);
                SalidaModelo7 << setprecision(NDEC) << (double)Edges[k].sumUsoP_camiones(Prod,"-1",1) / (double)Edges[k].sumYPallets_camiones(1) << ";";
            }
            else
                SalidaModelo7 << "--;";
            SalidaModelo7 << endl;
        }
    }       // end for

    double IndicadorGlobal7 = (double) SumPT / (double) SumYPT ;
    
    // computamos Porcentaje de utilización en pallets interplanta +++++++++++++++++++++++++++++++++++++++++++++++++++++
    SalidaModelo8 << "CodigoNodoOrigen;CodigoNodoDestino;UsoPallets;CapacidadPallets;UsoPallets/CapacidadPallets;" << endl;
    SalidaModelo8 << setiosflags(ios_base::fixed);

    double SumPI = 0;
    double SumYPI = 0;
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 1) && (Nodes[Edges[k].w()].get_type() == 1))
        {
            SumPI += Edges[k].sumUsoP_camiones(Prod,"-1",2);
            if(Edges[k].sumUsoP_camiones(Prod,"-1",2) - floor(Edges[k].sumUsoP_camiones(Prod,"-1",2)))
                SalidaModelo8 << setprecision(NDEC2);
             else
                 SalidaModelo8 << setprecision(0);
            SalidaModelo8 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << Edges[k].sumUsoP_camiones(Prod,"-1",2) << ";" << setprecision(0) << Edges[k].sumYPallets_camiones(2) << ";";
            if (Edges[k].sumYPallets_camiones(2)  > 0)
            {
                SumYPI += Edges[k].sumYPallets_camiones(2);
                SalidaModelo8 << setprecision(NDEC) << (double)Edges[k].sumUsoP_camiones(Prod,"-1",2) / (double)Edges[k].sumYPallets_camiones(2) << ";";
            }
            else
                SalidaModelo8 << "--;";
            SalidaModelo8 << endl;
        }
    }       // end for
    
    double IndicadorGlobal8 = (double) SumPI / (double) SumYPI ;
    
    // computamos Porcentaje de utilización en pallets primario +++++++++++++++++++++++++++++++++++++++++++++++++++++
    SalidaModelo9 << "CodigoNodoOrigen;CodigoNodoDestino;UsoPallets;CapacidadPallets;UsoPallets/CapacidadPallets;" << endl;
    SalidaModelo9 << setiosflags(ios_base::fixed);

    double SumPp = 0;
    double SumYPp = 0;
    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 1) && (Nodes[Edges[k].w()].get_type() == 1))
        {
            SumPp += Edges[k].sumUsoP_camiones(Prod,"-1",3);
            if(Edges[k].sumUsoP_camiones(Prod,"-1",3) - floor(Edges[k].sumUsoP_camiones(Prod,"-1",3)))
                SalidaModelo9 << setprecision(NDEC2);
             else
                 SalidaModelo9 << setprecision(0);
            SalidaModelo9 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << Edges[k].sumUsoP_camiones(Prod,"-1",3) << ";" << setprecision(0) << Edges[k].sumYPallets_camiones(3) << ";";
            if (Edges[k].sumYPallets_camiones(3)  > 0)
            {
                SumYPp += Edges[k].sumYPallets_camiones(3);
                SalidaModelo9 << setprecision(NDEC) << (double)Edges[k].sumUsoP_camiones(Prod,"-1",3) / (double)Edges[k].sumYPallets_camiones(3) << ";";
            }
            else
                SalidaModelo9 << "--;";
            SalidaModelo9 << endl;
        }
        if((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 1) && (Nodes[Edges[k].w()].get_type() == 2))
        {
            SumPp += Edges[k].sumUsoP_camiones(Prod,"-1",1);
            if(Edges[k].sumUsoP_camiones(Prod,"-1",1) - floor(Edges[k].sumUsoP_camiones(Prod,"-1",1)))
                SalidaModelo9 << setprecision(NDEC2);
             else
                 SalidaModelo9 << setprecision(0);
            SalidaModelo9 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << Edges[k].sumUsoP_camiones(Prod,"-1",1) << ";" << setprecision(0) << Edges[k].sumYPallets_camiones(1) << ";";
            if (Edges[k].sumYPallets_camiones(1)  > 0)
            {
                SumYPp += Edges[k].sumYPallets_camiones(1);
                SalidaModelo9 << setprecision(NDEC) << (double)Edges[k].sumUsoP_camiones(Prod,"-1",1) / (double)Edges[k].sumYPallets_camiones(1) << ";";
            }
            else
                SalidaModelo9 << "--;";
            SalidaModelo9 << endl;
        }
        if((Edges[k].fleet_size() > 0) && (Nodes[Edges[k].v()].get_type() == 2) && (Nodes[Edges[k].w()].get_type() == 2))
        {
            SumPp += Edges[k].sumUsoP_camiones(Prod,"-1",1);
            if(Edges[k].sumUsoP_camiones(Prod,"-1",1) - floor(Edges[k].sumUsoP_camiones(Prod,"-1",1)))
                SalidaModelo9 << setprecision(NDEC2);
             else
                 SalidaModelo9 << setprecision(0);
            SalidaModelo9 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << Edges[k].sumUsoP_camiones(Prod,"-1",1) << ";" << setprecision(0) << Edges[k].sumYPallets_camiones(1) << ";";
            if (Edges[k].sumYPallets_camiones(1)  > 0)
            {
                SumYPp += Edges[k].sumYPallets_camiones(1);
                SalidaModelo9 << setprecision(NDEC) << (double)Edges[k].sumUsoP_camiones(Prod,"-1",1) / (double)Edges[k].sumYPallets_camiones(1) << ";";
            }
            else
                SalidaModelo9 << "--;";
            SalidaModelo9 << endl;
        }
    }       // end for
    
    double IndicadorGlobal9 = (double) SumPp / (double) SumYPp ;

 // computamos Nivel de servicio +++++++++++++++++++++++++++++++++++++++++++++++++++++
    SalidaModelo10 << "CodigoNodo;;IDProducto;INCajas;DemandaCajas;INCajas/DemandaCajas;" << endl;
    SalidaModelo10 << setiosflags(ios_base::fixed);
    SalidaModelo11 << "CodigoNodo;INCajas;DemandaCajas;INCajas/DemandaCajas;" << endl;
    SalidaModelo11 << setiosflags(ios_base::fixed);
    
    double INF_ACUM_TOT = 0;
    double DEM_ACUM_TOT = 0;
    
    for (unsigned int k = 0; k < Nodes.size(); k++)
    {
        if (Nodes[k].get_type() == 2)    //se trata de sucursal
        {
            SalidaModelo10 << setprecision(0);
            double cumpl = 0;
            int count = 0;
            double INF_ACUM = 0;
            double DEM_ACUM = 0;
            if (Nodes[k].demanda.size() > 0)
            {
                for (unsigned int l = 0; l<Nodes[k].demanda.size(); l++)
                {
                    double OUTF, INF;
                    
                    bool existeSuper = Nodes[k].demanda[l].Supermercado;
                    string Ncodigo = Nodes[k].get_cod();
                    if(existeSuper)
                        Ncodigo += ";CCS";
                    else
                        Ncodigo += ";";
                    SalidaModelo10 << Ncodigo << ";" << Nodes[k].demanda[l].Codigo << ";";
                    G.InOutXFiltrado(k, Nodes[k].demanda[l].Codigo, Edges, Nodes, Prod, 1, &OUTF, &INF,  existeSuper);
                    SalidaModelo10 << INF << ";" << Nodes[k].demanda[l].amount << ";";
                    if(Nodes[k].demanda[l].amount > 0)
                        SalidaModelo10 << setprecision(NDEC) << (double)INF / (double)Nodes[k].demanda[l].amount << ";" << endl;
                    else
                        SalidaModelo10 << "--;" << endl;

                    if (Nodes[k].demanda[l].amount > 0)
                    {
                        cumpl += (double)INF / (double)Nodes[k].demanda[l].amount;
                        INF_ACUM += INF;
                        DEM_ACUM += Nodes[k].demanda[l].amount;
                        count++;
                    }
                }       // end for
            }           // end if

            //para computar un gran indicador global
            INF_ACUM_TOT += INF_ACUM;
            DEM_ACUM_TOT += DEM_ACUM;
            
            
            SalidaModelo11 << setprecision(0) << Nodes[k].get_cod() << ";" << INF_ACUM << ";" << DEM_ACUM << ";";
            if(DEM_ACUM > 0)
                SalidaModelo11 << setprecision(NDEC) << (double) INF_ACUM / (double) DEM_ACUM << ";" << endl;
            else
                SalidaModelo11 << "--;" << endl;
            
        }
    }       // end for
    
    double IndicadorGlobal10 = (double) INF_ACUM_TOT / (double) DEM_ACUM_TOT;
    
    // computamos Ratio $/kg ++++++++++++++++++++++++++++++++++++++++++++++++

    SalidaModelo12 << "CodigoOrigen;CodigoDestino;CVar;Tkilos;CVar/Tkilos;" << endl;
    SalidaModelo12 << setiosflags(ios_base::fixed);

    double CVcum = 0;
    double Tkilos = 0;

    for (unsigned int k = 0; k < Edges.size(); k++)
    {
        if (Edges[k].fleet_size() > 0)
        {
            double CVar = Edges[k].sumCosto(Prod, Nodes, 1);
            CVcum += CVar;
            double TK = Edges[k].sumUsoX_camiones(Prod,"-1",1);
            Tkilos += TK;
            
            if(TK > 0)
                SalidaModelo12 << Nodes[Edges[k].v()].get_cod() << ";" << Nodes[Edges[k].w()].get_cod() << ";" << setprecision(0) << CVar << ";" << setprecision(NDEC) << TK << ";" << setprecision(NDEC) << (double)(CVar) / (double)(TK) << ";" << endl;
            
        }
    }       // end for

    //computando indicador global (11)
    double IndGlobalRatioCK11 = (double)(CVcum) / (double)(Tkilos);
    
    
    // computamos Visita Nodos Pickup +++++++++++++++++++++++++++++++++++++++++++++++++++++
    SalidaModelo13 << "IDcamion;Clasificación;Ruta;Planta1;PLanta2;#PtosCarga;" << endl;
    SalidaModelo13 << setiosflags(ios_base::fixed);
    SalidaModelo13 << setprecision(0);
    
    int NRutas = 0;
    int NParadas = 0;
    
    for(unsigned int i=0; i<Edges.size(); i++)
    {
        if((Nodes[Edges[i].v()].get_type() == 1) && (Nodes[Edges[i].w()].get_type() == 1))
        {
            if(Edges[i].CamionesD.size()>0)
            {
                string ruta = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                for(unsigned int j=0; j<Edges[i].CamionesD.size(); j++)
                {
                    SalidaModelo13 << Edges[i].CamionesD[j].get_idc() << ";" << Edges[i].CamionesD[j].ClasifCamion << ";" << ruta << ";" << Nodes[Edges[i].v()].get_cod() << ";;" << 1 << ";" << endl;
                    NRutas++;
                    NParadas++;
                            
                }           // end for j
            }       // end if CamionesD
            
            // caso de Camiones2 (planta a planta) ++++++++++++++++++++++++++++++++++
            if(Edges[i].Camiones2.size() > 0)
            {
                string ruta = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                for(unsigned int j=0; j<Edges[i].Camiones2.size(); j++)
                {
                    if(Edges[i].Camiones2[j].size()>0)
                    {
                        for(unsigned int l=0; l<Edges[i].Camiones2[j].size(); l++)
                        {
                            NRutas++;
                            int next_link_id = Edges[i].Camiones2[j][l].get_nxt();
                            string ruta_final = ruta + "-" + Nodes[Edges[next_link_id].w()].get_cod();
                            bool doble_carga = Camion2(Edges[i].Camiones2[j][l],Edges);
                            if(!doble_carga)
                            {
                                SalidaModelo13 << Edges[i].Camiones2[j][l].get_idc() << ";" << Edges[i].Camiones2[j][l].ClasifCamion << ";" << ruta_final << ";" << Nodes[Edges[i].v()].get_cod() << ";;" << 1 << ";" << endl;
                                NParadas++;
                            }
                            else
                            {
                                SalidaModelo13 << Edges[i].Camiones2[j][l].get_idc() << ";" << Edges[i].Camiones2[j][l].ClasifCamion << ";" << ruta_final << ";" << Nodes[Edges[i].v()].get_cod() << ";" << Nodes[Edges[i].w()].get_cod() << ";" << 2 << ";" << endl;
                                NParadas = NParadas + 2;
                            }
                        }       // end for l
                    }
                }           // end for j
            
            }   // end if para Camiones2 en arco Planta a planta
            
        }   // end if planta-planta

    }             // end for i recorriendo todos los arcos
    
    for(unsigned int i=0; i<Edges.size(); i++)
    {
        if((Nodes[Edges[i].v()].get_type() == 1) && (Nodes[Edges[i].w()].get_type() == 2))
        {
            if(Edges[i].CamionesD.size()>0)
            {
                string ruta = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                for(unsigned int j=0; j<Edges[i].CamionesD.size(); j++)
                {
                    NRutas++;
                    NParadas++;
                    SalidaModelo13 << Edges[i].CamionesD[j].get_idc() << ";" << Edges[i].CamionesD[j].ClasifCamion << ";" << ruta << ";" << Nodes[Edges[i].v()].get_cod() << ";;" << 1 << ";" << endl;
                            
                }           // end for j
            }       // end if CamionesD
            
            // caso de CamionesS (planta a sucursal) ++++++++++++++++++++++++++++++++++
            if(Edges[i].CamionesS.size() > 0)
            {
                string ruta = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                for(unsigned int j=0; j<Edges[i].CamionesS.size(); j++)
                {
                    if(Edges[i].CamionesS[j].size()>0)
                    {
                        for(unsigned int l=0; l<Edges[i].CamionesS[j].size(); l++)
                        {
                            NRutas++;
                            int next_link_id = Edges[i].CamionesS[j][l].get_nxt();
                            string ruta_final = ruta + "-" + Nodes[Edges[next_link_id].w()].get_cod();
                            
                            SalidaModelo13 << Edges[i].CamionesS[j][l].get_idc() << ";" << Edges[i].CamionesS[j][l].ClasifCamion << ";" << ruta_final << ";" << Nodes[Edges[i].v()].get_cod() << ";;" << 1 << ";" << endl;
                                NParadas++;
                      
                        }       // end for l
                    }
                }           // end for j
            
            }   // end if para CamionesS en arco
            
        }
    }

    double IndicadorGlobal12 = (double)(NParadas) / (double)(NRutas);

    // computa Carga Nodos pickup ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    SalidaModelo14 << "CodigoPlanta;OUTKilos;INKilos;" << endl;
    SalidaModelo14 << setiosflags(ios_base::fixed);
    
    double IN_ACUM = 0;
    double OUT_ACUM = 0;
    
    for (unsigned int k = 0; k < Nodes.size(); k++)
    {
        if (Nodes[k].get_type() == 1)    //se trata de una planta
        {
            double INF, OUTF;
            G.InOutXTotalKilos(k, Edges, Nodes, Prod, 1 ,&OUTF, &INF);
            IN_ACUM += INF;
            OUT_ACUM += OUTF;
            
            if((OUTF-floor(OUTF)) > 0)
                SalidaModelo14 << setprecision(NDEC);
            else
                SalidaModelo14 << setprecision(0);
            SalidaModelo14 << Nodes[k].get_cod() << ";" << OUTF << ";";
            if((INF-floor(INF)) > 0)
                SalidaModelo14 << setprecision(NDEC);
            else
                SalidaModelo14 << setprecision(0);
            SalidaModelo14 << INF << ";" << endl;
        }   // end if
    }       // end for
    
    double IndicadorGlobal13_1 = OUT_ACUM;
    double IndicadorGlobal13_2 = IN_ACUM;

    // computa Camiones por planta ++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    SalidaModelo15 << "CodigoPLanta;OUTCamiones;INCamiones;" << endl;
    SalidaModelo15 << setiosflags(ios_base::fixed);
    SalidaModelo15 << setprecision(0);
    
    double IN_CAM = 0;
    double OUT_CAM = 0;
    for (unsigned int k = 0; k < Nodes.size(); k++)
    {
        if (Nodes[k].get_type() == 1)    //se trata de una planta
        {
            double INF, OUTF;
            G.InOut(k, "y", Edges, Nodes, Prod, 1 ,&OUTF, &INF);     //poner false en super da lo mismo acá
            IN_CAM += INF;
            OUT_CAM += OUTF;
            SalidaModelo15 << Nodes[k].get_cod() << ";" << OUTF << ";" << INF << ";" << endl;
        }   // end if
    }       // end for

    double IndicadorGlobal14_1 = OUT_CAM;
    double IndicadorGlobal14_2 = IN_CAM;
    
    // computa indicadore globales ++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    SalidaModelo16 << "Indicadores globales;;;;" << endl;
    SalidaModelo16 << ";;;;" << endl;
    SalidaModelo16 << setiosflags(ios_base::fixed);
    SalidaModelo16 << "Costos Distribución Total;" << setprecision(0) << CVTotal1 << ";;($);" << endl;
    SalidaModelo16 << "Costos Distribución Interplanta;" << CVTotal2 << ";;($);" << endl;
    SalidaModelo16 << "Costos Distribución Primario;" << CVTotal3 << ";;($);" << endl;
    SalidaModelo16 << "Porcentaje de utilización de transporte en kilos total;" << setprecision(NDEC) << IndicadorGlobal4 << ";;(%);" << endl;
    SalidaModelo16 << "Porcentaje de utilización de transporte en kilos Interplanta;" << IndicadorGlobal5 << ";;(%);" << endl;
    SalidaModelo16 << "Porcentaje de utilización de transporte en kilos primario;" << IndicadorGlobal6 << ";;(%);" << endl;
    SalidaModelo16 << "Porcentaje de utilización de transporte en pallets total;" << IndicadorGlobal7 << ";;(%);" << endl;
    SalidaModelo16 << "Porcentaje de utilización de transporte en pallets Interplanta;" << IndicadorGlobal8 << ";;(%);" << endl;
    SalidaModelo16 << "Porcentaje de utilización de transporte en pallets primario;" << IndicadorGlobal9 << ";;(%);" << endl;
    SalidaModelo16 << "Cumplimiento de la demanda;" << IndicadorGlobal10 << ";;(%);" << endl;
    SalidaModelo16 << "Ratio Costo/Kilo;" << IndGlobalRatioCK11 << ";;($/Kilo);" << endl;
    SalidaModelo16 << "VisitaNodosPlanta;" << IndicadorGlobal12 << ";;(Paradas/Ruta);" << endl;
    SalidaModelo16 << "CargaNodosPlanta(OUT-IN);" << setprecision(0) << IndicadorGlobal13_1 << ";" << IndicadorGlobal13_2 << ";(Kilos);" << endl;
    SalidaModelo16 << "CamionesNodosPlanta(OUT-IN);" << IndicadorGlobal14_1 << ";" << IndicadorGlobal14_2 << ";(Camiones);" << endl;

}   // end compute indicadores

bool LlevaDummy(Camion CAux)
{
    for(unsigned int i=0; i<CAux.carga.size(); i++)
    {
        if(CAux.carga[i].getid_pallet() == -100)
            return(true);
    }
    return(false);
}

void DetalleCargaCamiones(ofstream& SalidaDetalle, Graph& G, vector<Edge>& Edges, vector <Node>& Nodes, vector<Producto>& Prod, vector<Familia>& FA)
{
    // computamos Visita Nodos Pickup +++++++++++++++++++++++++++++++++++++++++++++++++++++
    SalidaDetalle << "IDcamion;Tipo;Clasificacion;Ruta;TTotal;P1C;P1F;P2C;P2F;#PtosCarga;Dummy;" << endl;
    SalidaDetalle << setiosflags(ios_base::fixed);
    SalidaDetalle << setprecision(0);
    
    for(unsigned int i=0; i<Edges.size(); i++)
    {
        if((Nodes[Edges[i].v()].get_type() == 1) && (Nodes[Edges[i].w()].get_type() == 1))
        {
            if(Edges[i].CamionesD.size()>0)
            {
                string ruta = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                for(unsigned int j=0; j<Edges[i].CamionesD.size(); j++)
                {
                    bool DUM = LlevaDummy(Edges[i].CamionesD[j]);
                    int nPF = Edges[i].CamionesD[j].nPallets() - Edges[i].CamionesD[j].nPalletsC(FA);
                    SalidaDetalle << Edges[i].CamionesD[j].get_idc() << ";" << Edges[i].CamionesD[j].get_stype() << ";" << Edges[i].CamionesD[j].ClasifCamion << ";" << ruta << ";" << Edges[i].CamionesD[j].TTotal << ";" << Edges[i].CamionesD[j].nPalletsC(FA) << ";" << nPF << ";;;" << 1 << ";" << DUM << ";" << endl;
                            
                }           // end for j
            }       // end if CamionesD
            
            // caso de Camiones2 (planta a planta) ++++++++++++++++++++++++++++++++++
            if(Edges[i].Camiones2.size() > 0)
            {
                string ruta = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                for(unsigned int j=0; j<Edges[i].Camiones2.size(); j++)
                {
                    if(Edges[i].Camiones2[j].size()>0)
                    {
                        for(unsigned int l=0; l<Edges[i].Camiones2[j].size(); l++)
                        {
                            bool DUM = LlevaDummy(Edges[i].Camiones2[j][l]);
                            int next_link_id = Edges[i].Camiones2[j][l].get_nxt();
                            string ruta_final = ruta + "-" + Nodes[Edges[next_link_id].w()].get_cod();
                            bool doble_carga = Camion2(Edges[i].Camiones2[j][l],Edges);
                            if(!doble_carga)
                            {
                                int nPF = Edges[i].Camiones2[j][l].nPallets() - Edges[i].Camiones2[j][l].nPalletsC(FA);
                                SalidaDetalle << Edges[i].Camiones2[j][l].get_idc() << ";" << Edges[i].Camiones2[j][l].get_stype() << ";" << Edges[i].Camiones2[j][l].ClasifCamion << ";" << ruta_final << ";" << Edges[i].Camiones2[j][l].TTotal << ";" << Edges[i].Camiones2[j][l].nPalletsC(FA) << ";" << nPF << ";" << Edges[i].Camiones2[j][l].nPalletsC(FA) << ";" << nPF << ";" << 1 << ";" << DUM << ";" << endl;
                            }
                            else
                            {
                                int ii,jj;
                                int second_id = Edges[i].Camiones2[j][l].get_nxt();
                                Edges[second_id].searchCamion(Edges[i].Camiones2[j][l].get_idc(), &ii, &jj);
                                int nPC = Edges[second_id].Camiones2[ii][jj].nPalletsC(FA);
                                int nPF = Edges[second_id].Camiones2[ii][jj].nPallets() - Edges[second_id].Camiones2[ii][jj].nPalletsC(FA);
                                
                                int nPF1 = Edges[i].Camiones2[j][l].nPallets() - Edges[i].Camiones2[j][l].nPalletsC(FA);
                                SalidaDetalle << Edges[i].Camiones2[j][l].get_idc() << ";" << Edges[i].Camiones2[j][l].get_stype() << ";" << Edges[i].Camiones2[j][l].ClasifCamion << ";" << ruta_final << ";" << Edges[i].Camiones2[j][l].TTotal << ";" << Edges[i].Camiones2[j][l].nPalletsC(FA) << ";" << nPF1 << ";" << nPC << ";" << nPF << ";" << 2 << ";" << DUM << ";" << endl;
                            }
                        }       // end for l
                    }
                }           // end for j
            
            }   // end if para Camiones2 en arco Planta a planta
            
        }   // end if planta-planta

    }             // end for i recorriendo todos los arcos
    
    for(unsigned int i=0; i<Edges.size(); i++)
    {
        if((Nodes[Edges[i].v()].get_type() == 1) && (Nodes[Edges[i].w()].get_type() == 2))
        {
            if(Edges[i].CamionesD.size()>0)
            {
                string ruta = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                for(unsigned int j=0; j<Edges[i].CamionesD.size(); j++)
                {
                    bool DUM = LlevaDummy(Edges[i].CamionesD[j]);
                    int nPF = Edges[i].CamionesD[j].nPallets() - Edges[i].CamionesD[j].nPalletsC(FA);
                    SalidaDetalle << Edges[i].CamionesD[j].get_idc() << ";" << Edges[i].CamionesD[j].get_stype() << ";" << Edges[i].CamionesD[j].ClasifCamion << ";" << ruta << ";" << Edges[i].CamionesD[j].TTotal << ";" <<  Edges[i].CamionesD[j].nPalletsC(FA) << ";" << nPF << ";;;" << 1 << ";" << DUM << ";" << endl;
                            
                }           // end for j
            }       // end if CamionesD
            
            // caso de CamionesS (planta a sucursal) ++++++++++++++++++++++++++++++++++
            if(Edges[i].CamionesS.size() > 0)
            {
                string ruta = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                for(unsigned int j=0; j<Edges[i].CamionesS.size(); j++)
                {
                    if(Edges[i].CamionesS[j].size()>0)
                    {
                        for(unsigned int l=0; l<Edges[i].CamionesS[j].size(); l++)
                        {
                            bool DUM = LlevaDummy(Edges[i].CamionesS[j][l]);
                            int next_link_id = Edges[i].CamionesS[j][l].get_nxt();
                            string ruta_final = ruta + "-" + Nodes[Edges[next_link_id].w()].get_cod();
                            
                            int ii,jj;
                            int second_id = Edges[i].CamionesS[j][l].get_nxt();
                            Edges[second_id].searchCamionS(Edges[i].CamionesS[j][l].get_idc(), &ii, &jj);
                            int nPC = Edges[second_id].CamionesS[ii][jj].nPalletsC(FA);
                            int nPF = Edges[second_id].CamionesS[ii][jj].nPallets() - Edges[second_id].CamionesS[ii][jj].nPalletsC(FA);
                                
                            int nPF1 = Edges[i].CamionesS[j][l].nPallets() - Edges[i].CamionesS[j][l].nPalletsC(FA);
                            SalidaDetalle << Edges[i].CamionesS[j][l].get_idc() << ";" << Edges[i].CamionesS[j][l].get_stype() << ";" << Edges[i].CamionesS[j][l].ClasifCamion << ";" << ruta_final << ";" << Edges[i].CamionesS[j][l].TTotal << ";" << Edges[i].CamionesS[j][l].nPalletsC(FA) << ";" << nPF1 << ";" << nPC << ";" << nPF << ";" << 1 << ";" << DUM << ";" << endl;
                        
                        }       // end for l
                    }
                }           // end for j
            
            }   // end if para CamionesS en arco Planta a sucursal
        }
    }       // end for recorriendo edges

}   // end fn que muestra Pallets congelados y fresco de cada camión



int EjecutarModelo(int argc, char *argv[])
{
    // Opcionales: factor 1/2/4/8/16, semilla y corte anticipado (1=si, 0=no).
    // Invocacion historica con cinco parametros sigue intacta.
    if(argc == 7 || argc == 8 || argc == 9) {
        const int factor = atoi(argv[6]);
        if(factor != 1 && factor != 2 && factor != 4 && factor != 8 && factor != 16) {
            fprintf(stderr, "Factor GRASP invalido: usar 1, 2, 4, 8 o 16.\n");
            return 2;
        }
        GraspPPEstrictaParametros::FactorReplicasExperimental() = factor;
        if(argc >= 8) {
            char* endp = NULL;
            unsigned long seed = strtoul(argv[7], &endp, 10);
            if(endp == argv[7] || *endp != '\0' || seed > 4294967295UL) {
                fprintf(stderr, "Semilla GRASP invalida.\n");
                return 2;
            }
            GraspPPEstrictaParametros::SemillaExperimental() = (unsigned int)seed;
        }
        if(argc == 9) {
            if(string(argv[8]) != "0" && string(argv[8]) != "1") {
                fprintf(stderr, "Corte GRASP invalido: usar 0 (sin corte) o 1 (con corte).\n");
                return 2;
            }
            GraspPPEstrictaParametros::CorteTempranoExperimental() = (string(argv[8]) == "1");
        }
    }
    InicializaSemillaGlobalReproducible05F();
	vector<Edge> e1;
	vector<Node> n1;
	vector<Producto> p1;
	vector<Familia> Fa;
	Graph g1;

    // Solo se usan con argc == 1. Cadenas mutables para la interfaz C heredada
    // de cargaVectores; sin literales asignados a char* ni buffers fijos.
    std::string rutaLargo = ioPATH + "/tmp2/testout-v13largo.csv";
    std::string rutaCuad  = ioPATH + "/tmp2/testout-v13cuad.csv";
    std::string rutaExport= ioPATH + "/tmp2/exportCPP.txt";
    char nombrePrograma[] = "DFS.exe";
    char argumentoVacio1[] = "";
    char argumentoVacio2[] = "";
    char* argvz[] = { nombrePrograma, &rutaLargo[0], &rutaCuad[0],
                      argumentoVacio1, argumentoVacio2, &rutaExport[0] };

    // Fallos de entrada claros en Mac y Windows, antes del lector historico.
    auto exigirEntrada = [](const std::string& ruta, const char* descripcion) {
        std::error_code ec;
        if (!std::filesystem::is_regular_file(std::filesystem::path(ruta), ec))
            throw std::runtime_error(std::string("No se puede abrir entrada ") + descripcion + ": " + ruta);
    };
    if (argc == 1) {
        exigirEntrada(rutaLargo, "original");
        exigirEntrada(rutaCuad, "cuadratura");
        exigirEntrada(rutaExport, "exportCPP");
    } else if (argc >= 6 && argc <= 9) {
        exigirEntrada(argv[1], "original");
        if (argv[4][0] == '1')
            exigirEntrada(argv[2], "cuadratura");
        exigirEntrada(argv[5], "exportCPP");
    }
    // ExportCPP se lee UNA sola vez; todos los modulos comparten los datos cargados.
    const ImportPython datosExport(argc==1 ? rutaExport : std::string(argv[5]));
    set<string> setSectores;
    if (argc == 1) {
        setSectores = cargaVectores(argvz, n1, g1, p1, Fa, e1, datosExport);
    }
    else {
        if (argc == 6 || argc == 7 || argc == 8 || argc == 9) {
            ioPATH = string(argv[3 /*19*/]);
            ioPATH2 = string(argv[3 /*19*/]);
            ioPATH3 = string(argv[3 /*19*/]);
            CUAD = argv[4 /*20*/][0] == '1';

            setSectores = cargaVectores(argv, n1, g1, p1, Fa, e1, datosExport);
        }
        else {
            fprintf(stderr, "Uso: DFS largo.csv cuadratura.csv carpeta_salida 1 exportCPP.txt [factor] [semilla] [corte_0_1]\n");
            return 2;
        }
    }
    // Camiones bolsa: mismo exportCPP utilizado por cargaVectores(), sin
    // archivo camionesbolsa.txt independiente ni cambios a paths.h.
    // No modifica las variables x/qx, los pallets, los camiones ni el GRASP.
    // Con invocacion por argumentos se utilizan los archivos efectivamente
    // pasados como argv[1] y argv[2], no las rutas por defecto.
    const std::string csvOriginalBolsa=(argc==1? rutaLargo : std::string(argv[1]));
    const std::string csvCuadraturaBolsa=(argc==1? rutaCuad : std::string(argv[2]));
    
    const std::vector<BolsaEntradaV1::Solicitud> solicitudesBolsa=
        BolsaEntradaV1::LeerPlanExport(datosExport);
    // Todos los archivos de etapa y auditoria usan prefijos de archivo dentro
    // de SALIDA_FINAL. No se crean carpetas temporales; la marca EN CURSO
    // impide confundir una ejecucion incompleta con un resultado publicado.
    const std::string salidaUnicaSolicitada = ioPATH + "/SALIDA_FINAL";// (argc == 1 ? ioPATH + "/SALIDA_FINAL" : ioPATH);
    SalidaFinal::Sesion sesion(salidaUnicaSolicitada);
    const std::string directorioInterno=sesion.DirectorioTrabajo();
    ioPATH=directorioInterno;
    ioPATH2=directorioInterno;
    ioPATH3=directorioInterno;
    try {
    Bolsa3D3::Iniciar(ioPATH);
    BolsaEntradaV1::Ejecutar(ioPATH,csvCuadraturaBolsa,csvOriginalBolsa,solicitudesBolsa, CUAD);
	ofstream outInd1(ioPATH + "/IndicadorCostosDistribucion.txt");
    ofstream outInd2(ioPATH + "/IndicadorCostosDistribucionInterplanta.txt");
    ofstream outInd3(ioPATH + "/IndicadorCostosDistribucionPrimario.txt");
    
	ofstream outInd4(ioPATH + "/IndicadorInFullKilos.txt");
    ofstream outInd5(ioPATH + "/IndicadorInFullKilosInterplanta.txt");
    ofstream outInd6(ioPATH + "/IndicadorInFullKilosPrimario.txt");
    
	ofstream outInd7(ioPATH + "/IndicadorInFullPallets.txt");
    ofstream outInd8(ioPATH + "/IndicadorInFullPalletsInterplanta.txt");
    ofstream outInd9(ioPATH + "/IndicadorInFullPalletsPrimario.txt");
    
	ofstream outInd10(ioPATH + "/IndicadorInNivelServicio.txt");
    ofstream outInd11(ioPATH + "/IndicadorInNivelServicioNodo.txt");
    
	ofstream outInd12(ioPATH + "/IndicadorRatioCostosKilos.txt");
    ofstream outInd13(ioPATH + "/IndicadorVisitaNodosPlanta.txt");
    ofstream outInd14(ioPATH + "/IndicadorCargaNodosPlanta.txt");
    ofstream outInd15(ioPATH + "/IndicadorCamionesNodosPlanta.txt");

    ofstream outInd16(ioPATH + "/IndicadoresGlobales.txt");
    
    ofstream outSalida(ioPATH + "/SalidaDetalle.txt");
    ofstream outSalida2(ioPATH + "/SalidaDetalle2.txt");
    ofstream outSalida3(ioPATH + "/SalidaDetalle3.txt");
    ofstream outSalidaCabecera(ioPATH + "/transportes-cabecera.txt");
    ofstream outVenta(ioPATH + "/venta-traslado.txt");
    ofstream outDetalle(ioPATH + "/transportes-detalle.txt");
    
    ofstream outRutas(ioPATH + "/Rutas.txt");
    ofstream outCuadratura(ioPATH + "/Cuadratura.txt");
    
    ofstream outCarga(ioPATH + "/CargaCamiones.txt");
    ofstream outCapacidades(ioPATH + "/capacidades.txt");

	ofstream outCatIdx(ioPATH + "/catalogo-idx.txt");
	outCatIdx << "IndicadoresGlobales.txt;IndicadoresGlobales;" << endl;
	outCatIdx << "IndicadorCamionesNodosPlanta.txt;IndicadorCamionesNodosPlanta;" << endl;
	outCatIdx << "IndicadorCargaNodosPlanta.txt;IndicadorCargaNodosPlanta;" << endl;
	outCatIdx << "IndicadorVisitaNodosPlanta.txt;IndicadorVisitaNodosPlanta;" << endl;
	outCatIdx << "IndicadorRatioCostosKilos.txt;IndicadorRatioCostosKilos;" << endl;
	outCatIdx << "IndicadorInNivelServicioNodo.txt;IndicadorInNivelServicioNodo;" << endl;
	outCatIdx << "IndicadorInNivelServicio.txt;IndicadorInNivelServicio;" << endl;
	outCatIdx << "IndicadorInFullPalletsPrimario.txt;IndicadorInFullPalletsPrimario;" << endl;
	outCatIdx << "IndicadorInFullPalletsInterplanta.txt;IndicadorInFullPalletsInterplanta;" << endl;
	outCatIdx << "IndicadorInFullPallets.txt;IndicadorInFullPallets;" << endl;
	outCatIdx << "IndicadorInFullKilosPrimario.txt;IndicadorInFullKilosPrimario;" << endl;
	outCatIdx << "IndicadorInFullKilosInterplanta.txt;IndicadorInFullKilosInterplanta;" << endl;
	outCatIdx << "IndicadorInFullKilos.txt;IndicadorInFullKilos;" << endl;
	outCatIdx << "IndicadorCostosDistribucionPrimario.txt;IndicadorCostosDistribucionPrimario;" << endl;
	outCatIdx << "IndicadorCostosDistribucionInterplanta.txt;IndicadorCostosDistribucionInterplanta;" << endl;
	outCatIdx << "IndicadorCostosDistribucion.txt;IndicadorCostosDistribucion;" << endl;
	    
    vector<Edge_parts> SOB;
    vector<Pallet> SOBP;
    int LabelLastCam;

    auto tiempoInicioHeuristica = std::chrono::steady_clock::now();
    LogInicioLimpioV9(e1, n1);
    cout << "[V5.5d0] GRASP factor=" << GraspPPEstrictaParametros::FactorReplicasExperimental()
         << " semilla=" << ConfigGraspPPEstricta().seed
         << " corte_anticipado=" << (ConfigGraspPPEstricta().corte_si_sobrante_cero ? 1 : 0) << endl;

// Actualizo estado de familias
    for(unsigned int p=0; p<Fa.size();p++)
        Fa[p].set_congelado(p1);
    
//Actualizo tiempos de viaje
    for(unsigned gg=0; gg<e1.size(); gg++)
        e1[gg].AjustaTV(n1);
    // V5.4a Etapa A: fotografia INMUTABLE de los Edge_parts, previa al palletizado.
    // No cambia Edges, pallets, orden, RNG ni parametros operacionales.
    V54a::Snapshot destinoV54a = V54a::CapturarAntes(e1, n1);
    V54a::GuardarAntes(ioPATH + "/AUDIT_DESTINOS_ANTICIPADOS_V54a.csv", destinoV54a);
    // V5.4b: etiquetas observacionales de origen exacto y destino, sin activar CPP especial.
    V54b::EtiquetarEdgeParts(e1, destinoV54a);
    // V5.5a: synchronize the legacy Edge_parts capacity used by sortXsCUAD
    // with the propagated FINAL destination before any GRASP or palletization.
    auto ajustaCppEPV55a = [&](vector<Edge_parts>& v) {
        for(size_t i=0;i<v.size();++i) {
            int id=get_Prod_id(v[i].atributo,p1);
            if(id>=0) v[i].CajasPorPallet=p1[id].get_CajasPallet(v[i].destino_final_anticipado);
        }
    };
    for(size_t e=0;e<e1.size();++e) {
        ajustaCppEPV55a(e1[e].x);
        ajustaCppEPV55a(e1[e].x2);
        ajustaCppEPV55a(e1[e].xr);
        ajustaCppEPV55a(e1[e].xs);
    }
    V55b::Reset();
    Cargando_pallets2R(g1, e1, n1, p1, SOB, SOBP,Fa,&LabelLastCam);
    ConsolaProduccionSilenciosa silencioConsola;
    silencioConsola.Activar();
    // FINAL: solo arcos con entrega a cliente, nunca sumar una copia interplanta
    // y su sucesora como dos entregas. Se mantienen clases separadas para auditar.
    for(size_t ei=0;ei<e1.size();++ei) {
        if(n1[e1[ei].w()].get_type()!=2) continue;
        V55b::RegistrarCamiones("FINAL_ENTREGA","CAMION_D",(int)ei,e1[ei].CamionesD,p1);
        for(size_t si=0;si<e1[ei].Camiones2.size();++si)
           V55b::RegistrarCamiones("FINAL_ENTREGA","CAMION_X2",(int)ei,e1[ei].Camiones2[si],p1);
        for(size_t si=0;si<e1[ei].CamionesS.size();++si)
           V55b::RegistrarCamiones("FINAL_ENTREGA","CAMION_XS",(int)ei,e1[ei].CamionesS[si],p1);
    }
    V55b::Guardar(ioPATH,p1,e1,n1);

    // V5.4c: auditoria SOLO diagnostica de toda la carga final, por arco y camion.
    V54c::RegistrarFinal(e1, n1, p1, Fa);
    V54c::Guardar(ioPATH);
    V54d::GuardarBloqueos(ioPATH);
    V55c::Guardar(ioPATH);
    V55d0::Guardar(ioPATH);
    V55d2Orden::Guardar(ioPATH);
    V55d2Trace::Guardar(ioPATH);
    // V5.3b: auditoria automatica del destino final de cada pallet.
    // Se guarda en la misma carpeta de salida de la corrida para encontrarlo facilmente.
    string archivoAuditDestino = ioPATH + "/AUDIT_DESTINOS_PALLET.csv";
    cout << "[DESTCAP AUDIT] Generando " << archivoAuditDestino << endl;
    AuditaDestinosPalletCSV(archivoAuditDestino, e1, n1, p1);
    // Contraste observacional: pallet ya formado vs Edge_parts previos.
    V54a::Conteo resultadoV54a = V54a::GuardarComparacion(
        ioPATH + "/AUDIT_COMPARACION_DESTINOS_V54a.csv",
        ioPATH + "/AUDIT_PALLETS_DESTINOS_MIXTOS_V54a.csv",
        destinoV54a, e1, n1, p1);
    cout << "[V5.4a DESTINO ANTICIPADO] filas=" << resultadoV54a.registros
         << " ok=" << resultadoV54a.ok
         << " diferentes=" << resultadoV54a.diferentes
         << " ambiguos=" << resultadoV54a.ambiguos
         << " sin_match=" << resultadoV54a.sin_match
         << " error=" << resultadoV54a.error
         << " mixtos=" << resultadoV54a.mixtos
         << " indeterminados=" << resultadoV54a.indeterminados << endl;

    // Etapa B: auditoria de trazabilidad, sin ningun control que cambie la decision operativa.
    V54b::Totales propagacion = V54b::Guardar(ioPATH, destinoV54a, e1, n1, p1, SOB, SOBP);
    if(propagacion.origen_no_conciliado || propagacion.origen_multiple ||
       propagacion.origen_desconocido || propagacion.cuadra_tipo ||
       propagacion.errores_identidad || propagacion.diferencias ||
       propagacion.destino_incompleto || propagacion.destino_mixto ||
       propagacion.errores_carga_final)
        throw runtime_error("TRAZA ERROR FATAL: balance u origen/destino no certificado; no exportar solucion");
    cout << "[V5.4b PROPAGACION] pallets=" << propagacion.pallets
         << " bunches=" << propagacion.bunches
         << " exactos=" << propagacion.origen_unico
         << " multiples=" << propagacion.origen_multiple
         << " sin_origen=" << propagacion.origen_desconocido
         << " pallets_finales=" << propagacion.pallets_finales
         << " errores_carga_final=" << propagacion.errores_carga_final << endl;
    // V5.5a: independently recompute product-destination fractional capacity.
    V55a::Conteo auditV55=V55a::Guardar(ioPATH,e1,p1);
    cout << "[V5.5a CAP DEST] bunches=" << auditV55.bunches
         << " excepciones=" << auditV55.excepciones
         << " pallet_overfill=" << auditV55.excesos
         << " destino_sin_resolver=" << auditV55.sinDestino
         << " cache_ocup_distinta=" << auditV55.ocupacionDistinta << endl;
    if(auditV55.excesos || auditV55.sinDestino || auditV55.ocupacionDistinta)
        throw runtime_error("CPP ERROR FATAL: auditoria independiente producto-destino; no exportar solucion");
    cout << "[DESTCAP AUDIT] OK" << endl;

    // Camiones bolsa, ETAPA 2: identificar los camiones fisicos por ruta y
    // fotografiar pallets/cajas/kilos por tramo. NO cambia la solucion.
    BolsaPlanV2::Auditar(ioPATH,e1,n1,p1,solicitudesBolsa);

    // ETAPA 3A: construir una flota multiorigen independiente en SOMBRA.
    // Conserva los pallets originales y de cuadratura completos, incluso
    // con mezclas y excesos de las capacidades referenciales; esos excesos
    // generan warnings y NO bloquean la construccion. No reemplaza aun.
    std::vector<Bolsa3A::CamionB> CamionesB;
    const Bolsa3A::Resultado auditoriaBolsa3A=
        Bolsa3A::Construir(ioPATH,e1,n1,p1,CamionesB,solicitudesBolsa);
    (void)auditoriaBolsa3A;

    // ETAPA 3B.1: vista efectiva por ID fisico. Los ocho camiones fuente
    // dejan de contarse en esta vista y se incorporan los CamionesB.
    // El compromiso en Edge + todos los exportadores ocurre en ETAPA 3B.2.
    Bolsa3B1::FlotaEfectiva flotaBolsa3B1=
        Bolsa3B1::Preparar(ioPATH,e1,p1,Fa,CamionesB,solicitudesBolsa);
    (void)flotaBolsa3B1;

    // ETAPA 3B.3: minimizar suma de tarifas 26P por arco y usar criterio
    // termico/PS solo para desempates. No modifica asignaciones ni cargas.
    const Bolsa3B3::Resultado auditoriaRutas3B3=
        Bolsa3B3::Proponer(ioPATH,flotaBolsa3B1,Fa,datosExport);
    (void)auditoriaRutas3B3;

    g1.Actualiza_tiempos_totales(e1, n1, LabelLastCam);
    
    // seteando schedules de nodos sucursales
    ProgramaItinerarioCamiones(g1,e1,n1,LabelLastCam);
    vector<string> vv(setSectores.begin(), setSectores.end());
    outRutas << g1.PrintRutas(e1,n1,p1, vv);
    outCuadratura << g1.PrintCuadratura(e1,n1,p1);
    
    //archivos para SAP
    salidaTransportesCabecera(outSalidaCabecera, g1, e1, n1, Fa);
    salidaVentaTraslado(outVenta,g1,e1,n1,p1);
    salidaTransporteDetalle(outDetalle, g1, e1, n1, p1, LabelLastCam, Fa);
    
    compute_indicadores(outInd1,outInd2,outInd3,outInd4,outInd5,outInd6,outInd7,outInd8,outInd9,outInd10,outInd11,outInd12,outInd13,outInd14,outInd15,outInd16,g1, e1, n1, p1);
    salida_detalle(outSalida, g1, e1, n1, p1);
    DetalleCargaCamiones(outCarga, g1, e1, n1, p1, Fa);
    salida_detalle2(outSalida2, g1, e1, n1, p1);
    salida_detalle3(outSalida3, g1, e1, n1, p1);
    //nuevo archivo para Bonny
    salida_capacidades(outCapacidades, g1, e1, n1, p1, Fa);
    // ETAPA 3B.2: los exports canonicos permanecen intactos hasta la
    // integracion transaccional de TODOS los indicadores/tiempos/costos.
    // Se cierran las salidas que se utilizaran como referencia de la vista
    // fisica candidata (camiones normales renumerados + bolsas al final).
    // Cerrar antes de releer: compatible tambien con el bloqueo de archivos
    // que puede aplicar la biblioteca estandar de Visual Studio.
    outSalidaCabecera.close();
    outSalida3.close();
    outSalida.close();
    outCarga.close();
    Bolsa3B2::GenerarPreview(ioPATH,e1,p1,Fa,flotaBolsa3B1);
    // ETAPA 3C.1: preparar un juego de archivos operacionales con sus
    // nombres finales en una carpeta AISLADA, sin publicar ni tocar el
    // output canonico. Auditar IDs, rutas, cajas reales y cuadratura.
    // No inventar horarios ni costos: quedan para la etapa siguiente.
    outSalida2.close();
    outVenta.close();
    Bolsa3C1::Preparar(ioPATH,e1,flotaBolsa3B1);
    // ETAPA 3C.2: indicadores calculados desde los camiones fisicos
    // conservados y los tramos efectivamente recorridos por las bolsas.
    // El calculo historico permanece como comparacion, no se sobrescribe.
    // Cerrar los dieciseis archivos antiguos antes de leerlos para el audit.
    outInd1.close(); outInd2.close(); outInd3.close(); outInd4.close();
    outInd5.close(); outInd6.close(); outInd7.close(); outInd8.close();
    outInd9.close(); outInd10.close(); outInd11.close(); outInd12.close();
    outInd13.close(); outInd14.close(); outInd15.close(); outInd16.close();
    Bolsa3C2::Preparar(ioPATH,e1,n1,p1,flotaBolsa3B1,
                       datosExport);
    // ETAPA 3D2: conjunto autoconsistente de 27 archivos de flota efectiva.
    // No sobreescribe las salidas historicas en la carpeta principal.
    // Las horas de los nuevos camiones bolsa quedan vacias, sin agendamiento.
    outRutas.close(); outCuadratura.close(); outCapacidades.close();
    outDetalle.close(); outCatIdx.close();
    Bolsa3D2::Publicar(ioPATH,e1,flotaBolsa3B1,p1,Fa,datosExport);
    // ETAPA 3D.3: solo tras cerrar/verificar los 27 candidatos, respaldo
    // historico y promocion a los nombres canonicos de la carpeta principal.
    Bolsa3D3::Publicar(ioPATH,e1,flotaBolsa3B1);
    // 3D.5: solo 27 salidas originales + 1 reporte de infactibilidades,
    // todo generado internamente por C++, sin scripts externos.
    Bolsa3D5::Produccion(ioPATH,e1,flotaBolsa3B1,Fa,n1,datosExport);
    sesion.Publicar(Bolsa3D3::Archivos());
    silencioConsola.Restaurar();
    std::cout << "[AGROSUPER 3D5g] PUBLICADO: " << salidaUnicaSolicitada
              << " (28 archivos)\n";
    auto tiempoFinHeuristica = std::chrono::steady_clock::now();
    double segundos = std::chrono::duration_cast<std::chrono::duration<double> >(tiempoFinHeuristica - tiempoInicioHeuristica).count();
    LogFinLimpioV9(segundos, e1, p1, SOB, SOBP);
    
    return 0;
    } catch(const std::exception& ex) {
        std::cerr << "[AGROSUPER 3D5g] NO PUBLICADO: " << ex.what() << std::endl;
        // La sesion RAII conserva SALIDA_FINAL con marca INCOMPLETA en errores controlados.
        return 4;
    }
}



// Punto de entrada comun a Xcode y Visual Studio: diagnostico controlado.
int main(int argc, char* argv[]) {
    if (argc == 1) {
        std::cerr << "[AGROSUPER] Faltan argumentos de ejecucion. "
                  << "Configure las rutas en Xcode o use EJECUTAR_WINDOWS.cmd.\n"
                  << "Uso: DFS largo.csv cuad.csv carpeta_salida 1 exportCPP.txt 8 73129 0\n";
        return 2;
    }
    try { return EjecutarModelo(argc, argv); }
    catch (const std::exception& ex) {
        std::cerr << "[AGROSUPER] ERROR: " << ex.what() << std::endl;
        return 4;
    }
}
