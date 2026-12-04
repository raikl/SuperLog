#ifndef GRAPH_H
#define GRAPH_H

// Program to check if a given directed graph is strongly connected or not
#include <iostream>
#include <list>
#include <stack>
#include <vector>
#include <algorithm>
#include <string>
#include <fstream>
#include <iomanip>
#include <stdlib.h>
#include <ctime>
#include <sstream>
#define _USE_MATH_DEFINES
#include <cmath>
#include <deque>
#include <map>
#include <set>
#include <float.h>
#include <functional>
#include <random>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <cctype>
#include "paths.h"
#include "GRASP_PP_ESTRICTO_CONFIG.hpp"
#include "AuditSensibilidadGraspV55d0.hpp"
#include <chrono>
#include <time.h>
#include <ctime>

using namespace std;

// definición de constantes
// V5.5d1: parametros de evaluacion GRASP (no alteran restricciones fisicas).
const bool V55D1_PRIORIDAD_CAJAS_ORIGINALES = true;
const bool V55D1_CAPACIDAD_AUXILIAR_POR_DESTINO = true;
const bool V55D1_CONCENTRACION_COMO_DESEMPATE = true;
const double V55D1_EPS_SCORE = 1e-9;

const double RAD = 6371.0088;       //radio de la Tierra considerado
const int NDEC = 3;
const int NDEC2 = 1;

//Algunos atributos de los camiones
//const double CapKilosTrucks = 25000;
const double Factor = 1.0;              // esto es para calibrar la capacidad máxima que voy aceptar en peso de los pallets, para poder armarlos de a pares
//const double CapPalletsT1 = 26;
//const double CapPalletsT2 = 12;

const double UmbralPesoCaja = 800;
const double UmbralMinimoAmount = 0.01; //chequea si hay error
bool CUAD = true;                 // true si se corre modelo con cuadratura, false si es sin cuadratura
const bool cajas_enteras = true;     // true si es con cajas var enteras, false si aguanta var continuas
const bool Ascendente = true;       // si es true considera primero los valores más pequeños de cajas por pallets (para cargar pallets, si es false es al revés
const size_t ITER_GRASP = 500;   //ACÁ TENGO 500
const int PGRASP = 3;
const bool USAR_GRASP_PALLETS = false;
const bool ORDENAR_BATCHES_PALLETS = false;  // PRODUCTO_PRIMERO: no ordenar batches globalmente por capacidad; se agrupan y ordenan por familia/producto
const bool PRIORIZAR_DEMANDA_SOBRE_CUADRATURA = false; // evita la regla fuerte que bloqueaba qx por familia; se confía en sortXsCUAD para dejar qx al final
const bool ORDENAR_PALLETS_POR_OCUPACION = false;
const bool AGRUPAR_BATCHES_POR_PRODUCTO = true; // agrupa batches compatibles del mismo producto
const bool PRODUCTO_PRIMERO_ESTRICTO = true; // maximo: minimo teorico de pallets por producto; el remanente queda sin palletizar
const bool USAR_BEST_FIT_DECREASING_FAMILIA = false; // PRODUCTO_PRIMERO: desactiva el BFD global entre productos

// PRODUCTO-PRIMERO-ESTRICTO-GRASP:
// Mantiene la regla estricta de fragmentacion cero, pero prueba varios ordenes
// de productos dentro de cada llamada de palletizado y conserva el orden que
// deja menos cajas sin palletizar. No modifica rutas, camiones ni pallets
// despues de formados; solo cambia la secuencia en que los grupos producto
// consumen la capacidad disponible de su familia.
// Valores por defecto de 05E. Se configuran editando GRASP_PP_ESTRICTO_CONFIG.hpp
// y recompilando. No se usa archivo .txt externo ni variables de ambiente.
const bool USAR_GRASP_PRODUCTO_PRIMERO_ESTRICTO = true;
const int ITER_GRASP_PRODUCTO_PRIMERO_ESTRICTO = 48;
const int RCL_GRASP_PRODUCTO_PRIMERO_ESTRICTO = 3;
const unsigned int SEED_GRASP_PRODUCTO_PRIMERO_ESTRICTO = 73129;
const bool DEBUG_PROGRESO_GRASP_PRODUCTO_PRIMERO_ESTRICTO = true;
const bool DEBUG_DETALLE_ITER_GRASP_PRODUCTO_PRIMERO_ESTRICTO = false;
const int MAX_SWAPS_AJUSTE_ESTRICTO = 10000;


struct GraspPPEstrictaConfig
{
    bool usar_grasp;
    int iter_min;
    int iter_max;
    int iter_base;
    int grupos_por_iter;
    int rcl;
    unsigned int seed;
    bool debug_progreso;
    bool debug_iter;
    int max_swaps_ajuste;
    bool corte_si_sobrante_cero;
    string modo;

    GraspPPEstrictaConfig():
        usar_grasp(USAR_GRASP_PRODUCTO_PRIMERO_ESTRICTO),
        iter_min(8),
        iter_max(ITER_GRASP_PRODUCTO_PRIMERO_ESTRICTO),
        iter_base(8),
        grupos_por_iter(6),
        rcl(RCL_GRASP_PRODUCTO_PRIMERO_ESTRICTO),
        seed(SEED_GRASP_PRODUCTO_PRIMERO_ESTRICTO),
        debug_progreso(DEBUG_PROGRESO_GRASP_PRODUCTO_PRIMERO_ESTRICTO),
        debug_iter(DEBUG_DETALLE_ITER_GRASP_PRODUCTO_PRIMERO_ESTRICTO),
        max_swaps_ajuste(MAX_SWAPS_AJUSTE_ESTRICTO),
        corte_si_sobrante_cero(true),
        modo("INTERMEDIO") {}
};

string trimGraspPPEstricta(string s)
{
    size_t a = 0;
    while(a < s.size() && isspace((unsigned char)s[a])) a++;
    size_t b = s.size();
    while(b > a && isspace((unsigned char)s[b-1])) b--;
    return s.substr(a, b-a);
}

string lowerGraspPPEstricta(string s)
{
    for(size_t i=0; i<s.size(); ++i)
        s[i] = (char)tolower((unsigned char)s[i]);
    return s;
}

bool boolGraspPPEstricta(string v, bool def)
{
    v = lowerGraspPPEstricta(trimGraspPPEstricta(v));
    if(v=="1" || v=="true" || v=="si" || v=="yes" || v=="on") return true;
    if(v=="0" || v=="false" || v=="no" || v=="off") return false;
    return def;
}

void aplicaModoGraspPPEstricta(GraspPPEstrictaConfig& cfg, string modo)
{
    string m = lowerGraspPPEstricta(trimGraspPPEstricta(modo));
    if(m.empty()) return;
    cfg.modo = modo;

    if(m=="greedy")
    {
        cfg.usar_grasp = false;
        cfg.iter_min = 1; cfg.iter_max = 1; cfg.iter_base = 1; cfg.grupos_por_iter = 1000000;
        cfg.debug_iter = false;
    }
    else if(m=="rapido" || m=="05c")
    {
        cfg.usar_grasp = true;
        cfg.iter_min = 3; cfg.iter_max = 8; cfg.iter_base = 3; cfg.grupos_por_iter = 25;
        cfg.debug_iter = false;
    }
    else if(m=="intermedio" || m=="05d")
    {
        cfg.usar_grasp = true;
        cfg.iter_min = 8; cfg.iter_max = 48; cfg.iter_base = 8; cfg.grupos_por_iter = 6;
        cfg.debug_iter = false;
    }
    else if(m=="intensivo")
    {
        cfg.usar_grasp = true;
        cfg.iter_min = 16; cfg.iter_max = 96; cfg.iter_base = 12; cfg.grupos_por_iter = 4;
        cfg.debug_iter = false;
    }
    else if(m=="pesado")
    {
        cfg.usar_grasp = true;
        cfg.iter_min = 32; cfg.iter_max = 300; cfg.iter_base = 24; cfg.grupos_por_iter = 2;
        cfg.debug_iter = false;
    }
}

const GraspPPEstrictaConfig& ConfigGraspPPEstricta()
{
    static GraspPPEstrictaConfig cfg;
    static bool cargada = false;
    if(cargada) return cfg;
    cargada = true;

    // 05E: la configuracion se toma exclusivamente desde
    // GRASP_PP_ESTRICTO_CONFIG.hpp. Esto evita problemas de working directory
    // en Xcode y facilita la integracion con otros codigos.
    cfg = GraspPPEstrictaConfig();

    string modoBase = GraspPPEstrictaParametros::MODO;
    aplicaModoGraspPPEstricta(cfg, modoBase);

    string modoLower = lowerGraspPPEstricta(modoBase);
    bool usarManual = GraspPPEstrictaParametros::USAR_PARAMETROS_MANUALES || (modoLower == "manual");

    if(usarManual)
    {
        cfg.usar_grasp = GraspPPEstrictaParametros::USAR_GRASP;
        cfg.iter_min = GraspPPEstrictaParametros::ITER_MIN;
        cfg.iter_max = GraspPPEstrictaParametros::ITER_MAX;
        cfg.iter_base = GraspPPEstrictaParametros::ITER_BASE;
        cfg.grupos_por_iter = GraspPPEstrictaParametros::GRUPOS_POR_ITER;
        cfg.rcl = GraspPPEstrictaParametros::RCL;
        cfg.seed = GraspPPEstrictaParametros::SemillaExperimental();
        cfg.debug_progreso = GraspPPEstrictaParametros::DEBUG_PROGRESO;
        cfg.debug_iter = GraspPPEstrictaParametros::DEBUG_ITER;
        cfg.max_swaps_ajuste = GraspPPEstrictaParametros::MAX_SWAPS_AJUSTE;
        cfg.corte_si_sobrante_cero = GraspPPEstrictaParametros::CorteTempranoExperimental();
        cfg.modo = string("MANUAL/") + modoBase;
    }
    else
    {
        // Campos que conviene poder fijar aun en presets sin cambiar el perfil
        // de iteraciones del modo elegido.
        cfg.seed = GraspPPEstrictaParametros::SemillaExperimental();
        cfg.debug_progreso = GraspPPEstrictaParametros::DEBUG_PROGRESO;
        cfg.debug_iter = GraspPPEstrictaParametros::DEBUG_ITER;
        cfg.max_swaps_ajuste = GraspPPEstrictaParametros::MAX_SWAPS_AJUSTE;
        cfg.corte_si_sobrante_cero = GraspPPEstrictaParametros::CorteTempranoExperimental();
    }

    cfg.iter_min = max(1, cfg.iter_min);
    cfg.iter_max = max(cfg.iter_min, cfg.iter_max);
    cfg.iter_base = max(1, cfg.iter_base);
    cfg.grupos_por_iter = max(1, cfg.grupos_por_iter);
    cfg.rcl = max(1, cfg.rcl);
    cfg.max_swaps_ajuste = max(1, cfg.max_swaps_ajuste);

    if(cfg.debug_progreso)
    {
        cerr << "[GRASP-PP-EST][CONFIG-HPP] modo=" << cfg.modo
             << " usar_grasp=" << cfg.usar_grasp
             << " iter_min=" << cfg.iter_min
             << " iter_max=" << cfg.iter_max
             << " iter_base=" << cfg.iter_base
             << " grupos_por_iter=" << cfg.grupos_por_iter
             << " rcl=" << cfg.rcl
             << " seed=" << cfg.seed
             << " debug_iter=" << cfg.debug_iter
             << endl;
    }
    return cfg;
}
const int ITER_BFD_V5 = 80; // se conserva EXACTAMENTE el multistart global de V5
const bool USAR_REEMPAQUE_VECINDARIO_V9 = false; // PRODUCTO_PRIMERO: no rearmar pallets después de terminar cada producto
const int MAX_PALLETS_EXTRA_VECINDARIO_V9 = 2;
const int MAX_EXTRAS_CANDIDATOS_V9 = 6;
const int INTENTOS_GREEDY_VECINDARIO_V9 = 48;
const int MAX_PASADAS_REPARACION_V9 = 3;

const int NITERSP = 100;// número de iteraciones máximas para tratar de cargar pallets no cargados (100)
const int NITERDES = 5;
const int MaxIterAjuste = 50; // numero máximo de iteraciones para tratar de traspasar dos pallets congelados de un camión a otro
const size_t MAXIterFam = 10;
const int ITERAJUSTECong = 5;      // número maximo de iteraciones para ajustar restriccion de congelados, default 5
const int NOPTIONS = 10;    // opciones de descarga para arreglar pallets no cargados
const double DeltaTime = 6; // 24 - delta es el umbral de horas que tengo para programar next day

const bool COND_DESARMA = true; //true si decido sacar cajas, false si no
const double F1 = 0.5;      //factor de reducción si se me queda un pallet abajo
const double F2 = 0.75;     //factor de reducción 2 o más pallets abajo (más raro que pase esto)
const double F3 = 0.5;      //máxima reducción de tamaño
const int NITERPROG = 10;

const bool NoFamilia = true;

const int COND_CONGELADO = 2;   //0 si trata de llenar camiones completos con congelado y al final reparte fresco; 1 si se reparte más parejo; 2 llena de congelado los camiones en orden


// Devuelve la clase estructural del flujo sin el prefijo de cuadratura.
// Las clases x, x2, xr y xs siguen rutas distintas y nunca se agrupan entre sí.
string ClaseFlujoDesdeType(const string& type)
{
    if(type.empty())
        return "NA";

    string clase = type;
    if(clase[0] == 'q')
        clase = clase.substr(1);

    return clase;
}

struct Prod_parts
{
    string Codigo;       // nodo en que ese producto es producido en caso de Precio, codigo de producto en caso de demanda
    double amount;      // se usa para precio, y o, u
    bool Supermercado;  // se usa para demanda, true si la demanda es en supermercado, false si es precio o demanda no en supermercado
    int frescura;
    
    Prod_parts(string t, double am, bool super): Codigo(t), amount(am), Supermercado(super), frescura(-1) {}
};

struct Transporte {
    string  tipo;
    int peso;
    int volumen;
    int minP;
    int maxP;
};

// class Producto
class Producto
{
private:
    int id;                 // id del producto en vector de producto
    string codigo;         // string que me indica codigo del producto
    double Cfijo;
    double PesoCaja;        // peso en kilos de cada caja de este tipo de producto
    double CajasPallet;      // cantidad de cajas por pallet
    int familia;            // id en vector de famila a la que pertenece el producto
	string sector;
	string estado;
    
    
public:
	Producto(int idd, string codeP, string PCaja, string CPallets, string sector, string estado) : id(idd), codigo(codeP), Cfijo(0), PesoCaja(stod(PCaja)), CajasPallet(stod(CPallets)), sector(sector), estado(estado), familia(-1) {}
    vector<Prod_parts> Precio;      // vector de precios de este producto en varias plantas
    int getid() {return id;};
    string get_code() {return codigo;}
    double get_cfijo() {return Cfijo;}
    double get_PesoCaja() {return PesoCaja;}
    double get_CajasPallet() {return CajasPallet;}
    double get_CajasPallet(const string& destino) {
        auto it = cajasPalletDest.find(destino);
        if(it != cajasPalletDest.end() && it->second > 0)
            return (double)it->second;
        return CajasPallet;
    }
    bool tiene_CajasPalletDestino(const string& destino) {
        auto it = cajasPalletDest.find(destino);
        return (it != cajasPalletDest.end() && it->second > 0);
    }
    void ReadInfoCF(double CF) { Cfijo = CF;}
     int get_familia() {return familia;}
    void set_familia(int i) {familia = i;}
    double get_price(string Code);
	string get_sector() { return sector; }
	string get_estado() { return estado; }

    map<string, int> cajasPalletDest; // mapa para modificar cajas-pallet por destino
};

double Producto::get_price(string Code)
{
    if(Precio.size()>0)
    {
        for(unsigned int i=0; i<Precio.size(); i++)
        {
            if(Precio[i].Codigo == Code)
                return Precio[i].amount;
        }
        return(Precio[0].amount);
    }       // end if
    else
        return 0;   // no se reporta precio de venta para ese producto
}                   // end get price

int get_Prod_id(string CODE, vector<Producto>& Prod)
{
    for(unsigned int k = 0; k < Prod.size(); k++)
    {
        if(CODE.compare(Prod[k].get_code()) == 0)
            return(k);
    }
    return(-1);     //codigo ID no fue encontrado...acá hay un error
}

// class familia
class Familia
{
private:
    vector<string> productos;
    int id;
public:
    Familia(int idd):id(idd) {congelado = false;}
    
    bool congelado;             //true si familia tiene productos congelados slamente, false si es familia de frescos
    int get_id() {return id;}
    void addp(string p)
    { productos.push_back(p); }
    bool belong(string pr)
    {
        for(unsigned int i=0; i<productos.size(); i++)
            if(productos[i]==pr)
                return(true);
        return(false);
    };
    void set_congelado(vector<Producto>& Prod);
    string PrintFamilias();
};

//la familia congelado significa que primer producto que pertenece es congelado
void Familia::set_congelado(vector<Producto>& Prod)
{
   if(productos.size()>0)
   {
       for(unsigned int i=0; i<productos.size(); i++)
       {
           int IDP = get_Prod_id(productos[0],Prod);
           if(Prod[IDP].get_estado() == "Congelado")
           {
               congelado = true;
               break;
           }
       }
   }
}       // end set_congelado

// imprime los id de productos por familia
string Familia::PrintFamilias()
{
    stringstream s;
    s << "Familia " << id << ";";
    if(congelado)
        s << "Congelado:";
    else
        s << "Fresco:";
    for(unsigned  int k= 0; k<productos.size(); k++)
        s << productos[k] << ";";
    s << endl;
    return s.str();
}

// clase Bunch_cajas
class Bunch_cajas
{
private:
    int id_producto;        //id de producto en vector de productos
    double n_cajas;         // número de cajas de ese producto
    int frescura;
    bool super;         // true si es super, false si no
    int descarga;       //solo si se crea de xs, e indica si se descarga en primera o segunda sucursal
    string tipo_original; // tipo original del flujo que creó este bunch (x, qx, x2, xr, qxr, xs, qxs, etc.)
    // V5.4b: atributos SOLO diagnóstico. No afectan cabida ni elección de pallets.
    string destino_final_anticipado;
    long long origen_edge_part; // >=0 registro exacto; -1 desconocido; -2 fusion de origenes
    // Conjuntos observacionales: no imputan cantidades cuando un bunch fusionado se divide.
    set<long long> origenes_posibles;
    set<string> destinos_posibles;
    
public:
    Bunch_cajas(int ip, double nc, int fr, bool sp, bool cu, int des, string tipo="NA",
                string destinoAnt="", long long origenEP=-1): id_producto(ip), n_cajas(nc), frescura(fr), super(sp), descarga(des), tipo_original(tipo),
                destino_final_anticipado(destinoAnt), origen_edge_part(origenEP), CUAD(cu) {
        if(origenEP>=0) origenes_posibles.insert(origenEP);
        if(!destinoAnt.empty()) destinos_posibles.insert(destinoAnt);
    }
   
    bool CUAD;                               // true si flujo proviene de cuadratura, false por defecto
    int get_idP() {return id_producto;}
    double Peso_bunch(vector<Producto>& Prod)
     { return Prod[id_producto].get_PesoCaja()*n_cajas;}
    string getProduct(vector<Producto>& Prod) {return Prod[id_producto].get_code();}
    string getSector(vector<Producto>& Prod) {return Prod[id_producto].get_sector();}
    double getCajas() {return n_cajas;}
    int getFrescura() {return frescura;}
    bool getSuper() {return super;}
    int getCUAD() {if(CUAD) return(1); else return 0;}
    int get_descarga() {return descarga;}
    string getTipoOriginal() {return tipo_original;}
    const string& getDestinoAnticipado() const {return destino_final_anticipado;}
    long long getOrigenEdgePart() const {return origen_edge_part;}
    const set<long long>& getOrigenesPosibles() const {return origenes_posibles;}
    const set<string>& getDestinosPosibles() const {return destinos_posibles;}
    void CopiaTrazabilidadDe(const Bunch_cajas& src) {
        destino_final_anticipado=src.destino_final_anticipado;
        origen_edge_part=src.origen_edge_part;
        origenes_posibles=src.origenes_posibles;
        destinos_posibles=src.destinos_posibles;
    }
    // Solo metadatos: mantiene conjuntos de fuentes conocidos aun en un origen mezclado.
    void UneTrazabilidadDe(const Bunch_cajas& src) {
        origenes_posibles.insert(src.origenes_posibles.begin(),src.origenes_posibles.end());
        destinos_posibles.insert(src.destinos_posibles.begin(),src.destinos_posibles.end());
        if(src.origen_edge_part!=origen_edge_part || origenes_posibles.size()>1) origen_edge_part=-2;
        if(destinos_posibles.size()!=1 || destino_final_anticipado!=src.destino_final_anticipado)
            destino_final_anticipado.clear();
    }
    string getEstado(vector<Producto>& Prod)
    { return Prod[id_producto].get_estado(); }
    double capac_prod(vector<Producto>& Prod)
    {
        // No permitir fallback silencioso si el producto tiene excepciones
        // y se perdio el destino durante desarme, recarga o consolidacion.
        if(destino_final_anticipado.empty() && !Prod[id_producto].cajasPalletDest.empty())
            throw std::runtime_error("CPP_DESTINO_NO_RESUELTO: producto " + Prod[id_producto].get_code());
        const double cpp = Prod[id_producto].get_CajasPallet(destino_final_anticipado);
        if(!(cpp > 0.0) || !std::isfinite(cpp))
            throw std::runtime_error("CPP_DESTINO_INVALIDO: producto " + Prod[id_producto].get_code());
        return cpp;
    }
    void Add_cajas(double ExtraCajas)
    { n_cajas += ExtraCajas;}

 
    double ocupBunch(vector<Producto>& Prod) {
        return ((double) n_cajas / (double) capac_prod(Prod));
    }
    
    double pesoBunch(vector<Producto>& Prod) {
        return(n_cajas*Prod[id_producto].get_PesoCaja());
    }
    
    //fn que genera un bunch de cajas con lo que se decide remover y actualiza n_cajas
    Bunch_cajas desarma_bunch(double cajas_removidas)
    {
        Bunch_cajas auxiliar(id_producto,0,frescura,super,CUAD,descarga,tipo_original, destino_final_anticipado, origen_edge_part);
        auxiliar.CopiaTrazabilidadDe(*this);
        n_cajas -= cajas_removidas;
        if(n_cajas < 0)
            n_cajas = 0;
        auxiliar.Add_cajas(cajas_removidas);
        return(auxiliar);
    }
    
    string PrintBunch(vector<Producto>& Prod)
    {
        stringstream s;
        if(n_cajas > 0)
        {
            s << "Bunch ;" << Prod[id_producto].get_code() << ";" << Prod[id_producto].get_sector() << ";" << Prod[id_producto].get_estado() << ";" << n_cajas << ";" << frescura << ";" << super << ";" << Peso_bunch(Prod) << ";" << capac_prod(Prod) << ";" << ocupBunch(Prod) << ";" << CUAD << ";" << descarga << ";[" << Prod[id_producto].get_familia() << "]" << endl;
        }
        return s.str();
    }
};

bool CompareBCUAD(const Bunch_cajas &B1, const Bunch_cajas &B2)
{ return B1.CUAD > B2.CUAD; }

// clase pallet
class Pallet
{
private:
    int id_pallet;              // identifica el pallet correspondiente (es un id único por pallet, no corresponde a la posición del pallet en ninguna estructura
    int id_camion;              // id de camion que mueve este pallet en arco correspondiente (es un id único por camion, no corresponde a la posición del camión en ninguna estructura
    int prev_edge;
    int next_edge;
    int descarga;   //-1 para todos, excepto aquellos que vienen de zs, 1 si se descargan en el arco propio, 2 si siguen hasta arco S-S
    string destino_final_anticipado;
    string estado_destino_anticipado; // UNICO, MIXTO, INCOMPLETO, SIN_BUNCH
    
public:
    vector<Bunch_cajas> BC;     // vector con grupos de caja de cada producto
    double ocupacion;
    double peso;
    int familia;
    Pallet(int ip, int f, int pe, int se, int des): id_pallet(ip), id_camion(-1), familia(f), ocupacion(0), peso(0), prev_edge(pe), next_edge(se), descarga(des), estado_destino_anticipado("SIN_BUNCH") {}
    const string& getDestinoAnticipado() const {return destino_final_anticipado;}
    const string& getEstadoDestinoAnticipado() const {return estado_destino_anticipado;}
    // Observacional: reconoce multiples destinos pero NUNCA bloquea consolidaciones.
    void ActualizaDestinoAnticipado() {
        set<string> claves;
        bool incompleto=false;
        for(size_t i=0;i<BC.size();++i) {
            if(BC[i].getDestinoAnticipado().empty()) incompleto=true;
            else claves.insert(BC[i].getDestinoAnticipado());
        }
        if(BC.empty()) {destino_final_anticipado.clear();estado_destino_anticipado="SIN_BUNCH";}
        else if(claves.size()>1) {destino_final_anticipado.clear();estado_destino_anticipado="MIXTO";}
        else if(incompleto || claves.empty()) {
            destino_final_anticipado=claves.size()==1?*claves.begin():"";
            estado_destino_anticipado="INCOMPLETO";
        } else {destino_final_anticipado=*claves.begin();estado_destino_anticipado="UNICO";}
    }
    
    double nCajas();    //número de cajas que tiene el pallet de varios productos
    void OcupPesoCuad(vector<Producto>& Prod);      //ocupación del pallet de varios productos (fracción ente 0 y 1)
    double ParteSector(string sector, vector<Producto>& Prod);      //obtiene la parte del pallet que es ocupada por sector
    double ParteSectorKilos(string sector, vector<Producto>& Prod);
    void set_camion(int cid) {id_camion = cid; }
    void change_adjacents(int pr, int nx) {prev_edge = pr; next_edge = nx;}
    int getid_pallet() const {return id_pallet;}
    int get_prev_edge() {return prev_edge;}
    int get_next_edge() {return next_edge;}
    int get_descarga() {return descarga;}
    double CUAD;      // va entre 0 y 1
    double IndCUAD;     //potencial de CUAD = peso*CUAD
    
    void desarma_pallet(double pesoTarget, vector<Bunch_cajas>& cajasBorradas, vector<Producto>& Prod);
    void desarma_pallet2(double pesoTarget, vector<Bunch_cajas>& cajasBorradas, vector<Producto>& Prod);
    bool cargaExtra_pallet(Bunch_cajas BC, vector<Producto>& Prod);
    string Print_pallet(vector<Producto>& Prod);
    
};
// funciones para ordenar los Pallets de menor a mayor en ocupación, y de mayor a menor en Peso (para dos objetivos distintos)
bool CompareOcup(const Pallet &P1, const Pallet &P2)
{    return P1.ocupacion < P2.ocupacion; }

bool ComparePeso(const Pallet &P1, const Pallet &P2)
{    return P1.peso > P2.peso; }

bool CompareCUAD(const Pallet &P1, const Pallet &P2)
{ return P1.IndCUAD > P2.IndCUAD; }

bool CompareFam(const Pallet &P1, const Pallet &P2) //permite agrupar familias en vector de pallets
{
    if(NoFamilia)
        return(P1.peso > P2.peso);
    else
        return P1.familia < P2.familia || (P1.familia == P2.familia && P1.peso > P2.peso);
}

double Pallet::nCajas()
{
    double NAcum = 0;
    if(BC.size() > 0)
    {
        for(unsigned int k=0; k<BC.size(); k++)
            NAcum += BC[k].getCajas();
    }
    return(NAcum);
}
// actualiza datos de ocupación, peso y cuadratura
void Pallet::OcupPesoCuad(vector<Producto>& Prod)
{
    double Ocup = 0;
    double CA = 0;
    double pAcum = 0;
    double CajasTotales = 0;
    
    if(BC.size() > 0)
    {
        for(unsigned int k=0; k<BC.size(); k++)
        {
            pAcum += BC[k].Peso_bunch(Prod);
            Ocup += (double)BC[k].getCajas()/(double)BC[k].capac_prod(Prod);
            CajasTotales += BC[k].getCajas();
            CA += BC[k].getCUAD()*BC[k].getCajas();
        }
    }
    ocupacion = Ocup;
    CUAD = (CajasTotales > 0.0) ? (double)CA/(double)CajasTotales : 0.0;
    peso = pAcum;
    IndCUAD = CUAD*pAcum;
    // V5.4b: cache puramente diagnostica, sin evaluar factibilidad ni ocupacion.
    ActualizaDestinoAnticipado();
}


double Pallet::ParteSector(string sector, vector<Producto>& Prod)
{
    double parte = 0;
    for(unsigned int k=0; k<BC.size(); k++)
    {
        if(BC[k].getSector(Prod) == sector)
            parte += BC[k].ocupBunch(Prod);
    }       // end for
    return(parte);
}

double Pallet::ParteSectorKilos(string sector, vector<Producto>& Prod)
{
    double parte = 0;
    for(unsigned int k=0; k<BC.size(); k++)
    {
        if(BC[k].getSector(Prod) == sector)
            parte += BC[k].pesoBunch(Prod);
    }       // end for
    return(parte);
}

void DeleteAllBunch(vector<Bunch_cajas>& data, const vector<int>& deleteIndices)
{
    vector<bool> markedElements(data.size(), false);
    vector<Bunch_cajas> tempBuffer;
    tempBuffer.reserve(data.size()-deleteIndices.size());

    for (vector<int>::const_iterator itDel = deleteIndices.begin(); itDel != deleteIndices.end(); itDel++)
        markedElements[*itDel] = true;

    for (size_t i=0; i<data.size(); i++)
    {
        if (!markedElements[i])
            tempBuffer.push_back(data[i]);
    }
    data = tempBuffer;
}

void Pallet::desarma_pallet2(double pesoTarget, vector<Bunch_cajas>& cajasBorradas, vector<Producto>& Prod)
{
    OcupPesoCuad(Prod);
    
    vector<int> Lista_Borrar;
    Lista_Borrar.clear();
    double PesoAux = peso;
    double PesoAdd = 0;
    
    sort(BC.begin(),BC.end(),&CompareBCUAD);
    
    for(unsigned int k=0; k< BC.size(); k++)
    {
        double faltante = peso - pesoTarget;
        
        if(BC[k].pesoBunch(Prod) <= faltante)
        {
            cajasBorradas.push_back(BC[k]);
            Lista_Borrar.push_back(k);
            PesoAdd += BC[k].Peso_bunch(Prod);
        }
        else{

            double cajas_por_remover = floor((double)faltante/(double)Prod[BC[k].get_idP()].get_PesoCaja());
            Bunch_cajas aux = BC[k].desarma_bunch(cajas_por_remover);
            cajasBorradas.push_back(aux);

        }   // end else
        
        OcupPesoCuad(Prod);
        PesoAux = peso - PesoAdd;
        
        if(PesoAux < pesoTarget)
            break;
    }       // end for recorriendo BC
    //ahora hay que borrar los BC que se eliminaron completos
    if(Lista_Borrar.size() > 0)
        DeleteAllBunch(BC, Lista_Borrar);

}   // end desarma pallet2

void Pallet::desarma_pallet(double pesoTarget, vector<Bunch_cajas>& cajasBorradas, vector<Producto>& Prod)
{

    OcupPesoCuad(Prod);
    
    bool cond = true;
    bool encuentraCuad = true;
    int nit = 0;
    while(cond)
    {
        for(unsigned int k=0; k< BC.size(); k++)
        {
            if((BC[k].getCUAD() == 1)||(encuentraCuad == false)||(BC.size() == 1))
            {
                double faltante = peso - pesoTarget;
                
                if(BC[k].pesoBunch(Prod) <= faltante)
                {
                    cajasBorradas.push_back(BC[k]);
                    BC.erase(BC.begin()+k);
                }
                else{
                                        
                    double cajas_por_remover = floor((double)faltante/(double)Prod[BC[k].get_idP()].get_PesoCaja());
                    Bunch_cajas aux = BC[k].desarma_bunch(cajas_por_remover);
                    cajasBorradas.push_back(aux);
                    
                }
                break;
            }       // end if
            if(k==(BC.size()-1))
                encuentraCuad = false;
        }
        OcupPesoCuad(Prod);
                
        if(peso < pesoTarget)
            break;
        if(nit >= 2*BC.size())
            cond = false;
        nit++;
    }       // end while
    
}       // end desarma pallet
 
//me cabe o no me cabe el BC adicional que quiero subir
bool Pallet::cargaExtra_pallet(Bunch_cajas BC, vector<Producto>& Prod)
{
    if(id_pallet == -100) return false; // V5.5d0d: posicion dummy siempre vacia
    OcupPesoCuad(Prod);
    double ExtraOcup = (double)BC.getCajas()/(double)BC.capac_prod(Prod);
    double OcFinal = ocupacion + ExtraOcup;
    if(OcFinal > 1)
        return(false);
    else
        return(true);
}   // end fn

string Pallet::Print_pallet(vector<Producto>& Prod)
{
    stringstream s;
    OcupPesoCuad(Prod);
    s << "(" << id_pallet << ";" << id_camion << ";" << ocupacion << ";" << peso << ";" << nCajas() << ";" << CUAD << ";" << prev_edge  << ";" << next_edge << ";" << descarga << ")[" << familia << "]" << endl;
    if(BC.size()>0)
    {
        for(unsigned int i=0; i<BC.size(); i++)
            s << BC[i].PrintBunch(Prod);
    }           // end if
    s << endl;
    return s.str();
}

struct trioPallet     // para reportar la carga de camion (id de familia 0 a 4, y id de Pallet a ser cargado y su peso)
{
    int fam; int idPallet; double peso;
    trioPallet(int f, int p, double pp): fam(f), idPallet(p), peso(pp) {}
    string print_pair()
    {
        stringstream ss;
        ss << fam << ";" << idPallet << ";" << peso << ";" << endl;
        return ss.str();
    }        // end print_solution
    
    bool operator< (const trioPallet &other) const {
        return peso > other.peso; }
};

bool CompareFamTrio(const trioPallet &P1, const trioPallet &P2) //permite agrupar familias en vector de pallets
{    return P1.fam < P2.fam || (P1.fam == P2.fam && P1.peso > P2.peso); }

// clase Camion
class Camion
{
private:
    int id_camion;  // id de camion que mueve este pallet en arco correspondiente (es un id único por camion, no corresponde a la posición del camión en ninguna estructura
//    int type;   // 1 de 26 pallets, 2 de 12 pallets
    string stype;   // 26P, 12P
    int id_edge;    // edge en lista de edges que sirve este camion
    int prev_edge;
    int next_edge;
public:
    string ClasifCamion;      // primario o interplanta
    bool Fresco1capa;
    int capacP;
    double capacK;
    int minPalletsC;    //mínima cantidad de Pallets congelados que soporta este tipo de camión si es compartido
    int maxPalletsC;    //idem pero cota máxima
    
    double TTotal;  //estimación de tiempo total requerido por este camión en cpmpletar su ruta
   
    Camion (int id) : id_camion(id), stype("dummy"), id_edge(-1), prev_edge(-1), next_edge(-1) {}
    Camion(int id, string t, int ed, int pe, int se, string ClCam, size_t NF, int capP, int capK, int minP, int maxP) : id_camion(id), stype(t), id_edge(ed), prev_edge(pe), next_edge(se), ClasifCamion(ClCam), capacP(capP), capacK(capK), minPalletsC(minP), maxPalletsC(maxP), TTotal(0)
    {
                
        Fresco1capa = false;
        carga.clear();

        computePesoOcupacion();
        for(unsigned int k=0; k<NF; k++)
            PalletsPorFamilia.push_back(0);
    }
    vector<Pallet> carga;       //tiene los pallets asociados a cada camión
    vector<int> PalletsPorFamilia;  // da cuenta de cuantos pallets tengo por cada familia en carga
    int get_idc() {return id_camion;}
    int get_prev() {return prev_edge;}
    int get_nxt() {return next_edge;}
    string get_stype() {return stype;}
    double ocupacion;
    double peso;
    int nPallets();
    int nCajas();
    void computePesoOcupacion();
    void change_adjacents(int pr, int nx) {prev_edge = pr; next_edge = nx;}
    // funciones para chequear si es posible meter más carga en pallets o kilos al camión
    bool sobreCargaP(int ExtraP);
    bool sobreCargaK(double ExtraK, vector<Producto>& Prod);
    
    int nPalletsC(vector<Familia>& FA);        //output el número de número de pallets congelados cargados en el camión en cada instante
    bool separador(vector<Familia>& FA);
    vector<double> palletsPorSector(vector<Pallet>& cargaN, vector<Familia>& FA, vector<Producto>& Prod);
    vector<double> KilosPorSector(vector<Pallet>& cargaN, vector<Familia>& FA, vector<Producto>& Prod);
    string print_camion();
    string print_camionDetails(vector<Producto>& Prod);
};

void Camion::computePesoOcupacion()
{
    double PT = 0;
    if(carga.size() > 0)
    {
        for(unsigned int i=0; i<carga.size(); i++)
            PT += carga[i].peso;
    }
    ocupacion = (double)PT/(double)capacK;
    peso = PT;
}

int Camion::nPallets()
{ return (int) carga.size(); }

int Camion::nCajas()
{
    int Cajas = 0;
    if(carga.size()>0)
    {
        for(unsigned int k=0; k<carga.size(); k++)
            Cajas += carga[k].nCajas();
    }
    return(Cajas);
}

bool Camion::sobreCargaP(int ExtraP)
{
    if(capacP >= (nPallets() + ExtraP))
        return(false);
    else return(true);
}
bool Camion::sobreCargaK(double ExtraK, vector<Producto>& Prod)
{
    computePesoOcupacion();
    if(capacK >= (peso + ExtraK))
        return(false);
    else return(true);
}

int Camion::nPalletsC(vector<Familia>& FA)
{
    int nC = 0;
    for(unsigned int k=0; k<carga.size(); k++)
    {
        if(FA[carga[k].familia].congelado)
            nC++;
    }       // end for
    return(nC);
}

bool Camion::separador(vector<Familia>& FA)        // indica si tiene separador o no el camión
{
    int Dif = nPallets() - nPalletsC(FA);
    if((Dif > 0)&&(Dif < nPallets()))
        return(true);
    else
        return(false);
}   //end separador

//fn que entrega la desagregación de archivo SAP transportes detalle
vector<double> Camion::KilosPorSector(vector<Pallet>& cargaN,  vector<Familia>& FA, vector<Producto>& Prod)
{
    vector<double> Aux; //acá guardo la secuencia de pallets clasificados
    Aux.clear();
    for(unsigned int i=0; i<13; i++)
        Aux.push_back(0);
    for(unsigned int k=0; k<cargaN.size(); k++)
    {
        if(FA[cargaN[k].familia].congelado)       //se guarda en un orden
        {
            double PolloCongelado = cargaN[k].ParteSectorKilos("Pollo", Prod);
            double PavoCongelado = cargaN[k].ParteSectorKilos("Pavo", Prod);
            double CerdoCongelado = cargaN[k].ParteSectorKilos("Cerdo", Prod);
            double ElaboradoCongelado = cargaN[k].ParteSectorKilos("Elaborado", Prod);
            double HortalizasCongelado = cargaN[k].ParteSectorKilos("Hortalizas y Frutas", Prod);
            double SalmonCongelado = cargaN[k].ParteSectorKilos("Salmón", Prod);
            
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
            double Cecina = cargaN[k].ParteSectorKilos("Cecina", Prod);
            double PolloFresco = cargaN[k].ParteSectorKilos("Pollo", Prod);
            double PavoFresco = cargaN[k].ParteSectorKilos("Pavo", Prod);
            double CerdoFresco = cargaN[k].ParteSectorKilos("Cerdo", Prod);
            double SalmonFresco = cargaN[k].ParteSectorKilos("Salmón", Prod);
            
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
//fn que entrega la desagregación de archivo SAP transportes detalle
vector<double> Camion::palletsPorSector(vector<Pallet>& cargaN, vector<Familia>& FA, vector<Producto>& Prod)
{
    vector<double> Aux; //acá guardo la secuencia de pallets clasificados
    Aux.clear();
    for(unsigned int i=0; i<13; i++)
        Aux.push_back(0);
    for(unsigned int k=0; k<cargaN.size(); k++)
    {
        if(FA[cargaN[k].familia].congelado)       //se guarda en un orden
        {
            double PolloCongelado = cargaN[k].ParteSector("Pollo", Prod);
            double PavoCongelado = cargaN[k].ParteSector("Pavo", Prod);
            double CerdoCongelado = cargaN[k].ParteSector("Cerdo", Prod);
            double ElaboradoCongelado = cargaN[k].ParteSector("Elaborado", Prod);
            double HortalizasCongelado = cargaN[k].ParteSector("Hortalizas y Frutas", Prod);
            double SalmonCongelado = cargaN[k].ParteSector("Salmón", Prod);
            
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
            double Cecina = cargaN[k].ParteSector("Cecina", Prod);
            double PolloFresco = cargaN[k].ParteSector("Pollo", Prod);
            double PavoFresco = cargaN[k].ParteSector("Pavo", Prod);
            double CerdoFresco = cargaN[k].ParteSector("Cerdo", Prod);
            double SalmonFresco = cargaN[k].ParteSector("Salmón", Prod);
            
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

string Camion::print_camion()
{
    stringstream s;
    s << "CAMION (" << id_camion << ";" << stype << ";" << ocupacion  << ";" << nCajas() << ";" << TTotal << ";" << prev_edge << ";" << next_edge;
    for(unsigned int k=0; k<PalletsPorFamilia.size();k++)
        s << ";" << PalletsPorFamilia[k];
    s << ";" << nPallets() << ")";
    return s.str();
}

string Camion::print_camionDetails(vector<Producto>& Prod)
{
    stringstream s;
    s << "CAMION (" << id_camion << ";" << stype << ";" << ocupacion << ";" << nCajas() << ";" << TTotal << ";" << prev_edge << ";" << next_edge;
    for(unsigned int k=0; k<PalletsPorFamilia.size();k++)
        s << ";" << PalletsPorFamilia[k];
    s << ";" << nPallets() << ")" << endl;
    s << "Detalle de Pallets cargados" << endl;
    s << endl;
    for(unsigned int i=0; i<carga.size(); i++)
        s << carga[i].Print_pallet(Prod);
    
    return s.str();
}

// función para ordenar de más chico a más grande vector de camiones por ocupación en peso, partiendo por camiones más grandes
bool CompareCamion(const Camion &C1, const Camion &C2)
{
    return C1.capacP > C2.capacP || (C1.capacP == C2.capacP && C1.peso < C2.peso);      // para ordenar de mayor a menor en peso cargado, podría cambiarse por ocupación en número de pallets, aparentemente los resultados son parecidos
}

//funciones que se generan para ordenar dejando primero a los que tienen más pallets de una cierta familia (acá se construye para máxino de 10 familias)
bool CompareCamionF0(const Camion &C1, const Camion &C2)
{ return C1.PalletsPorFamilia[0] > C2.PalletsPorFamilia[0] || (C1.PalletsPorFamilia[0] == C2.PalletsPorFamilia[0] && (C1.capacP > C2.capacP || (C1.capacP == C2.capacP && C1.peso < C2.peso)));}
bool CompareCamionF1(const Camion &C1, const Camion &C2)
{ return C1.PalletsPorFamilia[1] > C2.PalletsPorFamilia[1] || (C1.PalletsPorFamilia[1] == C2.PalletsPorFamilia[1] && (C1.capacP > C2.capacP || (C1.capacP == C2.capacP && C1.peso < C2.peso)));}
bool CompareCamionF2(const Camion &C1, const Camion &C2)
{ return C1.PalletsPorFamilia[2] > C2.PalletsPorFamilia[2] || (C1.PalletsPorFamilia[2] == C2.PalletsPorFamilia[2] && (C1.capacP > C2.capacP || (C1.capacP == C2.capacP && C1.peso < C2.peso)));}
bool CompareCamionF3(const Camion &C1, const Camion &C2)
{ return C1.PalletsPorFamilia[3] > C2.PalletsPorFamilia[3] || (C1.PalletsPorFamilia[3] == C2.PalletsPorFamilia[3] && (C1.capacP > C2.capacP || (C1.capacP == C2.capacP && C1.peso < C2.peso)));}
bool CompareCamionF4(const Camion &C1, const Camion &C2)
{ return C1.PalletsPorFamilia[4] > C2.PalletsPorFamilia[4] || (C1.PalletsPorFamilia[4] == C2.PalletsPorFamilia[4] && (C1.capacP > C2.capacP || (C1.capacP == C2.capacP && C1.peso < C2.peso)));}
bool CompareCamionF5(const Camion &C1, const Camion &C2)
{ return C1.PalletsPorFamilia[5] > C2.PalletsPorFamilia[5] || (C1.PalletsPorFamilia[5] == C2.PalletsPorFamilia[5] && (C1.capacP > C2.capacP || (C1.capacP == C2.capacP && C1.peso < C2.peso)));}
bool CompareCamionF6(const Camion &C1, const Camion &C2)
{ return C1.PalletsPorFamilia[6] > C2.PalletsPorFamilia[6] || (C1.PalletsPorFamilia[6] == C2.PalletsPorFamilia[6] && (C1.capacP > C2.capacP || (C1.capacP == C2.capacP && C1.peso < C2.peso)));}
bool CompareCamionF7(const Camion &C1, const Camion &C2)
{ return C1.PalletsPorFamilia[7] > C2.PalletsPorFamilia[7] || (C1.PalletsPorFamilia[7] == C2.PalletsPorFamilia[7] && (C1.capacP > C2.capacP || (C1.capacP == C2.capacP && C1.peso < C2.peso)));}
bool CompareCamionF8(const Camion &C1, const Camion &C2)
{ return C1.PalletsPorFamilia[8] > C2.PalletsPorFamilia[8] || (C1.PalletsPorFamilia[8] == C2.PalletsPorFamilia[8] && (C1.capacP > C2.capacP || (C1.capacP == C2.capacP && C1.peso < C2.peso)));}
bool CompareCamionF9(const Camion &C1, const Camion &C2)
{ return C1.PalletsPorFamilia[9] > C2.PalletsPorFamilia[9] || (C1.PalletsPorFamilia[9] == C2.PalletsPorFamilia[9] && (C1.capacP > C2.capacP || (C1.capacP == C2.capacP && C1.peso < C2.peso)));}

//chequea si es posible cargar pallets congelados en la segunda etapa del viaje, treu si trae fresco, false si no
bool TraeFresco(Camion cam, vector<Familia>& FA)
{
    if(cam.carga.size() > 0)
    {
        for(unsigned int i=0; i<cam.carga.size(); i++)
        {
            if(!FA[cam.carga[i].familia].congelado)
                return(true);      // no se puede cargar este pallet en este camión
        }
    }
    return(false);
}

/*string time_to_local_date(time_t utc)
{
    time_t utc2  = utc + 3*3600;
    struct tm *now = localtime(&utc2);
    char buffer[80];
    strftime(buffer, 80, "%d/%m/%Y %I:%M%p", now);
    return string(buffer);
}*/

//me identifica donde están los camiones
struct camion_identificador
{
    int camion_id;      // id de camión identificado
    int edge_id;        // id de edge asociado a schedule de camión
    int CamArray_type;    // 1 si camion está en CamionesD, 2 si está en Camiones2, y 3 si está en CamionesS
    int CamArray_id;       // id dentro de vector de tipo definido arriba
    int CamArray_id2;       // id segunda capa en caso de ser Camiones2 o CamionesS, -1 en caso de CamionesD
    
    camion_identificador(int ci, int ei, int ct, int cid, int cid2): camion_id(ci),edge_id(ei), CamArray_type(ct), CamArray_id(cid), CamArray_id2(cid2) {}
};

struct trioProgramacion     // se reporta dos atributos
{
    int camion_id;
    time_t programacion;
    double ttotal;     //tiempo total de viaje de este camion
    bool TieneCamionFeeder;
    string NodeAdjacent;    //nodo origen o destino asociado a esta programación
    trioProgramacion() {}
    trioProgramacion(int ci, bool tf): camion_id(ci), programacion(static_cast<time_t>(-1)), ttotal(0), TieneCamionFeeder(tf), NodeAdjacent("-")  {}
    trioProgramacion(int ci, double tt, bool tf, string na): camion_id(ci), programacion(static_cast<time_t>(-1)), ttotal(tt), TieneCamionFeeder(tf), NodeAdjacent(na) {}
    string print_trio()
    {
        stringstream ss;
            ss << "[" << camion_id << "];" << programacion << ";";
        ss << endl;
        return ss.str();
    }        // end print_solution
    
};

bool CompareTrioTT(const trioProgramacion &T1, const trioProgramacion &T2) {
    return T1.ttotal > T2.ttotal;
}

bool CompareTrioP(const trioProgramacion &T1, const trioProgramacion &T2) {
    return T1.programacion < T2.programacion;
}

vector<trioProgramacion> sortTrioP(vector<trioProgramacion> x) {
    vector<trioProgramacion> xBajo;
    vector<trioProgramacion> xSobre;

    for (auto e = x.begin(); e != x.end(); e++) {
        if ((*e).TieneCamionFeeder) {
            xSobre.push_back(*e);
        } else {
            xBajo.push_back(*e);
        }
    }
    sort(xSobre.begin(), xSobre.end(), &CompareTrioTT);
    sort(xBajo.begin(), xBajo.end(), &CompareTrioTT);
    xSobre.insert(xSobre.end(), xBajo.begin(), xBajo.end());
    return xSobre;
}


// clase nodo
class Node
{
private:
    string codigo;         // string que me indica codigo del nodo
    int type;           //  VERSION ACTUAL 0 si es nodo ficticio, 1 SI ES PLANTA Y 2 SI ES CENTRO DE DISTRIBUCION
    double Latitud;     //latitud de nodo, hay que hacer transformación para computar distancia
    double Longitud;    //idem con longitud
    time_t ventanaA;
    time_t ventanaB;
    double tCarga;
    double tDescarga;
    int andenes;
    
public:
    Node(string cod, int typep, double latt, double longg, double vA, double vB, double tC, double tD, int nAnd): codigo(cod), type(typep), Latitud(latt), Longitud(longg), tCarga(tC), tDescarga(tD), andenes(nAnd) {
        if (vA >= 0) {
            ventanaA = static_cast<time_t>(vA * 3600 * 24);
        }
        else {
            ventanaA = vA;
        }
        if (vB >= 0) {
            ventanaB = static_cast<time_t>(vB * 3600 * 24);
        }
        else {
            ventanaB = vB;
        }
        if(((vB - vA) < 0) && (vA >=0) && (vB >= 0))
        {
            long vBT = 24*3600*(1 + vB);
            ventanaB = static_cast<time_t>(vBT);
            
        }
        
        Schedule0.clear();
        Schedule1.clear();
        Schedule2.clear();
        Schedule3.clear();
    }
    
    vector<trioProgramacion> Schedule0;  //programacion de camiones mismo día
    vector<trioProgramacion> Schedule1;  //programacion de camiones un día tarde
    vector<trioProgramacion> Schedule2;  //programacion de camiones dos días tarde
    vector<trioProgramacion> Schedule3;  //programacion de camiones tres días tarde
    
    vector<Prod_parts> demanda;     // desagregado por tipo de producto; vacío si es planta
    vector<Prod_parts> o1;          // output del modelo
    vector<Prod_parts> o2;          // output del modelo
    vector<Prod_parts> u;           // output del modelo
    
    string get_cod() {return codigo;}
    int get_type() {return type;}
    double Latit() {return Latitud;}
    double Longit() {return Longitud;}
    
    double getTcarga() {return tCarga;}
    double getTdescarga() {return tDescarga;}
    double getWidthTW() {return ventanaB - ventanaA;}
    time_t getVentanaB() {return ventanaB;}
    time_t getMiddleVentana() {return(ventanaA + 0.5*getWidthTW());}
    time_t getProgramacion(double delta) {return(ventanaB - floor(delta));}    //RAUL REVISAR UNIDADES
    
    double Dist(Node& n2);    //función que calcula distancia desde este noda hasta n2
    string print_node();
    string printProg_node();
    string printProg_nodeSYNTHESIS();
    int DiaProgramacion(time_t PR, bool* dentroTW);
    void OrdenaProgramaciones();
    int findCamionSchedule(int camion_id, int* pos);
    void Reasigna_schedule(double DeltaT, int camion_id);
    time_t TiempoCritico(vector<int>& cid);     //fn que entrega el tiempo crítico entre un grupo de camiones
    time_t CorrigeTiempoAsignacion(time_t TiempoSch);
};

double Node::Dist(Node& n2)
{
    const double pi = 3.141592653589793238462643383279502884;
    double lat1RAD = pi*Latit()/180;
    double long1RAD = pi*Longit()/180;
    double lat2RAD = pi*n2.Latit()/180;
    double long2RAD = pi*n2.Longit()/180;
    double dlat = lat2RAD-lat1RAD;
    double dlong = long2RAD-long1RAD;
    double a = pow(sin(0.5*dlat),2)+cos(lat1RAD)*cos(lat2RAD)*pow(sin(0.5*dlong),2);
    double c = 2*asin(sqrt(a));
    
    return(1000*RAD*c);     // entrega distancia en metros
}

int Node::DiaProgramacion(time_t PR, bool* dentroTW)
{
    double HW = 0.5*getWidthTW();
    time_t VP0 = ventanaA + HW;     //mitad de la ventana en día 0
    double Dif0 = fabs(PR-VP0);
    int id_menor = -1;
    if(Dif0 < HW)
    {
        *dentroTW = true;
        return(0);  // cae en ventana de día 0
    }
    else
    {
        time_t VP1 = ventanaA + HW + 24*3600;
        double Dif1 = fabs(PR-VP1);
        if(Dif0 < Dif1)
            id_menor = 0;
        else
            id_menor = 1;
        if(Dif1 < HW)
        {
            *dentroTW = true;
            return(1);
        }
        else
        {
            time_t VP2 = ventanaA + HW + 2*24*3600;
            double Dif2 = fabs(PR-VP2);
            if(id_menor == 0)
            {
                if(Dif2 < Dif0)
                    id_menor = 2;
            }
            else if(id_menor == 1)
            {
                if(Dif2 < Dif1)
                    id_menor = 2;
            }
            
            if(Dif2 < HW)
            {
                *dentroTW = true;
                return(2);
            }
            else
            {
                time_t VP3 = ventanaA + HW + 3*24*3600;
                double Dif3 = fabs(PR-VP3);
                
                if(id_menor == 0)
                {
                    if(Dif3 < Dif0)
                        id_menor = 3;
                }
                else if(id_menor == 1)
                {
                    if(Dif3 < Dif1)
                        id_menor = 3;
                }
                else if(id_menor == 2)
                {
                    if(Dif3 < Dif2)
                        id_menor = 3;
                }
                
                if(Dif3 < HW)
                {
                    *dentroTW = true;
                    return(3);
                }
                else
                {
                    *dentroTW = false;
                    return(id_menor);
                }
            }
        }
    }
}           // end function que encuentra el día en que ocurre esta programación

int Node::findCamionSchedule(int camion_id, int* pos)
{
    for(unsigned int k=0; k<Schedule0.size(); k++)
    {
        if(camion_id == Schedule0[k].camion_id)
        {
            *pos = k;
            return(0);
        }
    }
    for(unsigned int k=0; k<Schedule1.size(); k++)
    {
        if(camion_id == Schedule1[k].camion_id)
        {
            *pos = k;
            return(1);
        }
    }
    for(unsigned int k=0; k<Schedule2.size(); k++)
    {
        if(camion_id == Schedule2[k].camion_id)
        {
            *pos = k;
            return(2);
        }
    }
    for(unsigned int k=0; k<Schedule3.size(); k++)
    {
        if(camion_id == Schedule3[k].camion_id)
        {
            *pos = k;
            return(3);
        }
    }
    *pos = -1;
    return(-1);
}

void Node::Reasigna_schedule(double DeltaT, int camion_id)
{
    bool dentroV;
    int pos;
    int CID = findCamionSchedule(camion_id,&pos);
    if(CID == 0)
    {
        Schedule0[pos].programacion -= DeltaT;
    }
    else if (CID == 1)
    {
        Schedule1[pos].programacion -= DeltaT;
        int DIA = DiaProgramacion(Schedule1[pos].programacion, &dentroV);
        if(DIA == 0)
        {
            Schedule0.push_back(Schedule1[pos]);
            Schedule1.erase(Schedule1.begin()+pos);
        }
    }
    else if (CID == 2)
    {
        Schedule2[pos].programacion -= DeltaT;
        int DIA = DiaProgramacion(Schedule2[pos].programacion, &dentroV);
        if(DIA == 0)
        {
            Schedule0.push_back(Schedule2[pos]);
            Schedule2.erase(Schedule2.begin()+pos);
        }
        else if(DIA == 1)
        {
            Schedule1.push_back(Schedule2[pos]);
            Schedule2.erase(Schedule2.begin()+pos);
        }
    }
    else if (CID == 3)
    {
        Schedule3[pos].programacion -= DeltaT;
        int DIA = DiaProgramacion(Schedule3[pos].programacion, &dentroV);
        if(DIA == 0)
        {
            Schedule0.push_back(Schedule3[pos]);
            Schedule3.erase(Schedule3.begin()+pos);
        }
        else if(DIA == 1)
        {
            Schedule1.push_back(Schedule3[pos]);
            Schedule3.erase(Schedule3.begin()+pos);
        }
        else if(DIA == 2)
        {
            Schedule2.push_back(Schedule3[pos]);
            Schedule3.erase(Schedule3.begin()+pos);
        }
        
    }   // end else if
    
}   // end function Reasigna schedule

time_t Node::TiempoCritico(vector<int>& cid)
{
    time_t ProgCritica0 = 0;
    for(unsigned int k=0; k<cid.size(); k++)
    {
        int pos;
        time_t ProgCritica;
        int sch = findCamionSchedule(cid[k], &pos);
        if(sch == 0)
            ProgCritica = Schedule0[pos].programacion;
        else if(sch == 1)
            ProgCritica = Schedule1[pos].programacion;
        else if(sch == 2)
            ProgCritica = Schedule2[pos].programacion;
        else if(sch == 3)
            ProgCritica = Schedule3[pos].programacion;
        else
            ProgCritica = 0;
        
        if(ProgCritica > ProgCritica0)
            ProgCritica0 = ProgCritica;
    }
    return(ProgCritica0);
}

time_t Node::CorrigeTiempoAsignacion(time_t TiempoSch)
{
    int deltaT = TiempoSch % 900;
    if((deltaT == 0) || (TiempoSch == -1))
        return(TiempoSch);
    else
    {
        time_t Tcorr = TiempoSch - deltaT + 900;
        if(Tcorr > ventanaB)
        {
            int delta2 = ventanaB % 900;
            if(delta2 == 0)
                return(ventanaB);
            else
            {
                time_t Tcorr2 = ventanaB - delta2 + 900;
                return (Tcorr2);
            }
        }
        else
            return(Tcorr);
    }
}       // end fn que deja cada 15 mins los schedules

void Node::OrdenaProgramaciones()
{
    sort(Schedule0.begin(),Schedule0.end(), &CompareTrioP);
    sort(Schedule1.begin(),Schedule1.end(), &CompareTrioP);
    sort(Schedule2.begin(),Schedule2.end(), &CompareTrioP);
    sort(Schedule3.begin(),Schedule3.end(), &CompareTrioP);
}

string Node::print_node()
{
    stringstream s;
    double DeltaVentana = ventanaB - ventanaA;
    s   << "(" << codigo << ";" << type << ";" << Latitud << ";" << Longitud << ";" << ventanaA << ";" << ventanaB << ";" << DeltaVentana << ";" << tCarga << ";" << tDescarga << ")";
        return s.str();
}
                                                 
string Node::printProg_node()
{
    stringstream s;
    double DeltaVentana = ventanaB - ventanaA;
    s   << "(" << codigo << ";" << type << ";" << Latitud << ";" << Longitud << ";" << ventanaA << ";" << ventanaB << ";" << DeltaVentana << ";" << tCarga << ";" << tDescarga << ")" << endl;
        for(unsigned int k=0; k<Schedule0.size(); k++)
            s << "Sch0:" << Schedule0[k].camion_id << ";" << Schedule0[k].programacion << ";[" << Schedule0[k].TieneCamionFeeder << ":" << Schedule0[k].ttotal << "];";
        s << endl;
        for(unsigned int k=0; k<Schedule1.size(); k++)
            s << "Sch1:" << Schedule1[k].camion_id << ";" << Schedule1[k].programacion << ";[" << Schedule1[k].TieneCamionFeeder << ":" << Schedule1[k].ttotal << "];";
        s << endl;
        for(unsigned int k=0; k<Schedule2.size(); k++)
            s << "Sch2:" << Schedule2[k].camion_id << ";" << Schedule2[k].programacion << ";[" << Schedule2[k].TieneCamionFeeder << ":" << Schedule2[k].ttotal << "];";
        s << endl;
        for(unsigned int k=0; k<Schedule3.size(); k++)
            s << "Sch3:" << Schedule3[k].camion_id << ";" << Schedule3[k].programacion << ";[" << Schedule3[k].TieneCamionFeeder << ":" << Schedule3[k].ttotal << "];";
        s << endl;
    
    return s.str();
}

string Node::printProg_nodeSYNTHESIS()
{
    stringstream s;
    s   << codigo << ";" << type << ";" << ventanaA << ";" << ventanaB << ";" << tCarga << ";" << tDescarga << ";" << endl;
    s << "Sch0;";
        for(unsigned int k=0; k<Schedule0.size(); k++)
           s  << Schedule0[k].camion_id << ";" << Schedule0[k].programacion << ";" << Schedule0[k].NodeAdjacent << ";";
        s << endl;
    s << "Sch1;";
        for(unsigned int k=0; k<Schedule1.size(); k++)
           s  << Schedule1[k].camion_id << ";" << Schedule1[k].programacion << ";" << Schedule1[k].NodeAdjacent << ";";
        s << endl;
    s << "Sch2;";
        for(unsigned int k=0; k<Schedule2.size(); k++)
            s  << Schedule2[k].camion_id << ";" << Schedule2[k].programacion << ";" << Schedule2[k].NodeAdjacent << ";";
        s << endl;
    s << "Sch3;";
        for(unsigned int k=0; k<Schedule3.size(); k++)
           s << Schedule3[k].camion_id << ";" << Schedule3[k].programacion << ";" << Schedule3[k].NodeAdjacent << ";";
        s << endl;
    
    return s.str();
}


struct Edge_parts
{
    string type;        // puede ser x, x2,p,z, z2, zc, z2c y, y2, xr, zr, pr, zrc, qx, qx2, qz, qz2, qzc, qz2c, ahora tb puede ser xs, zs o ys
    string atributo;    // si es x tipo de producto segun codigo, si es p o z atributo indica la familia, si es y representa cap camion en pallets
    double amount;      // para x es double para el resto es entero
    int frescura;       // se lee nuevo atributo de frescura para el caso de los x, para el resto frescura queda por defecto en -1
    bool SuperMercado;  // true si nodo es tratado como supermercado, false si no (se hace true solo si es una x)
    double pesoCaja;    // -1 para z,y, y vale el peso por caja de este producto
    int id_camionD;     // guarda el id del camión, en caso de tratarse de la asignación del modelo desagregado, vale para x y para z solamente, default value -1
    int id_predec;      // si se trata de un link x2, y2, z2, zs, ys indica id del arco que lo precede, -1 en cualquier otro caso, -2 si se identifica predecesor
    int id_sucesor;     // si se trata de un link x2, y2, z2, zs, ys indica id del arco sucesor, -1 en cualquier otro caso, -2 si se identifica sucesor
    int id_ep;          // si hay un predecesor o un sucesor, indica en el arco correspondiente, cual es el id del edge_parts que le corresponde, -1 en cualquier otro caso
    int node_id;  // nodo asociado a arco que complementa, que puede ser predecesor o sucesor (id asociado a vector Nodos)
    int descarga;   //sólo aplica en xs y zs, y vale 1 si se descarga al final del presente arco, 2 si sigue hasta el siguiente nodo sucursal (arco aguas abajo)
    double CajasPorPallet;      //cajas por pallet, ++++++++++++ RAUL AGREGAR CRITERIO POR ESTE ITEM
    // V5.4b, solo trazabilidad. No modifica ni recalcula CajasPorPallet.
    string destino_final_anticipado;
    long long origen_edge_part; // id estable de snapshot para distinguir x de qx
    
    Edge_parts(string t, string at, double am, int fr, bool sp, double pc, int ic, int idp, int ids, int nid, int des, double cjp): type(t), atributo(at), amount(am), frescura(fr), SuperMercado(sp), pesoCaja(pc), id_camionD(ic), id_predec(idp), id_sucesor(ids), id_ep(-1), node_id(nid), descarga(des), CajasPorPallet(cjp), origen_edge_part(-1) {}
    
    void asignaPesoCaja(double pc) {pesoCaja = pc;}
    
    string print_parts()
    {
        stringstream s;
        s << "(" << type << ";" << atributo << ";" << amount << ";" << frescura << ";" << SuperMercado << ";" << pesoCaja << ";" << CajasPorPallet << ";" << id_camionD << ";" << id_predec << ";" << id_sucesor << ";" << id_ep << ";" << descarga << ")";
        return s.str();
    }
    
    bool operator< (const Edge_parts &other) const {
		bool rtn = amount > other.amount;
        if(pesoCaja > UmbralPesoCaja)
            rtn = pesoCaja > other.pesoCaja || (pesoCaja == other.pesoCaja && amount > other.amount);
		return rtn;
    }
};

bool CompareEdgeParts(const Edge_parts &E1, const Edge_parts &E2)
{
    if((E1.type == E2.type) && (E1.atributo == E2.atributo) && (E1.amount == E2.amount) && (E1.frescura == E2.frescura) && (E1.SuperMercado == E2.SuperMercado) && (E1.pesoCaja == E2.pesoCaja) && (E1.id_camionD == E2.id_camionD))
        return true;    // true si el contenido es el mismo
    else
        return false;
}

// Grupo de batches compatibles del mismo producto dentro de UNA llamada de palletizado.
// Las clases de flujo se mantienen separadas: x/qx, x2/qx2, xr/qxr y xs/qxs.
// Esta separacion ya existe estructuralmente en los vectores y filtros de la heuristica,
// y se refuerza en la clave para impedir mezclas entre rutas distintas.
struct GrupoCargaProducto
{
    string codigo_producto;
    vector<Edge_parts> batches;
    double cajas_totales;

    GrupoCargaProducto(): codigo_producto(""), cajas_totales(0) {}
    GrupoCargaProducto(string codigo): codigo_producto(codigo), cajas_totales(0) {}
};


// Bloque indivisible de un producto para la estrategia Best-Fit Decreasing V5.
// Se construye con demanda base y cuadratura del MISMO producto y contexto de ruta.
// Las porciones conservan tipo original, frescura y supermercado; dentro del bloque
// se ordenan primero x/x2/xr/xs y luego qx/qx2/qxr/qxs.
struct BloqueCargaProducto
{
    string clave_grupo;
    string codigo_producto;
    int id_producto;
    int familia;
    int orden_grupo;
    int orden_bloque;
    vector<Edge_parts> porciones;
    double cajas_totales;
    double cajas_demanda;
    double cajas_cuadratura;
    double ocupacion;
    double peso;
    double tamanio_relativo;
    bool contiene_demanda;

    BloqueCargaProducto(): clave_grupo(""), codigo_producto(""), id_producto(-1), familia(-1),
                           orden_grupo(-1), orden_bloque(-1), cajas_totales(0),
                           cajas_demanda(0), cajas_cuadratura(0), ocupacion(0), peso(0),
                           tamanio_relativo(0), contiene_demanda(false) {}
};

struct InfoCapac
{
    int camion_id;
    string stype;   //12P; 26P
    string TipoViaje;   //primario, interplanta
    string nodoOperacion;   //si es carga es el origen, si es descarga es el destino
    string tipoOperacion;   // carga si es en nodo orgien, descarga si en nodo destino
    string estado;
    string sector;
    bool separador;     //true si hay separador, false si no
    bool compartido;    //true si es un viaje compartido P-S-S
    double npallets;    //npallets asociados a este ítem
    double nkilos;      //idem pero con peso en kilos
    
    InfoCapac(int idc, string st, string tiv, string no, string to, string es, string sec, bool se, bool com, double np, double nk): camion_id(idc), stype(st), TipoViaje(tiv), nodoOperacion(no), tipoOperacion(to), estado(es), sector(sec), separador(se), compartido(com), npallets(np), nkilos(nk) {}
    
    string print_Capac()
    {
        stringstream s;
        s << camion_id << ";" << stype << ";" << TipoViaje << ";" << nodoOperacion << ";" << tipoOperacion << ";" << estado << ";" << sector << ";" << separador << ";" << compartido << ";" << npallets << ";" << nkilos << ";";
        return s.str();
    }
    
};

// clase edge
class Edge
{
private:
    int edge_id;    // id de edge en el vector de edges
    int unode;      // id nodo origen
    int dnode;      // ide nodo destino
    map<string, double> costT;
    map<string, Transporte> transportes;
    double tViaje;
    
public:
    Edge(int e, int u, int d): edge_id(e), unode(u), dnode(d) {}
    
    // variables para tramos directos
    vector<Edge_parts> x;
    vector<Edge_parts> p;
    vector<Edge_parts> z;
    vector<Edge_parts> y;
    
    //variables para tramos en dos capas (se repite esta información an arcos predecesores o antecesores, dependiendo el caso
    vector<Edge_parts> x2;
    vector<Edge_parts> p2;
    vector<Edge_parts> z2;
    vector<Edge_parts> y2;
    
    //variables qie se agregan para viajes compartidos
    vector<Edge_parts> xs;
    vector<Edge_parts> zs;
    vector<Edge_parts> ys;
    
    vector<Edge_parts> zc;
    vector<Edge_parts> z2c;
    
    // para consolidado
    vector<Edge_parts> xr;
    vector<Edge_parts> pr;
    vector<Edge_parts> zr;
    
    vector<Edge_parts> zrc;
    
    vector<vector<Pallet>> CargaD; //identifica los pallets familias 0,1,2,3,4... directos, como se cargan de producto y en que camión se mueven en este arco
    vector<vector<vector<Pallet>>> Carga2; //identifica los pallets familias 0,1,2,3,4... que se mueven en dos arcos, como se cargan de producto y en que camión se mueven en este arco. Además, se identifica el origen (o destino) del siguiente arco (nodo), por eso la dimensión adicional, con # el número de arcos conectados aguas arriba (o abajo) de este arco.
    vector<vector<vector<Pallet>>> CargaR; //identifica los pallets familias 0,1,2,3,4... que se mueven en dos arcos pero son de consolidación, como se cargan de producto y en que camión se mueven en este arco. Explicación de dimesnion adicional, idem al de arriba
    vector<vector<vector<Pallet>>> CargaS;  //idem, pero para viajes combinados, que ahora son P-S-S, CargaS[destinos(or)][familias][id_pallets]
    
    vector<Camion> CamionesD;    //camiones que sirven este par O-D en forma directa
    vector<vector<Camion>> Camiones2; //camiones definidos para viajes en dos tramos (P-P-S)
    vector<vector<Camion>> CamionesS; //camiones definidos para viajes en dos tramos (P-S-S)
    
    int getID() {return edge_id;}
    void setTViaje(double tv) { tViaje = tv; }
    double getTViaje() {return tViaje;}
    int v() { return unode;}
    int w() { return dnode;}
    double getCostT(string key) {return costT[key];}
    // Consulta sin insercion: getCostT() historico crea una entrada cero
    // cuando no encuentra el tipo de camion solicitado.
    bool buscarCostT(const string& key, double& costo) const {
        map<string,double>::const_iterator it=costT.find(key);
        if(it==costT.end())return false;
        costo=it->second;
        return true;
    }
    void setCostT(string key, double c) {costT[key] = c;}
    void setTransportes(map<string, Transporte> trans) { transportes = trans; }
    bool ArcUsed()
    { if ((x.size() == 0) && (x2.size() == 0) && (xr.size() == 0) && (xs.size() == 0))
        return(false);
      else
          return(true);
        }
    int CamionesSize()
    {return( CamionesD.size() +  Camiones2.size() +  CamionesS.size());}
    
  // FUNCIONES PARA CALCULAR INDICADORES AGREGADOS
    int fleet_size();
    int CapKilosTrucks();   //computa la capacidad de los camiones que más se repiten en este arco
    double sumUsoX(vector<Edge_parts>& xP, vector<Producto>& Prod);     //uso de kilos totales
    double sumUsoP(vector<Edge_parts>& xP, vector<Producto>& Prod);     //uso de pallets totales
    double sumYKilos(vector<Edge_parts>& yP);                         // suma de cap de kilos de camiones
    double sumYPallets(vector<Edge_parts>& yP);                       // suma de cap en pallets
    
    // En estas funciones Indicador vale 1 si proceso Camiones y CamionesD, vale 2 si proceso sólo CamionesD y vale 3 si proceso solo Camiones2
    double sumUsoX_camiones(vector<Producto>& Prod, string ProdCode, int Indicador);     // obtenidos de la carga de pallets sobre camiones en ese arco
    double sumCajasX_camiones(vector<Producto>& Prod, string ProdCode, int Indicador, bool super);             // entrega la cantidad total de cajas que se mueven en el arco
    double sumCajasX_camionesTodo(vector<Producto>& Prod, string ProdCode, int Indicador);
    double sumPallets_camiones(vector<Producto>& Prod, int Indicador);   //cuenta el número total de pallets usados, incluyendo pallet virtual requerido para emprejar congelados
    double sumUsoP_camiones(vector<Producto>& Prod, string ProdCode, int Indicador);     //uso de pallets totales
    double sumYKilos_camiones(int Indicador);                         // suma de cap de kilos de camiones
    double sumYPallets_camiones(int Indicador);                       // suma de cap en pallets
    
    double sumCosto(vector<Producto>& Prod, vector<Node>& Nodes, int Indicador);             // costos de distribución asociados a costo variable por arco.
    
    //FUNCIONES QUE ACTUALIZAN INFORMACIÓN DE PALLETS EN ARCO PREDECESOR O SUCESOR
    bool searchPallet(int idPallet, bool* r, int* i, int* j, int* k);  // busca el pallet en el arco, ya sea de consolidación (en tal caso r = true) o de paso entre dos arcos (en tal caso r = false). Los outputs i, j entregan los íncdices de ya sea Carga2 o CargaR, según bool r. Return true si la encuentra, false en otro caso
    bool searchPalletS(int idPallet, int* i, int* j, int* k);
    bool searchPalletCamion(int idPallet, int* i, int* j, int* id_vpallets); //mismo de arriba pero busca en Camiones2 (i,j), y entrega además el id en vextor de pallets dentro de Camion, return false si no lo encuentra
    bool searchPalletCamionS(int idPallet, int* i, int* j, int* id_vpallets);
    bool searchCamion(int idCamion, int* i, int* j);    //entrega posición en Camiones2, si lo encuentra
    bool searchCamionS(int idCamion, int* i, int* j);
    int searchCamionTotal(int idCamion, int* i, int* j);  //idem pero busca en Camiones y Camiones2
    void findDestinos(vector<Edge_parts>& xP, set<int>& destinos);
    void findOrigenes(vector<Camion>& cP, set<int>& origenes);
    //FUNCIONES PARA CARGAR PRODUCTOS A PALLETS Y PALLETS EN CAMIONES
    void updateCarga(vector<vector<Pallet>>& CargaP, vector<Producto>& Prod, int fam);         // se hace un update de las occupancies y se ordenan los vectores de carga segun ocup
    void asignaPesoCajaX(vector<Edge_parts>& xP, vector<Producto>& Prod);
    void consolida_carga(vector<vector<vector<Pallet>>>& CargaP, vector<vector<Pallet>>& CargaPCons, size_t NF);
    void consolida_camiones(vector<vector<Camion>>& CamionesP, vector<Camion>& CamionesPCons);
    void desconsolida_camiones(vector<vector<Camion>>& CamionesP, vector<Camion>& CamionesPCons);
    void separa_camiones(vector<Camion>& CamionesPAgregado, vector<Camion>& CamionesP, vector<Camion>& CamionesPCons);
    int createPallets(int idFirstPallet, int filtro_origen, int filtro_destino, int filtro_descarga, vector<Edge_parts>& xP, vector<Edge_parts>& zP, vector<vector<Pallet>>& CargaP, vector<Producto>& Prod, vector<Familia>& FA);       // crea los pallets de acuerdo con vector z
    bool PalletTieneProducto(Pallet& P, int idProd);
    bool PalletCompatibleCuadratura(Pallet& P, bool cuadratura);
    double RemanentePalletProducto(Pallet& P, Producto& Prod, const string& destino="");
    int BuscaPalletPreferido(vector<Pallet>& CargaP, Producto& Prod, bool cuadratura, const string& destino="");
    void ProdPallet(double Amount, int i, string type, vector<Pallet>& CargaP, Producto Prod, vector<Edge_parts>& Sobrante, int frescura, bool super, int id_pred, int id_suc, int id_ep, int node_id, int des, string destinoAnt="", long long origenEP=-1);  // fn con algoritmo que carga x de una familia en pallets disponibles, i es el próximo pallet a cargar
    void CargaAmountEP(Edge_parts xPc, vector<Producto>& Prod, vector<vector<Pallet>>& CargaP, vector<Edge_parts>& Sobrante);
    void CargaGrupoProducto(const vector<Edge_parts>& grupo, vector<Producto>& Prod, vector<vector<Pallet>>& CargaP, vector<Edge_parts>& Sobrante);
    void CargaGrupoProductoDestinoV55(const vector<Edge_parts>& grupo, vector<Producto>& Prod, vector<vector<Pallet>>& CargaP, vector<Edge_parts>& Sobrante);
    vector<BloqueCargaProducto> ConstruyeBloquesProductoBFD(const GrupoCargaProducto& grupo, int ordenGrupo, vector<Producto>& Prod, vector<Edge_parts>& Sobrante);
    bool CabeBloqueCompletoEnPallet(const BloqueCargaProducto& bloque, Pallet& pallet, vector<Producto>& Prod);
    int BuscaPalletBestFitBloque(const BloqueCargaProducto& bloque, vector<Pallet>& palletsFamilia, vector<Producto>& Prod);
    void CargaBloqueCompletoEnPallet(const BloqueCargaProducto& bloque, Pallet& pallet, vector<Producto>& Prod);
    void CargaGruposBestFitDecreasing(const vector<GrupoCargaProducto>& grupos, vector<Producto>& Prod, vector<vector<Pallet>>& CargaP, vector<Edge_parts>& Sobrante);
    int cargaPalletsProductos(int idFirstPallet, vector<Producto>& Prod, vector<Edge_parts>& xP, vector<Edge_parts>& zP, vector<vector<Pallet>>& CargaP, int filtro_origen, int filtro_destino, int filtro_descarga, vector<Edge_parts>& Sobrante, vector<Familia>& FA);    // carga los pallets a los productos
    int createCamiones(int idFirstCamion, int filtro_origen, int filtro_destino, vector<Edge_parts>& yP, vector<Camion>& CamionesP, vector<Node>& Nodes, size_t NF);
    void LoadCamiones(vector<Camion>& CamionesP, int k, vector<Pallet>& P1, int p1_id, vector<Pallet>& P2, int p2_id, vector<Producto>& Prod, vector<trioPallet>& sobranteP);
    void LoadCamionesSingle(vector<Camion>& CamionesP, int k, vector<Pallet>& P1, int p1_id, vector<Producto>& Prod, vector<trioPallet>& sobranteP, vector<Familia>& FA);
    void Carga_CongeladoV0(vector<Camion>& CamionesP, vector<Pallet>& CargaCongelados, bool HayFresco, size_t SizeCarga2, vector<trioPallet>& sobranteC, vector<Producto>& Prod);
    void Carga_CongeladoV1(vector<Camion>& CamionesP, vector<Pallet>& CargaCongelados, bool HayFresco, size_t SizeCarga2, vector<trioPallet>& sobranteC, vector<Producto>& Prod);
    void Carga_CongeladoV2(vector<Camion>& CamionesP, vector<Pallet>& CargaCongelados, bool HayFresco, size_t SizeCarga2, vector<trioPallet>& sobranteC, vector<Producto>& Prod);
    int LoadCamionesEdge(int idFirstCamion, vector<Camion>& CamionesPrevios, vector<Camion>& CamionesP, vector<vector<Pallet>>& CargaP1, vector<vector<Pallet>>& CargaP2, vector<Edge_parts>& yP, vector<Producto>& Prod, vector<Node>& Nodes, int filtro_origen, int filtro_destino, vector<Pallet>& sobranteF,bool consolidacion, vector<Familia>& FA);
    bool CheckPalletCargado(int search_idP);
    
    //funciones para cargar pallets no cargados, en camiones que estoy analizando
    void FixPalletsNoCargadosPP(vector<Camion>& CamAux, vector<Pallet>& PNC, int noptions, vector<Producto>& Prod, vector<Pallet>& sobP, vector<Familia>& FA);
    void FixPalletsNoCargadosPS(vector<Camion>& CamAux, vector<Camion>& CamCons, vector<Pallet>& PNC, int noptions, vector<Producto>& Prod, vector<Pallet>& sobP, vector<Familia>& FA);
    Pallet RemovePallet(int idCam, vector<Camion>& CamAux, bool congelado, vector<Familia>& FA);
  // fns que ajustan camiones carga congelados
    bool MovePalletC(int idCamO, int idCamD, vector<Camion>& CamAux, vector<Producto>& Prod);
    bool AjustaCamiones(vector<Camion>& CamAux, vector<Producto>& Prod);
    bool AjustaCamiones2(vector<Camion>& CamAux, vector<Producto>& Prod);   //caso de cargar camiones a tope
    void AjustaTV(vector<Node>& Nodes);
    
    //función que entrega estadística de carga en este nodo, por sector-estado
    vector<InfoCapac> DetalleAnalisisCapacidad(bool carga, vector<Node>& Nodes, vector<Producto>& Prod, vector<Familia>& FA, vector<Edge>& Edges);
    
  // IMPRIMIENDO SÍNTESIS DE RESULTADOS
    
    double Pallets_producto(string id_producto, vector<Node>& Nodes, vector<Producto>& Prod); //cuenta número de pallets de un cierto producto id_producto llegando a nodo fin de EdgeIN
    double Cajas_producto(string id_producto, vector<Node>& Nodes, vector<Producto>& Prod);    //idem pero con número de cajas
    string PalletsNoCargados(vector<Node>& Nodes, vector<Producto>& Prod);
    string PrintDetails(string IDEN, vector<Camion>& CamionesP, vector<vector<Pallet>>& CargaP, vector<Node>& Nodes, vector<Producto>& Prod);
    string PrintDetailsD(string IDEN, vector<vector<Camion>>& CamionesP, vector<vector<vector<Pallet>>>& CargaP, vector<Node>& Nodes, vector<Producto>& Prod);
    string PrintDetailsD2(string IDEN, vector<Camion>& CamionesP, vector<vector<vector<Pallet>>>& CargaP, vector<Node>& Nodes, vector<Producto>& Prod);
    string PrintDetails2(vector<Node>& Nodes, vector<Producto>& Prod);
    string PrintCarga(vector<Node>& Nodes, vector<Producto>& Prod);
    string PrintCamiones(vector<Node>& Nodes, vector<Producto>& Prod);
    string PrintCamionesDetails(vector<Node>& Nodes, vector<Producto>& Prod);
    string PrintTVHaversine(vector<Node>& Nodes);
};

int get_Edge_id(string N0, string N1, vector<Edge>& Edges, vector<Node>& Nodes)
{
    for(unsigned int k=0; k<Edges.size(); k++)
    {
        if((Nodes[Edges[k].v()].get_cod() == N0)&&(Nodes[Edges[k].w()].get_cod() == N1))
            return(k);
    }
    return(-1);     //no existe arco con esas características
}

// ==================== V5.3: TRAZABILIDAD DESTINO FINAL DE PALLET ====================
// Primera etapa de la capacidad cajas/pallet por producto-destino.
// Estas funciones RESUELVEN y AUDITAN el destino final, pero aun no cambian
// las llamadas operacionales existentes a get_CajasPallet().
struct DestinoFinalPalletInfo
{
    bool ok;
    int node_id;
    string codigo_interno;
    string clave_destino;
    vector<int> arcos_recorridos;
    string error;

    DestinoFinalPalletInfo(): ok(false), node_id(-1), codigo_interno(""), clave_destino(""), error("") {}
};

// Convierte el codigo interno (p.ej. SuT122 o Ve3200...) a la llave usada
// por dataCajasPalletDest (p.ej. T122 o 3200...).
string ClaveDestinoCajasPallet(const Node& nodo);

// Busca una copia del mismo pallet en las estructuras de carga del arco.
// Se usa para continuar la traza cuando existe next_edge.
Pallet* BuscaPalletParaSeguimiento(Edge& edge, int idPallet);

// Resuelve la sucursal/venta-directa donde el pallet finalmente se descarga.
// Respeta descarga=1/2 y sigue next_edge para P-P-S, P-S-S y consolidacion P-P.
DestinoFinalPalletInfo ResolverDestinoFinalPallet(int edgeActual, Pallet& pallet,
                                                  vector<Edge>& Edges, vector<Node>& Nodes);

int Edge::CapKilosTrucks()      //computa el peso de los camiones que más se repiten en ese arco
{
    map<string, int> kk;
    string keyMax = "";
    int valMax = 0;

    for(unsigned int i=0; i<y.size(); i++)
    {
        if(kk.find(y[i].atributo) == kk.end())
            kk[y[i].atributo]=0;
        kk[y[i].atributo]++;
    }
    
    for(unsigned int i=0; i<y2.size(); i++)
    {
        if(kk.find(y2[i].atributo) == kk.end())
            kk[y2[i].atributo]=0;
        kk[y2[i].atributo]++;
    }
    
    for(unsigned int i=0; i<ys.size(); i++)
    {
        if(kk.find(ys[i].atributo) == kk.end())
            kk[ys[i].atributo]=0;
        kk[ys[i].atributo]++;
    }

    for (auto it = kk.begin(); it != kk.end(); it++)
    {
 
        if (it->second > valMax) {
            valMax = it->second;
            keyMax = it->first;
        }
    
        else if (it->second == valMax && transportes[it->first].peso > transportes[keyMax].peso) {
                    valMax = it->second;
                    keyMax = it->first;
                }
    }

    return(transportes[keyMax].peso);
}

int Edge::fleet_size()
{
    int sum = 0;
    if(Camiones2.size() > 0)
    {
        for(unsigned int r=0; r<Camiones2.size(); r++)
        {
            if(Camiones2[r].size() > 0)
            {
                for(unsigned int m=0; m<Camiones2[r].size(); m++)
                {
                    if(Camiones2[r][m].carga.size() > 0)
                        sum++;
                }
            }
        }
    }       // end if
    
    if(CamionesD.size() > 0)
    {
        for(unsigned int r=0; r<CamionesD.size(); r++)
        {
            if(CamionesD[r].carga.size() > 0)
                sum++;
        }
    }       // end if
    
    if(CamionesS.size() > 0)
    {
        for(unsigned int r=0; r<CamionesS.size(); r++)
        {
            if(CamionesS[r].size() > 0)
            {
                for(unsigned int m=0; m<CamionesS[r].size(); m++)
                {
                    if(CamionesS[r][m].carga.size() > 0)
                        sum++;
                }
            }
        }
    }       // end if
    
    return(sum);
}

double Edge::sumUsoX(vector<Edge_parts>& xP, vector<Producto>& Prod)
{
    double sum = 0;
    if(xP.size() > 0)
    {
        for(unsigned int r=0; r<xP.size(); r++)
        {
            int Prod_id = get_Prod_id(xP[r].atributo,Prod);
            double Peso = Prod[Prod_id].get_PesoCaja();
            sum += xP[r].amount*Peso;
        }
    }       // end if
    return(sum);
}      // end sum sobre todo producto

// para cada arco suma el uso de pallets
double Edge::sumUsoP(vector<Edge_parts>& xP, vector<Producto>& Prod)
{
    double sum = 0;
    if(xP.size() > 0)
    {
        for(unsigned int r=0; r<xP.size(); r++)
        {
            int Prod_id = get_Prod_id(xP[r].atributo,Prod);
            double CajasP = Prod[Prod_id].get_CajasPallet(xP[r].destino_final_anticipado);
            sum += (double)xP[r].amount/(double)CajasP;
        }
    }       // end if
    return(sum);
}      // end sum sobre todo producto

double Edge::sumYKilos(vector<Edge_parts>& yP)
{
    double sum = 0;
    if(yP.size() > 0)
    {
        for(unsigned int r=0; r<yP.size(); r++)
            sum += yP[r].amount*transportes[yP[r].atributo].peso;
    }       // end if
    return(sum);
}      // end sum sobre todo producto

double Edge::sumYPallets(vector<Edge_parts>& yP)
{
    double sum = 0;
    if(yP.size() > 0)
    {
        for(unsigned int r=0; r<yP.size(); r++)
        {
            /*if(yP[r].atributo == "Truck2")
             sum += yP[r].amount*CapPalletsT2;
            else if(yP[r].atributo == "Truck1")
             sum += yP[r].amount*CapPalletsT1;*/
            sum += yP[r].amount*transportes[yP[r].atributo].volumen;
        }
    }       // end if
    return(sum);
}      // end sum sobre todo producto

// funciones que calculan lo mismo anterior, pero a partir de la asignación de cajas a pallets y pallets a camciones, tanto CamionesD como Camiones2
double Edge::sumUsoX_camiones(vector<Producto>& Prod, string ProdCode, int Indicador)     // obtenidos de la carga de pallets sobre camiones en ese arco, si ProdCode == "-1" significa que procesa todos los códigos. Indicador vale 1 si proceso Camiones2, CamionesS y CamionesD, vale 2 si proceso sólo CamionesD y vale 3 si proceso solo Camiones2 y CamionesS
{
    double sum = 0;
    if((Camiones2.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<Camiones2.size(); r++)
        {
            if(Camiones2[r].size() > 0)
            {
                for(unsigned int m=0; m<Camiones2[r].size(); m++)
                {
                    if(Camiones2[r][m].carga.size() > 0)
                    {
                        for(unsigned int p=0; p<Camiones2[r][m].carga.size(); p++)
                        {
                            Camiones2[r][m].carga[p].OcupPesoCuad(Prod);
                            if(ProdCode == "-1")
                                sum += Camiones2[r][m].carga[p].peso;
                            else
                            {
                                if(Camiones2[r][m].carga[p].BC.size() > 0)
                                {
                                    for(unsigned int z=0; z<Camiones2[r][m].carga[p].BC.size(); z++)
                                    {
                                        if(Camiones2[r][m].carga[p].BC[z].getProduct(Prod) == ProdCode)
                                            sum += Camiones2[r][m].carga[p].BC[z].Peso_bunch(Prod);
                                    }
                                }
                                
                            }
                            
                        }
                    }
                }
            }
           
        }
    }       // end if
    
    if((CamionesS.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<CamionesS.size(); r++)
        {
            if(CamionesS[r].size() > 0)
            {
                for(unsigned int m=0; m<CamionesS[r].size(); m++)
                {
                    if(CamionesS[r][m].carga.size() > 0)
                    {
                        for(unsigned int p=0; p<CamionesS[r][m].carga.size(); p++)
                        {
                            CamionesS[r][m].carga[p].OcupPesoCuad(Prod);
                            if(ProdCode == "-1")
                                sum += CamionesS[r][m].carga[p].peso;
                            else
                            {
                                if(CamionesS[r][m].carga[p].BC.size() > 0)
                                {
                                    for(unsigned int z=0; z<CamionesS[r][m].carga[p].BC.size(); z++)
                                    {
                                        if(CamionesS[r][m].carga[p].BC[z].getProduct(Prod) == ProdCode)
                                            sum += CamionesS[r][m].carga[p].BC[z].Peso_bunch(Prod);
                                    }
                                }
                                
                            }
                            
                        }
                    }
                }
            }
           
        }
    }       // end if
    
    if((CamionesD.size() > 0)&&(Indicador != 3))
    {
        for(unsigned int r=0; r<CamionesD.size(); r++)
        {
            if(CamionesD[r].carga.size() > 0)
            {
                for(unsigned int p=0; p<CamionesD[r].carga.size(); p++)
                {
                    CamionesD[r].carga[p].OcupPesoCuad(Prod);
                    if(ProdCode == "-1")
                        sum += CamionesD[r].carga[p].peso;
                    else
                    {
                        if(CamionesD[r].carga[p].BC.size() > 0)
                        {
                            for(unsigned int z=0; z<CamionesD[r].carga[p].BC.size(); z++)
                            {
                                if(CamionesD[r].carga[p].BC[z].getProduct(Prod) == ProdCode)
                                    sum += CamionesD[r].carga[p].BC[z].Peso_bunch(Prod);
                            }
                        }
                        
                    }
                }
            }
        }
    }       // end if
    
    return(sum);
}       // end de cómputo de peso total de pallets


double Edge::sumCajasX_camiones(vector<Producto>& Prod, string ProdCode, int Indicador, bool super)     // computa las cajas obtenidos de la carga de pallets sobre camiones en ese arco, idem al anterior para ProdCode o no (string -1). Indicador vale 1 si proceso Camiones2, CamionesS y CamionesD, vale 2 si proceso sólo CamionesD y vale 3 si proceso solo Camiones2 y CamionesS
{
    double sum = 0;
    if((Camiones2.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<Camiones2.size(); r++)
        {
            if(Camiones2[r].size() > 0)
            {
                for(unsigned int m=0; m<Camiones2[r].size(); m++)
                {
                    if(Camiones2[r][m].carga.size() > 0)
                    {
                        for(unsigned int p=0; p<Camiones2[r][m].carga.size(); p++)
                        {
                            if(ProdCode == "-1")
                                sum += Camiones2[r][m].carga[p].nCajas();
                            else
                            {
                                if(Camiones2[r][m].carga[p].BC.size() > 0)
                                {
                                    for(unsigned int z=0; z<Camiones2[r][m].carga[p].BC.size(); z++)
                                    {
                                        if(Camiones2[r][m].carga[p].BC[z].getProduct(Prod) == ProdCode)
                                        {
                                            if(super == Camiones2[r][m].carga[p].BC[z].getSuper())
                                               sum += Camiones2[r][m].carga[p].BC[z].getCajas();
                                        }
                                    }
                                }
                                
                            }
                            
                        }
                    }

                }
            }
           
        }
    }       // end if
    
    if((CamionesS.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<CamionesS.size(); r++)
        {
            if(CamionesS[r].size() > 0)
            {
                for(unsigned int m=0; m<CamionesS[r].size(); m++)
                {
                    if(CamionesS[r][m].carga.size() > 0)
                    {
                        for(unsigned int p=0; p<CamionesS[r][m].carga.size(); p++)
                        {
                            bool condD = ((CamionesS[r][m].carga[p].get_descarga() == 1)&&(CamionesS[r][m].get_prev() == -1))||((CamionesS[r][m].carga[p].get_descarga() == 2)&&(CamionesS[r][m].get_nxt() == -1));
                            
                            if(ProdCode == "-1")
                            {
                                if(condD)
                                    sum += CamionesS[r][m].carga[p].nCajas();
                            }
                            else
                            {
                                if((CamionesS[r][m].carga[p].BC.size() > 0)&&(condD))
                                {
                                    for(unsigned int z=0; z<CamionesS[r][m].carga[p].BC.size(); z++)
                                    {
                                        if(CamionesS[r][m].carga[p].BC[z].getProduct(Prod) == ProdCode)
                                        {
                                            if(super == CamionesS[r][m].carga[p].BC[z].getSuper())
                                               sum += CamionesS[r][m].carga[p].BC[z].getCajas();
                                        }
                                    }
                                }
                                
                            }
                            
                        }
                    }

                }
            }
           
        }
    }       // end if
    
    if((CamionesD.size() > 0)&&(Indicador != 3))
    {
        for(unsigned int r=0; r<CamionesD.size(); r++)
        {
            if(CamionesD[r].carga.size() > 0)
            {
                for(unsigned int p=0; p<CamionesD[r].carga.size(); p++)
                {
                    CamionesD[r].carga[p].OcupPesoCuad(Prod);
                    if(ProdCode == "-1")
                        sum += CamionesD[r].carga[p].nCajas();
                    else
                    {
                        if(CamionesD[r].carga[p].BC.size() > 0)
                        {
                            for(unsigned int z=0; z<CamionesD[r].carga[p].BC.size(); z++)
                            {
                                if(CamionesD[r].carga[p].BC[z].getProduct(Prod) == ProdCode)
                                {
                                    if(super == CamionesD[r].carga[p].BC[z].getSuper())
                                        sum += CamionesD[r].carga[p].BC[z].getCajas();
                                }
                                    
                            }
                        }
                        
                    }
                }
            }
        }
    }       // end if
    
    return(sum);
}       // end de cómputo de número de cajas totales

double Edge::sumCajasX_camionesTodo(vector<Producto>& Prod, string ProdCode, int Indicador)     // computa las cajas obtenidos de la carga de pallets sobre camiones en ese arco, idem al anterior para ProdCode o no (string -1). Indicador vale 1 si proceso Camiones2, CamionesS y CamionesD, vale 2 si proceso sólo CamionesD y vale 3 si proceso solo Camiones2 y CamionesS
{
    double sum = 0;
    if((Camiones2.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<Camiones2.size(); r++)
        {
            if(Camiones2[r].size() > 0)
            {
                for(unsigned int m=0; m<Camiones2[r].size(); m++)
                {
                    if(Camiones2[r][m].carga.size() > 0)
                    {
                        for(unsigned int p=0; p<Camiones2[r][m].carga.size(); p++)
                        {
                            if(ProdCode == "-1")
                                sum += Camiones2[r][m].carga[p].nCajas();
                            else
                            {
                                if(Camiones2[r][m].carga[p].BC.size() > 0)
                                {
                                    for(unsigned int z=0; z<Camiones2[r][m].carga[p].BC.size(); z++)
                                    {
                                        if(Camiones2[r][m].carga[p].BC[z].getProduct(Prod) == ProdCode)
                                        {
                                               sum += Camiones2[r][m].carga[p].BC[z].getCajas();
                                        }
                                    }
                                }
                                
                            }
                            
                        }
                    }

                }
            }
           
        }
    }       // end if
    
    if((CamionesS.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<CamionesS.size(); r++)
        {
            if(CamionesS[r].size() > 0)
            {
                for(unsigned int m=0; m<CamionesS[r].size(); m++)
                {
                    if(CamionesS[r][m].carga.size() > 0)
                    {
                        for(unsigned int p=0; p<CamionesS[r][m].carga.size(); p++)
                        {
                            if(ProdCode == "-1")
                                sum += CamionesS[r][m].carga[p].nCajas();
                            else
                            {
                                if(CamionesS[r][m].carga[p].BC.size() > 0)
                                {
                                    for(unsigned int z=0; z<CamionesS[r][m].carga[p].BC.size(); z++)
                                    {
                                        if(CamionesS[r][m].carga[p].BC[z].getProduct(Prod) == ProdCode)
                                        {
                                               sum += CamionesS[r][m].carga[p].BC[z].getCajas();
                                        }
                                    }
                                }
                                
                            }
                            
                        }
                    }

                }
            }
           
        }
    }       // end if
    
    if((CamionesD.size() > 0)&&(Indicador != 3))
    {
        for(unsigned int r=0; r<CamionesD.size(); r++)
        {
            if(CamionesD[r].carga.size() > 0)
            {
                for(unsigned int p=0; p<CamionesD[r].carga.size(); p++)
                {
                    CamionesD[r].carga[p].OcupPesoCuad(Prod);
                    if(ProdCode == "-1")
                        sum += CamionesD[r].carga[p].nCajas();
                    else
                    {
                        if(CamionesD[r].carga[p].BC.size() > 0)
                        {
                            for(unsigned int z=0; z<CamionesD[r].carga[p].BC.size(); z++)
                            {
                                if(CamionesD[r].carga[p].BC[z].getProduct(Prod) == ProdCode)
                                {
                                        sum += CamionesD[r].carga[p].BC[z].getCajas();
                                }
                                    
                            }
                        }
                        
                    }
                }
            }
        }
    }       // end if
    
    return(sum);
}       // end de cómputo de número de cajas totales


double Edge::sumPallets_camiones(vector<Producto>& Prod, int Indicador)     // cantidad total de pallets transportados. Indicador vale 1 si proceso Camiones2, CamionesS y CamionesD, vale 2 si proceso sólo CamionesD y vale 3 si proceso solo Camiones2 y CamionesS
{
    double sum = 0;
    if((Camiones2.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<Camiones2.size(); r++)
        {
            if(Camiones2[r].size() > 0)
            {
                for(unsigned int m=0; m<Camiones2[r].size(); m++)
                {
                    if(Camiones2[r][m].carga.size() > 0)
                    {
                        for(unsigned int p=0; p<Camiones2[r][m].carga.size(); p++)
                        {
                            Camiones2[r][m].carga[p].OcupPesoCuad(Prod);
                            if((Camiones2[r][m].carga[p].peso > 0) || (Camiones2[r][m].carga[p].getid_pallet() == -100))
                                sum++;
                        }
                            
                    }
                }
            }
           
        }
    }       // end if
    
    if((CamionesS.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<CamionesS.size(); r++)
        {
            if(CamionesS[r].size() > 0)
            {
                for(unsigned int m=0; m<CamionesS[r].size(); m++)
                {
                    if(CamionesS[r][m].carga.size() > 0)
                    {
                        for(unsigned int p=0; p<CamionesS[r][m].carga.size(); p++)
                        {
                            CamionesS[r][m].carga[p].OcupPesoCuad(Prod);
                            if((CamionesS[r][m].carga[p].peso > 0) || (CamionesS[r][m].carga[p].getid_pallet() == -100))
                                sum++;
                        }
                            
                    }
                }
            }
           
        }
    }       // end if
    
    if((CamionesD.size() > 0)&&(Indicador != 3))
    {
        for(unsigned int r=0; r<CamionesD.size(); r++)
        {
            if(CamionesD[r].carga.size() > 0)
            {
                for(unsigned int p=0; p<CamionesD[r].carga.size(); p++)
                {
                    CamionesD[r].carga[p].OcupPesoCuad(Prod);
                    if((CamionesD[r].carga[p].peso > 0) || (CamionesD[r].carga[p].getid_pallet() == -100))
                        sum++;
                }
            }
        }
    }       // end if
    
    return(sum);
}       // end de cómputo de número de cajas totales


double Edge::sumUsoP_camiones(vector<Producto>& Prod, string ProdCode, int Indicador)     //uso de pallets totales computados de la carga de los camiones. Indicador vale 1 si proceso Camiones2, CamionesS y CamionesD, vale 2 si proceso sólo CamionesD y vale 3 si proceso solo Camiones2 y CamionesS
{
    double sum = 0;
    if((Camiones2.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<Camiones2.size(); r++)
        {
            if(Camiones2[r].size() > 0)
            {
                for(unsigned int m=0; m<Camiones2[r].size(); m++)
                {
                    if(Camiones2[r][m].carga.size() > 0)
                    {
                        for(unsigned int p=0; p<Camiones2[r][m].carga.size(); p++)
                        {
                            Camiones2[r][m].carga[p].OcupPesoCuad(Prod);
                            if(ProdCode == "-1")
                                sum += Camiones2[r][m].carga[p].ocupacion;
                            else
                            {
                                if(Camiones2[r][m].carga[p].BC.size() > 0)
                                {
                                    for(unsigned int z=0; z<Camiones2[r][m].carga[p].BC.size(); z++)
                                    {
                                        if(Camiones2[r][m].carga[p].BC[z].getProduct(Prod) == ProdCode)
                                            sum += Camiones2[r][m].carga[p].BC[z].ocupBunch(Prod);
                                    }
                                }
                                
                            }
                            
                        }
                
                    }
                }
            }
           
        }
    }       // end if
    
    if((CamionesS.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<CamionesS.size(); r++)
        {
            if(CamionesS[r].size() > 0)
            {
                for(unsigned int m=0; m<CamionesS[r].size(); m++)
                {
                    if(CamionesS[r][m].carga.size() > 0)
                    {
                        for(unsigned int p=0; p<CamionesS[r][m].carga.size(); p++)
                        {
                            CamionesS[r][m].carga[p].OcupPesoCuad(Prod);
                            if(ProdCode == "-1")
                                sum += CamionesS[r][m].carga[p].ocupacion;
                            else
                            {
                                if(CamionesS[r][m].carga[p].BC.size() > 0)
                                {
                                    for(unsigned int z=0; z<CamionesS[r][m].carga[p].BC.size(); z++)
                                    {
                                        if(CamionesS[r][m].carga[p].BC[z].getProduct(Prod) == ProdCode)
                                            sum += CamionesS[r][m].carga[p].BC[z].ocupBunch(Prod);
                                    }
                                }
                                
                            }
                            
                        }
                
                    }
                }
            }
           
        }
    }       // end if
    
    if((CamionesD.size() > 0)&&(Indicador != 3))
    {
        for(unsigned int r=0; r<CamionesD.size(); r++)
        {
            if(CamionesD[r].carga.size() > 0)
            {
                for(unsigned int p=0; p<CamionesD[r].carga.size(); p++)
                {
                    CamionesD[r].carga[p].OcupPesoCuad(Prod);
                    if(ProdCode == "-1")
                        sum += CamionesD[r].carga[p].ocupacion;
                    else
                    {
                        if(CamionesD[r].carga[p].BC.size() > 0)
                        {
                            for(unsigned int z=0; z<CamionesD[r].carga[p].BC.size(); z++)
                            {
                                if(CamionesD[r].carga[p].BC[z].getProduct(Prod) == ProdCode)
                                    sum += CamionesD[r].carga[p].BC[z].ocupBunch(Prod);
                            }
                        }
                        
                    }
                }
            }
        }
    }       // end if
    
    return(sum);
}               // end UsoPallets a partir de carga de camiones

double Edge::sumYKilos_camiones(int Indicador)                        // suma de cap de kilos de camiones. Indicador vale 1 si proceso Camiones2, CamionesS y CamionesD, vale 2 si proceso sólo CamionesD y vale 3 si proceso solo Camiones2 y CamionesS
{
    double sum = 0;
    if((Camiones2.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<Camiones2.size(); r++)
        {
            if(Camiones2[r].size() > 0)
            {
                for(unsigned int m=0; m<Camiones2[r].size(); m++)
                    sum += Camiones2[r][m].capacK;
            }
           
        }
    }       // end if
    
    if((CamionesS.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<CamionesS.size(); r++)
        {
            if(CamionesS[r].size() > 0)
            {
                for(unsigned int m=0; m<CamionesS[r].size(); m++)
                    sum += CamionesS[r][m].capacK;
            }
           
        }
    }       // end if
    
    if((CamionesD.size() > 0)&&(Indicador != 3))
    {
        for(unsigned int r=0; r<CamionesD.size(); r++)
            sum += CamionesD[r].capacK;
    }       // end if
    
    return(sum);
}

double Edge::sumYPallets_camiones(int Indicador)                       // suma de cap en pallets. Indicador vale 1 si proceso Camiones2, CamionesS y CamionesD, vale 2 si proceso sólo CamionesD y vale 3 si proceso solo Camiones2 y CamionesS
{
    double sum = 0;
    if((Camiones2.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<Camiones2.size(); r++)
        {
            if(Camiones2[r].size() > 0)
            {
                for(unsigned int m=0; m<Camiones2[r].size(); m++)
                    sum += Camiones2[r][m].capacP;
            }
           
        }
    }       // end if
    
    if((CamionesS.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<CamionesS.size(); r++)
        {
            if(CamionesS[r].size() > 0)
            {
                for(unsigned int m=0; m<CamionesS[r].size(); m++)
                    sum += CamionesS[r][m].capacP;
            }
           
        }
    }       // end if
    
    if((CamionesD.size() > 0)&&(Indicador != 3))
    {
        for(unsigned int r=0; r<CamionesD.size(); r++)
            sum += CamionesD[r].capacP;
    }       // end if
    
    return(sum);
}


//Indicador vale 1 si proceso Camiones2, CamionesS y CamionesD, vale 2 si proceso sólo CamionesD y vale 3 si proceso solo Camiones2 y CamionesS
double Edge::sumCosto(vector<Producto>& Prod, vector<Node>& Nodes, int Indicador)
{
    double sumYCV = 0;
    // CÁLCULO DE COSTOS VARIABLES
    if((Camiones2.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<Camiones2.size(); r++)
        {
            if(Camiones2[r].size() > 0)
            {
                for(unsigned int m=0; m<Camiones2[r].size(); m++)
                {
//                    outPrueba << "Arco2: " << edge_id << ";" <<  costT1 << ";" << costT2 << endl;
                        
                    /*if(Camiones2[r][m].get_stype() == "Truck1")
                        sumYCV += costT1;
                    else if(Camiones2[r][m].get_stype() == "Truck2")
                        sumYCV += costT2;*/
                    sumYCV += costT[Camiones2[r][m].get_stype()];
                }
            }       // end if
        }           // end for r
    }       // end if
    
    if((CamionesS.size() > 0)&&(Indicador != 2))
    {
        for(unsigned int r=0; r<CamionesS.size(); r++)
        {
            if(CamionesS[r].size() > 0)
            {
                for(unsigned int m=0; m<CamionesS[r].size(); m++)
                {
                    sumYCV += costT[CamionesS[r][m].get_stype()];
                }
            }       // end if
        }           // end for r
    }       // end if
        
    if((CamionesD.size() > 0)&&(Indicador != 3))
    {
        for(unsigned int r=0; r<CamionesD.size(); r++)
        {
//            outPrueba << "ArcoD: " << edge_id << ";" <<  costT1 << ";" << costT2 << endl;
                
            /*if(CamionesD[r].get_stype() == "Truck1")
                sumYCV += costT1;
            else if(CamionesD[r].get_stype() == "Truck2")
                sumYCV += costT2;*/
            sumYCV += costT[CamionesD[r].get_stype()];
        }   // end for r
    }       // end if
        

    return(sumYCV);
    
}   // end SumCosto

bool Edge::searchPallet(int idPallet, bool* r, int* i, int* j, int* k)  // busca el pallet en el arco, ya sea de consolidación (en tal caso r = true) o de paso entre dos arcos (en tal caso r = false). Los outputs i, j entregan los íncdices de ya sea Carga2 o CargaR, según bool r. Return true si la encuentra, false en otro caso
{
    for(unsigned int ii=0; ii<Carga2.size(); ii++)
    {
        for(unsigned int jj=0; jj<Carga2[ii].size(); jj++)
        {
            for(unsigned int kk=0; kk<Carga2[ii][jj].size(); kk++)
            {
                if(Carga2[ii][jj][kk].getid_pallet() == idPallet)
                {
                    *r = false;
                    *i = ii;
                    *j = jj;
                    *k = kk;
                    return(true);
                }
            }
        }
    }       // end for cerrando búsqueda
    
    for(unsigned int ii=0; ii<CargaR.size(); ii++)
    {
        for(unsigned int jj=0; jj<CargaR[ii].size(); jj++)
        {
            for(unsigned int kk=0; kk<CargaR[ii][jj].size(); kk++)
            {
                if(CargaR[ii][jj][kk].getid_pallet() == idPallet)
                {
                    *r = true;
                    *i = ii;
                    *j = jj;
                    *k = kk;
                    return(true);
                }
            }
        }
    }       // end for cerrando búsqueda
    
    *r = false;
    *i = 0;
    *j = 0;
    *k = 0;
    return(false);
    
}   // end searchPallet

bool Edge::searchPalletS(int idPallet, int* i, int* j, int* k)  // busca el pallet en el arco, en CargaS (viajes combinados exclusivamente). Los outputs i, j entregan los íncdices de CargaS o. Return true si la encuentra, false en otro caso
{
    for(unsigned int ii=0; ii<CargaS.size(); ii++)
    {
        for(unsigned int jj=0; jj<CargaS[ii].size(); jj++)
        {
            for(unsigned int kk=0; kk<CargaS[ii][jj].size(); kk++)
            {
                if(CargaS[ii][jj][kk].getid_pallet() == idPallet)
                {
                    *i = ii;
                    *j = jj;
                    *k = kk;
                    return(true);
                }
            }
        }
    }       // end for cerrando búsqueda
    
    *i = 0;
    *j = 0;
    *k = 0;
    return(false);
    
}   // end searchPallet

string ClaveDestinoCajasPallet(const Node& nodo)
{
    string codigo = const_cast<Node&>(nodo).get_cod();
    if(codigo.size() > 2)
    {
        string pref = codigo.substr(0,2);
        if(pref == "Su" || pref == "Ve")
            return codigo.substr(2);
    }
    return codigo;
}

Pallet* BuscaPalletParaSeguimiento(Edge& edge, int idPallet)
{
    // Directos: normalmente no continuan, pero se incluyen por robustez.
    for(unsigned int i=0; i<edge.CargaD.size(); ++i)
        for(unsigned int j=0; j<edge.CargaD[i].size(); ++j)
            if(edge.CargaD[i][j].getid_pallet() == idPallet)
                return &edge.CargaD[i][j];

    for(unsigned int i=0; i<edge.Carga2.size(); ++i)
        for(unsigned int j=0; j<edge.Carga2[i].size(); ++j)
            for(unsigned int k=0; k<edge.Carga2[i][j].size(); ++k)
                if(edge.Carga2[i][j][k].getid_pallet() == idPallet)
                    return &edge.Carga2[i][j][k];

    for(unsigned int i=0; i<edge.CargaR.size(); ++i)
        for(unsigned int j=0; j<edge.CargaR[i].size(); ++j)
            for(unsigned int k=0; k<edge.CargaR[i][j].size(); ++k)
                if(edge.CargaR[i][j][k].getid_pallet() == idPallet)
                    return &edge.CargaR[i][j][k];

    for(unsigned int i=0; i<edge.CargaS.size(); ++i)
        for(unsigned int j=0; j<edge.CargaS[i].size(); ++j)
            for(unsigned int k=0; k<edge.CargaS[i][j].size(); ++k)
                if(edge.CargaS[i][j][k].getid_pallet() == idPallet)
                    return &edge.CargaS[i][j][k];

    // Fallback para etapas posteriores al carguio, por si la copia relevante
    // solo es facilmente ubicable dentro del camion.
    for(unsigned int i=0; i<edge.CamionesD.size(); ++i)
        for(unsigned int k=0; k<edge.CamionesD[i].carga.size(); ++k)
            if(edge.CamionesD[i].carga[k].getid_pallet() == idPallet)
                return &edge.CamionesD[i].carga[k];

    for(unsigned int i=0; i<edge.Camiones2.size(); ++i)
        for(unsigned int j=0; j<edge.Camiones2[i].size(); ++j)
            for(unsigned int k=0; k<edge.Camiones2[i][j].carga.size(); ++k)
                if(edge.Camiones2[i][j].carga[k].getid_pallet() == idPallet)
                    return &edge.Camiones2[i][j].carga[k];

    for(unsigned int i=0; i<edge.CamionesS.size(); ++i)
        for(unsigned int j=0; j<edge.CamionesS[i].size(); ++j)
            for(unsigned int k=0; k<edge.CamionesS[i][j].carga.size(); ++k)
                if(edge.CamionesS[i][j].carga[k].getid_pallet() == idPallet)
                    return &edge.CamionesS[i][j].carga[k];

    return NULL;
}

DestinoFinalPalletInfo ResolverDestinoFinalPallet(int edgeActual, Pallet& pallet,
                                                  vector<Edge>& Edges, vector<Node>& Nodes)
{
    DestinoFinalPalletInfo out;
    const int idPallet = pallet.getid_pallet();
    int edgeId = edgeActual;
    Pallet* pal = &pallet;
    set<int> visitados;

    for(unsigned int paso=0; paso<=Edges.size()+1; ++paso)
    {
        if(edgeId < 0 || edgeId >= (int)Edges.size())
        {
            out.error = "edge_actual_fuera_de_rango";
            return out;
        }
        if(visitados.find(edgeId) != visitados.end())
        {
            out.error = "ciclo_en_next_edge";
            return out;
        }
        visitados.insert(edgeId);
        out.arcos_recorridos.push_back(edgeId);

        int nodoDestino = Edges[edgeId].w();
        if(nodoDestino < 0 || nodoDestino >= (int)Nodes.size())
        {
            out.error = "nodo_destino_fuera_de_rango";
            return out;
        }

        const bool esDestinoFinal = (Nodes[nodoDestino].get_type() == 2);
        const int descarga = pal->get_descarga();
        const int next = pal->get_next_edge();

        // En P-S-S, descarga=1 manda bajar en la primera sucursal aun cuando
        // exista next_edge para otros pallets/carga del mismo viaje.
        if(descarga == 1)
        {
            if(!esDestinoFinal)
            {
                out.error = "descarga_1_en_nodo_no_destino";
                return out;
            }
            out.ok = true;
            out.node_id = nodoDestino;
            out.codigo_interno = Nodes[nodoDestino].get_cod();
            out.clave_destino = ClaveDestinoCajasPallet(Nodes[nodoDestino]);
            return out;
        }

        // Si llegamos a sucursal/venta directa, terminamos salvo el caso
        // explicito descarga=2 que debe continuar al segundo destino.
        if(esDestinoFinal && !(descarga == 2 && next != -1))
        {
            out.ok = true;
            out.node_id = nodoDestino;
            out.codigo_interno = Nodes[nodoDestino].get_cod();
            out.clave_destino = ClaveDestinoCajasPallet(Nodes[nodoDestino]);
            return out;
        }

        if(next == -1)
        {
            out.error = esDestinoFinal ? "descarga_2_sin_next_edge" : "cadena_termina_en_planta";
            return out;
        }
        if(next < 0 || next >= (int)Edges.size())
        {
            out.error = "next_edge_fuera_de_rango";
            return out;
        }

        Pallet* siguiente = BuscaPalletParaSeguimiento(Edges[next], idPallet);
        if(siguiente == NULL)
        {
            // Para el caso comun de dos tramos, el next_edge por si solo ya
            // permite identificar el destino si termina en sucursal.
            int ndNext = Edges[next].w();
            if(ndNext >= 0 && ndNext < (int)Nodes.size() && Nodes[ndNext].get_type() == 2)
            {
                out.arcos_recorridos.push_back(next);
                out.ok = true;
                out.node_id = ndNext;
                out.codigo_interno = Nodes[ndNext].get_cod();
                out.clave_destino = ClaveDestinoCajasPallet(Nodes[ndNext]);
                return out;
            }
            out.error = "pallet_no_encontrado_en_next_edge";
            return out;
        }

        edgeId = next;
        pal = siguiente;
    }

    out.error = "maximo_de_pasos_excedido";
    return out;
}

bool Edge::searchPalletCamion(int idPallet, int* i, int* j, int* id_vpallets) //mismo de arriba pero busca en Camiones2, y entrega además el id en vextor de pallets dentro de Camion, return false si no lo encuentra
{
    for(unsigned int ii=0; ii<Camiones2.size(); ii++)
    {
        for(unsigned int jj=0; jj<Camiones2[ii].size(); jj++)
        {
            for(unsigned int kk=0; kk<Camiones2[ii][jj].carga.size(); kk++)
            {
                if(Camiones2[ii][jj].carga[kk].getid_pallet() == idPallet)
                {
                        *i = ii;
                        *j = jj;
                        *id_vpallets = kk;
                        return(true);
                }
            }
        }
    }
    
    *i = 0;
    *j = 0;
    *id_vpallets = 0;
    return(false);
}                   // end searchPalletCamion

bool Edge::searchPalletCamionS(int idPallet, int* i, int* j, int* id_vpallets) //mismo de arriba pero busca en CamionesS, y entrega además el id en vextor de pallets dentro de Camion, return false si no lo encuentra
{
    for(unsigned int ii=0; ii<CamionesS.size(); ii++)
    {
        for(unsigned int jj=0; jj<CamionesS[ii].size(); jj++)
        {
            for(unsigned int kk=0; kk<CamionesS[ii][jj].carga.size(); kk++)
            {
                if(CamionesS[ii][jj].carga[kk].getid_pallet() == idPallet)
                {
                        *i = ii;
                        *j = jj;
                        *id_vpallets = kk;
                        return(true);
                }
            }
        }
    }
    
    *i = 0;
    *j = 0;
    *id_vpallets = 0;
    return(false);
}                   // end searchPalletCamion

bool Edge::searchCamion(int idCamion, int* i, int* j)    //entrega posición en Camiones2, si lo encuentra
{
    if(Camiones2.size()>0)
    {
        for(unsigned int ii=0; ii<Camiones2.size(); ii++)
        {
            for(unsigned int jj=0; jj<Camiones2[ii].size(); jj++)
            {
                if(idCamion == Camiones2[ii][jj].get_idc())
                {
                    *i = ii;
                    *j = jj;
                    return(true);
                }
            }
        }
    }
  
    *i = 0;
    *j = 0;
    return(false);
    
}       // end search Camion

bool Edge::searchCamionS(int idCamion, int* i, int* j)    //entrega posición en CamionesS, si lo encuentra
{
    if(CamionesS.size()>0)
    {
        for(unsigned int ii=0; ii<CamionesS.size(); ii++)
        {
            for(unsigned int jj=0; jj<CamionesS[ii].size(); jj++)
            {
                if(idCamion == CamionesS[ii][jj].get_idc())
                {
                    *i = ii;
                    *j = jj;
                    return(true);
                }
            }
        }
    }
  
    *i = 0;
    *j = 0;
    return(false);
    
}       // end search CamionS

//busca el camión en CamionesD, Camiones2 o CamionesS, donde lo encuentre
int Edge::searchCamionTotal(int idCamion, int* i, int* j)    //entrega posición en CamionesD o Camiones 2, si lo encuentra en CamionesD, *j = NULL. Return 0 si no encuentra, 1 si encuentra en CamionesD, 2 si lo encuentra en Camiones2 y 3 si lo encuentra en CamionesS
{
    if(CamionesD.size()>0)
    {
        for(unsigned int ii=0; ii<CamionesD.size(); ii++)
        {
            if(idCamion == CamionesD[ii].get_idc())
            {
                *i = ii;
                *j = 0;
                return(1);
            }
        }
    }       // en if si existe CamionesD
    
    if(Camiones2.size()>0)
    {
        for(unsigned int ii=0; ii<Camiones2.size(); ii++)
        {
            if(Camiones2[ii].size()>0)
            {
                for(unsigned int jj=0; jj<Camiones2[ii].size(); jj++)
                {
                    if(idCamion == Camiones2[ii][jj].get_idc())
                    {
                        *i = ii;
                        *j = jj;
                        return(2);
                    }
                }
            }
        }
    }
    
    if(CamionesS.size()>0)
    {
        for(unsigned int ii=0; ii<CamionesS.size(); ii++)
        {
            if(CamionesS[ii].size()>0)
            {
                for(unsigned int jj=0; jj<CamionesS[ii].size(); jj++)
                {
                    if(idCamion == CamionesS[ii][jj].get_idc())
                    {
                        *i = ii;
                        *j = jj;
                        return(3);
                    }
                }
            }
        }
    }
    
    
    *i = 0;
    *j = 0;
    return(0);
    
}       // end search Camion

// función para recorrer x2 y xR desde un arco PLanta a PLanta
void Edge::findDestinos(vector<Edge_parts>& xP, set<int>& destinos)
{
    destinos.clear();
    for(unsigned int k=0; k<xP.size(); k++)
    {
        set<int>::iterator setIter = destinos.find(xP[k].id_sucesor);
        if(setIter == destinos.end())
            destinos.insert(xP[k].id_sucesor);
        
        
        
    }    
}       // end findDestinos

// función para recorrer x2 y xR desde un arco PLanta a PLanta
void Edge::findOrigenes(vector<Camion>& cP, set<int>& origenes)
{
    origenes.clear();
    for(unsigned int k=0; k<cP.size(); k++)
    {
        set<int>::iterator setIter = origenes.find(cP[k].get_prev());
        if(setIter == origenes.end())
            origenes.insert(cP[k].get_prev());
    }
}       // end findDestinos

vector<Pallet> sortCPs(vector<Pallet> cp, bool(*fSort)(const Pallet &, const Pallet &)) {
	vector<Pallet> cp0, cp1, cpEmtre01;
	for (unsigned int i = 0; i < cp.size(); i++) {
		if (cp[i].CUAD == 0) {
			cp0.push_back(cp[i]);
		}
		else if (cp[i].CUAD == 1) {
			cp1.push_back(cp[i]);
		}
		else {
			cpEmtre01.push_back(cp[i]);
		}
	}
	sort(cp0.begin(), cp0.end(), fSort);
	sort(cp1.begin(), cp1.end(), fSort);
	sort(cpEmtre01.begin(), cpEmtre01.end(), fSort);
	cp0.insert(cp0.end(), cpEmtre01.begin(), cpEmtre01.end());
	cp0.insert(cp0.end(), cp1.begin(), cp1.end());
	return cp0;
}

void Edge::updateCarga(vector<vector<Pallet>>& CargaP, vector<Producto>& Prod, int fam)
{
    if(CargaP[fam].size() > 0)
    {
        for(unsigned int i = 0; i < CargaP[fam].size(); i++)
            CargaP[fam][i].OcupPesoCuad(Prod);

        if(ORDENAR_PALLETS_POR_OCUPACION)
            CargaP[fam] = sortCPs(CargaP[fam], &CompareOcup);
    }
    
}  // end updateCarga

void Edge::asignaPesoCajaX(vector<Edge_parts>& xP, vector<Producto>& Prod)
{
    for(unsigned int i=0; i<xP.size(); i++)
    {
        int prod_id = get_Prod_id(xP[i].atributo, Prod);
        double pc = Prod[prod_id].get_PesoCaja();
        xP[i].asignaPesoCaja(pc);
    }
}       // end AsignaPesoCajaX

void Edge::consolida_carga(vector<vector<vector<Pallet>>>& CargaP, vector<vector<Pallet>>& CargaPCons, size_t NF)
{
    CargaPCons.clear();
    CargaPCons.resize(CargaPCons.size() + NF);       // se diferencia solo por familia para asignar
    for(unsigned int k=0; k<CargaP.size(); k++)
    {
        for(unsigned int m=0; m < CargaP[k].size(); m++)
        {
            for(unsigned int l=0; l < CargaP[k][m].size(); l++)
            {
                CargaPCons[m].push_back(CargaP[k][m][l]);
            }
        }
        
    }       // end for por destino u origen, sea como esté agregado
}

void Edge::consolida_camiones(vector<vector<Camion>>& CamionesP, vector<Camion>& CamionesPCons)
{
    CamionesPCons.clear();
    if(CamionesP.size()>0)
    {
        for(unsigned int m=0; m < CamionesP.size(); m++)
            for(unsigned int l=0; l < CamionesP[m].size(); l++)
                CamionesPCons.push_back(CamionesP[m][l]);
    }
}

void Edge::desconsolida_camiones(vector<vector<Camion>>& CamionesP, vector<Camion>& CamionesPCons)
{
    CamionesP.clear();
    
    set<int> origenes;
    set<int>::iterator it;
    findOrigenes(CamionesPCons, origenes);
    
    if(origenes.size()>0)
    {
        CamionesP.resize(CamionesP.size() + origenes.size());
        int j=0;
        for (it=origenes.begin(); it!=origenes.end(); ++it)
        {
            for(unsigned int k=0; k< CamionesPCons.size(); k++)
            {
                if(CamionesPCons[k].get_prev() == *it)
                    CamionesP[j].push_back(CamionesPCons[k]);
            }
            j++;
        }
    }
}       // end función que desconsolida los caiones ya cargados

//separa CamionesPAgregado en los directos, que los pone en CamionesP de los y2, que quedan en CamionesPCons
void Edge::separa_camiones(vector<Camion>& CamionesPAgregado, vector<Camion>& CamionesP, vector<Camion>& CamionesPCons)
{
    CamionesP.clear();
    CamionesPCons.clear();
    for(unsigned int k=0; k<CamionesPAgregado.size(); k++)
    {
        if((CamionesPAgregado[k].get_prev() == -1)&&(CamionesPAgregado[k].get_nxt() == -1))
            CamionesP.push_back(CamionesPAgregado[k]);
        else
            CamionesPCons.push_back(CamionesPAgregado[k]);
    }
    CamionesPAgregado.clear();
}

//**************************** CREANDO LOS PALLETS DE CADA FAMILIA ***********************
int Edge::createPallets(int idFirstPallet, int filtro_origen, int filtro_destino, int filtro_descarga, vector<Edge_parts>& xP, vector<Edge_parts>& zP, vector<vector<Pallet>>& CargaP, vector<Producto>& Prod, vector<Familia>& FA)
{
    size_t NF = FA.size();
    CargaP.clear();
    CargaP.resize(CargaP.size() + NF);             //crea un vector de pallets por familia que son en total NF
    
    int kk = idFirstPallet;
    if(zP.size()>0)
    {
        for(unsigned int i=0; i<zP.size(); i++)
        {
            bool cond = false;
            if((zP[i].id_predec == -1)||(zP[i].id_predec == filtro_origen))
            {
                if((zP[i].id_sucesor == -1)||(zP[i].id_sucesor == filtro_destino))
                {
                    if(zP[i].descarga == filtro_descarga) //sólo se activa en viajes P-P-Szs
                        cond = true;
                }
            }
            
            if(cond)
            {
                for(unsigned int m=0; m<NF; m++)
                {
                    if(stoi(zP[i].atributo) == FA[m].get_id())
                    {
                        int TotalP = (int)zP[i].amount; // z está en pallets totales
                        
                        for(unsigned int j=0; j<TotalP; j++)
                        {
                            CargaP[m].push_back(Pallet(kk,m,zP[i].id_predec,zP[i].id_sucesor, zP[i].descarga));
                            kk++;
                        }
                    }
                }       // end for recorriendo todas las familias
                
            }   // end if cond
            
        }   // end for
        
        // escribiendo los pesos de caja en los xP
        asignaPesoCajaX(xP,Prod);
        
    }// END IF
    return(kk);
}                   // end createPallets()

//******************* ALGORITMOS QUE CARGAN PRODUCTOS A PALLETS ***************************
//*************************************************************++************************
// FUNCIONES AUXILIARES

bool Edge::PalletTieneProducto(Pallet& P, int idProd)
{
    for(unsigned int i = 0; i < P.BC.size(); i++)
    {
        if(P.BC[i].get_idP() == idProd)
            return true;
    }

    return false;
}

bool Edge::PalletCompatibleCuadratura(Pallet& P, bool cuadratura)
{
    if(P.BC.size() == 0)
        return true;

    for(unsigned int i = 0; i < P.BC.size(); i++)
    {
        if((bool)P.BC[i].getCUAD() != cuadratura)
            return false;
    }

    return true;
}

// V5.5a: compute remaining boxes from independent fractional occupancy and actual
// pallet weight, with the FINAL destination of the incoming batch.
double Edge::RemanentePalletProducto(Pallet& P, Producto& Prod, const string& destino)
{
    const double EPS = 1e-9;
    const double cpp = Prod.get_CajasPallet(destino);
    if(cpp <= EPS) return 0;
    const double capK = Factor * CapKilosTrucks();
    const double libreVol = max(0.0, 1.0 - P.ocupacion) * cpp;
    const double pesoCaja = Prod.get_PesoCaja();
    const double libreKg = capK - P.peso;
    const double librePeso = pesoCaja > EPS ? max(0.0, libreKg) / pesoCaja : libreVol;
    double rem = min(libreVol, librePeso);
    if(cajas_enteras) rem = floor(rem + EPS);
    return max(0.0, rem);
}

int Edge::BuscaPalletPreferido(vector<Pallet>& CargaP, Producto& Prod, bool cuadratura, const string& destino)
{
    int idProd = Prod.getid();

    int mejorMismoProducto = -1;
    int mejorMismaFamiliaOcupado = -1;
    int mejorVacio = -1;

    double mejorOcupMismoProducto = -1;
    double mejorOcupMismaFamilia = -1;

    for(unsigned int i = 0; i < CargaP.size(); i++)
    {
        double rem = RemanentePalletProducto(CargaP[i], Prod, destino);

        if(rem <= 0)
            continue;

        // No se filtra por cuadratura: x y qx pueden compartir pallet si hay capacidad.
        // La prioridad x sobre qx se controla en cargaPalletsProductos(), cargando primero demanda.
        if(PalletTieneProducto(CargaP[i], idProd))
        {
            if(CargaP[i].ocupacion > mejorOcupMismoProducto)
            {
                mejorOcupMismoProducto = CargaP[i].ocupacion;
                mejorMismoProducto = i;
            }
        }
        else if(CargaP[i].BC.size() > 0)
        {
            if(CargaP[i].ocupacion > mejorOcupMismaFamilia)
            {
                mejorOcupMismaFamilia = CargaP[i].ocupacion;
                mejorMismaFamiliaOcupado = i;
            }
        }
        else
        {
            if(mejorVacio == -1)
                mejorVacio = i;
        }
    }

    if(mejorMismoProducto != -1)
        return mejorMismoProducto;

    if(mejorMismaFamiliaOcupado != -1)
        return mejorMismaFamiliaOcupado;

    return mejorVacio;
}

void Edge::ProdPallet(double Amount, int i, string type, vector<Pallet>& CargaP,Producto Prod, vector<Edge_parts>& Sobrante, int frescura,bool super, int id_pred, int id_suc, int id_ep,int node_id, int des, string destinoAnt, long long origenEP)
{
    bool cuadratura = false;

    if((type == "qx") || (type == "qx2") || (type == "qxr") || (type == "qxs"))
        cuadratura = true;

    if(Amount <= 0)
        return;

    int idPallet = BuscaPalletPreferido(CargaP, Prod, cuadratura, destinoAnt);

    if(idPallet == -1)
    {
        double cpp = Prod.get_CajasPallet(destinoAnt);

        Sobrante.push_back(
            Edge_parts(type, Prod.get_code(), Amount, frescura, super,
                       Prod.get_PesoCaja(), -1, id_pred, id_suc,
                       node_id, des, cpp)
        );

        Sobrante.back().id_ep = id_ep;
        Sobrante.back().destino_final_anticipado=destinoAnt;
        Sobrante.back().origen_edge_part=origenEP;
        return;
    }

    double Remanente = RemanentePalletProducto(CargaP[idPallet], Prod, destinoAnt);

    if(Remanente <= 0)
    {
        double cpp = Prod.get_CajasPallet(destinoAnt);

        Sobrante.push_back(
            Edge_parts(type, Prod.get_code(), Amount, frescura, super,
                       Prod.get_PesoCaja(), -1, id_pred, id_suc,
                       node_id, des, cpp)
        );

        Sobrante.back().id_ep = id_ep;
        Sobrante.back().destino_final_anticipado=destinoAnt;
        Sobrante.back().origen_edge_part=origenEP;
        return;
    }

    if(Amount > Remanente)
    {
        CargaP[idPallet].BC.push_back(
            Bunch_cajas(Prod.getid(), Remanente, frescura, super, cuadratura, des, type, destinoAnt, origenEP)
        );

        // Occupancy is recomputed from the actual bunch; a weight-bound pallet
        // may still have fractional volume available.
        CargaP[idPallet].ocupacion += Remanente / Prod.get_CajasPallet(destinoAnt);
        CargaP[idPallet].peso += Remanente * Prod.get_PesoCaja();

        double DeltaPorCargar = Amount - Remanente;

        ProdPallet(DeltaPorCargar, 0, type, CargaP, Prod, Sobrante,
                   frescura, super, id_pred, id_suc, id_ep, node_id, des, destinoAnt, origenEP);
    }
    else
    {
        CargaP[idPallet].BC.push_back(
            Bunch_cajas(Prod.getid(), Amount, frescura, super, cuadratura, des, type, destinoAnt, origenEP)
        );
    }
}      // end ProdPallet

vector<Edge_parts> sortXs(vector<Edge_parts> x) {
	vector<Edge_parts> xBajo;
	vector<Edge_parts> xSobre;

	for (auto e = x.begin(); e != x.end(); e++) {
		if ((*e).pesoCaja > UmbralPesoCaja) {
			xSobre.push_back(*e);
		} else {
			xBajo.push_back(*e);
		}
	}
	sort(xSobre.begin(), xSobre.end());
	sort(xBajo.begin(), xBajo.end());
	xSobre.insert(xSobre.end(), xBajo.begin(), xBajo.end());
	return xSobre;
}

// V5.5d2: Ordenar por capacidad EFECTIVA (ya sincronizada con destino
// final), sin convertir double a int. La conversion anterior podia
// confundir dos capacidades distintas dentro del mismo grupo.
vector<Edge_parts> sortXsCajaPallets(vector<Edge_parts> x, bool ascendente) {
    map<double, vector<Edge_parts> > grupos;
    for(size_t i=0; i<x.size(); ++i) grupos[x[i].CajasPorPallet].push_back(x[i]);
    vector<Edge_parts> resultado;
    if(ascendente) {
        for(map<double, vector<Edge_parts> >::iterator it=grupos.begin(); it!=grupos.end(); ++it) {
            vector<Edge_parts> ordenados=sortXs(it->second);
            resultado.insert(resultado.end(), ordenados.begin(), ordenados.end());
        }
    } else {
        for(map<double, vector<Edge_parts> >::reverse_iterator it=grupos.rbegin(); it!=grupos.rend(); ++it) {
            vector<Edge_parts> ordenados=sortXs(it->second);
            resultado.insert(resultado.end(), ordenados.begin(), ordenados.end());
        }
    }
    return resultado;
}

vector<Edge_parts> sortXsCUAD(vector<Edge_parts> x) {
	vector<Edge_parts> xConCUAD;
	vector<Edge_parts> xSinCUAD;

	for (auto e = x.begin(); e != x.end(); e++) {
		if ((*e).type[0] == 'q') {
			xConCUAD.push_back(*e);
		}
		else {
			xSinCUAD.push_back(*e);
		}
	}
	vector<Edge_parts> xSinCUADSort = sortXsCajaPallets(xSinCUAD, Ascendente);// sortXs(xSinCUAD);
	vector<Edge_parts> xConCUADSort = sortXsCajaPallets(xConCUAD, Ascendente);// sortXs(xConCUAD);
	xSinCUADSort.insert(xSinCUADSort.end(), xConCUADSort.begin(), xConCUADSort.end());
	return xSinCUADSort;
}


bool EsBatchCuadratura(const Edge_parts& x)
{
    return (!x.type.empty() && x.type[0] == 'q');
}

vector<Edge_parts> demandaAntesCuadraturaStable(vector<Edge_parts> x)
{
    vector<Edge_parts> xDemanda;
    vector<Edge_parts> xCuadratura;

    for(auto e = x.begin(); e != x.end(); e++)
    {
        if(EsBatchCuadratura(*e))
            xCuadratura.push_back(*e);
        else
            xDemanda.push_back(*e);
    }

    xDemanda.insert(xDemanda.end(), xCuadratura.begin(), xCuadratura.end());
    return xDemanda;
}

// Carga todos los batches del mismo producto como una unidad de decision.
// Selecciona el menor numero posible de pallets segun el espacio disponible actual.
// Si todo el producto cabe en un pallet, no se reparte en varios pallets parcialmente vacios.
// Carga estricta producto-primero.
// Regla: un producto no puede usar mas pallets que su minimo teorico calculado
// con la capacidad efectiva de un pallet vacio (volumen y peso).
// Si el producto no cabe completamente dentro de ese numero de pallets,
// se carga la mayor cantidad posible en esos pallets y el resto queda en Sobrante.
// Los pallets seleccionados se llenan consecutivamente: todos salvo el ultimo
// quedan saturados para ese producto antes de abrir el siguiente.
// V5.5a: per-destination mixed-capacity product packer for groups with exceptions.
// Keep original demand before quadratura, never mix families, and limit the product
// to its theoretical minimum of pallets measured by fractional occupancy and weight.
void Edge::CargaGrupoProductoDestinoV55(const vector<Edge_parts>& grupo,
                                        vector<Producto>& Prod,
                                        vector<vector<Pallet>>& CargaP,
                                        vector<Edge_parts>& Sobrante)
{
    const double EPS=1e-9;
    if(grupo.empty()) return;
    int idP=get_Prod_id(grupo[0].atributo,Prod);
    if(idP<0) return;
    int fam=Prod[idP].get_familia();
    if(fam<0 || fam>=(int)CargaP.size() || CargaP[fam].empty())
    {
        Sobrante.insert(Sobrante.end(),grupo.begin(),grupo.end());
        return;
    }
    const double capPesoKg=Factor*CapKilosTrucks();
    double totalFraccion=0,totalKg=0;
    for(size_t b=0;b<grupo.size();++b)
    {
        double cpp=Prod[idP].get_CajasPallet(grupo[b].destino_final_anticipado);
        if(cpp<=EPS) {Sobrante.insert(Sobrante.end(),grupo.begin(),grupo.end()); return;}
        totalFraccion+=grupo[b].amount/cpp;
        totalKg+=grupo[b].amount*Prod[idP].get_PesoCaja();
    }
    double minTeorico=max(totalFraccion,capPesoKg>EPS ? totalKg/capPesoKg : totalFraccion);
    int nPallets=max(1,(int)ceil(minTeorico-EPS));
    struct Libre {int idx; double fraccion; double kg; bool mismo; bool ocupado;};
    vector<Libre> candidatos;
    for(size_t p=0;p<CargaP[fam].size();++p)
    {
        Pallet& pal=CargaP[fam][p];
        pal.OcupPesoCuad(Prod);
        double fv=max(0.0,1.0-pal.ocupacion),fw=max(0.0,capPesoKg-pal.peso);
        if(fv<=EPS || fw<=EPS) continue;
        candidatos.push_back({(int)p,fv,fw,PalletTieneProducto(pal,idP),!pal.BC.empty()});
    }
    // Reserve the largest physically available spaces first so 1-box special
    // destinations can occupy one complete empty pallet if one is available.
    stable_sort(candidatos.begin(),candidatos.end(),[](const Libre& a,const Libre& b){
        if(fabs(a.fraccion-b.fraccion)>1e-9) return a.fraccion>b.fraccion;
        if(fabs(a.kg-b.kg)>1e-9) return a.kg>b.kg;
        if(a.mismo!=b.mismo) return a.mismo>b.mismo;
        if(a.ocupado!=b.ocupado) return a.ocupado>b.ocupado;
        return a.idx<b.idx;
    });
    if((int)candidatos.size()>nPallets) candidatos.resize(nPallets);
    vector<Edge_parts> ordenados;
    for(size_t b=0;b<grupo.size();++b)
        if(grupo[b].type.empty() || grupo[b].type[0]!='q') ordenados.push_back(grupo[b]);
    for(size_t b=0;b<grupo.size();++b)
        if(!grupo[b].type.empty() && grupo[b].type[0]=='q') ordenados.push_back(grupo[b]);
    // Within demand/quadratura tiers, place the more demanding destination
    // fraction first (smaller CPP); do not change any box provenance.
    stable_sort(ordenados.begin(),ordenados.end(),[&](const Edge_parts& a,const Edge_parts& b){
        bool qa=!a.type.empty()&&a.type[0]=='q',qb=!b.type.empty()&&b.type[0]=='q';
        if(qa!=qb) return !qa;
        return Prod[idP].get_CajasPallet(a.destino_final_anticipado)
              <Prod[idP].get_CajasPallet(b.destino_final_anticipado);
    });
    for(size_t b=0;b<ordenados.size();++b)
    {
        const Edge_parts& ep=ordenados[b];
        double pendiente=ep.amount;
        double cpp=Prod[idP].get_CajasPallet(ep.destino_final_anticipado);
        const double pc=Prod[idP].get_PesoCaja();
        for(size_t p=0;p<candidatos.size() && pendiente>EPS;++p)
        {
            Libre& libre=candidatos[p];
            double maxVol=libre.fraccion*cpp;
            double maxKg=pc>EPS ? libre.kg/pc : pendiente;
            double cajas=min(pendiente,min(maxVol,maxKg));
            if(cajas_enteras) cajas=floor(cajas+EPS);
            if(cajas<=EPS) continue;
            Pallet& pal=CargaP[fam][libre.idx];
            pal.BC.push_back(Bunch_cajas(idP,cajas,ep.frescura,ep.SuperMercado,
                                         !ep.type.empty()&&ep.type[0]=='q',ep.descarga,
                                         ep.type,ep.destino_final_anticipado,ep.origen_edge_part));
            pal.ActualizaDestinoAnticipado();
            libre.fraccion=max(0.0,libre.fraccion-cajas/cpp);
            libre.kg=max(0.0,libre.kg-cajas*pc);
            pendiente-=cajas;
        }
        if(pendiente>EPS)
        {
            Edge_parts sob=ep;
            sob.amount=pendiente;
            Sobrante.push_back(sob);
        }
    }
    for(size_t p=0;p<candidatos.size();++p)
        CargaP[fam][candidatos[p].idx].OcupPesoCuad(Prod);
}

void Edge::CargaGrupoProducto(const vector<Edge_parts>& grupo, vector<Producto>& Prod,
                              vector<vector<Pallet>>& CargaP, vector<Edge_parts>& Sobrante)
{
    if(grupo.size() == 0)
        return;

    int idP = get_Prod_id(grupo[0].atributo, Prod);
    if(idP < 0)
        return;

    int Fam = Prod[idP].get_familia();
    updateCarga(CargaP, Prod, Fam);

    // Dentro del mismo producto y clase de flujo se carga primero demanda base
    // y luego cuadratura: x antes de qx, xr antes de qxr, etc.
    vector<Edge_parts> batchesOrdenados;
    for(unsigned int i=0; i<grupo.size(); i++)
        if(grupo[i].type.empty() || grupo[i].type[0] != 'q')
            batchesOrdenados.push_back(grupo[i]);
    for(unsigned int i=0; i<grupo.size(); i++)
        if(!grupo[i].type.empty() && grupo[i].type[0] == 'q')
            batchesOrdenados.push_back(grupo[i]);

    double total = 0;
    for(unsigned int i=0; i<batchesOrdenados.size(); i++)
        total += batchesOrdenados[i].amount;

    const double EPS = 1e-9;
    if(total <= EPS)
        return;

    if(Fam < 0 || Fam >= (int)CargaP.size() || CargaP[Fam].size() == 0)
    {
        for(unsigned int i=0; i<batchesOrdenados.size(); i++)
            Sobrante.push_back(batchesOrdenados[i]);
        return;
    }

    // V5.5a: when a group has several destination capacities, the minimum
    // pallets is computed from summed fractional occupation, not total boxes.
    // The separate path below conserves batch destination and demand priority.
    bool capacidadesMultiples=false;
    for(size_t i=0;i<batchesOrdenados.size();++i)
        if(fabs(Prod[idP].get_CajasPallet(batchesOrdenados[i].destino_final_anticipado)
                - Prod[idP].get_CajasPallet(batchesOrdenados[0].destino_final_anticipado)) > 1e-9)
            capacidadesMultiples=true;
    if(capacidadesMultiples || Prod[idP].tiene_CajasPalletDestino(batchesOrdenados[0].destino_final_anticipado))
    {
        CargaGrupoProductoDestinoV55(batchesOrdenados, Prod, CargaP, Sobrante);
        return;
    }

    // Capacidad efectiva de un pallet vacio para este producto.
    double capVolumen = Prod[idP].get_CajasPallet(batchesOrdenados[0].destino_final_anticipado);
    double capPesoKg = Factor * CapKilosTrucks();
    double capPorPeso = (Prod[idP].get_PesoCaja() > EPS)
                      ? capPesoKg / Prod[idP].get_PesoCaja()
                      : capVolumen;
    double capEfectiva = min(capVolumen, capPorPeso);
    if(cajas_enteras)
        capEfectiva = floor(capEfectiva + EPS);

    if(capEfectiva <= EPS)
    {
        for(unsigned int i=0; i<batchesOrdenados.size(); i++)
            Sobrante.push_back(batchesOrdenados[i]);
        return;
    }

    int minimoPallets = (int)ceil((total - EPS) / capEfectiva);
    if(minimoPallets < 1)
        minimoPallets = 1;

    struct CandidatoPalletEstricto
    {
        int idx;
        double rem;
        bool mismoProducto;
        bool ocupado;
        CandidatoPalletEstricto(int i, double r, bool m, bool o)
            : idx(i), rem(r), mismoProducto(m), ocupado(o) {}
    };

    vector<CandidatoPalletEstricto> candidatos;
    vector<double> remanentes(CargaP[Fam].size(), 0.0);

    for(unsigned int i=0; i<CargaP[Fam].size(); i++)
    {
        double rem = RemanentePalletProducto(CargaP[Fam][i], Prod[idP]);
        remanentes[i] = rem;
        if(rem > EPS)
        {
            candidatos.push_back(CandidatoPalletEstricto(
                (int)i, rem,
                PalletTieneProducto(CargaP[Fam][i], idP),
                CargaP[Fam][i].BC.size() > 0));
        }
    }

    if(candidatos.size() == 0)
    {
        for(unsigned int i=0; i<batchesOrdenados.size(); i++)
            Sobrante.push_back(batchesOrdenados[i]);
        return;
    }

    // Para garantizar la mayor capacidad posible usando como maximo el minimo
    // teorico de pallets, se parte con los pallets de mayor remanente.
    stable_sort(candidatos.begin(), candidatos.end(),
        [](const CandidatoPalletEstricto& A, const CandidatoPalletEstricto& B)
        {
            const double EPSL = 1e-9;
            if(fabs(A.rem - B.rem) > EPSL)
                return A.rem > B.rem;
            if(A.mismoProducto != B.mismoProducto)
                return A.mismoProducto > B.mismoProducto;
            if(A.ocupado != B.ocupado)
                return A.ocupado > B.ocupado;
            return A.idx < B.idx;
        });

    int nSeleccionar = min(minimoPallets, (int)candidatos.size());
    vector<CandidatoPalletEstricto> seleccionados;
    vector<CandidatoPalletEstricto> noSeleccionados;
    double capacidadSeleccionada = 0;

    for(int i=0; i<(int)candidatos.size(); i++)
    {
        if(i < nSeleccionar)
        {
            seleccionados.push_back(candidatos[i]);
            capacidadSeleccionada += candidatos[i].rem;
        }
        else
            noSeleccionados.push_back(candidatos[i]);
    }

    // Si es posible cargar todo dentro del minimo teorico, se intenta reemplazar
    // pallets grandes por residuos mas pequenos sin perder factibilidad. Esto usa
    // espacios residuales solo cuando no aumenta el numero de pallets del producto.
    if(capacidadSeleccionada + EPS >= total)
    {
        bool cambio = true;
        int guardAjusteEstricto = 0;
        int maxAjusteEstricto = max(1, min(ConfigGraspPPEstricta().max_swaps_ajuste,
            (int)(seleccionados.size() * max((size_t)1, noSeleccionados.size()) + seleccionados.size() + noSeleccionados.size() + 10)));
        while(cambio && guardAjusteEstricto < maxAjusteEstricto)
        {
            guardAjusteEstricto++;
            cambio = false;
            int mejorSel = -1;
            int mejorNoSel = -1;
            double mejorReduccion = 0;

            for(int s=0; s<(int)seleccionados.size(); s++)
            {
                for(int u=0; u<(int)noSeleccionados.size(); u++)
                {
                    if(noSeleccionados[u].rem + EPS >= seleccionados[s].rem)
                        continue;

                    double nuevaCap = capacidadSeleccionada
                                    - seleccionados[s].rem
                                    + noSeleccionados[u].rem;
                    if(nuevaCap + EPS < total)
                        continue;

                    double reduccion = capacidadSeleccionada - nuevaCap;
                    bool mejorPreferencia = false;
                    if(fabs(reduccion - mejorReduccion) <= EPS)
                    {
                        // A igualdad de ajuste, preferir aprovechar un pallet ocupado.
                        mejorPreferencia = noSeleccionados[u].ocupado
                                         && (mejorNoSel < 0 || !noSeleccionados[mejorNoSel].ocupado);
                    }

                    if(reduccion > mejorReduccion + EPS || mejorPreferencia)
                    {
                        mejorReduccion = reduccion;
                        mejorSel = s;
                        mejorNoSel = u;
                    }
                }
            }

            if(mejorSel >= 0 && mejorNoSel >= 0)
            {
                CandidatoPalletEstricto sale = seleccionados[mejorSel];
                CandidatoPalletEstricto entra = noSeleccionados[mejorNoSel];
                capacidadSeleccionada = capacidadSeleccionada - sale.rem + entra.rem;
                seleccionados[mejorSel] = entra;
                noSeleccionados[mejorNoSel] = sale;
                cambio = true;
            }
        }
        if(cambio && guardAjusteEstricto >= maxAjusteEstricto)
        {
            cerr << "[GRASP-PP-EST][WARN] corte ajuste estricto por guarda: arco=" << edge_id
                 << " producto=" << Prod[idP].get_code()
                 << " seleccionados=" << seleccionados.size()
                 << " no_seleccionados=" << noSeleccionados.size() << endl;
        }
    }

    // Se cargan primero los residuos menores. Asi, si el producto usa n pallets,
    // los primeros n-1 quedan saturados para ese producto y solo el ultimo puede
    // contener un remanente parcial.
    stable_sort(seleccionados.begin(), seleccionados.end(),
        [](const CandidatoPalletEstricto& A, const CandidatoPalletEstricto& B)
        {
            const double EPSL = 1e-9;
            if(fabs(A.rem - B.rem) > EPSL)
                return A.rem < B.rem;
            if(A.mismoProducto != B.mismoProducto)
                return A.mismoProducto > B.mismoProducto;
            if(A.ocupado != B.ocupado)
                return A.ocupado > B.ocupado;
            return A.idx < B.idx;
        });

    vector<int> palletsSeleccionados;
    for(unsigned int i=0; i<seleccionados.size(); i++)
        palletsSeleccionados.push_back(seleccionados[i].idx);

    // Distribuye todos los batches del producto consecutivamente dentro de los
    // pallets estrictamente reservados. Nunca abre un pallet adicional.
    unsigned int posPallet = 0;
    for(unsigned int b=0; b<batchesOrdenados.size(); b++)
    {
        double porCargar = batchesOrdenados[b].amount;
        bool cuadratura = (!batchesOrdenados[b].type.empty() && batchesOrdenados[b].type[0] == 'q');

        while(porCargar > EPS && posPallet < palletsSeleccionados.size())
        {
            int idPal = palletsSeleccionados[posPallet];
            if(remanentes[idPal] <= EPS)
            {
                posPallet++;
                continue;
            }

            double cargar = min(porCargar, remanentes[idPal]);
            if(cajas_enteras)
                cargar = floor(cargar + EPS);

            if(cargar <= EPS)
            {
                posPallet++;
                continue;
            }

            CargaP[Fam][idPal].BC.push_back(
                Bunch_cajas(Prod[idP].getid(), cargar,
                            batchesOrdenados[b].frescura,
                            batchesOrdenados[b].SuperMercado,
                            cuadratura,
                            batchesOrdenados[b].descarga,
                            batchesOrdenados[b].type,
                            batchesOrdenados[b].destino_final_anticipado,
                            batchesOrdenados[b].origen_edge_part)
            );
            CargaP[Fam][idPal].ActualizaDestinoAnticipado();

            porCargar -= cargar;
            remanentes[idPal] -= cargar;

            if(remanentes[idPal] <= EPS)
                posPallet++;
        }

        if(porCargar > EPS)
        {
            Edge_parts sob(
                batchesOrdenados[b].type,
                Prod[idP].get_code(),
                porCargar,
                batchesOrdenados[b].frescura,
                batchesOrdenados[b].SuperMercado,
                Prod[idP].get_PesoCaja(),
                batchesOrdenados[b].id_camionD,
                batchesOrdenados[b].id_predec,
                batchesOrdenados[b].id_sucesor,
                batchesOrdenados[b].node_id,
                batchesOrdenados[b].descarga,
                Prod[idP].get_CajasPallet(batchesOrdenados[b].destino_final_anticipado)
            );
            sob.id_ep = batchesOrdenados[b].id_ep;
            sob.destino_final_anticipado = batchesOrdenados[b].destino_final_anticipado;
            sob.origen_edge_part = batchesOrdenados[b].origen_edge_part;
            Sobrante.push_back(sob);
        }
    }

    for(unsigned int i=0; i<palletsSeleccionados.size(); i++)
        CargaP[Fam][palletsSeleccionados[i]].OcupPesoCuad(Prod);
}


// Construye bloques indivisibles del mismo producto. Cada bloque ocupa como maximo
// un pallet segun la capacidad efectiva por volumen y peso. A diferencia de V4,
// x y qx compatibles se consideran conjuntamente: primero se agregan las porciones
// de demanda base y luego las de cuadratura, sin perder sus metadatos individuales.
vector<BloqueCargaProducto> Edge::ConstruyeBloquesProductoBFD(const GrupoCargaProducto& grupo, int ordenGrupo,
                                                               vector<Producto>& Prod, vector<Edge_parts>& Sobrante)
{
    vector<BloqueCargaProducto> bloques;
    if(grupo.batches.empty())
        return bloques;

    int idP = get_Prod_id(grupo.batches[0].atributo, Prod);
    if(idP < 0)
    {
        for(unsigned int i=0; i<grupo.batches.size(); i++)
            Sobrante.push_back(grupo.batches[i]);
        return bloques;
    }

    double capVolumen = Prod[idP].get_CajasPallet(grupo.batches[0].destino_final_anticipado);
    // PRODUCTO_PRIMERO is the supported active path in V5.5a.
    // The dormant BFD mode requires a separate mixed-capacity block partitioning.
    for(size_t q=1;q<grupo.batches.size();++q)
        if(fabs(Prod[idP].get_CajasPallet(grupo.batches[q].destino_final_anticipado)-capVolumen)>1e-9)
            throw runtime_error("V5.5a: BFD mixto por destino aun no habilitado");
    double capPesoKg = Factor * CapKilosTrucks();
    double capPorPeso = (Prod[idP].get_PesoCaja() > 0)
                      ? capPesoKg / Prod[idP].get_PesoCaja()
                      : capVolumen;
    double capEfectiva = min(capVolumen, capPorPeso);
    if(cajas_enteras)
        capEfectiva = floor(capEfectiva + 1e-9);

    if(capEfectiva <= 1e-9)
    {
        for(unsigned int i=0; i<grupo.batches.size(); i++)
            Sobrante.push_back(grupo.batches[i]);
        return bloques;
    }

    vector<Edge_parts> ordenados;
    // Prioridad dentro de cada producto: demanda base primero.
    for(unsigned int i=0; i<grupo.batches.size(); i++)
        if(grupo.batches[i].type.empty() || grupo.batches[i].type[0] != 'q')
            ordenados.push_back(grupo.batches[i]);
    // Cuadratura completa el ultimo bloque del producto antes de abrir bloques puros q.
    for(unsigned int i=0; i<grupo.batches.size(); i++)
        if(!grupo.batches[i].type.empty() && grupo.batches[i].type[0] == 'q')
            ordenados.push_back(grupo.batches[i]);

    BloqueCargaProducto actual;
    actual.clave_grupo = grupo.codigo_producto;
    actual.codigo_producto = Prod[idP].get_code();
    actual.id_producto = idP;
    actual.familia = Prod[idP].get_familia();
    actual.orden_grupo = ordenGrupo;
    actual.orden_bloque = 0;

    double espacio = capEfectiva;
    int nBloque = 0;
    const double EPS = 1e-9;

    auto cierraBloque = [&]()
    {
        if(actual.cajas_totales <= EPS)
            return;
        actual.ocupacion = 0.0;
        for(size_t q=0;q<actual.porciones.size();++q)
            actual.ocupacion += actual.porciones[q].amount / Prod[idP].get_CajasPallet(actual.porciones[q].destino_final_anticipado);
        actual.peso = actual.cajas_totales * Prod[idP].get_PesoCaja();
        double ratioPeso = (capPesoKg > EPS) ? actual.peso / capPesoKg : actual.ocupacion;
        actual.tamanio_relativo = max(actual.ocupacion, ratioPeso);
        actual.contiene_demanda = actual.cajas_demanda > EPS;
        bloques.push_back(actual);
    };

    for(unsigned int b=0; b<ordenados.size(); b++)
    {
        double restante = ordenados[b].amount;
        bool esQ = (!ordenados[b].type.empty() && ordenados[b].type[0] == 'q');

        while(restante > EPS)
        {
            if(espacio <= EPS)
            {
                cierraBloque();
                nBloque++;
                actual = BloqueCargaProducto();
                actual.clave_grupo = grupo.codigo_producto;
                actual.codigo_producto = Prod[idP].get_code();
                actual.id_producto = idP;
                actual.familia = Prod[idP].get_familia();
                actual.orden_grupo = ordenGrupo;
                actual.orden_bloque = nBloque;
                espacio = capEfectiva;
            }

            double tomar = min(restante, espacio);
            if(cajas_enteras)
                tomar = floor(tomar + EPS);

            if(tomar <= EPS)
            {
                Edge_parts sob = ordenados[b];
                sob.amount = restante;
                Sobrante.push_back(sob);
                restante = 0;
                break;
            }

            Edge_parts porcion = ordenados[b];
            porcion.amount = tomar;
            actual.porciones.push_back(porcion);
            actual.cajas_totales += tomar;
            if(esQ)
                actual.cajas_cuadratura += tomar;
            else
                actual.cajas_demanda += tomar;
            restante -= tomar;
            espacio -= tomar;
        }
    }

    cierraBloque();
    return bloques;
}

bool Edge::CabeBloqueCompletoEnPallet(const BloqueCargaProducto& bloque, Pallet& pallet, vector<Producto>& Prod)
{
    const double EPS = 1e-9;
    pallet.OcupPesoCuad(Prod);
    double capPesoKg = Factor * CapKilosTrucks();
    return (pallet.ocupacion + bloque.ocupacion <= 1.0 + EPS) &&
           (pallet.peso + bloque.peso <= capPesoKg + EPS);
}

// Best fit: selecciona el pallet factible que queda mas lleno despues de insertar
// el bloque. En empates prefiere uno que ya contenga el producto y luego uno ocupado.
int Edge::BuscaPalletBestFitBloque(const BloqueCargaProducto& bloque, vector<Pallet>& palletsFamilia,
                                   vector<Producto>& Prod)
{
    int mejor = -1;
    double mejorResidualVol = 1e100;
    double mejorResidualPeso = 1e100;
    bool mejorMismoProducto = false;
    bool mejorOcupado = false;
    double capPesoKg = Factor * CapKilosTrucks();
    const double EPS = 1e-9;

    for(unsigned int i=0; i<palletsFamilia.size(); i++)
    {
        if(!CabeBloqueCompletoEnPallet(bloque, palletsFamilia[i], Prod))
            continue;

        double residualVol = 1.0 - (palletsFamilia[i].ocupacion + bloque.ocupacion);
        double residualPeso = capPesoKg - (palletsFamilia[i].peso + bloque.peso);
        bool mismoProducto = PalletTieneProducto(palletsFamilia[i], bloque.id_producto);
        bool ocupado = !palletsFamilia[i].BC.empty();

        bool mejora = false;
        if(mejor == -1)
            mejora = true;
        else if(residualVol < mejorResidualVol - EPS)
            mejora = true;
        else if(fabs(residualVol - mejorResidualVol) <= EPS && residualPeso < mejorResidualPeso - EPS)
            mejora = true;
        else if(fabs(residualVol - mejorResidualVol) <= EPS && fabs(residualPeso - mejorResidualPeso) <= EPS && mismoProducto && !mejorMismoProducto)
            mejora = true;
        else if(fabs(residualVol - mejorResidualVol) <= EPS && fabs(residualPeso - mejorResidualPeso) <= EPS && mismoProducto == mejorMismoProducto && ocupado && !mejorOcupado)
            mejora = true;

        if(mejora)
        {
            mejor = (int)i;
            mejorResidualVol = residualVol;
            mejorResidualPeso = residualPeso;
            mejorMismoProducto = mismoProducto;
            mejorOcupado = ocupado;
        }
    }

    return mejor;
}

void Edge::CargaBloqueCompletoEnPallet(const BloqueCargaProducto& bloque, Pallet& pallet, vector<Producto>& Prod)
{
    for(unsigned int i=0; i<bloque.porciones.size(); i++)
    {
        const Edge_parts& ep = bloque.porciones[i];
        bool cuadratura = (!ep.type.empty() && ep.type[0] == 'q');
        pallet.BC.push_back(Bunch_cajas(Prod[bloque.id_producto].getid(), ep.amount, ep.frescura,
                                        ep.SuperMercado, cuadratura, ep.descarga, ep.type,
                                        ep.destino_final_anticipado, ep.origen_edge_part));
    }
    pallet.ActualizaDestinoAnticipado();
    pallet.OcupPesoCuad(Prod);
}


// Best-Fit Decreasing V5 por familia.
// 1) construye bloques conjuntos x+qx por producto;
// 2) empaqueta TODOS los bloques de la familia en una sola planificacion;
// 3) usa multistart deterministico y reparacion local antes de dividir;
// 4) si no existe una colocacion completa, prioriza dejar fuera cuadratura antes que demanda;
// 5) solo al final usa el fallback historico para conservar el nivel de servicio.
void Edge::CargaGruposBestFitDecreasing(const vector<GrupoCargaProducto>& grupos, vector<Producto>& Prod,
                                         vector<vector<Pallet>>& CargaP, vector<Edge_parts>& Sobrante)
{
    map<int, vector<BloqueCargaProducto>> bloquesPorFamilia;

    for(unsigned int g=0; g<grupos.size(); g++)
    {
        vector<BloqueCargaProducto> bloques = ConstruyeBloquesProductoBFD(grupos[g], (int)g, Prod, Sobrante);
        for(unsigned int b=0; b<bloques.size(); b++)
            bloquesPorFamilia[bloques[b].familia].push_back(bloques[b]);
    }

    struct EstadoPalletV5
    {
        double ocupacion;
        double peso;
        set<int> productos;
        vector<int> bloques;
        EstadoPalletV5(): ocupacion(0), peso(0) {}
    };

    struct SolucionPackingV5
    {
        vector<EstadoPalletV5> estados;
        vector<int> no_colocados;
        double cajas_demanda_no_colocadas;
        double cajas_totales_no_colocadas;
        int pallets_multiproducto;
        int pallets_usados;
        SolucionPackingV5(): cajas_demanda_no_colocadas(0), cajas_totales_no_colocadas(0),
                             pallets_multiproducto(0), pallets_usados(0) {}
    };

    const double EPS = 1e-9;
    const double capPesoKg = Factor * CapKilosTrucks();

    for(map<int, vector<BloqueCargaProducto>>::iterator it=bloquesPorFamilia.begin(); it!=bloquesPorFamilia.end(); ++it)
    {
        int fam = it->first;
        vector<BloqueCargaProducto>& bloques = it->second;

        if(fam < 0 || fam >= (int)CargaP.size() || CargaP[fam].empty())
        {
            for(unsigned int b=0; b<bloques.size(); b++)
                for(unsigned int p=0; p<bloques[b].porciones.size(); p++)
                    Sobrante.push_back(bloques[b].porciones[p]);
            continue;
        }

        updateCarga(CargaP, Prod, fam);
        vector<Pallet> palletsBase = CargaP[fam];
        vector<double> ocupacionBase(palletsBase.size(), 0.0);
        vector<double> pesoBase(palletsBase.size(), 0.0);
        vector< set<int> > productosBase(palletsBase.size());

        for(unsigned int i=0; i<palletsBase.size(); i++)
        {
            palletsBase[i].OcupPesoCuad(Prod);
            ocupacionBase[i] = palletsBase[i].BC.empty() ? 0.0 : palletsBase[i].ocupacion;
            pesoBase[i] = palletsBase[i].BC.empty() ? 0.0 : palletsBase[i].peso;
            for(unsigned int j=0; j<palletsBase[i].BC.size(); j++)
                productosBase[i].insert(palletsBase[i].BC[j].get_idP());
        }

        auto inicializaEstados = [&]()
        {
            vector<EstadoPalletV5> estados(palletsBase.size());
            for(unsigned int i=0; i<estados.size(); i++)
            {
                estados[i].ocupacion = ocupacionBase[i];
                estados[i].peso = pesoBase[i];
                estados[i].productos = productosBase[i];
            }
            return estados;
        };

        auto reconstruyeEstado = [&](EstadoPalletV5& e, int idPal)
        {
            e.ocupacion = ocupacionBase[idPal];
            e.peso = pesoBase[idPal];
            e.productos = productosBase[idPal];
            for(unsigned int k=0; k<e.bloques.size(); k++)
            {
                const BloqueCargaProducto& bl = bloques[e.bloques[k]];
                e.ocupacion += bl.ocupacion;
                e.peso += bl.peso;
                e.productos.insert(bl.id_producto);
            }
        };

        auto cabe = [&](const EstadoPalletV5& e, const BloqueCargaProducto& bl)
        {
            return e.ocupacion + bl.ocupacion <= 1.0 + EPS &&
                   e.peso + bl.peso <= capPesoKg + EPS;
        };

        auto buscaPallet = [&](const vector<EstadoPalletV5>& estados, int idBloque, int modo, int excluir)
        {
            int mejor = -1;
            double mejorScore1 = 1e100;
            double mejorScore2 = 1e100;
            bool mejorMismoProducto = false;
            bool mejorOcupado = false;
            const BloqueCargaProducto& bl = bloques[idBloque];

            for(unsigned int i=0; i<estados.size(); i++)
            {
                if((int)i == excluir || !cabe(estados[i], bl))
                    continue;

                double postO = estados[i].ocupacion + bl.ocupacion;
                double postP = (capPesoKg > EPS) ? (estados[i].peso + bl.peso) / capPesoKg : postO;
                double resO = 1.0 - postO;
                double resP = 1.0 - postP;
                bool mismoProducto = estados[i].productos.find(bl.id_producto) != estados[i].productos.end();
                bool ocupado = estados[i].ocupacion > EPS || estados[i].peso > EPS;

                double score1;
                double score2;
                if(modo == 1)
                {
                    score1 = resO + resP;               // ajuste conjunto volumen-peso
                    score2 = max(resO, resP);
                }
                else if(modo == 2)
                {
                    score1 = max(resO, resP);            // minimiza la peor holgura
                    score2 = min(resO, resP);
                }
                else
                {
                    score1 = resO;                       // best fit historico por volumen
                    score2 = resP;
                }

                bool mejora = false;
                if(mejor == -1)
                    mejora = true;
                else if(score1 < mejorScore1 - EPS)
                    mejora = true;
                else if(fabs(score1-mejorScore1) <= EPS && score2 < mejorScore2 - EPS)
                    mejora = true;
                else if(fabs(score1-mejorScore1) <= EPS && fabs(score2-mejorScore2) <= EPS && mismoProducto && !mejorMismoProducto)
                    mejora = true;
                else if(fabs(score1-mejorScore1) <= EPS && fabs(score2-mejorScore2) <= EPS && mismoProducto == mejorMismoProducto && ocupado && !mejorOcupado)
                    mejora = true;

                if(mejora)
                {
                    mejor = (int)i;
                    mejorScore1 = score1;
                    mejorScore2 = score2;
                    mejorMismoProducto = mismoProducto;
                    mejorOcupado = ocupado;
                }
            }
            return mejor;
        };

        auto coloca = [&](vector<EstadoPalletV5>& estados, int idPal, int idBloque)
        {
            estados[idPal].bloques.push_back(idBloque);
            reconstruyeEstado(estados[idPal], idPal);
        };

        // Reparacion local: libera espacio en un pallet moviendo uno o mas bloques pequenos
        // hacia otros pallets. El bloque pendiente se coloca antes de reinsertar los removidos.
        auto intentaReparacion = [&](vector<EstadoPalletV5>& estados, int idPendiente, int modo)
        {
            for(unsigned int target=0; target<estados.size(); target++)
            {
                if(estados[target].bloques.empty())
                    continue;

                vector<int> movibles = estados[target].bloques;
                stable_sort(movibles.begin(), movibles.end(), [&](int a, int b)
                {
                    if(bloques[a].tamanio_relativo != bloques[b].tamanio_relativo)
                        return bloques[a].tamanio_relativo < bloques[b].tamanio_relativo;
                    return bloques[a].cajas_totales < bloques[b].cajas_totales;
                });

                for(unsigned int nMover=1; nMover<=movibles.size(); nMover++)
                {
                    vector<EstadoPalletV5> prueba = estados;
                    set<int> quitar;
                    for(unsigned int q=0; q<nMover; q++)
                        quitar.insert(movibles[q]);

                    vector<int> quedan;
                    for(unsigned int q=0; q<prueba[target].bloques.size(); q++)
                        if(quitar.find(prueba[target].bloques[q]) == quitar.end())
                            quedan.push_back(prueba[target].bloques[q]);
                    prueba[target].bloques = quedan;
                    reconstruyeEstado(prueba[target], (int)target);

                    if(!cabe(prueba[target], bloques[idPendiente]))
                        continue;

                    coloca(prueba, (int)target, idPendiente);

                    vector<int> reinsertar;
                    for(set<int>::iterator q=quitar.begin(); q!=quitar.end(); ++q)
                        reinsertar.push_back(*q);
                    stable_sort(reinsertar.begin(), reinsertar.end(), [&](int a, int b)
                    {
                        return bloques[a].tamanio_relativo > bloques[b].tamanio_relativo;
                    });

                    bool ok = true;
                    for(unsigned int q=0; q<reinsertar.size(); q++)
                    {
                        int idPal = buscaPallet(prueba, reinsertar[q], modo, -1);
                        if(idPal < 0)
                        {
                            ok = false;
                            break;
                        }
                        coloca(prueba, idPal, reinsertar[q]);
                    }

                    if(ok)
                    {
                        estados.swap(prueba);
                        return true;
                    }
                }
            }
            return false;
        };

        auto evalua = [&](SolucionPackingV5& sol)
        {
            sol.cajas_demanda_no_colocadas = 0;
            sol.cajas_totales_no_colocadas = 0;
            for(unsigned int i=0; i<sol.no_colocados.size(); i++)
            {
                const BloqueCargaProducto& bl = bloques[sol.no_colocados[i]];
                sol.cajas_demanda_no_colocadas += bl.cajas_demanda;
                sol.cajas_totales_no_colocadas += bl.cajas_totales;
            }
            sol.pallets_multiproducto = 0;
            sol.pallets_usados = 0;
            for(unsigned int i=0; i<sol.estados.size(); i++)
            {
                if(sol.estados[i].ocupacion > EPS || sol.estados[i].peso > EPS)
                    sol.pallets_usados++;
                if(sol.estados[i].productos.size() > 1)
                    sol.pallets_multiproducto++;
            }
        };

        auto mejorQue = [&](const SolucionPackingV5& a, const SolucionPackingV5& b)
        {
            if(a.cajas_demanda_no_colocadas < b.cajas_demanda_no_colocadas - EPS) return true;
            if(b.cajas_demanda_no_colocadas < a.cajas_demanda_no_colocadas - EPS) return false;
            if(a.cajas_totales_no_colocadas < b.cajas_totales_no_colocadas - EPS) return true;
            if(b.cajas_totales_no_colocadas < a.cajas_totales_no_colocadas - EPS) return false;
            if(a.no_colocados.size() != b.no_colocados.size()) return a.no_colocados.size() < b.no_colocados.size();
            if(a.pallets_multiproducto != b.pallets_multiproducto) return a.pallets_multiproducto < b.pallets_multiproducto;
            return a.pallets_usados < b.pallets_usados;
        };

        auto ejecutaOrden = [&](const vector<int>& orden, int modo, bool reparar)
        {
            SolucionPackingV5 sol;
            sol.estados = inicializaEstados();
            for(unsigned int pos=0; pos<orden.size(); pos++)
            {
                int idBloque = orden[pos];
                int idPal = buscaPallet(sol.estados, idBloque, modo, -1);
                if(idPal >= 0)
                    coloca(sol.estados, idPal, idBloque);
                else if(reparar && intentaReparacion(sol.estados, idBloque, modo))
                {
                    // colocado por la reparacion
                }
                else
                    sol.no_colocados.push_back(idBloque);
            }
            evalua(sol);
            return sol;
        };

        vector<int> baseOrden(bloques.size());
        iota(baseOrden.begin(), baseOrden.end(), 0);

        vector< vector<int> > ordenes;
        vector<int> o1 = baseOrden;
        stable_sort(o1.begin(), o1.end(), [&](int a, int b)
        {
            if(fabs(bloques[a].tamanio_relativo-bloques[b].tamanio_relativo)>EPS)
                return bloques[a].tamanio_relativo > bloques[b].tamanio_relativo;
            if(bloques[a].contiene_demanda != bloques[b].contiene_demanda)
                return bloques[a].contiene_demanda;
            if(fabs(bloques[a].cajas_totales-bloques[b].cajas_totales)>EPS)
                return bloques[a].cajas_totales > bloques[b].cajas_totales;
            if(bloques[a].orden_grupo != bloques[b].orden_grupo)
                return bloques[a].orden_grupo < bloques[b].orden_grupo;
            return bloques[a].orden_bloque < bloques[b].orden_bloque;
        });
        ordenes.push_back(o1);

        vector<int> o2 = baseOrden;
        stable_sort(o2.begin(), o2.end(), [&](int a, int b)
        {
            if(fabs(bloques[a].ocupacion-bloques[b].ocupacion)>EPS)
                return bloques[a].ocupacion > bloques[b].ocupacion;
            if(fabs(bloques[a].peso-bloques[b].peso)>EPS)
                return bloques[a].peso > bloques[b].peso;
            return bloques[a].contiene_demanda && !bloques[b].contiene_demanda;
        });
        ordenes.push_back(o2);

        vector<int> o3 = baseOrden;
        stable_sort(o3.begin(), o3.end(), [&](int a, int b)
        {
            double ra = (capPesoKg > EPS) ? bloques[a].peso/capPesoKg : bloques[a].ocupacion;
            double rb = (capPesoKg > EPS) ? bloques[b].peso/capPesoKg : bloques[b].ocupacion;
            if(fabs(ra-rb)>EPS) return ra > rb;
            if(fabs(bloques[a].ocupacion-bloques[b].ocupacion)>EPS)
                return bloques[a].ocupacion > bloques[b].ocupacion;
            return bloques[a].contiene_demanda && !bloques[b].contiene_demanda;
        });
        ordenes.push_back(o3);

        SolucionPackingV5 mejor;
        mejor.cajas_demanda_no_colocadas = 1e100;
        mejor.cajas_totales_no_colocadas = 1e100;

        for(unsigned int oo=0; oo<ordenes.size(); oo++)
            for(int modo=0; modo<3; modo++)
            {
                SolucionPackingV5 cand = ejecutaOrden(ordenes[oo], modo, true);
                if(mejorQue(cand, mejor))
                    mejor = cand;
            }

        // Multistart reproducible: perturba el orden solo entre bloques de tamanio cercano.
        mt19937 gen(20240611u + (unsigned int)(edge_id*1009 + fam*97 + bloques.size()));
        uniform_real_distribution<double> ruido(-0.06, 0.06);
        for(int itV5=0; itV5<ITER_BFD_V5; itV5++)
        {
            vector< pair<double,int> > claves;
            for(unsigned int b=0; b<bloques.size(); b++)
            {
                double prioridadDemanda = bloques[b].contiene_demanda ? 0.015 : 0.0;
                claves.push_back(make_pair(-(bloques[b].tamanio_relativo + prioridadDemanda + ruido(gen)), (int)b));
            }
            stable_sort(claves.begin(), claves.end());
            vector<int> orden;
            for(unsigned int b=0; b<claves.size(); b++) orden.push_back(claves[b].second);
            SolucionPackingV5 cand = ejecutaOrden(orden, itV5%3, true);
            if(mejorQue(cand, mejor))
                mejor = cand;
            if(mejor.cajas_totales_no_colocadas <= EPS && mejor.pallets_multiproducto == 0)
                break;
        }

        // Materializa la mejor planificacion completa encontrada.
        vector<Pallet> palletsFinal = palletsBase;
        for(unsigned int i=0; i<mejor.estados.size(); i++)
            for(unsigned int b=0; b<mejor.estados[i].bloques.size(); b++)
                CargaBloqueCompletoEnPallet(bloques[mejor.estados[i].bloques[b]], palletsFinal[i], Prod);
        CargaP[fam] = palletsFinal;

        // Fallback final: solo para bloques que no pudieron colocarse completos despues
        // del multistart y la reparacion local. Mantiene metadatos y nivel de servicio.
        for(unsigned int i=0; i<mejor.no_colocados.size(); i++)
        {
            const BloqueCargaProducto& bl = bloques[mejor.no_colocados[i]];
            for(unsigned int p=0; p<bl.porciones.size(); p++)
                CargaAmountEP(bl.porciones[p], Prod, CargaP, Sobrante);
        }


        // ---------------------------------------------------------------------
        // V9: REEMPAQUE FINAL DE VECINDARIOS, PARTIENDO DE LA SOLUCION V5.
        // ---------------------------------------------------------------------
        // Se ejecuta DESPUES del BFD y del fallback V5, pero ANTES de cargar
        // camiones. Detecta exclusivamente productos que caben completos en un
        // pallet y quedaron repartidos en varios pallets. Para cada caso vacia
        // solo un vecindario pequeno (pallets que contienen el producto y hasta
        // dos pallets auxiliares de la misma familia/contexto), consolida el
        // producto objetivo en un pallet y reempaqueta todos los demas bunches.
        //
        // La reparacion se acepta solamente si:
        //  * conserva exactamente todas las cajas y sus metadatos;
        //  * respeta peso y volumen;
        //  * deja el producto objetivo en un solo pallet;
        //  * ningun otro producto pasa a usar mas pallets que antes;
        //  * mantiene los mismos ids y cantidad de pallets.
        //
        // No mezcla clases de flujo ni OD: CargaP[fam] corresponde a una unica
        // llamada de palletizado ya filtrada por flujo, origen, destino y descarga.
        if(USAR_REEMPAQUE_VECINDARIO_V9)
        {
            struct ItemLocalV9
            {
                Bunch_cajas bc;
                int id_producto;
                double ocupacion;
                double peso;
                double tamanio;
                ItemLocalV9(Bunch_cajas b, vector<Producto>& P, double capPeso): bc(b)
                {
                    id_producto = bc.get_idP();
                    ocupacion = bc.ocupBunch(P);
                    peso = bc.pesoBunch(P);
                    double rp = (capPeso > 1e-9) ? peso/capPeso : ocupacion;
                    tamanio = max(ocupacion, rp);
                }
            };

            auto actualizaPalletV9 = [&](Pallet& pal)
            {
                if(pal.BC.empty())
                {
                    pal.ocupacion = 0;
                    pal.peso = 0;
                    pal.CUAD = 0;
                    pal.IndCUAD = 0;
                }
                else
                    pal.OcupPesoCuad(Prod);
            };

            auto cuentaPalletsPorProductoV9 = [&](vector<Pallet>& pals)
            {
                map<int, set<int> > usados;
                for(unsigned int ip=0; ip<pals.size(); ip++)
                {
                    set<int> vistos;
                    for(unsigned int ib=0; ib<pals[ip].BC.size(); ib++)
                        vistos.insert(pals[ip].BC[ib].get_idP());
                    for(set<int>::iterator itp=vistos.begin(); itp!=vistos.end(); ++itp)
                        usados[*itp].insert((int)ip);
                }
                return usados;
            };

            auto cajasPorProductoV9 = [&](vector<Pallet>& pals)
            {
                map<int,double> cajas;
                for(unsigned int ip=0; ip<pals.size(); ip++)
                    for(unsigned int ib=0; ib<pals[ip].BC.size(); ib++)
                        cajas[pals[ip].BC[ib].get_idP()] += pals[ip].BC[ib].getCajas();
                return cajas;
            };

            auto capacidadEfectivaProductoV9 = [&](int idProd)
            {
                if(idProd < 0 || idProd >= (int)Prod.size()) return 0.0;
                // El vecindario puede contener el mismo producto con destinos
                // diferentes. Capacidad equivalente armonica, no estandar.
                double cajas = 0.0, equivalentes = 0.0;
                for(size_t ip=0;ip<CargaP[fam].size();++ip)
                    for(size_t ib=0;ib<CargaP[fam][ip].BC.size();++ib) {
                        Bunch_cajas& bc=CargaP[fam][ip].BC[ib];
                        if(bc.get_idP()!=idProd) continue;
                        cajas += bc.getCajas();
                        equivalentes += bc.ocupBunch(Prod);
                    }
                if(cajas <= EPS || equivalentes <= EPS) return 0.0;
                double capCajas = cajas / equivalentes;
                double pesoCaja = Prod[idProd].get_PesoCaja();
                double capPeso = (pesoCaja > EPS) ? capPesoKg/pesoCaja : capCajas;
                double cap = min(capCajas, capPeso);
                if(cajas_enteras) cap = floor(cap + EPS);
                return cap;
            };

            auto totalIncidenciasV9 = [&](const map<int,set<int> >& m)
            {
                int total=0;
                for(map<int,set<int> >::const_iterator itc=m.begin(); itc!=m.end(); ++itc)
                    total += (int)itc->second.size();
                return total;
            };

            auto palletsMultiproductoV9 = [&](vector<Pallet>& pals)
            {
                int total=0;
                for(unsigned int ip=0; ip<pals.size(); ip++)
                {
                    set<int> prods;
                    for(unsigned int ib=0; ib<pals[ip].BC.size(); ib++)
                        prods.insert(pals[ip].BC[ib].get_idP());
                    if(prods.size()>1) total++;
                }
                return total;
            };

            // Une solamente bunches con metadatos exactamente iguales. Esto reduce
            // el numero de items del reempaque sin borrar frescura, supermercado,
            // cuadratura, descarga ni tipo original.
            auto fusionaBunchesExactosV9 = [&](const vector<Bunch_cajas>& entrada)
            {
                vector<Bunch_cajas> salida;
                map<string,int> pos;
                for(unsigned int iB=0; iB<entrada.size(); iB++)
                {
                    const Bunch_cajas& bconst = entrada[iB];
                    Bunch_cajas b = bconst;
                    string clave = to_string(b.get_idP()) + "|" + to_string(b.getFrescura()) + "|" +
                                   to_string((int)b.getSuper()) + "|" + to_string(b.getCUAD()) + "|" +
                                   to_string(b.get_descarga()) + "|" + b.getTipoOriginal() + "|" + b.getDestinoAnticipado();
                    map<string,int>::iterator itpos=pos.find(clave);
                    if(itpos==pos.end())
                    {
                        pos[clave]=(int)salida.size();
                        salida.push_back(b);
                    }
                    else {
                        salida[itpos->second].UneTrazabilidadDe(b);
                        salida[itpos->second].Add_cajas(b.getCajas());
                    }
                }
                return salida;
            };

            auto intentaVecindarioV9 = [&](vector<Pallet>& pals, int productoObjetivo,
                                           const vector<int>& vecindario,
                                           const map<int,set<int> >& globalAntes,
                                           int& idPalletObjetivo,
                                           int& incidenciasDespues,
                                           int& multiDespues,
                                           long& intentosRealizados)
            {
                idPalletObjetivo=-1;
                incidenciasDespues=1000000000;
                multiDespues=1000000000;
                intentosRealizados=0;
                if(vecindario.empty()) return false;

                set<int> setVec(vecindario.begin(), vecindario.end());
                vector<Bunch_cajas> todos;
                map<int,int> palletsFuera;
                for(unsigned int ip=0; ip<pals.size(); ip++)
                {
                    set<int> vistos;
                    for(unsigned int ib=0; ib<pals[ip].BC.size(); ib++)
                    {
                        if(setVec.find((int)ip)!=setVec.end())
                            todos.push_back(pals[ip].BC[ib]);
                        else
                            vistos.insert(pals[ip].BC[ib].get_idP());
                    }
                    for(set<int>::iterator iv=vistos.begin(); iv!=vistos.end(); ++iv)
                        palletsFuera[*iv]++;
                }

                todos = fusionaBunchesExactosV9(todos);
                vector<Bunch_cajas> objetivo;
                vector<ItemLocalV9> otros;
                double ocupObjetivo=0, pesoObjetivo=0;
                for(unsigned int iB=0; iB<todos.size(); iB++)
                {
                    if(todos[iB].get_idP()==productoObjetivo)
                    {
                        objetivo.push_back(todos[iB]);
                        ocupObjetivo += todos[iB].ocupBunch(Prod);
                        pesoObjetivo += todos[iB].pesoBunch(Prod);
                    }
                    else
                        otros.push_back(ItemLocalV9(todos[iB],Prod,capPesoKg));
                }
                if(objetivo.empty() || ocupObjetivo>1.0+EPS || pesoObjetivo>capPesoKg+EPS)
                    return false;

                // Cotas de pallets que puede usar cada producto DENTRO del vecindario.
                // Se derivan de su cantidad global anterior menos los pallets externos.
                map<int,int> maxPalletsLocales;
                for(map<int,set<int> >::const_iterator itg=globalAntes.begin(); itg!=globalAntes.end(); ++itg)
                {
                    int afuera = 0;
                    map<int,int>::iterator ito=palletsFuera.find(itg->first);
                    if(ito!=palletsFuera.end()) afuera=ito->second;
                    maxPalletsLocales[itg->first] = max(0, (int)itg->second.size()-afuera);
                }
                maxPalletsLocales[productoObjetivo]=1;

                // Ordena las porciones del objetivo: demanda base antes que cuadratura.
                stable_sort(objetivo.begin(), objetivo.end(), [&](Bunch_cajas a, Bunch_cajas b)
                {
                    if(a.getCUAD()!=b.getCUAD()) return a.getCUAD()<b.getCUAD();
                    return a.getCajas()>b.getCajas();
                });

                vector<Pallet> mejorPals;
                bool existe=false;
                int mejorInc=1000000000, mejorMulti=1000000000, mejorUsados=1000000000;
                int mejorDestino=-1;

                // Ordenes deterministas base para los otros bunches.
                vector< vector<int> > ordenes;
                vector<int> baseOtros(otros.size());
                iota(baseOtros.begin(),baseOtros.end(),0);

                vector<int> ord1=baseOtros;
                stable_sort(ord1.begin(),ord1.end(),[&](int a,int b)
                {
                    if(fabs(otros[a].tamanio-otros[b].tamanio)>EPS) return otros[a].tamanio>otros[b].tamanio;
                    return otros[a].bc.getCajas()>otros[b].bc.getCajas();
                });
                ordenes.push_back(ord1);

                map<int,double> tamProducto;
                for(unsigned int io=0; io<otros.size(); io++) tamProducto[otros[io].id_producto]+=otros[io].tamanio;
                vector<int> ord2=baseOtros;
                stable_sort(ord2.begin(),ord2.end(),[&](int a,int b)
                {
                    if(fabs(tamProducto[otros[a].id_producto]-tamProducto[otros[b].id_producto])>EPS)
                        return tamProducto[otros[a].id_producto]>tamProducto[otros[b].id_producto];
                    if(otros[a].id_producto!=otros[b].id_producto) return otros[a].id_producto<otros[b].id_producto;
                    return otros[a].tamanio>otros[b].tamanio;
                });
                ordenes.push_back(ord2);

                vector<int> ord3=baseOtros;
                stable_sort(ord3.begin(),ord3.end(),[&](int a,int b)
                {
                    int ma=maxPalletsLocales[otros[a].id_producto];
                    int mb=maxPalletsLocales[otros[b].id_producto];
                    if(ma!=mb) return ma<mb;
                    if(otros[a].id_producto!=otros[b].id_producto) return otros[a].id_producto<otros[b].id_producto;
                    return otros[a].tamanio>otros[b].tamanio;
                });
                ordenes.push_back(ord3);

                mt19937 genV9(20240619u + (unsigned int)(edge_id*10007 + fam*503 + productoObjetivo*17 + vecindario.size()));
                uniform_real_distribution<double> ruidoV9(-0.12,0.12);
                for(int ir=0; ir<INTENTOS_GREEDY_VECINDARIO_V9; ir++)
                {
                    vector<pair<double,int> > claves;
                    for(unsigned int io=0; io<otros.size(); io++)
                    {
                        double prioridadGrupo = tamProducto[otros[io].id_producto]*0.05;
                        claves.push_back(make_pair(-(otros[io].tamanio+prioridadGrupo+ruidoV9(genV9)),(int)io));
                    }
                    stable_sort(claves.begin(),claves.end());
                    vector<int> o;
                    for(unsigned int ik=0; ik<claves.size(); ik++) o.push_back(claves[ik].second);
                    ordenes.push_back(o);
                }

                for(unsigned int d=0; d<vecindario.size(); d++)
                {
                    int destinoLocal=(int)d;
                    for(unsigned int ioOrden=0; ioOrden<ordenes.size(); ioOrden++)
                    for(int modo=0; modo<3; modo++)
                    {
                        intentosRealizados++;
                        vector<Pallet> prueba;
                        prueba.reserve(vecindario.size());
                        for(unsigned int q=0; q<vecindario.size(); q++)
                        {
                            Pallet cp=pals[vecindario[q]];
                            cp.BC.clear();
                            actualizaPalletV9(cp);
                            prueba.push_back(cp);
                        }

                        for(unsigned int ob=0; ob<objetivo.size(); ob++)
                            prueba[destinoLocal].BC.push_back(objetivo[ob]);
                        actualizaPalletV9(prueba[destinoLocal]);
                        if(prueba[destinoLocal].ocupacion>1.0+EPS || prueba[destinoLocal].peso>capPesoKg+EPS)
                            continue;

                        map<int,set<int> > usadosLocal;
                        usadosLocal[productoObjetivo].insert(destinoLocal);
                        bool ok=true;
                        for(unsigned int pos=0; pos<ordenes[ioOrden].size(); pos++)
                        {
                            int idItem=ordenes[ioOrden][pos];
                            ItemLocalV9& item=otros[idItem];
                            int mejorPal=-1;
                            double mejorS1=1e100, mejorS2=1e100;
                            bool mejorMismo=false;
                            for(unsigned int lp=0; lp<prueba.size(); lp++)
                            {
                                double no=prueba[lp].ocupacion+item.ocupacion;
                                double np=prueba[lp].peso+item.peso;
                                if(no>1.0+EPS || np>capPesoKg+EPS) continue;
                                bool ya=usadosLocal[item.id_producto].find((int)lp)!=usadosLocal[item.id_producto].end();
                                int maxLoc=maxPalletsLocales[item.id_producto];
                                if(!ya && (int)usadosLocal[item.id_producto].size()>=maxLoc) continue;

                                double ro=1.0-no;
                                double rp=(capPesoKg>EPS)?1.0-np/capPesoKg:ro;
                                bool mismo=ya;
                                double s1,s2;
                                if(modo==1){s1=ro+rp;s2=max(ro,rp);} 
                                else if(modo==2){s1=max(ro,rp);s2=min(ro,rp);} 
                                else {s1=ro;s2=rp;}
                                bool mejora=false;
                                if(mejorPal<0) mejora=true;
                                else if(mismo && !mejorMismo) mejora=true;
                                else if(mismo==mejorMismo && s1<mejorS1-EPS) mejora=true;
                                else if(mismo==mejorMismo && fabs(s1-mejorS1)<=EPS && s2<mejorS2-EPS) mejora=true;
                                if(mejora){mejorPal=(int)lp;mejorS1=s1;mejorS2=s2;mejorMismo=mismo;}
                            }
                            if(mejorPal<0){ok=false;break;}
                            prueba[mejorPal].BC.push_back(item.bc);
                            usadosLocal[item.id_producto].insert(mejorPal);
                            actualizaPalletV9(prueba[mejorPal]);
                        }
                        if(!ok) continue;

                        // Orden interno estable: cada producto queda contiguo y su demanda
                        // base precede a cuadratura, evitando patrones A-B-A.
                        for(unsigned int lp=0; lp<prueba.size(); lp++)
                        {
                            stable_sort(prueba[lp].BC.begin(),prueba[lp].BC.end(),[&](Bunch_cajas a,Bunch_cajas b)
                            {
                                if(a.get_idP()!=b.get_idP()) return a.get_idP()<b.get_idP();
                                if(a.getCUAD()!=b.getCUAD()) return a.getCUAD()<b.getCUAD();
                                return a.getCajas()>b.getCajas();
                            });
                            actualizaPalletV9(prueba[lp]);
                        }

                        vector<Pallet> familiaPrueba=pals;
                        for(unsigned int lp=0; lp<vecindario.size(); lp++)
                            familiaPrueba[vecindario[lp]]=prueba[lp];
                        map<int,set<int> > globalDespues=cuentaPalletsPorProductoV9(familiaPrueba);

                        bool noEmpeora=true;
                        for(map<int,set<int> >::const_iterator ia=globalAntes.begin(); ia!=globalAntes.end(); ++ia)
                        {
                            int desp=0;
                            map<int,set<int> >::iterator idp=globalDespues.find(ia->first);
                            if(idp!=globalDespues.end()) desp=(int)idp->second.size();
                            if(ia->first!=productoObjetivo && desp>(int)ia->second.size())
                            {noEmpeora=false;break;}
                        }
                        int palletsObjetivoDesp=0;
                        map<int,set<int> >::iterator iobj=globalDespues.find(productoObjetivo);
                        if(iobj!=globalDespues.end()) palletsObjetivoDesp=(int)iobj->second.size();
                        if(!noEmpeora || palletsObjetivoDesp!=1) continue;

                        int inc=totalIncidenciasV9(globalDespues);
                        int multi=palletsMultiproductoV9(familiaPrueba);
                        int usados=0;
                        for(unsigned int pp=0; pp<familiaPrueba.size(); pp++) if(!familiaPrueba[pp].BC.empty()) usados++;
                        bool mejora=false;
                        if(!existe) mejora=true;
                        else if(inc<mejorInc) mejora=true;
                        else if(inc==mejorInc && multi<mejorMulti) mejora=true;
                        else if(inc==mejorInc && multi==mejorMulti && usados<mejorUsados) mejora=true;
                        if(mejora)
                        {
                            existe=true;
                            mejorPals=familiaPrueba;
                            mejorInc=inc;
                            mejorMulti=multi;
                            mejorUsados=usados;
                            mejorDestino=vecindario[destinoLocal];
                        }
                    }
                }

                if(existe)
                {
                    pals.swap(mejorPals);
                    idPalletObjetivo=pals[mejorDestino].getid_pallet();
                    incidenciasDespues=mejorInc;
                    multiDespues=mejorMulti;
                    return true;
                }
                return false;
            };

            for(int pasada=0; pasada<MAX_PASADAS_REPARACION_V9; pasada++)
            {
                bool progreso=false;
                map<int,set<int> > globalAntes=cuentaPalletsPorProductoV9(CargaP[fam]);
                map<int,double> cajasProd=cajasPorProductoV9(CargaP[fam]);
                vector<int> candidatos;
                for(map<int,set<int> >::iterator ic=globalAntes.begin(); ic!=globalAntes.end(); ++ic)
                {
                    double cap=capacidadEfectivaProductoV9(ic->first);
                    if(ic->second.size()>1 && cap>EPS && cajasProd[ic->first]<=cap+EPS)
                        candidatos.push_back(ic->first);
                }
                stable_sort(candidatos.begin(),candidatos.end(),[&](int a,int b)
                {
                    if(globalAntes[a].size()!=globalAntes[b].size()) return globalAntes[a].size()>globalAntes[b].size();
                    return cajasProd[a]<cajasProd[b];
                });

                for(unsigned int ic=0; ic<candidatos.size(); ic++)
                {
                    int prodObj=candidatos[ic];
                    // Recalcula porque una reparacion anterior puede haber cambiado la familia.
                    map<int,set<int> > antesCaso=cuentaPalletsPorProductoV9(CargaP[fam]);
                    if(antesCaso[prodObj].size()<=1) continue;
                    map<int,double> cajasCaso=cajasPorProductoV9(CargaP[fam]);
                    double cap=capacidadEfectivaProductoV9(prodObj);
                    if(cajasCaso[prodObj]>cap+EPS) continue;

                    vector<int> baseVec(antesCaso[prodObj].begin(),antesCaso[prodObj].end());
                    vector<int> extras;
                    for(unsigned int pp=0; pp<CargaP[fam].size(); pp++)
                        if(antesCaso[prodObj].find((int)pp)==antesCaso[prodObj].end()) extras.push_back((int)pp);
                    stable_sort(extras.begin(),extras.end(),[&](int a,int b)
                    {
                        set<int> pa,pb;
                        for(unsigned int z=0;z<CargaP[fam][a].BC.size();z++) pa.insert(CargaP[fam][a].BC[z].get_idP());
                        for(unsigned int z=0;z<CargaP[fam][b].BC.size();z++) pb.insert(CargaP[fam][b].BC[z].get_idP());
                        if(CargaP[fam][a].BC.empty()!=CargaP[fam][b].BC.empty()) return CargaP[fam][a].BC.empty();
                        if(pa.size()!=pb.size()) return pa.size()<pb.size();
                        if(fabs(CargaP[fam][a].ocupacion-CargaP[fam][b].ocupacion)>EPS) return CargaP[fam][a].ocupacion<CargaP[fam][b].ocupacion;
                        return a<b;
                    });
                    if((int)extras.size()>MAX_EXTRAS_CANDIDATOS_V9) extras.resize(MAX_EXTRAS_CANDIDATOS_V9);

                    vector< vector<int> > vecindarios;
                    vecindarios.push_back(baseVec);
                    for(unsigned int e=0;e<extras.size();e++)
                    {
                        vector<int> v=baseVec; v.push_back(extras[e]); vecindarios.push_back(v);
                    }
                    if(MAX_PALLETS_EXTRA_VECINDARIO_V9>=2)
                        for(unsigned int e1=0;e1<extras.size();e1++)
                            for(unsigned int e2=e1+1;e2<extras.size();e2++)
                            {
                                vector<int> v=baseVec; v.push_back(extras[e1]); v.push_back(extras[e2]); vecindarios.push_back(v);
                            }

                    bool reparado=false;
                    for(unsigned int vv=0; vv<vecindarios.size() && !reparado; vv++)
                    {
                        int pfinal=-1, idesp=-1, mdesp=-1; long itLoc=0;
                        vector<Pallet> copia=CargaP[fam];
                        bool ok=intentaVecindarioV9(copia,prodObj,vecindarios[vv],antesCaso,pfinal,idesp,mdesp,itLoc);
                        if(ok)
                        {
                            CargaP[fam].swap(copia);
                            reparado=true;
                            progreso=true;
                        }
                    }


                }
                if(!progreso) break;
            }
        }
    }
}

void Edge::CargaAmountEP(Edge_parts xPc, vector<Producto>& Prod, vector<vector<Pallet>>& CargaP, vector<Edge_parts>& Sobrante)
{
    int idP = get_Prod_id(xPc.atributo,Prod);
    double Amount = xPc.amount;
    int Fam = Prod[idP].get_familia();
    
    updateCarga(CargaP,Prod,Fam);
    if(CargaP[Fam].size()>0)
        ProdPallet(Amount,0,xPc.type, CargaP[Fam], Prod[idP], Sobrante, xPc.frescura, xPc.SuperMercado, xPc.id_predec, xPc.id_sucesor, xPc.id_ep, xPc.node_id, xPc.descarga,
                   xPc.destino_final_anticipado, xPc.origen_edge_part);
    
}       // end fn auxiliar para cargar

//cuenta las cajas de Sobrante
int NcajasSobrante(vector<Edge_parts>& Sobrante)
{
    int cajas = 0;
    if(Sobrante.size()>0)
    {
        for(unsigned int k=0; k<Sobrante.size();k++)
            cajas += Sobrante[k].amount;
    }
        return cajas;
}

// carga los pallets a los productos
int Edge::cargaPalletsProductos(int idFirstPallet, vector<Producto>& Prod, vector<Edge_parts>& xP, vector<Edge_parts>& zP, vector<vector<Pallet>>& CargaP, int filtro_origen, int filtro_destino, int filtro_descarga, vector<Edge_parts>& Sobrante, vector<Familia>& FA)
{
    Sobrante.clear();
    size_t NF = FA.size();
    vector<vector<Pallet>> CargaPAux;
    vector<Edge_parts> SobranteAux;
    
    int lastPallet = createPallets(idFirstPallet, filtro_origen, filtro_destino, filtro_descarga, xP, zP, CargaPAux, Prod, FA);

    vector<Edge_parts> xTrabajo = xP;

    if(ORDENAR_BATCHES_PALLETS)
        xTrabajo = sortXsCUAD(xTrabajo);

    if(xTrabajo.size() > 0)
    {
        if(AGRUPAR_BATCHES_POR_PRODUCTO)
        {
            vector<GrupoCargaProducto> grupos;
            map<string, int> indiceGrupo;

            for(unsigned int i=0; i<xTrabajo.size(); i++)
            {
                bool cond = false;
                if((xTrabajo[i].id_predec == -1) || (xTrabajo[i].id_predec == filtro_origen))
                {
                    if((xTrabajo[i].id_sucesor == -1) || (xTrabajo[i].id_sucesor == filtro_destino))
                    {
                        if(xTrabajo[i].descarga == filtro_descarga)
                            cond = true;
                    }
                }

                if(!cond)
                    continue;
                // Solo se compactan batches compatibles: mismo producto, misma clase de flujo
                // y el mismo contexto OD representado por esta llamada y sus filtros.
                // No se separa por frescura ni por bandera supermercado, porque el modelo
                // agrega ambos destinos logicos en el mismo nodo fisico y conserva la etiqueta
                // individual en cada Bunch_cajas.
                string clave = ClaseFlujoDesdeType(xTrabajo[i].type) + "|"
                             + xTrabajo[i].atributo + "|"
                             + to_string(filtro_origen) + "|"
                             + to_string(filtro_destino) + "|"
                             + to_string(filtro_descarga);
                map<string,int>::iterator itGrupo = indiceGrupo.find(clave);
                if(itGrupo == indiceGrupo.end())
                {
                    int nuevo = (int)grupos.size();
                    grupos.push_back(GrupoCargaProducto(clave));
                    indiceGrupo[clave] = nuevo;
                    itGrupo = indiceGrupo.find(clave);
                }

                grupos[itGrupo->second].batches.push_back(xTrabajo[i]);
                grupos[itGrupo->second].cajas_totales += xTrabajo[i].amount;
            }

            if(USAR_BEST_FIT_DECREASING_FAMILIA)
            {
                CargaGruposBestFitDecreasing(grupos, Prod, CargaPAux, SobranteAux);
            }
            else
            {
                // PRODUCTO_PRIMERO_ESTRICTO_GRASP:
                // Se mantiene la regla estricta dentro de CargaGrupoProducto:
                // cada grupo producto-flujo usa como maximo su minimo teorico
                // de pallets. El GRASP solo cambia el orden de procesamiento
                // de productos para aprovechar mejor la capacidad disponible de
                // cada familia antes de que otros productos ocupen los residuos.
                struct ScoreProductoPrimeroGrasp
                {
                    double cajas_sobrantes_total;
                    double pallet_eq_sobrante_demanda;
                    double kg_sobrantes_demanda;
                    double cajas_sobrantes_demanda;
                    double pallet_eq_sobrante_cuadratura;
                    double kg_sobrantes_cuadratura;
                    double cajas_sobrantes_cuadratura;
                    double severidad_mezcla;
                    int iteracion;
                    string fase;
                    ScoreProductoPrimeroGrasp(): cajas_sobrantes_total(1e100),
                        pallet_eq_sobrante_demanda(1e100), kg_sobrantes_demanda(1e100), cajas_sobrantes_demanda(1e100),
                        pallet_eq_sobrante_cuadratura(1e100), kg_sobrantes_cuadratura(1e100), cajas_sobrantes_cuadratura(1e100),
                        severidad_mezcla(1e100), iteracion(-1), fase("NA") {}
                };

                auto cajasSobrantesTotal = [&](const vector<Edge_parts>& sob)->double
                {
                    double x = 0;
                    for(unsigned int i=0; i<sob.size(); i++)
                        x += sob[i].amount;
                    return x;
                };

                auto idProductoGrupo = [&](int g)->int
                {
                    if(g < 0 || g >= (int)grupos.size() || grupos[g].batches.empty())
                        return -1;
                    return get_Prod_id(grupos[g].batches[0].atributo, Prod);
                };

                auto familiaGrupo = [&](int g)->int
                {
                    int id = idProductoGrupo(g);
                    return (id >= 0) ? Prod[id].get_familia() : 999999;
                };

                auto codigoGrupo = [&](int g)->string
                {
                    int id = idProductoGrupo(g);
                    return (id >= 0) ? Prod[id].get_code() : grupos[g].codigo_producto;
                };

                auto cajasDemandaGrupo = [&](int g)->double
                {
                    double x = 0;
                    for(unsigned int b=0; b<grupos[g].batches.size(); b++)
                        if(grupos[g].batches[b].type.empty() || grupos[g].batches[b].type[0] != 'q')
                            x += grupos[g].batches[b].amount;
                    return x;
                };

                auto cajasCuadraturaGrupo = [&](int g)->double
                {
                    double x = 0;
                    for(unsigned int b=0; b<grupos[g].batches.size(); b++)
                        if(!grupos[g].batches[b].type.empty() && grupos[g].batches[b].type[0] == 'q')
                            x += grupos[g].batches[b].amount;
                    return x;
                };

                auto capEfectivaProducto = [&](int id)->double
                {
                    if(id < 0 || id >= (int)Prod.size())
                        return 1.0;
                    const double EPS = 1e-9;
                    double capVolumen = Prod[id].get_CajasPallet();
                    double capPesoKg = Factor * CapKilosTrucks();
                    double capPorPeso = (Prod[id].get_PesoCaja() > EPS)
                                      ? capPesoKg / Prod[id].get_PesoCaja()
                                      : capVolumen;
                    double cap = min(capVolumen, capPorPeso);
                    if(cajas_enteras)
                        cap = floor(cap + EPS);
                    if(cap <= EPS)
                        cap = 1.0;
                    return cap;
                };

                auto capEfectivaGrupo = [&](int g)->double
                {
                    int id = idProductoGrupo(g);
                    if(!V55D1_CAPACIDAD_AUXILIAR_POR_DESTINO || id < 0)
                        return capEfectivaProducto(id);
                    // Media armonica ponderada: cajas / equivalentes de pallets.
                    // Se usa solo para ORDENAMIENTO, no como autorizacion de carga.
                    double cajas = 0.0, equivalentes = 0.0;
                    for(size_t k = 0; k < grupos[g].batches.size(); ++k)
                    {
                        const Edge_parts& b = grupos[g].batches[k];
                        if(b.amount <= 0) continue;
                        double cpp = Prod[id].get_CajasPallet(b.destino_final_anticipado);
                        double capPeso = Prod[id].get_PesoCaja() > 1e-9
                            ? Factor * CapKilosTrucks() / Prod[id].get_PesoCaja() : cpp;
                        double cap = min(cpp, capPeso);
                        if(cajas_enteras) cap = floor(cap + 1e-9);
                        cap = max(1.0, cap);
                        cajas += b.amount;
                        equivalentes += b.amount / cap;
                    }
                    return equivalentes > 1e-9 ? cajas / equivalentes : capEfectivaProducto(id);
                };

                auto volumenEspecialGrupo = [&](int g)->double
                {
                    int id=idProductoGrupo(g);
                    if(id<0) return 0;
                    double volumen=0;
                    for(size_t k=0;k<grupos[g].batches.size();++k)
                        volumen+=grupos[g].batches[k].amount /
                          Prod[id].get_CajasPallet(grupos[g].batches[k].destino_final_anticipado);
                    return volumen;
                };

                auto minimoPalletsGrupo = [&](int g)->int
                {
                    double volumen=volumenEspecialGrupo(g);
                    int id=idProductoGrupo(g);
                    double capKg=Factor*CapKilosTrucks();
                    double peso= id>=0 ? grupos[g].cajas_totales*Prod[id].get_PesoCaja():0;
                    return max(1,(int)ceil(max(volumen,capKg>1e-9?peso/capKg:volumen)-1e-9));
                };

                auto residuoGrupo = [&](int g)->double
                {
                    double volumen=volumenEspecialGrupo(g);
                    double residuo=fmod(volumen,1.0);
                    if(residuo<1e-9) residuo=1.0;
                    return residuo;
                };

                auto severidadMezclaPallets = [&](vector<vector<Pallet>>& CP)->double
                {
                    double sev = 0;
                    for(unsigned int f=0; f<CP.size(); f++)
                    {
                        for(unsigned int p=0; p<CP[f].size(); p++)
                        {
                            double totalPal = CP[f][p].nCajas();
                            if(totalPal <= 1e-9)
                                continue;
                            map<int,double> cajasPorProd;
                            for(unsigned int b=0; b<CP[f][p].BC.size(); b++)
                                cajasPorProd[CP[f][p].BC[b].get_idP()] += CP[f][p].BC[b].getCajas();
                            if(cajasPorProd.size() <= 1)
                                continue;
                            for(map<int,double>::iterator it=cajasPorProd.begin(); it!=cajasPorProd.end(); ++it)
                            {
                                double ratio = it->second / totalPal;
                                sev += it->second * (1.0 - ratio);
                            }
                        }
                    }
                    return sev;
                };

                auto scoreSolucion = [&](vector<vector<Pallet>>& CP, const vector<Edge_parts>& sob, int iter, const string& fase)->ScoreProductoPrimeroGrasp
                {
                    ScoreProductoPrimeroGrasp sc;
                    sc.cajas_sobrantes_total = cajasSobrantesTotal(sob);
                    sc.pallet_eq_sobrante_demanda = 0;
                    sc.kg_sobrantes_demanda = 0;
                    sc.cajas_sobrantes_demanda = 0;
                    sc.pallet_eq_sobrante_cuadratura = 0;
                    sc.kg_sobrantes_cuadratura = 0;
                    sc.cajas_sobrantes_cuadratura = 0;

                    for(unsigned int i=0; i<sob.size(); i++)
                    {
                        int id = get_Prod_id(sob[i].atributo, Prod);
                        double cap = capEfectivaProducto(id);
                        if(id>=0)
                        {
                            double cpp=Prod[id].get_CajasPallet(sob[i].destino_final_anticipado);
                            double capKg=Factor*CapKilosTrucks();
                            double capPeso=Prod[id].get_PesoCaja()>1e-9 ? capKg/Prod[id].get_PesoCaja():cpp;
                            cap=max(1.0,min(cpp,capPeso));
                        }
                        double cajas = sob[i].amount;
                        double kg = (id >= 0) ? cajas * Prod[id].get_PesoCaja() : 0.0;
                        double peq = cajas / max(1.0, cap);
                        bool cuadratura = (!sob[i].type.empty() && sob[i].type[0] == 'q');
                        if(cuadratura)
                        {
                            sc.pallet_eq_sobrante_cuadratura += peq;
                            sc.kg_sobrantes_cuadratura += kg;
                            sc.cajas_sobrantes_cuadratura += cajas;
                        }
                        else
                        {
                            sc.pallet_eq_sobrante_demanda += peq;
                            sc.kg_sobrantes_demanda += kg;
                            sc.cajas_sobrantes_demanda += cajas;
                        }
                    }

                    sc.severidad_mezcla = severidadMezclaPallets(CP);
                    sc.iteracion = iter;
                    sc.fase = fase;
                    return sc;
                };

                auto mejorScore = [&](const ScoreProductoPrimeroGrasp& A, const ScoreProductoPrimeroGrasp& B)->bool
                {
                    const double EPS = V55D1_EPS_SCORE;
                    // 05F RESCATE: prioridad lexicografica de negocio. Demanda real siempre
                    // domina a cuadratura; dentro de cada clase se compara primero el
                    // equivalente de pallets, luego kilos y luego cajas.
                    // Primero recuperar CAJAS reales, no un equivalente que puede
                    // dar preferencia a menos cajas con productos de bajo CPP.
                    if(V55D1_PRIORIDAD_CAJAS_ORIGINALES)
                    {
                        if(A.cajas_sobrantes_demanda + EPS < B.cajas_sobrantes_demanda) return true;
                        if(A.cajas_sobrantes_demanda > B.cajas_sobrantes_demanda + EPS) return false;
                    }
                    if(A.pallet_eq_sobrante_demanda + EPS < B.pallet_eq_sobrante_demanda) return true;
                    if(A.pallet_eq_sobrante_demanda > B.pallet_eq_sobrante_demanda + EPS) return false;
                    if(A.kg_sobrantes_demanda + EPS < B.kg_sobrantes_demanda) return true;
                    if(A.kg_sobrantes_demanda > B.kg_sobrantes_demanda + EPS) return false;
                    if(A.cajas_sobrantes_demanda + EPS < B.cajas_sobrantes_demanda) return true;
                    if(A.cajas_sobrantes_demanda > B.cajas_sobrantes_demanda + EPS) return false;

                    if(A.pallet_eq_sobrante_cuadratura + EPS < B.pallet_eq_sobrante_cuadratura) return true;
                    if(A.pallet_eq_sobrante_cuadratura > B.pallet_eq_sobrante_cuadratura + EPS) return false;
                    if(A.kg_sobrantes_cuadratura + EPS < B.kg_sobrantes_cuadratura) return true;
                    if(A.kg_sobrantes_cuadratura > B.kg_sobrantes_cuadratura + EPS) return false;
                    if(A.cajas_sobrantes_cuadratura + EPS < B.cajas_sobrantes_cuadratura) return true;
                    if(A.cajas_sobrantes_cuadratura > B.cajas_sobrantes_cuadratura + EPS) return false;

                    if(V55D1_CONCENTRACION_COMO_DESEMPATE)
                    {
                        if(A.severidad_mezcla + EPS < B.severidad_mezcla) return true;
                        if(A.severidad_mezcla > B.severidad_mezcla + EPS) return false;
                    }
                    return A.iteracion < B.iteracion;
                };

                auto construyeOrden = [&](int iter)->vector<int>
                {
                    vector<int> orden(grupos.size());
                    iota(orden.begin(), orden.end(), 0);

                    int modo = iter % 8;
                    if(iter < 8)
                    {
                        stable_sort(orden.begin(), orden.end(), [&](int ia, int ib)
                        {
                            int famA = familiaGrupo(ia);
                            int famB = familiaGrupo(ib);
                            if(famA != famB) return famA < famB;

                            if(modo == 0)
                            {
                                string ca = codigoGrupo(ia);
                                string cb = codigoGrupo(ib);
                                if(ca != cb) return ca < cb;
                            }
                            else if(modo == 1)
                            {
                                if(fabs(grupos[ia].cajas_totales - grupos[ib].cajas_totales) > 1e-9)
                                    return grupos[ia].cajas_totales > grupos[ib].cajas_totales;
                            }
                            else if(modo == 2)
                            {
                                int ma = minimoPalletsGrupo(ia);
                                int mb = minimoPalletsGrupo(ib);
                                if(ma != mb) return ma > mb;
                            }
                            else if(modo == 3)
                            {
                                double ra = residuoGrupo(ia);
                                double rb = residuoGrupo(ib);
                                if(fabs(ra - rb) > 1e-9) return ra > rb;
                            }
                            else if(modo == 4)
                            {
                                double ra = residuoGrupo(ia);
                                double rb = residuoGrupo(ib);
                                if(fabs(ra - rb) > 1e-9) return ra < rb;
                            }
                            else if(modo == 5)
                            {
                                double da = cajasDemandaGrupo(ia);
                                double db = cajasDemandaGrupo(ib);
                                if(fabs(da - db) > 1e-9) return da > db;
                            }
                            else if(modo == 6)
                            {
                                double qa = cajasCuadraturaGrupo(ia);
                                double qb = cajasCuadraturaGrupo(ib);
                                if(fabs(qa - qb) > 1e-9) return qa < qb;
                            }
                            else
                            {
                                double fa = grupos[ia].cajas_totales / max(1.0, capEfectivaGrupo(ia));
                                double fb = grupos[ib].cajas_totales / max(1.0, capEfectivaGrupo(ib));
                                if(fabs(fa - fb) > 1e-9) return fa > fb;
                            }

                            string ca = codigoGrupo(ia);
                            string cb = codigoGrupo(ib);
                            if(ca != cb) return ca < cb;
                            return grupos[ia].codigo_producto < grupos[ib].codigo_producto;
                        });
                        return orden;
                    }

                    // Iteraciones GRASP: construye una lista restringida de candidatos (RCL)
                    // y escoge aleatoriamente entre los mejores segun distintos criterios.
                    vector<int> restantes = orden;
                    vector<int> salida;
                    unsigned int seed = ConfigGraspPPEstricta().seed
                                      + (unsigned int)(1009 * (iter + 1))
                                      + (unsigned int)(9176 * (edge_id + 1))
                                      + (unsigned int)(131 * (filtro_origen + 2))
                                      + (unsigned int)(17 * (filtro_destino + 2))
                                      + (unsigned int)(7 * (filtro_descarga + 2));
                    mt19937 rng(seed);

                    int guardOrden = 0;
                    int maxGuardOrden = (int)restantes.size() + 5;
                    while(!restantes.empty() && guardOrden < maxGuardOrden)
                    {
                        guardOrden++;
                        stable_sort(restantes.begin(), restantes.end(), [&](int ia, int ib)
                        {
                            int famA = familiaGrupo(ia);
                            int famB = familiaGrupo(ib);
                            if(famA != famB) return famA < famB;

                            int criterio = (iter / 8) % 5;
                            if(criterio == 0)
                            {
                                if(fabs(grupos[ia].cajas_totales - grupos[ib].cajas_totales) > 1e-9)
                                    return grupos[ia].cajas_totales > grupos[ib].cajas_totales;
                            }
                            else if(criterio == 1)
                            {
                                int ma = minimoPalletsGrupo(ia);
                                int mb = minimoPalletsGrupo(ib);
                                if(ma != mb) return ma > mb;
                            }
                            else if(criterio == 2)
                            {
                                double ra = residuoGrupo(ia);
                                double rb = residuoGrupo(ib);
                                if(fabs(ra - rb) > 1e-9) return ra > rb;
                            }
                            else if(criterio == 3)
                            {
                                double da = cajasDemandaGrupo(ia);
                                double db = cajasDemandaGrupo(ib);
                                if(fabs(da - db) > 1e-9) return da > db;
                            }
                            else
                            {
                                double fa = grupos[ia].cajas_totales / max(1.0, capEfectivaGrupo(ia));
                                double fb = grupos[ib].cajas_totales / max(1.0, capEfectivaGrupo(ib));
                                if(fabs(fa - fb) > 1e-9) return fa > fb;
                            }

                            string ca = codigoGrupo(ia);
                            string cb = codigoGrupo(ib);
                            if(ca != cb) return ca < cb;
                            return grupos[ia].codigo_producto < grupos[ib].codigo_producto;
                        });

                        int rcl = min((int)restantes.size(), max(1, ConfigGraspPPEstricta().rcl));
                        uniform_int_distribution<int> dist(0, rcl - 1);
                        int pos = dist(rng);
                        salida.push_back(restantes[pos]);
                        restantes.erase(restantes.begin() + pos);
                    }
                    if(!restantes.empty())
                    {
                        cerr << "[GRASP-PP-EST][WARN] corte orden por guarda: arco=" << edge_id
                             << " restantes=" << restantes.size() << endl;
                        salida.insert(salida.end(), restantes.begin(), restantes.end());
                        restantes.clear();
                    }
                    return salida;
                };

                auto cargaOrdenProductoPrimero = [&](const vector<int>& orden,
                                                     vector<vector<Pallet>>& CargaPTrial,
                                                     vector<Edge_parts>& SobranteTrial,
                                                     int& lastPalletTrial)
                {
                    SobranteTrial.clear();
                    CargaPTrial.clear();
                    lastPalletTrial = createPallets(idFirstPallet, filtro_origen, filtro_destino,
                                                    filtro_descarga, xTrabajo, zP, CargaPTrial, Prod, FA);
                    for(unsigned int oo=0; oo<orden.size(); oo++)
                    {
                        int gidx = orden[oo];
                        if(gidx >= 0 && gidx < (int)grupos.size())
                            CargaGrupoProducto(grupos[gidx].batches, Prod, CargaPTrial, SobranteTrial);
                    }

                    for(unsigned int famAct = 0; famAct < CargaPTrial.size(); famAct++)
                        for(unsigned int pAct = 0; pAct < CargaPTrial[famAct].size(); pAct++)
                            CargaPTrial[famAct][pAct].OcupPesoCuad(Prod);
                };

                const auto tiempoInicioGraspV55d0 = std::chrono::steady_clock::now();
                int nIter = 1;
                if(ConfigGraspPPEstricta().usar_grasp && grupos.size() > 1)
                {
                    // 05D parametrico:
                    // nIter se controla desde GRASP_PP_ESTRICTO_CONFIG.txt.
                    // Por defecto queda en modo INTERMEDIO: mas busqueda que 05C,
                    // pero muy por debajo del GRASP pesado original.
                    int divisor = max(1, ConfigGraspPPEstricta().grupos_por_iter);
                    int iterSugeridas = ConfigGraspPPEstricta().iter_base
                                      + ((int)grupos.size() + divisor - 1) / divisor;
                    nIter = min(ConfigGraspPPEstricta().iter_max,
                                max(ConfigGraspPPEstricta().iter_min, iterSugeridas));
                }

                const int nIterBaseV55d0 = nIter;
                if(ConfigGraspPPEstricta().usar_grasp && grupos.size() > 1)
                    nIter *= GraspPPEstrictaParametros::FactorReplicasExperimental();
                int iterEjecutadasV55d0 = 0;

                vector<vector<Pallet>> CargaPMejor;
                vector<Edge_parts> SobranteMejor;
                ScoreProductoPrimeroGrasp scoreMejor;
                int lastPalletMejor = lastPallet;
                vector<int> ordenMejor;

                if(ConfigGraspPPEstricta().debug_progreso)
                {
                    cout << "[GRASP-PP-EST] arco=" << edge_id
                         << " filtro_origen=" << filtro_origen
                         << " filtro_destino=" << filtro_destino
                         << " filtro_descarga=" << filtro_descarga
                         << " grupos=" << grupos.size()
                         << " iter=" << nIter << endl;
                }

                for(int iter=0; iter<nIter; iter++)
                {
                    ++iterEjecutadasV55d0;
                    vector<int> orden = construyeOrden(iter);
                    vector<vector<Pallet>> CargaPTrial;
                    vector<Edge_parts> SobranteTrial;
                    int lastPalletTrial = lastPallet;

                    if(ConfigGraspPPEstricta().debug_iter)
                    {
                        cout << "[GRASP-PP-EST][iter] arco=" << edge_id
                             << " iter=" << iter + 1 << "/" << nIter
                             << " grupos=" << grupos.size() << " ..." << endl;
                    }

                    cargaOrdenProductoPrimero(orden, CargaPTrial, SobranteTrial, lastPalletTrial);
                    ScoreProductoPrimeroGrasp scoreTrial = scoreSolucion(CargaPTrial, SobranteTrial, iter, "GRASP");

                    if(ConfigGraspPPEstricta().debug_iter)
                    {
                        cout << "[GRASP-PP-EST][iter] arco=" << edge_id
                             << " iter=" << iter + 1 << "/" << nIter
                             << " demanda_peq=" << scoreTrial.pallet_eq_sobrante_demanda
                             << " demanda_kg=" << scoreTrial.kg_sobrantes_demanda
                             << " demanda_cajas=" << scoreTrial.cajas_sobrantes_demanda
                             << " q_peq=" << scoreTrial.pallet_eq_sobrante_cuadratura
                             << " q_kg=" << scoreTrial.kg_sobrantes_cuadratura
                             << " q_cajas=" << scoreTrial.cajas_sobrantes_cuadratura
                             << endl;
                    }

                    if(iter == 0 || mejorScore(scoreTrial, scoreMejor))
                    {
                        scoreMejor = scoreTrial;
                        CargaPMejor = CargaPTrial;
                        SobranteMejor = SobranteTrial;
                        lastPalletMejor = lastPalletTrial;
                        ordenMejor = orden;

                        if(ConfigGraspPPEstricta().corte_si_sobrante_cero
                           && scoreMejor.cajas_sobrantes_demanda <= 1e-9
                           && scoreMejor.cajas_sobrantes_cuadratura <= 1e-9)
                            break;
                    }
                }

                // R2_REEMPAQUE_ESTRICTO: si la mejor construccion aun deja demanda
                // real fuera, se reintenta la MISMA palletizacion estricta moviendo
                // cada producto critico al inicio del orden. CargaGrupoProducto sigue
                // imponiendo el minimo teorico de pallets por producto, por lo que R2
                // no introduce fragmentacion adicional.
                if(scoreMejor.cajas_sobrantes_demanda > 1e-9 && !ordenMejor.empty())
                {
                    vector<int> gruposCriticos;
                    set<int> vistosCriticos;
                    for(unsigned int ss=0; ss<SobranteMejor.size(); ss++)
                    {
                        if(!SobranteMejor[ss].type.empty() && SobranteMejor[ss].type[0] == 'q')
                            continue;
                        string claveCrit = ClaseFlujoDesdeType(SobranteMejor[ss].type) + "|"
                                         + SobranteMejor[ss].atributo + "|"
                                         + to_string(filtro_origen) + "|"
                                         + to_string(filtro_destino) + "|"
                                         + to_string(filtro_descarga);
                        map<string,int>::iterator itCrit = indiceGrupo.find(claveCrit);
                        if(itCrit != indiceGrupo.end() && vistosCriticos.insert(itCrit->second).second)
                            gruposCriticos.push_back(itCrit->second);
                    }

                    stable_sort(gruposCriticos.begin(), gruposCriticos.end(), [&](int ia, int ib)
                    {
                        double ca = capEfectivaGrupo(ia);
                        double cb = capEfectivaGrupo(ib);
                        if(fabs(ca-cb) > 1e-9) return ca < cb; // productos rigidos primero
                        double da = cajasDemandaGrupo(ia) / max(1.0, ca);
                        double db = cajasDemandaGrupo(ib) / max(1.0, cb);
                        if(fabs(da-db) > 1e-9) return da > db;
                        return codigoGrupo(ia) < codigoGrupo(ib);
                    });

                    for(unsigned int rr=0; rr<gruposCriticos.size(); rr++)
                    {
                        int gcrit = gruposCriticos[rr];
                        vector<int> ordenR2 = ordenMejor;
                        vector<int>::iterator posCrit = find(ordenR2.begin(), ordenR2.end(), gcrit);
                        if(posCrit != ordenR2.end())
                        {
                            ordenR2.erase(posCrit);
                            ordenR2.insert(ordenR2.begin(), gcrit);
                        }

                        vector<vector<Pallet>> CargaPR2;
                        vector<Edge_parts> SobranteR2;
                        int lastPalletR2 = lastPalletMejor;
                        int iterR2 = nIter + (int)rr;
                        cargaOrdenProductoPrimero(ordenR2, CargaPR2, SobranteR2, lastPalletR2);
                        ScoreProductoPrimeroGrasp scoreR2 = scoreSolucion(CargaPR2, SobranteR2, iterR2, "R2_REEMPAQUE_ESTRICTO");

                        if(mejorScore(scoreR2, scoreMejor))
                        {
                            scoreMejor = scoreR2;
                            CargaPMejor = CargaPR2;
                            SobranteMejor = SobranteR2;
                            lastPalletMejor = lastPalletR2;
                            ordenMejor = ordenR2;
                        }
                    }
                }

                if(ConfigGraspPPEstricta().debug_progreso)
                {
                    cout << "[GRASP-PP-EST] arco=" << edge_id
                         << " mejor_iter=" << scoreMejor.iteracion
                         << " fase=" << scoreMejor.fase
                         << " demanda_peq=" << scoreMejor.pallet_eq_sobrante_demanda
                         << " demanda_kg=" << scoreMejor.kg_sobrantes_demanda
                         << " demanda_cajas=" << scoreMejor.cajas_sobrantes_demanda
                         << " q_peq=" << scoreMejor.pallet_eq_sobrante_cuadratura
                         << " q_kg=" << scoreMejor.kg_sobrantes_cuadratura
                         << " q_cajas=" << scoreMejor.cajas_sobrantes_cuadratura
                         << " severidad_mezcla=" << scoreMejor.severidad_mezcla
                         << endl;
                }

                V55d0::Registro regV55d0;
                regV55d0.arco = edge_id;
                regV55d0.origen = filtro_origen;
                regV55d0.destino = filtro_destino;
                regV55d0.descarga = filtro_descarga;
                regV55d0.grupos = (int)grupos.size();
                regV55d0.iter_base = nIterBaseV55d0;
                regV55d0.iter_plan = nIter;
                regV55d0.iter_ejecutadas = iterEjecutadasV55d0;
                regV55d0.mejor_iter = scoreMejor.iteracion;
                regV55d0.fase = scoreMejor.fase;
                regV55d0.demanda_peq = scoreMejor.pallet_eq_sobrante_demanda;
                regV55d0.demanda_kg = scoreMejor.kg_sobrantes_demanda;
                regV55d0.demanda_cajas = scoreMejor.cajas_sobrantes_demanda;
                regV55d0.cuad_peq = scoreMejor.pallet_eq_sobrante_cuadratura;
                regV55d0.cuad_kg = scoreMejor.kg_sobrantes_cuadratura;
                regV55d0.cuad_cajas = scoreMejor.cajas_sobrantes_cuadratura;
                regV55d0.severidad_mezcla = scoreMejor.severidad_mezcla;
                regV55d0.segundos_grasp = std::chrono::duration_cast<std::chrono::duration<double> >(
                    std::chrono::steady_clock::now() - tiempoInicioGraspV55d0).count();
                V55d0::Registrar(regV55d0);

                CargaPAux = CargaPMejor;
                SobranteAux = SobranteMejor;
                lastPallet = lastPalletMejor;
            }
        }
        else
        {
            if(PRIORIZAR_DEMANDA_SOBRE_CUADRATURA)
            {
                vector<Edge_parts> xDemanda;
                vector<Edge_parts> xCuadratura;

                for(unsigned int i = 0; i < xTrabajo.size(); i++)
                {
                    bool cond = false;
                    if((xTrabajo[i].id_predec == -1) || (xTrabajo[i].id_predec == filtro_origen))
                    {
                        if((xTrabajo[i].id_sucesor == -1) || (xTrabajo[i].id_sucesor == filtro_destino))
                        {
                            if(xTrabajo[i].descarga == filtro_descarga)
                                cond = true;
                        }
                    }

                    if(cond)
                    {
                        if(EsBatchCuadratura(xTrabajo[i]))
                            xCuadratura.push_back(xTrabajo[i]);
                        else
                            xDemanda.push_back(xTrabajo[i]);
                    }
                }

                // Fase 1: siempre cargar primero demanda normal (x).
                for(unsigned int i = 0; i < xDemanda.size(); i++)
                {
                    CargaAmountEP(xDemanda[i], Prod, CargaPAux, SobranteAux);
                }

                // Identificar familias que ya tienen demanda normal en sobrante.
                // Para esas familias NO se carga cuadratura; se deja abajo como sobrante.
                // Esto evita que qx ocupe capacidad de pallets cuando todavía quedó x sin cargar.
                set<int> familiasConDemandaSobrante;
                for(unsigned int i = 0; i < SobranteAux.size(); i++)
                {
                    if(!EsBatchCuadratura(SobranteAux[i]))
                    {
                        int idP = get_Prod_id(SobranteAux[i].atributo, Prod);
                        if(idP >= 0)
                            familiasConDemandaSobrante.insert(Prod[idP].get_familia());
                    }
                }

                // Fase 2: cargar cuadratura solo si la familia no dejó demanda x abajo.
                for(unsigned int i = 0; i < xCuadratura.size(); i++)
                {
                    int idP = get_Prod_id(xCuadratura[i].atributo, Prod);
                    int Fam = Prod[idP].get_familia();

                    if(familiasConDemandaSobrante.find(Fam) == familiasConDemandaSobrante.end())
                    {
                        CargaAmountEP(xCuadratura[i], Prod, CargaPAux, SobranteAux);
                    }
                    else
                    {
                        SobranteAux.push_back(xCuadratura[i]);
                    }
                }
            }
            else
            {
                for(unsigned int i = 0; i < xTrabajo.size(); i++)
                {
                    bool cond = false;
                    if((xTrabajo[i].id_predec == -1) || (xTrabajo[i].id_predec == filtro_origen))
                    {
                        if((xTrabajo[i].id_sucesor == -1) || (xTrabajo[i].id_sucesor == filtro_destino))
                        {
                            if(xTrabajo[i].descarga == filtro_descarga)
                                cond = true;
                        }
                    }

                    if(cond)
                    {
                        CargaAmountEP(xTrabajo[i], Prod, CargaPAux, SobranteAux);
                    }
                }
            }

        }

        for(unsigned int famAct = 0; famAct < CargaPAux.size(); famAct++)
        {
            for(unsigned int pAct = 0; pAct < CargaPAux[famAct].size(); pAct++)
                CargaPAux[famAct][pAct].OcupPesoCuad(Prod);
        }

        if((NcajasSobrante(SobranteAux) == 0) || (xTrabajo.size() < PGRASP) || (!USAR_GRASP_PALLETS))
        {
            CargaP = CargaPAux;
            Sobrante = SobranteAux;
        }
        else    //implemento GRASP a ver si subo el sobrante a los pallets
        {
            // V5.1: rand() usa una sola semilla global reproducible inicializada en main.
            
            vector<vector<Pallet>> CargaPMejor = CargaPAux;
            vector<Edge_parts> SobranteMejor = SobranteAux;
            
            //número de iteraciones del GRASP
            for(unsigned int g=0; g<ITER_GRASP; g++)
            {
                lastPallet = createPallets(idFirstPallet, filtro_origen, filtro_destino, filtro_descarga, xTrabajo, zP, CargaPAux, Prod, FA);
                bool NotAssigned = true;
                set<int> counter;       //mantiene los xP que voy prendiendo
                set<int>::iterator it;
                while(NotAssigned)
                {
                    vector<int> GRASP_Candidates;
                    for(unsigned int i=0; i<xTrabajo.size(); i++)
                    {
                        bool cond = false;
                        bool cond2 = counter.find(i) != counter.end();
                        
                        if((xTrabajo[i].id_predec == -1)||(xTrabajo[i].id_predec == filtro_origen))
                        {
                            if((xTrabajo[i].id_sucesor == -1)||(xTrabajo[i].id_sucesor == filtro_destino))
                            {
                                if(xTrabajo[i].descarga == filtro_descarga)
                                    cond = true;
                            }
                        }

                        if((cond)&&(!cond2))
                            GRASP_Candidates.push_back(i);
                        if(GRASP_Candidates.size() == PGRASP)
                            break;
                    }   // end for
                    size_t NN = GRASP_Candidates.size();
                    if(NN == 0) {
                        NotAssigned = false;
                    }
                    else {
                        int Rnumber = rand() % NN;  // si NN = 3, genera RV 0,1,2
                        CargaAmountEP(xTrabajo[GRASP_Candidates[Rnumber]],Prod,CargaPAux,SobranteAux);
                        counter.insert(GRASP_Candidates[Rnumber]);
                    }
                }       // end while not assigned
                
                if(NcajasSobrante(SobranteAux) < NcajasSobrante(SobranteMejor))
                {
                    SobranteMejor = SobranteAux;
                    CargaPMejor = CargaPAux;
                }
                
                SobranteAux.clear();
                CargaPAux.clear();
                
            }       // end for iterando con el GRASP
            
            CargaP = CargaPMejor;
            Sobrante = SobranteMejor;
            
        }       // end else GRASP
        
    }   // end xP > 0

    // acá se actualiza la ocupación, peso y datos de cuadratura de los pallets
    
    for(unsigned int k=0; k<NF; k++)
    {
        for(unsigned int i=0; i<CargaP[k].size(); i++)
            CargaP[k][i].OcupPesoCuad(Prod);
    }



    return(lastPallet);
}       // end carga Pallets a productos


//**************************** CREANDO LOS CAMIONES **************************************

int Edge::createCamiones(int idFirstCamion, int filtro_origen, int filtro_destino, vector<Edge_parts>& yP, vector<Camion>& CamionesP, vector<Node>& Nodes, size_t NF)
{
    int kk = idFirstCamion;
    
    if(yP.size()>0)
    {
        for(unsigned int i=0; i<yP.size(); i++)
        {
            string Clasif;
            if((Nodes[unode].get_type() == 1) && (Nodes[dnode].get_type() == 1) && (yP[i].type == "y"))
               Clasif = "interplanta";
            else
               Clasif = "primario";
               
            bool cond = false;
            
    //        cout << "cond: " << yP[i].id_predec << ":" << yP[i].id_sucesor << endl;
            
            if((yP[i].id_predec == -1)||(yP[i].id_predec == filtro_origen))
                if((yP[i].id_sucesor == -1)||(yP[i].id_sucesor == filtro_destino))
                    cond = true;
            
            if(cond)
            {
                    int TotalC = (int)yP[i].amount;
  
                    for(unsigned int j=0; j<TotalC; j++)
                    {
                        CamionesP.push_back(Camion(kk, yP[i].atributo, edge_id, yP[i].id_predec, yP[i].id_sucesor, Clasif, NF, transportes[yP[i].atributo].volumen, transportes[yP[i].atributo].peso, transportes[yP[i].atributo].minP, transportes[yP[i].atributo].maxP));
                        kk++;
                    }
            }
           
        }   // end for
    }// END IF
    
    return(kk);
}                   // end createCamiones()

//*************************** ALGORITMO QUE CARGA PALLETS A CAMIONES *****************************
//************************************************************************************************
void Edge::LoadCamiones(vector<Camion>& CamionesP, int k, vector<Pallet>& P1, int p1_id, vector<Pallet>& P2, int p2_id, vector<Producto>& Prod, vector<trioPallet>& sobranteP)
{
    double PesoExtra = P1[p1_id].peso + P2[p2_id].peso;
    bool RestrP = CamionesP[k].sobreCargaP(2);
    bool RestrK = CamionesP[k].sobreCargaK(PesoExtra, Prod);
    bool condf = CamionesP[k].Fresco1capa;
        
    if((!RestrP)&&(!RestrK)&&(!condf))
    {
        CamionesP[k].carga.push_back(P1[p1_id]);
        CamionesP[k].carga.back().set_camion(CamionesP[k].get_idc());
        CamionesP[k].PalletsPorFamilia[P1[p1_id].familia]++;
        P1[p1_id].set_camion(k);
        CamionesP[k].carga.push_back(P2[p2_id]);
        CamionesP[k].carga.back().set_camion(CamionesP[k].get_idc());
        CamionesP[k].PalletsPorFamilia[P2[p2_id].familia]++;
        P2[p2_id].set_camion(k);
        CamionesP[k].computePesoOcupacion();
        
    }       // end if
    else
    {
        if((k+1) < CamionesP.size())
            LoadCamiones(CamionesP, k+1, P1, p1_id, P2,p2_id, Prod, sobranteP);
        else
        {
            sobranteP.push_back(trioPallet(P1[p1_id].familia, p1_id, P1[p1_id].peso));
            sobranteP.push_back(trioPallet(P2[p2_id].familia, p2_id, P2[p2_id].peso));
        }
    }       // end else
}       // end LoadCamiones

void Edge::LoadCamionesSingle(vector<Camion>& CamionesP, int k, vector<Pallet>& P1, int p1_id, vector<Producto>& Prod, vector<trioPallet>& sobranteP, vector<Familia>& FA)
{
    double PesoExtra = P1[p1_id].peso;
    bool RestrP = CamionesP[k].sobreCargaP(1);
    bool RestrK = CamionesP[k].sobreCargaK(PesoExtra, Prod);
    
    bool cong = FA[P1[p1_id].familia].congelado;
//    bool cong = (P1[p1_id].getf() == 2) || (P1[p1_id].getf() == 3) || (P1[p1_id].getf() == 4);
    
    bool condf = (CamionesP[k].Fresco1capa)&&(cong);
    
    if((!RestrP)&&(!RestrK)&&(!condf))
    {
        CamionesP[k].carga.push_back(P1[p1_id]);
        CamionesP[k].carga.back().set_camion(CamionesP[k].get_idc());
        CamionesP[k].PalletsPorFamilia[P1[p1_id].familia]++;
        P1[p1_id].set_camion(k);
        CamionesP[k].computePesoOcupacion();
        
    }       // end if
    else
    {
        if((k+1) < CamionesP.size())
            LoadCamionesSingle(CamionesP, k+1, P1, p1_id, Prod, sobranteP,FA);
        else
            sobranteP.push_back(trioPallet(P1[p1_id].familia, p1_id, P1[p1_id].peso));
    }       // end else
}       // end LoadCamiones

//función para ordenar vector de Camiones según fammilia que corresponde
void OrdenaCamionesFamilia(int familia, vector<Camion>& CamionesP)
{
    for(unsigned int pp=0; pp<CamionesP.size(); pp++)
        CamionesP[pp].computePesoOcupacion();
    
    if(NoFamilia)
        sort(CamionesP.begin(),CamionesP.end(),&CompareCamion);
    else
    {
        if(familia == 0)
            sort(CamionesP.begin(),CamionesP.end(),&CompareCamionF0);
        else if(familia == 1)
            sort(CamionesP.begin(),CamionesP.end(),&CompareCamionF1);
        else if(familia == 2)
            sort(CamionesP.begin(),CamionesP.end(),&CompareCamionF2);
        else if(familia == 3)
            sort(CamionesP.begin(),CamionesP.end(),&CompareCamionF3);
        else if(familia == 4)
            sort(CamionesP.begin(),CamionesP.end(),&CompareCamionF4);
        else if(familia == 5)
            sort(CamionesP.begin(),CamionesP.end(),&CompareCamionF5);
        else if(familia == 6)
            sort(CamionesP.begin(),CamionesP.end(),&CompareCamionF6);
        else if(familia == 7)
            sort(CamionesP.begin(),CamionesP.end(),&CompareCamionF7);
        else if(familia == 8)
            sort(CamionesP.begin(),CamionesP.end(),&CompareCamionF8);
        else if(familia == 9)
            sort(CamionesP.begin(),CamionesP.end(),&CompareCamionF9);
        else
            sort(CamionesP.begin(),CamionesP.end(),&CompareCamion);
    }
        
}

// fn que carga vector de productos congelados en vector de camiones, entra com input el hecho de traer o no fresco
void Edge::Carga_CongeladoV0(vector<Camion>& CamionesP, vector<Pallet>& CargaCongelados, bool HayFresco, size_t SizeCarga2, vector<trioPallet>& sobranteC, vector<Producto>& Prod)
{
    // +++++++++++++++++++++ cargando congelados ++++++++++++++++++++++++++++
    if(CamionesP.size() > 0)
    {
        if(NoFamilia)
            OrdenaCamionesFamilia(0,CamionesP);
        for(unsigned int k=0; k<SizeCarga2; k++)
        {
            if(!NoFamilia)
            {
                int fam = CargaCongelados[2*k].familia;
                OrdenaCamionesFamilia(fam,CamionesP);
            }
            LoadCamiones(CamionesP,0,CargaCongelados, 2*k, CargaCongelados, 2*k+1, Prod, sobranteC);
        }
        // AJUSTA CONGELADOS EN CASO QUE HAYA FRESCO QUE CARGAR
        if(HayFresco)
        {
            int nit = 0;
            bool cond = AjustaCamiones(CamionesP, Prod);
            
            while((!cond) && (nit < ITERAJUSTECong))
            {
                nit++;
                cond = AjustaCamiones(CamionesP, Prod);

            }
        }
    }
    else
    {
        for(unsigned int m=0; m<CargaCongelados.size(); m++)
            sobranteC.push_back(trioPallet(CargaCongelados[m].familia, m, CargaCongelados[m].peso));
    }
}       // end fn Carga_CongeladoV0

// fn que carga vector de productos congelados en vector de camiones, entra com input el hecho de traer o no fresco
void Edge::Carga_CongeladoV1(vector<Camion>& CamionesP, vector<Pallet>& CargaCongelados, bool HayFresco, size_t SizeCarga2, vector<trioPallet>& sobranteC, vector<Producto>& Prod)
{
    // +++++++++++++++++++++ cargando congelados ++++++++++++++++++++++++++++
    if(CamionesP.size() > 0)    //acá cargo para tratar de cumplir las condiciones de mínimo y máximo para congelados. Se corre ajuste de congelados, sólo en caso de tener productos frescos en este mismo arco
    {
        for(unsigned int pp=0; pp<CamionesP.size(); pp++)
            CamionesP[pp].computePesoOcupacion();
        sort(CamionesP.begin(),CamionesP.end(),&CompareCamion);
              
        int i=0;
        int MaxCarga = CamionesP[i].maxPalletsC;
        
        for(unsigned int k=0; k<SizeCarga2; k++)
        {
            LoadCamiones(CamionesP,i,CargaCongelados, 2*k, CargaCongelados, 2*k+1, Prod, sobranteC);
            for(unsigned int pp=0; pp<CamionesP.size(); pp++)
                CamionesP[pp].computePesoOcupacion();
            if(CamionesP[i].carga.size() == MaxCarga)
            {
                i++;
                if(i<CamionesP.size())
                {
                    if(CamionesP[i].carga.size() >= CamionesP[i].maxPalletsC)
                        MaxCarga = CamionesP[i].capacP;
                    else
                        MaxCarga = CamionesP[i].maxPalletsC;
                }
            }   // end if
            if(i==CamionesP.size())
            {
                i = 0;
                if(CamionesP[i].carga.size() >= CamionesP[i].maxPalletsC)
                    MaxCarga = CamionesP[i].capacP;
                else
                    MaxCarga = CamionesP[i].maxPalletsC;
            }   // end if
        }       // end for k para carga de pallets

        // AJUSTA CONGELADOS EN CASO QUE HAYA FRESCO QUE CARGAR
        if(HayFresco)
        {
            int nit = 0;
            bool cond = AjustaCamiones(CamionesP, Prod);
            
            while((!cond) && (nit < ITERAJUSTECong))
            {
                nit++;
                cond = AjustaCamiones(CamionesP, Prod);
            }
        }
    }       //  fin caso donde cargo primer arco PP o PS, acá debo imponer condición mínimo y máximo para congelados
    else
    {
        for(unsigned int m=0; m<CargaCongelados.size(); m++)
            sobranteC.push_back(trioPallet(CargaCongelados[m].familia, m, CargaCongelados[m].peso));
    }
}       // end fn Carga_CongeladoV1

// fn que carga vector de productos congelados en vector de camiones, entra com input el hecho de traer o no fresco
void Edge::Carga_CongeladoV2(vector<Camion>& CamionesP, vector<Pallet>& CargaCongelados, bool HayFresco, size_t SizeCarga2, vector<trioPallet>& sobranteC, vector<Producto>& Prod)
{
    // +++++++++++++++++++++ cargando congelados ++++++++++++++++++++++++++++
    if(CamionesP.size() > 0)    //acá cargo para tratar de cumplir las condiciones de mínimo y máximo para congelados. Se corre ajuste de congelados, sólo en caso de tener productos frescos en este mismo arco
    {

        if(NoFamilia)
            OrdenaCamionesFamilia(0,CamionesP);
        for(unsigned int k=0; k<SizeCarga2; k++)
        {
            if(!NoFamilia)
            {
                int fam = CargaCongelados[2*k].familia;
                OrdenaCamionesFamilia(fam,CamionesP);
            }
            LoadCamiones(CamionesP,0,CargaCongelados, 2*k, CargaCongelados, 2*k+1, Prod, sobranteC);
        }
        
        // AJUSTA CONGELADOS EN CASO QUE HAYA FRESCO QUE CARGAR
        if(HayFresco)
        {
            int nit = 0;
            bool cond = AjustaCamiones2(CamionesP, Prod);
            while((!cond) && (nit < ITERAJUSTECong))
            {
                nit++;
                cond = AjustaCamiones2(CamionesP, Prod);
            }
        }
    }       //  fin caso donde cargo primer arco PP o PS, acá debo imponer condición mínimo y máximo para congelados
    else
    {
        for(unsigned int m=0; m<CargaCongelados.size(); m++)
            sobranteC.push_back(trioPallet(CargaCongelados[m].familia, m, CargaCongelados[m].peso));
    }
}       // end fn Carga_CongeladoV2

// esta fn recibe como inputvector CargaP que hay que subir a los camiones, que se crean en el arco además de los que podrian venir con algún espacio desde otro arco CamionesPrevios
int Edge::LoadCamionesEdge(int idFirstCamion, vector<Camion>& CamionesPrevios, vector<Camion>& CamionesP, vector<vector<Pallet>>& CargaP1, vector<vector<Pallet>>& CargaP2, vector<Edge_parts>& yP, vector<Producto>& Prod, vector<Node>& Nodes, int  filtro_origen, int filtro_destino, vector<Pallet>& sobranteF, bool consolidacion,  vector<Familia>& FA)
{
    // Primero se generan los vectores por separado de carga congelados y carga no congelados
    // Partimos generando vector de congelados
    vector<Pallet> CargaCongelados;
    CargaCongelados.clear();
    
    if(CargaP1.size() > 0)
    {
        for(unsigned int i=0; i<FA.size(); i++)
        {
           if((FA[i].congelado)&&(CargaP1[i].size()>0))
           {
               for(unsigned int j=0; j<CargaP1[i].size(); j++)
               {

                  if((CargaP1[i][j].get_next_edge() == -1)||(CargaP1[i][j].get_next_edge() == filtro_destino)||(consolidacion))
                 {
                     if((CargaP1[i][j].get_prev_edge() == -1)||(CargaP1[i][j].get_prev_edge() == filtro_origen)||(consolidacion))
                                  CargaCongelados.push_back(CargaP1[i][j]);
                 }
               }
           }    // end if
            
        }   // end for recorriendo familias
    }       // end if CargaP1.size() > 0
        
    if(CargaP2.size() > 0)
    {
        for(unsigned int i=0; i<FA.size(); i++)
        {
           if((FA[i].congelado)&&(CargaP2[i].size()>0))
           {
               for(unsigned int j=0; j<CargaP2[i].size(); j++)
               {
                   if((CargaP2[i][j].get_next_edge() == -1)||(CargaP2[i][j].get_next_edge() == filtro_destino)||(consolidacion))
                   {
                       if((CargaP2[i][j].get_prev_edge() == -1)||(CargaP2[i][j].get_prev_edge() == filtro_origen)||(consolidacion))
                                      CargaCongelados.push_back(CargaP2[i][j]);
                   }
                   
               }
           }        // end if
        }           // end for
        
    }       // end if
    
    // ahora se genera vector de productos no congelados
    vector<Pallet> CargaNoCongelados;
    CargaNoCongelados.clear();
    
    if(CargaP1.size() > 0)
    {
        for(unsigned int i=0; i<FA.size(); i++)
        {
           if((!FA[i].congelado)&&(CargaP1[i].size()>0))
           {
               for(unsigned int j=0; j<CargaP1[i].size(); j++)
               {
                  if((CargaP1[i][j].get_next_edge() == -1)||(CargaP1[i][j].get_next_edge() == filtro_destino)||(consolidacion))
                  {
                     if((CargaP1[i][j].get_prev_edge() == -1)||(CargaP1[i][j].get_prev_edge() == filtro_origen)||(consolidacion))
                                    CargaNoCongelados.push_back(CargaP1[i][j]);
                  }
               }
           }      // end if
        }         // end for
    }             // end if
  
    if(CargaP2.size() > 0)
    {
        for(unsigned int i=0; i<FA.size(); i++)
        {
           if((!FA[i].congelado)&&(CargaP2[i].size()>0))
           {
               for(unsigned int j=0; j<CargaP2[i].size(); j++)
               {
                   if((CargaP2[i][j].get_next_edge() == -1)||(CargaP2[i][j].get_next_edge() == filtro_destino)||(consolidacion))
                   {
                       if((CargaP2[i][j].get_prev_edge() == -1)||(CargaP2[i][j].get_prev_edge() == filtro_origen)||(consolidacion))
                                       CargaNoCongelados.push_back(CargaP2[i][j]);
                   }
               }
               
           }      // end if
        }         // end for
    }             // end if
  
    //++++++++++++++ AHORA SE CARGAN LOS CONGELADOS PRIMERO DE A PARES Y RESPETANDO CONDICION SI VECTOR DE NO CONGELADOS TIENE TAMAÑO > 0+++++++++++++++++++++++++++
    bool HayFresco = true;
    if(CargaNoCongelados.size()==0)
        HayFresco = false;
    //ordena los pallets con criterio de familia primero y peso después (mayor peso primero)
    CargaCongelados = sortCPs(CargaCongelados, &CompareFam);
    
    // creo los camiones requeridos para ese arco, si no hay
    int idLastCam = createCamiones(idFirstCamion,filtro_origen,filtro_destino,yP,CamionesP,Nodes,FA.size());
    
    vector<trioPallet> sobrante;
    sobrante.clear();
    vector<trioPallet> sobrante2;
    sobrante2.clear();
    vector<trioPallet> sobrante3;
    sobrante3.clear();
    vector<trioPallet> sobrante4;
    sobrante4.clear();
    vector<trioPallet> sobrante5;
    sobrante5.clear();
   
    // SE CARGA DE A PARES DE PALLETS CONGELADOS, PRIMERO TODAS LAS FAMILIAS CONGELADOS, DE AHÍ SE REORDENA LA LISTA DE CAMIONES, Y SE SIGUE CARGANDO EL RESTO DE LAS FAMILIAS DE A UN PALLET A LA VEZ
    
    int resto = CargaCongelados.size() % 2;
    if(resto != 0)      // número impar de pallets congelado
        CargaCongelados.push_back(Pallet(-100, 4, -1, -1, -1));   //pallet congelado dummy (de familia 5 con id 4)
        
      int SizeCarga2 = floor(0.5*CargaCongelados.size());
    
    if(COND_CONGELADO == 0)
        Carga_CongeladoV0(CamionesP, CargaCongelados, HayFresco, SizeCarga2, sobrante, Prod);
    else if(COND_CONGELADO == 1)
        Carga_CongeladoV1(CamionesP, CargaCongelados, HayFresco, SizeCarga2, sobrante, Prod);
    else if(COND_CONGELADO == 2)
        Carga_CongeladoV2(CamionesP, CargaCongelados, HayFresco, SizeCarga2, sobrante, Prod);
   
    if(!HayFresco)
    {
        if((CamionesPrevios.size() > 0) && (sobrante.size() > 1))
        {
           sort(sobrante.begin(),sobrante.end(),&CompareFamTrio);
           int SizeCarga22 = floor(0.5*sobrante.size());
           
            if(NoFamilia)
                OrdenaCamionesFamilia(0,CamionesPrevios);
           for(unsigned int k=0; k<SizeCarga22; k++)
            {
                if(!NoFamilia)
                {
                    int fam = sobrante[2*k].fam;
                    OrdenaCamionesFamilia(fam,CamionesPrevios);
                }
                LoadCamiones(CamionesPrevios,0,CargaCongelados, sobrante[2*k].idPallet, CargaCongelados, sobrante[2*k+1].idPallet, Prod, sobrante2);
            }
        }
        
        else if((CamionesPrevios.size() > 0) && (sobrante.size() == 1))
        {
           int fam = sobrante[0].fam;
           OrdenaCamionesFamilia(fam,CamionesPrevios);
            
            LoadCamionesSingle(CamionesPrevios, 0, CargaCongelados,sobrante[0].idPallet,Prod,sobrante3, FA);
        }
        else if((CamionesPrevios.size() == 0) && (sobrante.size() > 0))
            sobrante2 = sobrante;
    }       // termino de chequear si no hay fresco
    else
        sobrante2 = sobrante;
    
    //++++++++++ acá se arregla el posible caso donde quede algún camión cargado con menos que el mínimo de congelados, el modelo en este caso debería tener holgura para cargar fresco, así que se rellena con pallets dummies
    for(unsigned int k=0; k<CamionesP.size(); k++)
    {
        if((CamionesP[k].nPallets() < CamionesP[k].minPalletsC) && (CamionesP[k].nPallets() > 0))
        {
            size_t palletsParaAgregar = CamionesP[k].minPalletsC - CamionesP[k].nPallets();
            for(unsigned int m=0; m<palletsParaAgregar; m++)
                CamionesP[k].carga.push_back(Pallet(-100, 4, -1, -1, -1));
        }
    }       // end for
    
    //++++++++++ todos los pallets de productos NO congelados se cargan a continuación de a uno a la vez +++++++++
     
    //ordena los pallets conc criterio de peso (mayor peso primero)
  //  CargaNoCongelados = sortCPs(CargaNoCongelados, &ComparePeso);
    sort(CargaNoCongelados.begin(),CargaNoCongelados.end(),&CompareFam);
    
    //cargando los productos no congelados
    if(CamionesP.size()>0)
    {
        if(NoFamilia)
            OrdenaCamionesFamilia(0,CamionesP);
        for(unsigned int j=0; j<CargaNoCongelados.size(); j++)
        {
            if(!NoFamilia)
            {
                int fam = CargaNoCongelados[j].familia;
                OrdenaCamionesFamilia(fam,CamionesP);
            }
            LoadCamionesSingle(CamionesP, 0, CargaNoCongelados,j,Prod,sobrante4, FA);
        }
    }
    else
    {
        for(unsigned int m=0; m<CargaNoCongelados.size(); m++)
            sobrante4.push_back(trioPallet(CargaNoCongelados[m].familia, m, CargaNoCongelados[m].peso));
    }
    
    // cargo en la segunda flota lo que queda remanente
    if((CamionesPrevios.size() > 0) && (sobrante4.size() > 0))
    {
        sort(sobrante4.begin(),sobrante4.end(),&CompareFamTrio);
        for(unsigned int k=0; k<sobrante4.size(); k++)
        {
            int fam = sobrante4[k].fam;
            OrdenaCamionesFamilia(fam,CamionesPrevios);
            LoadCamionesSingle(CamionesPrevios,0,CargaNoCongelados, sobrante4[k].idPallet, Prod, sobrante5, FA);
        }
    }
    else if((CamionesPrevios.size() == 0) && (sobrante4.size() > 0))
        sobrante5 = sobrante4;
    
    // pallets que no se pudieron cargar
    sobranteF.clear();
    for(unsigned int k=0; k<sobrante2.size(); k++)
        sobranteF.push_back(CargaCongelados[sobrante2[k].idPallet]);
    for(unsigned int k=0; k<sobrante3.size(); k++)
        sobranteF.push_back(CargaCongelados[sobrante3[k].idPallet]);
    for(unsigned int k=0; k<sobrante5.size(); k++)
        sobranteF.push_back(CargaNoCongelados[sobrante5[k].idPallet]);


    
    return(idLastCam);
    
}       // end LoadCamionesEdge

bool Edge::CheckPalletCargado(int search_idP)
{
    if(CamionesD.size() > 0)
    {
        for(unsigned int j=0; j<CamionesD.size(); j++)
        {
            if(CamionesD[j].carga.size()>0)
            {
                for(unsigned l=0; l<CamionesD[j].carga.size(); l++)
                    if(CamionesD[j].carga[l].getid_pallet() == search_idP)
                        return(true);
            }
                  
        }
    }       //check camiones D
    
    if(Camiones2.size() > 0)
    {
        for(unsigned int j=0; j<Camiones2.size(); j++)
        {
            if(Camiones2[j].size() > 0)
            {
                for(unsigned k=0; k<Camiones2[j].size(); k++)
                {
                    if(Camiones2[j][k].carga.size()>0)
                    {
                        for(unsigned l=0; l<Camiones2[j][k].carga.size(); l++)
                            if(Camiones2[j][k].carga[l].getid_pallet() == search_idP)
                                return(true);
                    }
                       
                }
            }
               
        }
    }       //check camiones 2
    
    if(CamionesS.size() > 0)
    {
        for(unsigned int j=0; j<CamionesS.size(); j++)
        {
            if(CamionesS[j].size() > 0)
            {
                for(unsigned k=0; k<CamionesS[j].size(); k++)
                {
                    if(CamionesS[j][k].carga.size()>0)
                    {
                        for(unsigned l=0; l<CamionesS[j][k].carga.size(); l++)
                            if(CamionesS[j][k].carga[l].getid_pallet() == search_idP)
                                return(true);
                    }
                       
                }
            }
               
        }
    }       //check camiones S
    
    return(false);
}       // end CheckPalletCarga

// imprime detalle de pallets no cargados en este arco
string Edge::PalletsNoCargados(vector<Node>& Nodes, vector<Producto>& Prod)
{
    stringstream s;
    s << "E:" << edge_id << "  NO: " << Nodes[unode].get_cod() << " ND: " << Nodes[dnode].get_cod() << endl;
    s << "  PALLETS NO CARGADOS" << endl;
    
    bool cond;
    bool condf = false;
    
    if(CargaD.size()>0)
    {
        s << "Pallets en CargaD" << endl;
        for(unsigned int k=0; k<CargaD.size(); k++)
        {
            if(CargaD[k].size()>0)
            {
                  for(unsigned int l=0; l<CargaD[k].size(); l++)
                  {
                      cond = CheckPalletCargado(CargaD[k][l].getid_pallet());
                      if(!cond)
                      {
                          s << CargaD[k][l].Print_pallet(Prod);
                          condf = true;
                      }
                  }
            }
              
        }
    }           // end if CargaD
    
    if(Carga2.size()>0)
    {
        s << "Pallets en Carga2" << endl;
        for(unsigned int k=0; k<Carga2.size(); k++)
        {
            if(Carga2[k].size()>0)
            {
                for(unsigned int l=0; l<Carga2[k].size(); l++)
                {
                    if(Carga2[k][l].size()>0)
                    {
                        for(unsigned int m=0; m<Carga2[k][l].size(); m++)
                        {
                            cond = CheckPalletCargado(Carga2[k][l][m].getid_pallet());
                            if(!cond)
                            {
                                s << Carga2[k][l][m].Print_pallet(Prod);
                                condf = true;
                            }
                        }
                    }
                }
                  
            }
            
        }
    }           // end if Carga2
    
    if(CargaR.size()>0)
    {
        s << "Pallets en CargaR" << endl;
        for(unsigned int k=0; k<CargaR.size(); k++)
        {
            if(CargaR[k].size()>0)
            {
                for(unsigned int l=0; l<CargaR[k].size(); l++)
                {
                    if(CargaR[k][l].size()>0)
                    {
                        for(unsigned int m=0; m<CargaR[k][l].size(); m++)
                        {
                            cond = CheckPalletCargado(CargaR[k][l][m].getid_pallet());
                            if(!cond)
                            {
                                s << CargaR[k][l][m].Print_pallet(Prod);
                                condf = true;
                            }
                        }
                    }
                }
                  
            }
            
        }
    }           // end if CargaR
    
    if(CargaS.size()>0)
    {
        s << "Pallets en CargaS" << endl;
        for(unsigned int k=0; k<CargaS.size(); k++)
        {
            if(CargaS[k].size()>0)
            {
                for(unsigned int l=0; l<CargaS[k].size(); l++)
                {
                    if(CargaS[k][l].size()>0)
                    {
                        for(unsigned int m=0; m<CargaS[k][l].size(); m++)
                        {
                            cond = CheckPalletCargado(CargaS[k][l][m].getid_pallet());
                            if(!cond)
                            {
                                s << CargaS[k][l][m].Print_pallet(Prod);
                                condf = true;
                            }
                        }
                    }
                }
                  
            }
            
        }
    }           // end if CargaS
    
    if(condf)
        return s.str();
    else
        return ("CARGA COMPLETA");
}       // end fn que imprime pallets no cargados

//cuenta número de pallets de un cierto producto id_producto llegando a nodo fin de este edge
double Edge::Pallets_producto(string id_producto, vector<Node>& Nodes, vector<Producto>& Prod)
{
    double sum = 0;
    //primero chequeo camiones directos
    if(CamionesD.size()>0)
    {
        for(unsigned int j=0; j<CamionesD.size(); j++)
        {
            if(CamionesD[j].carga.size()>0)
            {
                for(unsigned int k=0; k<CamionesD[j].carga.size(); k++)
                {
                    if(CamionesD[j].carga[k].BC.size() > 0)
                    {
                        for(unsigned int l=0; l<CamionesD[j].carga[k].BC.size(); l++)
                        {
                            if(CamionesD[j].carga[k].BC[l].getProduct(Prod) == id_producto)
                                sum += CamionesD[j].carga[k].BC[l].ocupBunch(Prod);
                        }
                    }
                }
            }
           
        }
    }       // end checking CamionesD
    // camiones 2 que llegan a destino final sucursal
    if((Camiones2.size() > 0) && (Nodes[dnode].get_type() == 2))
    {
        for(unsigned int j=0; j<Camiones2.size(); j++)
        {
            for(unsigned int m=0; m<Camiones2[j].size(); m++)
            {
                if(Camiones2[j][m].carga.size()>0)
                {
                    for(unsigned int k=0; k<Camiones2[j][m].carga.size(); k++)
                    {
                        if(Camiones2[j][m].carga[k].BC.size() > 0)
                        {
                            for(unsigned int l=0; l<Camiones2[j][m].carga[k].BC.size(); l++)
                            {
                                if(Camiones2[j][m].carga[k].BC[l].getProduct(Prod) == id_producto)
                                    sum += Camiones2[j][m].carga[k].BC[l].ocupBunch(Prod);
                            }
                        }
                    }
                }       // end for k
            }           // end for m
        }   // end for j
    }   // end checking Camiones2
    
    // camiones S que llegan a destino final sucursal
    if(CamionesS.size() > 0)
    {
        if((Nodes[unode].get_type() == 2)&&(Nodes[dnode].get_type() == 2))  //arco S-S
        {
            for(unsigned int j=0; j<CamionesS.size(); j++)
            {
                for(unsigned int m=0; m<CamionesS[j].size(); m++)
                {
                    if(CamionesS[j][m].carga.size()>0)
                    {
                        for(unsigned int k=0; k<CamionesS[j][m].carga.size(); k++)
                        {
                            if(CamionesS[j][m].carga[k].BC.size() > 0)
                            {
                                for(unsigned int l=0; l<CamionesS[j][m].carga[k].BC.size(); l++)
                                {
                                    if(CamionesS[j][m].carga[k].BC[l].getProduct(Prod) == id_producto)
                                        sum += CamionesS[j][m].carga[k].BC[l].ocupBunch(Prod);
                                }
                            }
                        }   // end for k
                    }
                }           // end for m
            }   // end for j
        }   // end if arcos S-S (se bajan todos los que quedan
        else if((Nodes[unode].get_type() == 1)&&(Nodes[dnode].get_type() == 2))  //arco P-S
        {
            for(unsigned int j=0; j<CamionesS.size(); j++)
            {
                for(unsigned int m=0; m<CamionesS[j].size(); m++)
                {
                    if(CamionesS[j][m].carga.size()>0)
                    {
                        for(unsigned int k=0; k<CamionesS[j][m].carga.size(); k++)
                        {
                            if((CamionesS[j][m].carga[k].BC.size() > 0)&&(CamionesS[j][m].carga[k].get_descarga()==1))  //se bajan los descarga 1
                            {
                                for(unsigned int l=0; l<CamionesS[j][m].carga[k].BC.size(); l++)
                                {
                                    if(CamionesS[j][m].carga[k].BC[l].getProduct(Prod) == id_producto)
                                        sum += CamionesS[j][m].carga[k].BC[l].ocupBunch(Prod);
                                }
                            }
                        }   // end for k
                    }
                }           // end for m
            }   // end for j
        }       // end if arcos P-S (se bajan los descarga 1)
        
    }   // end para CamionesS
    
    return(sum);
}


//cuenta número de cajas de un cierto producto id_producto llegando a nodo fin de este edge
double Edge::Cajas_producto(string id_producto, vector<Node>& Nodes, vector<Producto>& Prod)
{
    double sum = 0;
    //primero chequeo camiones directos
    if(CamionesD.size()>0)
    {
        for(unsigned int j=0; j<CamionesD.size(); j++)
        {
            if(CamionesD[j].carga.size()>0)
            {
                for(unsigned int k=0; k<CamionesD[j].carga.size(); k++)
                {
                    if(CamionesD[j].carga[k].BC.size() > 0)
                    {
                        for(unsigned int l=0; l<CamionesD[j].carga[k].BC.size(); l++)
                        {
                            if(CamionesD[j].carga[k].BC[l].getProduct(Prod) == id_producto)
                                sum += CamionesD[j].carga[k].BC[l].getCajas();
                        }
                    }
                }
            }
           
        }
    }       // end checking CamionesD
    // camiones 2 que llegan a destino final sucursal
    if((Camiones2.size() > 0) && (Nodes[dnode].get_type() == 2))
    {
        if(Camiones2.size()>0)
        {
            for(unsigned int j=0; j<Camiones2.size(); j++)
            {
                for(unsigned int m=0; m<Camiones2[j].size(); m++)
                {
                    if(Camiones2[j][m].carga.size()>0)
                    {
                        for(unsigned int k=0; k<Camiones2[j][m].carga.size(); k++)
                        {
                            if(Camiones2[j][m].carga[k].BC.size() > 0)
                            {
                                for(unsigned int l=0; l<Camiones2[j][m].carga[k].BC.size(); l++)
                                {
                                    if(Camiones2[j][m].carga[k].BC[l].getProduct(Prod) == id_producto)
                                        sum += Camiones2[j][m].carga[k].BC[l].getCajas();
                                }
                            }
                        }   // end for k
                    }
                }           // end for m
            }   // end for j
        }
    }   // end checking Camiones2
    
    // camiones S que llegan a destino final sucursal
    // camiones S que llegan a destino final sucursal
    if(CamionesS.size() > 0)
    {
        if((Nodes[unode].get_type() == 2)&&(Nodes[dnode].get_type() == 2))  //arco S-S
        {
            for(unsigned int j=0; j<CamionesS.size(); j++)
            {
                for(unsigned int m=0; m<CamionesS[j].size(); m++)
                {
                    if(CamionesS[j][m].carga.size()>0)
                    {
                        for(unsigned int k=0; k<CamionesS[j][m].carga.size(); k++)
                        {
                            if(CamionesS[j][m].carga[k].BC.size() > 0)
                            {
                                for(unsigned int l=0; l<CamionesS[j][m].carga[k].BC.size(); l++)
                                {
                                    if(CamionesS[j][m].carga[k].BC[l].getProduct(Prod) == id_producto)
                                        sum += CamionesS[j][m].carga[k].BC[l].getCajas();
                                }
                            }
                        }   // end for k
                    }
                }           // end for m
            }   // end for j
        }   // end if arcos S-S (se bajan todos los que quedan
        else if((Nodes[unode].get_type() == 1)&&(Nodes[dnode].get_type() == 2))  //arco P-S
        {
            for(unsigned int j=0; j<CamionesS.size(); j++)
            {
                for(unsigned int m=0; m<CamionesS[j].size(); m++)
                {
                    if(CamionesS[j][m].carga.size()>0)
                    {
                        for(unsigned int k=0; k<CamionesS[j][m].carga.size(); k++)
                        {
                            if((CamionesS[j][m].carga[k].BC.size() > 0)&&(CamionesS[j][m].carga[k].get_descarga()==1))  //se bajan los descarga 1
                            {
                                for(unsigned int l=0; l<CamionesS[j][m].carga[k].BC.size(); l++)
                                {
                                    if(CamionesS[j][m].carga[k].BC[l].getProduct(Prod) == id_producto)
                                        sum += CamionesS[j][m].carga[k].BC[l].getCajas();
                                }
                            }
                        }   // end for k
                    }
                }           // end for m
            }   // end for j
        }       // end if arcos P-S (se bajan los descarga 1)
        
    }   // end para CamionesS
    
    return(sum);
}

//mejora para poder cargar pallet no cargado. Sólo aplica sobre camiones en camiones directos P-P, y tb debería servir para pirimer tramo de CamionesS
void Edge::FixPalletsNoCargadosPP(vector<Camion>& CamAux, vector<Pallet>& PNC, int noptions, vector<Producto>& Prod, vector<Pallet>& sobP, vector<Familia>& FA)
{
    sobP.clear();
    vector<trioPallet> SobranteP;
    SobranteP.clear();
    vector<Pallet> Paux;
    Paux.clear();
    for(unsigned int k=0; k<PNC.size(); k++)
        Paux.push_back(PNC[k]);
    bool Ptipo = FA[PNC[0].familia].congelado;   //acá se identifica si el pallet que no se cargó es congelado o no
    
    for(unsigned int k=0; k<CamAux.size(); k++)
    {
        
        for(unsigned int j=0; j<noptions; j++)
        {
            Pallet pn = RemovePallet(k,CamAux,Ptipo,FA);   //siempre estos pallets serán aceptables de descargar
            
            if(pn.getid_pallet() != -1)
                Paux.push_back(pn);
        }   // end for j
    }   // end for k
    
    //hacemos la agrupación para que los pallets de la misma familia queden juntos
    sort(Paux.begin(),Paux.end(),&CompareFam);
    
    //vuelvo a tratar de cargar, pero no ordeno los pallets que saqué (diversidad)
    //si el que sobraba es congelado, eso implica que no hay fresco y por lo tanto la restriccion de a pares no me importa, tengo que chequear número mínimo de ocngelados, pero si hay puro congelado esa restricción no debería tener problemas tampoco.. Lo más probable es que se me quede fresco abajo.

    if(NoFamilia)
        OrdenaCamionesFamilia(0, CamAux);
    
    for(unsigned int kk=0; kk<Paux.size(); kk++)
    {
        if(!NoFamilia)
        {
            int fam = Paux[kk].familia;
            OrdenaCamionesFamilia(fam, CamAux);
        }
        
        LoadCamionesSingle(CamAux, 0, Paux, kk, Prod, SobranteP, FA);
        
    }       // end for cargando pallets
    if(SobranteP.size() > 0)
    {
        for(unsigned int k=0; k<SobranteP.size(); k++)
            sobP.push_back(Paux[SobranteP[k].idPallet]);
        
        sort(sobP.begin(),sobP.end(),&CompareFam);
    }
   
}   // end fn FixPNC_PP

// sirve para camiones y2
void Edge::FixPalletsNoCargadosPS(vector<Camion>& CamAux, vector<Camion>& CamCons, vector<Pallet>& PNC, int noptions, vector<Producto>& Prod, vector<Pallet>& sobP, vector<Familia>& FA)
{
    sobP.clear();
    vector<trioPallet> SobranteP;
    SobranteP.clear();
    vector<Pallet> Paux;
    Paux.clear();
    
    for(unsigned int k=0; k<PNC.size(); k++)
        Paux.push_back(PNC[k]);
    bool Ptipo = FA[PNC[0].familia].congelado;   //acá se identifica si el pallet que no se cargó es congelado o no
    
    vector<Camion> CamAgregado;     //acá se considera la opción de tener camiones y2
    CamAgregado = CamAux;
    if(CamCons.size() > 0)
        CamAgregado.insert(CamAgregado.end(),CamCons.begin(),CamCons.end());
    
    for(unsigned int k=0; k<CamAgregado.size(); k++)
    {
        
        for(unsigned int j=0; j<noptions; j++)
        {
            Pallet pn = RemovePallet(k,CamAgregado,Ptipo,FA);
            
            if(pn.getid_pallet() != -1)
                Paux.push_back(pn);
        }   // end for j
    }   // end for k
    
    
    //hacemos la agrupación para que los pallets de la misma familia queden juntos
    sort(Paux.begin(),Paux.end(),&CompareFam);

    //vuelvo a tratar de cargar, pero no ordeno los pallets que saqué (diversidad)
    //si el que sobraba es congelado, eso implica que no hay fresco y por lo tanto la restriccion de a pares no me importa, tengo que chequear número mínimo de ocngelados, pero si hay puro congelado esa restricción no debería tener problemas tampoco.. Lo más probable es que se me quede fresco abajo.
//    Paux = sortCPs(Paux, &ComparePeso);
    
    if(NoFamilia)
        OrdenaCamionesFamilia(0, CamAgregado);
    
    for(unsigned int kk=0; kk<Paux.size(); kk++)
    {
        if(!NoFamilia)
        {
            int fam = Paux[kk].familia;
            OrdenaCamionesFamilia(fam, CamAgregado);
        }

        LoadCamionesSingle(CamAgregado, 0, Paux, kk, Prod, SobranteP, FA);
        
    }       // end for cargando pallets
        
    if(SobranteP.size() > 0)
    {
        for(unsigned int k=0; k<SobranteP.size(); k++)
            sobP.push_back(Paux[SobranteP[k].idPallet]);
        
        sort(sobP.begin(),sobP.end(),&CompareFam);
    }
    
    //separa los vectores de camiones
    separa_camiones(CamAgregado, CamAux, CamCons);
   
}   // end fn FixPNC_PS

Pallet Edge::RemovePallet(int idCam, vector<Camion>& CamAux, bool congelado, vector<Familia>& FA)
{
    // V5.1: rand() usa una sola semilla global reproducible inicializada en main.
    vector<int> idTipo;
    idTipo.clear();
    
    for(unsigned int m=0; m<CamAux[idCam].carga.size(); m++)
    {
        if((FA[CamAux[idCam].carga[m].familia].congelado == congelado) && (CamAux[idCam].carga[m].get_prev_edge() == -1))
            idTipo.push_back(m);
    }
    size_t NN = idTipo.size();
    if(NN > 0)
    {
        int Rnumber = rand() % NN;  // si NN = 3, genera RV 0,1,2
        auto elem_to_remove = CamAux[idCam].carga.begin() + idTipo[Rnumber];
        if(elem_to_remove != CamAux[idCam].carga.end())
        {
            Pallet PRem = CamAux[idCam].carga[idTipo[Rnumber]];
            int familia = CamAux[idCam].carga[idTipo[Rnumber]].familia;
            CamAux[idCam].carga.erase(elem_to_remove);
            CamAux[idCam].PalletsPorFamilia[familia]--;
            CamAux[idCam].computePesoOcupacion();
            return(PRem);
        }
        else
            return(Pallet(-1,-1,-1,-1,-1));
    }
    else
        return(Pallet(-1,-1,-1,-1,-1));
}       // end RemovePallet

void DeleteAll(vector<Pallet>& data, const vector<int>& deleteIndices)
{
    vector<bool> markedElements(data.size(), false);
    vector<Pallet> tempBuffer;
    tempBuffer.reserve(data.size()-deleteIndices.size());

    for (vector<int>::const_iterator itDel = deleteIndices.begin(); itDel != deleteIndices.end(); itDel++)
        markedElements[*itDel] = true;

    for (size_t i=0; i<data.size(); i++)
    {
        if (!markedElements[i])
            tempBuffer.push_back(data[i]);
    }
    data = tempBuffer;
}

// fn para transferir dos pallets congelados de un camión a otro, siempre que sea factible. Prueba combinaciones random de a pares hasta que puede hacer el traspaso
bool Edge::MovePalletC(int idCamO, int idCamD, vector<Camion>& CamAux, vector<Producto>& Prod)
{
    // V5.1: rand() usa una sola semilla global reproducible inicializada en main.
    size_t NN = CamAux[idCamO].carga.size();
    size_t NN2 = CamAux[idCamD].carga.size();
    
    if(NN >= 2)     // solo puedo sacarle carga a los camiones que tienen pallets para sacar
    {
        for(unsigned int m=0; m<MaxIterAjuste; m++)
        {
            int Rnumber1 = 0, Rnumber2 = 0;
            //tratemos de que los pallets que se intercambien sean de la misma familia
            for(unsigned int pp=0; pp<MAXIterFam; pp++)
            {
                Rnumber1 = rand() % NN;  // si NN = 3, genera RV 0,1,2
                Rnumber2 = rand() % NN;
                while(Rnumber1 == Rnumber2)
                    Rnumber2 = rand() % NN;
               
                int familia1 = CamAux[idCamO].carga[Rnumber1].familia;
                int familia2 = CamAux[idCamO].carga[Rnumber2].familia;
                if(familia1 == familia2)
                    break;
            }
            
            double PesoExtra = CamAux[idCamO].carga[Rnumber1].peso + CamAux[idCamO].carga[Rnumber2].peso;
            bool RestrP = CamAux[idCamD].sobreCargaP(2);
            bool RestrK = CamAux[idCamD].sobreCargaK(PesoExtra, Prod);

            if((!RestrP)&&(!RestrK))    //traspaso factible de id0 a id1
            {
                Pallet PRem1 = CamAux[idCamO].carga[Rnumber1];
                int familia1 = CamAux[idCamO].carga[Rnumber1].familia;
                Pallet PRem2 = CamAux[idCamO].carga[Rnumber2];
                int familia2 = CamAux[idCamO].carga[Rnumber2].familia;
                
                vector<int> indicesBorrar = {Rnumber1,Rnumber2};
                DeleteAll(CamAux[idCamO].carga, indicesBorrar);
                CamAux[idCamD].carga.push_back(PRem1);
                CamAux[idCamD].carga.push_back(PRem2);
                    
                CamAux[idCamO].PalletsPorFamilia[familia1]--;
                CamAux[idCamO].PalletsPorFamilia[familia2]--;
                CamAux[idCamD].PalletsPorFamilia[familia1]++;
                CamAux[idCamD].PalletsPorFamilia[familia2]++;
                
                CamAux[idCamO].computePesoOcupacion();
                CamAux[idCamD].computePesoOcupacion();
                
                return(true);
            }       // end if codición factible
        
        }   // end for
    }       // end if NN>0
    return(false);
}       // end MOvePalletC

//fn que encuentra el camión factible con carga más cercana a su Máximo de pallets, por debajo, para ir con carga mixta. Ideal es carga = Max Pallets
int FindCamionMax(vector<Camion>& CamAux)
{
    int DeltaCarga = 100;       //se parte con un número grande
    int ichosen = -1;
    for(unsigned int j=0; j<CamAux.size(); j++)
    {
        int delta = CamAux[j].maxPalletsC - (int)CamAux[j].carga.size();
        if((delta >= 0) && (delta < DeltaCarga))
        {
            DeltaCarga = delta;
            ichosen = j;
        }
    }
    return(ichosen);
}

//fn que encuentra el camión que tiene carga de congelados positiva pero no está a tope (CTC), así como algún camion que si esté a tope si lo hay (CMC)
void FindCamionMax2(int* CMC, int* CTC, vector<Camion>& CamAux)
{
    int ichosenM = -1;
    int ichosenT = -1;
    
    for(unsigned int j=0; j<CamAux.size(); j++)
    {
        if(CamAux[j].carga.size() == CamAux[j].capacP)
            ichosenM = j;
        else if((CamAux[j].carga.size() < CamAux[j].capacP)&&(CamAux[j].carga.size()>0))
            ichosenT = j;
    }
    *CMC = ichosenM;
    *CTC = ichosenT;
}

// es true si todos los camiones están OK con las restricciones de congleado, false si alguno falla
bool CheckCamionesCongelados(vector<Camion>& CamAux)
{
    int count = 0;
    for(unsigned int i=0; i<CamAux.size(); i++)
    {
        if(((CamAux[i].carga.size() >= CamAux[i].minPalletsC) && (CamAux[i].carga.size() <= CamAux[i].maxPalletsC))||(CamAux[i].carga.size() == 0) || (CamAux[i].carga.size() == CamAux[i].capacP))
            count ++;
    }
    if(count == CamAux.size())
        return(true);
    else
        return(false);
}   // end fn Check

//esta función ajusta los pallets para cumplir con restricción de congelados
bool Edge::AjustaCamiones(vector<Camion>& CamAux, vector<Producto>& Prod)
{
    if(CheckCamionesCongelados(CamAux))
       return(true);

    for(unsigned int i=0; i<CamAux.size(); i++)
    {
        int j = FindCamionMax(CamAux);
        
        if((j!=i)&&(j!=-1))
        {
            
            if((CamAux[i].carga.size() < CamAux[i].minPalletsC) && (CamAux[i].carga.size() > 0))
            {
                bool cond1 = CamAux[j].carga.size() > (CamAux[j].minPalletsC + 2);
                
                if(cond1)
                {
                    bool transfer = MovePalletC(j,i,CamAux,Prod);
                    if(CheckCamionesCongelados(CamAux))
                        return(true);
                    
                    while((CamAux[i].carga.size() < CamAux[i].minPalletsC)&&(transfer)&&(cond1))
                    {
                        transfer = MovePalletC(j,i,CamAux,Prod);
                        if(CheckCamionesCongelados(CamAux))
                            return(true);
                    }
                }
                else
                {
                    bool transfer = MovePalletC(i,j,CamAux,Prod);   //dejo vacío el camión i
                    if(CheckCamionesCongelados(CamAux))
                        return(true);
                }
            }       // en if camiones que tienen menos que el mínimo
            
            else if((CamAux[i].carga.size() > CamAux[i].maxPalletsC) && (CamAux[i].carga.size() < CamAux[i].capacP))
            {
                bool cond2 = CamAux[j].carga.size() > (CamAux[j].minPalletsC + 2);
                
                if(cond2)
                {
                    bool transfer = MovePalletC(j,i,CamAux,Prod);
                    if(CheckCamionesCongelados(CamAux))
                        return(true);
                    
                    while((CamAux[i].carga.size() < CamAux[i].capacP)&&(transfer)&&(cond2))
                    {
                        transfer = MovePalletC(j,i,CamAux,Prod);
                        if(CheckCamionesCongelados(CamAux))
                            return(true);
                    }
                }
                else
                {
                    bool transfer = MovePalletC(i,j,CamAux,Prod);
                    if(CheckCamionesCongelados(CamAux))
                        return(true);
                    
                    while((CamAux[i].carga.size() < CamAux[i].capacP)&&(transfer))
                    {
                        transfer = MovePalletC(i,j,CamAux,Prod);
                        if(CheckCamionesCongelados(CamAux))
                            return(true);
        
                    }
                }
                
            }   // end else if camiones que tienen mas que el máximo
        }  // end if chequeando que sean camiones distintos
    }       // end for chequeando y ajustando camiones en CamAux
    
    if(CheckCamionesCongelados(CamAux))
        return(true);
    else
       return(false);
    
}   // end fn AjustaCamiones

//esta función ajusta los pallets para cumplir con restricción de congelados, caso de ir llenando camiones a tope
bool Edge::AjustaCamiones2(vector<Camion>& CamAux, vector<Producto>& Prod)
{
    if(CheckCamionesCongelados(CamAux))
       return(true);
    
    int camT, camM;
    FindCamionMax2(&camM, &camT, CamAux);
    
    if(camT != -1)
    {
        if(CamAux[camT].carga.size() < CamAux[camT].minPalletsC)    //hay que corregir, y si pasa esto necesariamente camM != -1
        {
            if(camM == -1)  //camión está solo y no hay forma que cumpla
            {
//              cout << "Error en AjustaCamiones2 con camión : " << CamAux[camT].get_idc() << endl;
                return(false);
//                exit(1);
            }
            else{
                bool cond = true;
                while(cond)
                {
                    bool transfer = MovePalletC(camM,camT,CamAux,Prod);
                    if(CheckCamionesCongelados(CamAux))
                        return(true);
                }
            }
        }   // end if
        else if(CamAux[camT].carga.size() > CamAux[camT].maxPalletsC)
        {
            int target0 = -1;
            for(unsigned int pp=0; pp<CamAux.size(); pp++)
            {
                if(CamAux[pp].carga.size() == 0)
                {
                    target0 = pp;
                    break;
                }
            }
            if(target0 == -1)   //no se puede ajustar estos congelados
                return(false);
            else
            {
                bool cond = true;
                while(cond)
                {
                    bool transfer = MovePalletC(camT,target0,CamAux,Prod);
                    if(CheckCamionesCongelados(CamAux))
                        return(true);
                }
            }
        }
    }
    
    if(CheckCamionesCongelados(CamAux))
        return(true);
    else
       return(false);

}   // end fn AjustaCamiones2

void Edge::AjustaTV(vector<Node>& Nodes)    //ajusta tiempos de viaje en base a distancia haversine
{
    if(tViaje <= 0)
    {
        double dist = Nodes[unode].Dist(Nodes[dnode]);
        if(dist<= 12000)
            tViaje = 1;
        else if((dist > 12000)&&(dist <= 15000))
            tViaje = 2;
        else if((dist > 15000)&&(dist <= 55000))
            tViaje = 3;
        else if((dist > 55000)&&(dist <= 90000))
            tViaje = 4;
        else if((dist > 90000)&&(dist <= 160000))
            tViaje = 5;
        else if((dist > 160000)&&(dist <= 250000))
            tViaje = 8;
        else if((dist > 250000)&&(dist <= 350000))
            tViaje = 11;
        else if(dist > 350000)
            tViaje = 30;
    }
}

//hace el match entre sectores y estados de detalle para Sap, con el detalle para Capacidades
void MapEstadoSector(int vecID, string* estado, string* sector)
{
    if(vecID == 0)
    {
        *estado = "Congelado";
        *sector = "Pollo";
    }
    else if(vecID == 1)
    {
        *estado = "Congelado";
        *sector = "Cerdo";
    }
    else if(vecID == 2)
    {
        *estado = "Congelado";
        *sector = "Elaborado";
    }
    else if(vecID == 3)
    {
        *estado = "Congelado";
        *sector = "Salmón";
    }
    else if(vecID == 4)
    {
        *estado = "Congelado";
        *sector = "Pavo";
    }
    else if(vecID == 5)
    {
        *estado = "Congelado";
        *sector = "Hortalizas y Frutas";
    }
    else if(vecID == 6)
    {
        *estado = "Fresco";
        *sector = "Pollo";
    }
    else if(vecID == 7)
    {
        *estado = "Fresco";
        *sector = "Cerdo";
    }
    else if(vecID == 8)
    {
        *estado = "Fresco";
        *sector = "Pavo";
    }
    else if(vecID == 9)
    {
        *estado = "Fresco";
        *sector = "Cecina";
    }
    else if(vecID == 10)
    {
        *estado = "Fresco";
        *sector = "Salmón";
    }
}

//identifica los pallets que no vienen de un arco previo
// Trazabilidad exacta de un pallet entre dos tramos del mismo camion Y2.
// Compartir el arco previo NO demuestra continuidad: el pallet puede llegar
// por un camion interplanta diferente y cargarse en la segunda planta.
inline bool PalletContinuaEnMismoCamionY2V55d2(
        vector<Edge>& edges, Camion& actual, Pallet& pallet) {
    const int previo = pallet.get_prev_edge();
    if (previo < 0 || previo != actual.get_prev() ||
        static_cast<size_t>(previo) >= edges.size()) return false;
    for (size_t j = 0; j < edges[previo].Camiones2.size(); ++j)
        for (size_t s = 0; s < edges[previo].Camiones2[j].size(); ++s) {
            Camion& anterior = edges[previo].Camiones2[j][s];
            if (anterior.get_idc() != actual.get_idc()) continue;
            for (size_t k = 0; k < anterior.carga.size(); ++k)
                if (anterior.carga[k].getid_pallet() == pallet.getid_pallet())
                    return true;
        }
    return false;
}

vector<Pallet> DeltaDemY2(Camion& Cam2, vector <Node>& Nodes, vector<Edge>& Edges)
{
    vector<Pallet> DeltaD;
    DeltaD.clear();
    for(unsigned int k=0; k<Cam2.carga.size();k++)
    {
        if(!PalletContinuaEnMismoCamionY2V55d2(Edges, Cam2, Cam2.carga[k]))
            DeltaD.push_back(Cam2.carga[k]);
    }
    return(DeltaD);
}       // end fn DeltaDemanda

vector<InfoCapac> Edge::DetalleAnalisisCapacidad(bool carga, vector<Node>& Nodes, vector<Producto>& Prod, vector<Familia>& FA, vector<Edge>& Edges)
{
    vector<InfoCapac> DataCruce;
    DataCruce.clear();
    if(carga)       //corresponde a un proceso de carga en nodo origen
    {
        if(Nodes[v()].get_type() == 1)  //corresponde analizar proceso de carga
        {
            //para camiones directos todo se carga en el origen
            for(unsigned int i=0; i<CamionesD.size(); i++)
            {
                CamionesD[i].computePesoOcupacion();
                vector<double> KPS = CamionesD[i].KilosPorSector(CamionesD[i].carga,FA, Prod);
                vector<double> PPS = CamionesD[i].palletsPorSector(CamionesD[i].carga, FA, Prod);
                for(unsigned k=0; k<KPS.size(); k++)
                {
                    if(KPS[k] > 0)  //caso de reportar un elemento a agregar
                    {
                        string estadoF, sectorF;
                        MapEstadoSector(k, &estadoF, &sectorF);
                        DataCruce.push_back(InfoCapac(CamionesD[i].get_idc(),CamionesD[i].get_stype(),CamionesD[i].ClasifCamion,Nodes[v()].get_cod(),"carga",estadoF,sectorF,CamionesD[i].separador(FA),false,PPS[k],KPS[k]));
                    }
                }
                
            }   //end chequeando camiones directos
            for(unsigned int j=0; j<Camiones2.size(); j++)
            {
                for(unsigned int k=0; k<Camiones2[j].size(); k++)
                {
                    if(Camiones2[j][k].get_prev() == -1)    //estoy en la primera planta del viaje P-P-S, todo se carga
                    {
                        Camiones2[j][k].computePesoOcupacion();
                        vector<double> KPS = Camiones2[j][k].KilosPorSector(Camiones2[j][k].carga, FA, Prod);
                        vector<double> PPS = Camiones2[j][k].palletsPorSector(Camiones2[j][k].carga, FA, Prod);
                        for(unsigned m=0; m<KPS.size(); m++)
                        {
                            if(KPS[m] > 0)  //caso de reportar un elemento a agregar
                            {
                                string estadoF, sectorF;
                                MapEstadoSector(m, &estadoF, &sectorF);
                                DataCruce.push_back(InfoCapac(Camiones2[j][k].get_idc(),Camiones2[j][k].get_stype(),Camiones2[j][k].ClasifCamion,Nodes[v()].get_cod(),"carga",estadoF,sectorF,Camiones2[j][k].separador(FA),false,PPS[m],KPS[m]));
                            }
                        }
                    }       // end if mirando planta 1
                    else    //acá sólo se reporta la carga adicional que se carga en la segunda planta
                    {
                        Camiones2[j][k].computePesoOcupacion();
                        vector<Pallet> ExtraPallets = DeltaDemY2(Camiones2[j][k], Nodes, Edges);           //extra pallets que se cargan en nodo intermedio
                        vector<double> KPS = Camiones2[j][k].KilosPorSector(ExtraPallets, FA, Prod);
                        vector<double> PPS = Camiones2[j][k].palletsPorSector(ExtraPallets, FA, Prod);
                        for(unsigned m=0; m<KPS.size(); m++)
                        {
                            if(KPS[m] > 0)  //caso de reportar un elemento a agregar
                            {
                                string estadoF, sectorF;
                                MapEstadoSector(m, &estadoF, &sectorF);
                                DataCruce.push_back(InfoCapac(Camiones2[j][k].get_idc(),Camiones2[j][k].get_stype(),Camiones2[j][k].ClasifCamion,Nodes[v()].get_cod(),"carga",estadoF,sectorF,Camiones2[j][k].separador(FA),false,PPS[m],KPS[m]));
                            }
                        }
                    
                    }   // end else estando en planta 2
                }
            }       // end for Camiones 2
            
            for(unsigned int j=0; j<CamionesS.size(); j++)
            {
                for(unsigned int k=0; k<CamionesS[j].size(); k++)
                {
                    CamionesS[j][k].computePesoOcupacion();
                    vector<double> KPS = CamionesS[j][k].KilosPorSector(CamionesS[j][k].carga, FA, Prod);
                    vector<double> PPS = CamionesS[j][k].palletsPorSector(CamionesS[j][k].carga, FA, Prod);
                    for(unsigned m=0; m<KPS.size(); m++)
                    {
                        if(KPS[m] > 0)  //caso de reportar un elemento a agregar
                        {
                            string estadoF, sectorF;
                            MapEstadoSector(m, &estadoF, &sectorF);
                            DataCruce.push_back(InfoCapac(CamionesS[j][k].get_idc(),CamionesS[j][k].get_stype(),CamionesS[j][k].ClasifCamion,Nodes[v()].get_cod(),"carga",estadoF,sectorF,CamionesS[j][k].separador(FA),true,PPS[m],KPS[m]));
                        }
                    }
                    
                }   // end for
                
            }       // end for Camiones S
            
        }   //revisando nodo origen que sea planta
    }
    else        //proceso de descarga en nodo destino
    {
        if(Nodes[w()].get_type() == 2)  //corresponde analizar proceso de descarga
        {
            //para camiones directos todo se descarga en el destino
            for(unsigned int i=0; i<CamionesD.size(); i++)
            {
                CamionesD[i].computePesoOcupacion();
                vector<double> KPS = CamionesD[i].KilosPorSector(CamionesD[i].carga,FA, Prod);
                vector<double> PPS = CamionesD[i].palletsPorSector(CamionesD[i].carga, FA, Prod);
                for(unsigned k=0; k<KPS.size(); k++)
                {
                    if(KPS[k] > 0)  //caso de reportar un elemento a agregar
                    {
                        string estadoF, sectorF;
                        MapEstadoSector(k, &estadoF, &sectorF);
                        DataCruce.push_back(InfoCapac(CamionesD[i].get_idc(),CamionesD[i].get_stype(),CamionesD[i].ClasifCamion,Nodes[w()].get_cod(),"descarga",estadoF,sectorF,CamionesD[i].separador(FA),false,PPS[k],KPS[k]));
                    }
                }
                
            }   //end chequeando camiones directos
            for(unsigned int j=0; j<Camiones2.size(); j++)
            {
                for(unsigned int k=0; k<Camiones2[j].size(); k++)
                {
                    Camiones2[j][k].computePesoOcupacion();
                    vector<double> KPS = Camiones2[j][k].KilosPorSector(Camiones2[j][k].carga, FA, Prod);
                    vector<double> PPS = Camiones2[j][k].palletsPorSector(Camiones2[j][k].carga, FA, Prod);
                    for(unsigned m=0; m<KPS.size(); m++)
                    {
                        if(KPS[m] > 0)  //caso de reportar un elemento a agregar
                        {
                            string estadoF, sectorF;
                            MapEstadoSector(m, &estadoF, &sectorF);
                            DataCruce.push_back(InfoCapac(Camiones2[j][k].get_idc(),Camiones2[j][k].get_stype(),Camiones2[j][k].ClasifCamion,Nodes[w()].get_cod(),"descarga",estadoF,sectorF,Camiones2[j][k].separador(FA),false,PPS[m],KPS[m]));
                        }
                    }
                }
 
            }       // end for Camiones 2
            
            for(unsigned int j=0; j<CamionesS.size(); j++)
            {
                for(unsigned int k=0; k<CamionesS[j].size(); k++)
                {
                    
                    if(Nodes[v()].get_type() == 2)  //caso simple, w es el último punto de descarga, todo se baja
                    {
                        CamionesS[j][k].computePesoOcupacion();
                        vector<double> KPS = CamionesS[j][k].KilosPorSector(CamionesS[j][k].carga, FA, Prod);
                        vector<double> PPS = CamionesS[j][k].palletsPorSector(CamionesS[j][k].carga, FA, Prod);
                        for(unsigned m=0; m<KPS.size(); m++)
                        {
                            if(KPS[m] > 0)  //caso de reportar un elemento a agregar
                            {
                                string estadoF, sectorF;
                                MapEstadoSector(m, &estadoF, &sectorF);
                                DataCruce.push_back(InfoCapac(CamionesS[j][k].get_idc(),CamionesS[j][k].get_stype(),CamionesS[j][k].ClasifCamion,Nodes[w()].get_cod(),"descarga",estadoF,sectorF,CamionesS[j][k].separador(FA),true,PPS[m],KPS[m]));
                            }
                        }
                    }
                    else    //sucursal es intemedia, así que sólo se descarga parte de la carga
                    {
                        vector<Pallet> AuxSuc1;     //acá se guardan los que se descargan en primera sucursal en P-S-S
                        AuxSuc1.clear();
                        for(unsigned int p=0; p<CamionesS[j][k].carga.size(); p++)
                        {
                            if(CamionesS[j][k].carga[p].get_descarga() == 1)
                                AuxSuc1.push_back(CamionesS[j][k].carga[p]);
                        }
                        
                        CamionesS[j][k].computePesoOcupacion();
                        vector<double> KPS = CamionesS[j][k].KilosPorSector(AuxSuc1, FA, Prod);
                        vector<double> PPS = CamionesS[j][k].palletsPorSector(AuxSuc1, FA, Prod);
                        for(unsigned m=0; m<KPS.size(); m++)
                        {
                            if(KPS[m] > 0)  //caso de reportar un elemento a agregar
                            {
                                string estadoF, sectorF;
                                MapEstadoSector(m, &estadoF, &sectorF);
                                DataCruce.push_back(InfoCapac(CamionesS[j][k].get_idc(),CamionesS[j][k].get_stype(),CamionesS[j][k].ClasifCamion,Nodes[w()].get_cod(),"descarga",estadoF,sectorF,CamionesS[j][k].separador(FA),true,PPS[m],KPS[m]));
                            }
                        }
                        
                    }       // end else caso descarga en sucursal 1
                
                }   // end for
                
            }       // end for Camiones S
            
        }   //end if revisando nodo destino sea una sucursal
        else if (Nodes[w()].get_type() == 1)    //voy a ver las descargas de los camiones interplanta
        {
            //sólo camiones directos interplanta descargando en destino que es planta
            for(unsigned int i=0; i<CamionesD.size(); i++)
            {
                CamionesD[i].computePesoOcupacion();
                vector<double> KPS = CamionesD[i].KilosPorSector(CamionesD[i].carga,FA, Prod);
                vector<double> PPS = CamionesD[i].palletsPorSector(CamionesD[i].carga, FA, Prod);
                for(unsigned k=0; k<KPS.size(); k++)
                {
                    if(KPS[k] > 0)  //caso de reportar un elemento a agregar
                    {
                        string estadoF, sectorF;
                        MapEstadoSector(k, &estadoF, &sectorF);
                        DataCruce.push_back(InfoCapac(CamionesD[i].get_idc(),CamionesD[i].get_stype(),CamionesD[i].ClasifCamion,Nodes[w()].get_cod(),"descarga",estadoF,sectorF,CamionesD[i].separador(FA),false,PPS[k],KPS[k]));
                    }
                }
                
            }   //end chequeando camiones directos
            
        }   //end viendo descargas de interplanta
    
    }   // end else revisando descarga
    return(DataCruce);
}

string Edge::PrintDetails(string IDEN, vector<Camion>& CamionesP, vector<vector<Pallet>>& CargaP, vector<Node>& Nodes, vector<Producto>& Prod)
{
    stringstream s;
    s << "E:" << edge_id << "  NO: " << Nodes[unode].get_cod() << " ND: " << Nodes[dnode].get_cod() << " xsize: " << x.size() << " x2size: " << x2.size() << " xrsize: " << xr.size() << " xssize: " << xs.size() << " ysize: " << y.size() <<  " y2size: " << y2.size() << " yssize: " << ys.size() << " psize: " << p.size() << " p2size: " << p2.size() << " prsize: " << pr.size() << " zsize: " << z.size() << " z2size: " << z2.size() << " zrsize: " << zr.size() << " zssize: " << zs.size() << endl;
    s << IDEN << endl;
   
    if(CargaP.size() > 0)
    {
        for(unsigned int k=0; k<5;k++)
        {
            s << "Productos familia " << k+1 << endl;
            for(unsigned int i=0; i<CargaP[k].size();i++)
                s << CargaP[k][i].Print_pallet(Prod);
        }
        s << endl;
        s << endl;
    }
    
    s << "Detalle camiones" << endl;
    for(unsigned int i=0; i<CamionesP.size();i++)
        s << CamionesP[i].print_camion() << endl;
    
    s << "Peso total: " << sumUsoX(x,Prod) + sumUsoX(x2,Prod) + sumUsoX(xr,Prod) + sumUsoX(xs,Prod) << endl;
    s << endl;
    s << endl;
         
    return s.str();
}

string Edge::PrintDetailsD(string IDEN, vector<vector<Camion>>& CamionesP, vector<vector<vector<Pallet>>>& CargaP, vector<Node>& Nodes, vector<Producto>& Prod)
{
    stringstream s;
    s << "E:" << edge_id << "  NO: " << Nodes[unode].get_cod() << " ND: " << Nodes[dnode].get_cod() << " xsize: " << x.size() << " x2size: " << x2.size() << " xrsize: " << xr.size() << " xssize: " << xs.size() << " ysize: " << y.size() <<  " y2size: " << y2.size() << " yssize: " << ys.size() << " psize: " << p.size() << " p2size: " << p2.size() << " prsize: " << pr.size() << " zsize: " << z.size() << " z2size: " << z2.size() << " zrsize: " << zr.size() << " zssize: " << zs.size() << endl;
    s << IDEN << endl;
   
    if(CargaP.size() > 0)
    {
        for(unsigned int l=0; l<CargaP.size(); l++)
        {
            if(CargaP[l].size()>0)
            {
                for(unsigned int k=0; k<5;k++)
                {
                    if(CargaP[l][k].size()>0)
                    {
                        s << "Productos familia " << k+1 << endl;
                        
                             for(unsigned int i=0; i<CargaP[l][k].size();i++)
                                 s << CargaP[l][k][i].Print_pallet(Prod);
                    }
                }
            }
            
        }
        s << endl;
    }
    
    if(CamionesP.size() > 0)
    {
        for(unsigned int i=0; i<CamionesP.size();i++)
        {
            if(CamionesP[i].size() > 0)
            {
                for(unsigned int j=0; j<CamionesP[i].size(); j++)
                    s << CamionesP[i][j].print_camion() << endl;
            }
        }
    }
    s << "Peso total: " << sumUsoX(x,Prod) + sumUsoX(x2,Prod) + sumUsoX(xr,Prod) + sumUsoX(xs,Prod) << endl;
    s << endl;
    s << endl;
         
    return s.str();
}

string Edge::PrintDetailsD2(string IDEN, vector<Camion>& CamionesP, vector<vector<vector<Pallet>>>& CargaP, vector<Node>& Nodes, vector<Producto>& Prod)
{
    stringstream s;
    s << "E:" << edge_id << "  NO: " << Nodes[unode].get_cod() << " ND: " << Nodes[dnode].get_cod() << " xsize: " << x.size() << " x2size: " << x2.size() << " xrsize: " << xr.size() << " xssize: " << xs.size() << " ysize: " << y.size() <<  " y2size: " << y2.size() << " yssize: " << ys.size() << " psize: " << p.size() << " p2size: " << p2.size() << " prsize: " << pr.size() << " zsize: " << z.size() << " z2size: " << z2.size() << " zrsize: " << zr.size() << " zssize: " << zs.size() << endl;
    s << IDEN << endl;
   
    if(CargaP.size() > 0)
    {
        for(unsigned int l=0; l<CargaP.size(); l++)
        {
            if(CargaP[l].size()>0)
            {
                for(unsigned int k=0; k<5;k++)
                {
                    if(CargaP[l][k].size()>0)
                    {
                        s << "Productos familia " << k+1 << endl;
                        
                             for(unsigned int i=0; i<CargaP[l][k].size();i++)
                                 s << CargaP[l][k][i].Print_pallet(Prod);
                    }
                }
            }
            
        }
        s << endl;
    }
    
     s << "Detalle camiones" << endl;
       for(unsigned int i=0; i<CamionesP.size();i++)
           s << CamionesP[i].print_camion() << endl;
    s << endl;
    s << "Peso total: " << sumUsoX(x,Prod) + sumUsoX(x2,Prod) + sumUsoX(xr,Prod) + sumUsoX(xs,Prod) << endl;
    s << endl;
    s << endl;
    
    return s.str();
}


// imprime info relevante de vectores x, x2, xr, y, y2, yr, z, z2, zr, etc
string Edge::PrintDetails2(vector<Node>& Nodes, vector<Producto>& Prod)
{
    stringstream s;
    s << "E:" << edge_id << "  NO: " << Nodes[unode].get_cod() << " ND: " << Nodes[dnode].get_cod() << " xsize: " << x.size() << " x2size: " << x2.size() << " xrsize: " << xr.size() << " xssize: " << xs.size() << " ysize: " << y.size() <<  " y2size: " << y2.size() << " yssize: " << ys.size() << " psize: " << p.size() << " p2size: " << p2.size() << " prsize: " << pr.size() << " zsize: " << z.size() << " z2size: " << z2.size() << " zrsize: " << zr.size() << " zssize: " << zs.size() << endl;
    s << endl;
	
    for(unsigned int i=0; i<x.size(); i++)
    {
        int pid = get_Prod_id(x[i].atributo, Prod);
		if (pid != -1)
			s << x[i].print_parts() << ";[" << Prod[pid].get_familia() << "];" << endl;
		else 
			cout << "atributo de X no existe: " << x[i].atributo << endl;
    }
    s << endl;
    
    for(unsigned int i=0; i<x2.size(); i++)
    {
        int pid = get_Prod_id(x2[i].atributo, Prod);
        if (pid != -1)
            s << x2[i].print_parts() << ";[" << Prod[pid].get_familia() << "];" << endl;
        else
            cout << "atributo de X2 no existe: " << x2[i].atributo << endl;
    }
    s << endl;
    
    for(unsigned int i=0; i<xr.size(); i++)
    {
        int pid = get_Prod_id(xr[i].atributo, Prod);
        if (pid != -1)
            s << xr[i].print_parts() << ";[" << Prod[pid].get_familia() << "];" << endl;
        else
            cout << "atributo de Xr no existe: " << xr[i].atributo << endl;
    }
    s << endl;
    
    for(unsigned int i=0; i<xs.size(); i++)
    {
        int pid = get_Prod_id(xs[i].atributo, Prod);
        if (pid != -1)
            s << xs[i].print_parts() << ";[" << Prod[pid].get_familia() << "];" << endl;
        else
            cout << "atributo de Xs no existe: " << xs[i].atributo << endl;
    }
    s << endl;
	
    for(unsigned int i=0; i<z.size(); i++)
        s << z[i].print_parts() << endl;
    s << endl;
    
    for(unsigned int i=0; i<z2.size(); i++)
        s << z2[i].print_parts() << endl;
      s << endl;
    
    for(unsigned int i=0; i<zr.size(); i++)
      s << zr[i].print_parts() << endl;
    s << endl;
    
    for(unsigned int i=0; i<zs.size(); i++)
      s << zs[i].print_parts() << endl;
    s << endl;
	
    for(unsigned int i=0; i<p.size(); i++)
        s << p[i].print_parts() << endl;
    s << endl;
    
    for(unsigned int i=0; i<p2.size(); i++)
        s << p2[i].print_parts() << endl;
    s << endl;
    
    for(unsigned int i=0; i<pr.size(); i++)
        s << pr[i].print_parts() << endl;
    s << endl;
	
    for(unsigned int i=0; i<y.size(); i++)
        s << y[i].print_parts() << endl;
    s << endl;
    
    for(unsigned int i=0; i<y2.size(); i++)
        s << y2[i].print_parts() << endl;
    
    for(unsigned int i=0; i<ys.size(); i++)
        s << ys[i].print_parts() << endl;
	
    return s.str();
}                       // end función que imprime en detalle la red

string Edge::PrintCarga(vector<Node>& Nodes, vector<Producto>& Prod)
{
    stringstream s;
    s << "E:" << edge_id << "  NO: " << Nodes[unode].get_cod() << " ND: " << Nodes[dnode].get_cod();
    s << "Detalle carga directa" << endl;
    if(CargaD.size()>0)
    {
        for(unsigned int i=0; i<CargaD.size(); i++)
            for(unsigned int j=0; j<CargaD[i].size(); j++)
                s << CargaD[i][j].Print_pallet(Prod);
    }
    s << endl;
    s << "Detalle carga consolidado" << endl;
    if(CargaR.size()>0)
    {
        for(unsigned int i=0; i<CargaR.size(); i++)
            for(unsigned int j=0; j<CargaR[i].size(); j++)
                for(unsigned int k=0; k<CargaR[i][j].size(); k++)
                    s << CargaR[i][j][k].Print_pallet(Prod);
    }
    s << endl;
    s << "Detalle carga dos tramos" << endl;
    if(Carga2.size()>0)
    {
        for(unsigned int i=0; i<Carga2.size(); i++)
            for(unsigned int j=0; j<Carga2[i].size(); j++)
                for(unsigned int k=0; k<Carga2[i][j].size(); k++)
                    s << Carga2[i][j][k].Print_pallet(Prod);
    }
    s << "Detalle carga dos tramos viajes compartidos" << endl;
    if(CargaS.size()>0)
    {
        for(unsigned int i=0; i<CargaS.size(); i++)
            for(unsigned int j=0; j<CargaS[i].size(); j++)
                for(unsigned int k=0; k<CargaS[i][j].size(); k++)
                    s << CargaS[i][j][k].Print_pallet(Prod);
    }
    return s.str();
}                   // end PrintCarga

string Edge::PrintCamiones(vector<Node>& Nodes, vector<Producto>& Prod)
{
    stringstream s;
    s << "E:" << edge_id << "  NO: " << Nodes[unode].get_cod() << " ND: " << Nodes[dnode].get_cod();
    
    s << "Detalle camiones directos" << endl;
    if(CamionesD.size()>0)
    {
        for(unsigned int i=0; i<CamionesD.size(); i++)
            s << CamionesD[i].print_camion();
    }
    s << endl;
    s << "Detalle camiones dos tramos" << endl;
    if(Camiones2.size()>0)
    {
        for(unsigned int i=0; i<Camiones2.size(); i++)
            for(unsigned int j=0; j<Camiones2[i].size(); j++)
                s << Camiones2[i][j].print_camion();
    }
    if(CamionesS.size()>0)
    {
        for(unsigned int i=0; i<CamionesS.size(); i++)
            for(unsigned int j=0; j<CamionesS[i].size(); j++)
                s << CamionesS[i][j].print_camionDetails(Prod);
    }
    s << endl;
    return s.str();
}           // end PrintCamiones

string Edge::PrintCamionesDetails(vector<Node>& Nodes, vector<Producto>& Prod)
{
    stringstream s;
    s << "E:" << edge_id << "  NO: " << Nodes[unode].get_cod() << " ND: " << Nodes[dnode].get_cod() << " xsize: " << x.size() << " x2size: " << x2.size() << " xrsize: " << xr.size() << " xssize: " << xs.size() << " ysize: " << y.size() <<  " y2size: " << y2.size() << " yssize: " << ys.size() << " psize: " << p.size() << " p2size: " << p2.size() << " prsize: " << pr.size() << " zsize: " << z.size() << " z2size: " << z2.size() << " zrsize: " << zr.size() << " zssize: " << zs.size() << endl;
    s << endl;
    
    s << "Detalle camiones directos" << endl;
    if(CamionesD.size()>0)
    {
        for(unsigned int i=0; i<CamionesD.size(); i++)
            s << CamionesD[i].print_camionDetails(Prod);
    }
    s << endl;
    s << endl;
    s << "Detalle camiones dos tramos" << endl;
    if(Camiones2.size()>0)
    {
        for(unsigned int i=0; i<Camiones2.size(); i++)
            for(unsigned int j=0; j<Camiones2[i].size(); j++)
                s << Camiones2[i][j].print_camionDetails(Prod);
    }
    s << endl;
    if(CamionesS.size()>0)
    {
        for(unsigned int i=0; i<CamionesS.size(); i++)
            for(unsigned int j=0; j<CamionesS[i].size(); j++)
                s << CamionesS[i][j].print_camionDetails(Prod);
    }
    s << endl;
    return s.str();
}           // end PrintCamiones

string Edge::PrintTVHaversine(vector<Node>& Nodes)
{
    stringstream s;
    double HaverDist = Nodes[unode].Dist(Nodes[dnode]);
    s << edge_id << ";" << Nodes[unode].get_cod() << ";" << Nodes[dnode].get_cod() << ";" << tViaje << ";" << HaverDist << ";";
    return s.str();
}


struct pairCC     // para reportar id de arco y nodo en lista de adjacencia
{
    int edge; int node;
    pairCC(int e, int n): edge(e), node(n) {}
    string print_pair()
    {
        stringstream ss;
        ss << edge << ";" << node << endl;
        return ss.str();
    }        // end print_solution
};

class Graph
{
    int V; // No. of vertices
    list<pairCC> *adj; // An array of adjacency lists ,keeps id of edge and id of node
    list<pairCC> *adjb; // adjacency list but backward
    
    // A recursive function to print DFS starting from v
	void DFSUtil(int v, vector<bool> visited);
public:
    // Gestion explicita de memoria: Graph es propietario unico de sus listas.
    // Constructor seguro aun cuando falla la carga de entradas antes de setSize().
    Graph() noexcept : V(0), adj(nullptr), adjb(nullptr) {}
    explicit Graph(int vertices) : Graph() { setSize(vertices); }
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;
    Graph(Graph&& other) noexcept : V(other.V), adj(other.adj), adjb(other.adjb)
    {
        other.V = 0;
        other.adj = nullptr;
        other.adjb = nullptr;
    }
    Graph& operator=(Graph&& other) noexcept
    {
        if (this != &other) {
            delete[] adj;
            delete[] adjb;
            V = other.V;
            adj = other.adj;
            adjb = other.adjb;
            other.V = 0;
            other.adj = nullptr;
            other.adjb = nullptr;
        }
        return *this;
    }
    void setSize(int vertices)
    {
        if (vertices < 0) throw std::invalid_argument("Graph::setSize: numero negativo de nodos");
        // Construccion segura ante excepciones y sin fugas si setSize se repite.
        std::unique_ptr<list<pairCC>[]> nuevoAdj(new list<pairCC>[vertices]);
        std::unique_ptr<list<pairCC>[]> nuevoAdjb(new list<pairCC>[vertices]);
        delete[] adj;
        delete[] adjb;
        adj = nuevoAdj.release();
        adjb = nuevoAdjb.release();
        V = vertices;
    }
    ~Graph()
    {
        delete[] adj;
        delete[] adjb;
    }
    
    // Method to add an edge
    void addEdge(int v, int w, int ne, bool pred, vector<Edge>& Edges, vector<string> &finalp, bool super, int descarga, vector<Producto>& Prod); // agrega arco (v,w), que en el caso de tener dos etapas, se conecta a nodo ne, el cual es es predecesor si pred = true, antecesor si pred = false, false en caso de no tener ni uno ni el otro
    int checkEdge(string NO, string ND, vector<Edge>& Edges, vector<Node>& Nodes);  // retorna la posición del vector comparado con exito en Edges, -1 en caso que no encuentra
    void addAtributo(int edge_id, int ne, bool pred, vector<Edge>& Edges, vector<string> &finalp, bool super, int descarga, vector<Producto>& Prod); // agrega atributo a arco edge_id, que en el caso de tener dos etapas, se conecta a nodo ne, el cual es predecesor si pred = true, antecesor si pred = false, false en caso de no tener ni uno ni el otro
    void Find_nodes(vector<string> finalp, string* NOF, string* NDF, string* NDFF, bool* super, bool* nodeAtrib, int* nodeDescarga);
    void Actualiza_arcos_compuestos(vector<Edge>& Edges, vector<Node>& Nodes);
    int get_Node_id(string NF, vector<Node>& Nodes);
    
    // The main function that returns true if the graph is strongly
    // connected, otherwise false
    bool isSC();
    
    // Function that returns reverse (or transpose) of this graph
    Graph getTranspose();
    void InOut(int node_id, string type, vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod, int Indicador, double* outgoing, double* Incoming);
    void InOutXFiltrado(int node_id, string CODEProd, vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod, int Indicador, double* outgoing, double* Incoming, bool super);
    void InOutXTotalKilos(int node_id, vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod, int Indicador, double* outgoing, double* Incoming);
    //cuenta número de pallets de un cierto producto id_producto llegando a nodo fin de EdgeIN
    double Pallets_producto(string id_producto, vector<Producto>& Prod);
    void FillCamionesSucursal(int node_id, vector<Edge>& Edges, vector<Node>& Nodes, vector<int>& Marcados);   //llena camiones llegando a node_id y que requieren ser programados
    void AjustaItinerarios(vector<Edge>& Edges, vector<Node>& Nodes);  //itinerarios se ajustan al siguiente horario en 15 mins
    void FillCamionesPlanta(vector<Edge>& Edges, vector<Node>& Nodes);
    Camion FindCamionSaliente(int node_id, int camion_id, vector<Edge>& Edges);
    int FindEdgeFeeder(int node_id, int camion_id, int* pos, vector<Edge>& Edges);
    void FillCamionesFeeder(vector<Edge>& Edges, vector<Node>& Nodes);
    string PrintLabels1(vector<Edge>& Edges, vector<Node>& Nodes);
    string PrintLabels(vector<Edge>& Edges, vector<Node>& Nodes);
    vector<camion_identificador> Find_camion(int camion_id, vector<Edge>& Edges);
    int NodeID_planta1(int camion_id, vector<Edge>& Edges, vector<Node>& Nodes);
    vector<int> NodesID(int camion_id, vector<Edge>& Edges, vector<Node>& Nodes);
    string PrintRutaCamion(int camion_id, vector<Edge>& Edges, vector<Node>& Nodes);
    string GetInOutCapacidades(int node_id,vector<Edge>& Edges, vector<Node>& Nodes,vector<Producto>& Prod, vector<Familia>& FA);
    void Actualiza_tiempos_totales(vector<Edge>& Edges, vector<Node>& Nodes, int IdLastCamion);
    bool Find_camion_feeder_interplanta(vector<int>& IDcamiones, Camion CM, vector<Edge>& Edges, vector<Node>& Nodes);
    vector<vector<int>> IdentificaOrigen(string CodProducto, string ND, set<string>& Plantas, vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod, bool* primario);
    // SalidaDetalle3: mismas cantidades por origen, preservando el ID del camion que entrega.
    map<int, vector<vector<int>>> IdentificaOrigenPorCamion(string CodProducto, string ND, set<string>& Plantas, vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod, bool* primario);
    string PrintRutas(vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod, vector<string>& sectores);
    string PrintCuadratura(vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod);
    
};

// A recursive function to print DFS starting from v
void Graph::DFSUtil(int v, vector<bool> visited)
{
    // Mark the current node as visited and print it
    visited[v] = true;
    
    // Recur for all the vertices adjacent to this vertex
    list<pairCC>::iterator i;
    for (i = adj[v].begin(); i != adj[v].end(); ++i)
    {
        if (!visited[i->node])
        {
            cout << v << "-" << i->node << "nv ";
            DFSUtil(i->node, visited);
        }
//        cout << v << "-" << *i << "v ";
    }       // end for
}

// Function that returns reverse (or transpose) of this graph
Graph Graph::getTranspose()
{
    Graph g(V);
    for (int v = 0; v < V; v++)
    {
        // Recur for all the vertices adjacent to this vertex
        list<pairCC>::iterator i;
        for (i = adj[v].begin(); i != adj[v].end(); ++i)
        {
            g.adj[i->node].push_back(pairCC(0,v));
        }
    }
    return g;
}

void Graph::addEdge(int v, int w, int ne, bool pred, vector<Edge>& Edges, vector<string> &finalp, bool super, int descarga, vector<Producto>& Prod)
{
    int edge_id = (int) Edges.size();
    double cajasPorPallet = -1;
    if((finalp[0] == "x")||(finalp[0] == "qx")||(finalp[0] == "x2")||(finalp[0] == "qx2")||(finalp[0] == "xr" )||(finalp[0] == "qxr")||(finalp[0] == "xs" )||(finalp[0] == "qxs"))
    {
        int prod_id = get_Prod_id(finalp[1],Prod);
        cajasPorPallet = Prod[prod_id].get_CajasPallet();
    }
    
    Edges.push_back(Edge(edge_id,v,w));
    int p,s;
    if(pred)
    { p=-2; s=-1;}
    else
    { p=-1; s=-2;}
    
	if (((finalp[0] == "x")||(finalp[0] == "qx")) && (stod(finalp[5]) > UmbralMinimoAmount))
        Edges[edge_id].x.push_back(Edge_parts(finalp[0], finalp[1], stod(finalp[5]), stoi(finalp[2]), super,-1,-1,-1,-1,-1,-1,cajasPorPallet));
    
    else if (((finalp[0] == "x2")||(finalp[0] == "qx2")) && (stod(finalp[6]) > UmbralMinimoAmount))
    {
        Edges[edge_id].x2.push_back(Edge_parts(finalp[0], finalp[1], stod(finalp[6]), stoi(finalp[2]), super,-1,-1,p,s,ne,-1,cajasPorPallet));
    }
    
    else if (((finalp[0] == "xr" )||(finalp[0] == "qxr")) && (stod(finalp[6]) > UmbralMinimoAmount))
        Edges[edge_id].xr.push_back(Edge_parts(finalp[0], finalp[1], stod(finalp[6]), stoi(finalp[2]), super,-1,-1,p,s,ne,-1,cajasPorPallet));
    
    else if (((finalp[0] == "xs")||(finalp[0] == "qxs")) && (stod(finalp[7]) > UmbralMinimoAmount))
    {
        
        if((!pred)&&(descarga == 1))
            Edges[edge_id].xs.push_back(Edge_parts(finalp[0], finalp[1], stod(finalp[7]), stoi(finalp[2]),super,-1,-1,p,s,ne,1,cajasPorPallet));
        else if((!pred)&&(descarga == 2))
            Edges[edge_id].xs.push_back(Edge_parts(finalp[0], finalp[1], stod(finalp[7]), stoi(finalp[2]), super,-1,-1,p,s,ne,2,cajasPorPallet));
        else if((pred)&&(descarga == 2))
            Edges[edge_id].xs.push_back(Edge_parts(finalp[0], finalp[1], stod(finalp[7]), stoi(finalp[2]), super,-1,-1,p,s,ne,2,cajasPorPallet));
    }
       
    else if(((finalp[0] == "p")||(finalp[0] == "qp")) && (stod(finalp[4]) > UmbralMinimoAmount))
        Edges[edge_id].p.push_back(Edge_parts(finalp[0], finalp[3], stod(finalp[4]),-1, false,-1,-1,-1,-1,-1,-1,-1));
    
    else if(((finalp[0] == "p2")||(finalp[0] == "qp2")) && (stod(finalp[5]) > UmbralMinimoAmount))
        Edges[edge_id].p2.push_back(Edge_parts(finalp[0], finalp[4], stod(finalp[5]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if(((finalp[0] == "pr")||(finalp[0] == "qpr")) && (stod(finalp[5]) > UmbralMinimoAmount))
        Edges[edge_id].pr.push_back(Edge_parts(finalp[0], finalp[4], stod(finalp[5]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if(((finalp[0] == "z")||(finalp[0] == "qz")) && (stod(finalp[4]) > UmbralMinimoAmount))
        Edges[edge_id].z.push_back(Edge_parts(finalp[0], finalp[3], stod(finalp[4]),-1, false,-1,-1,-1,-1,-1,-1,-1));
    
    else if(((finalp[0] == "z2")||(finalp[0] == "qz2")) && (stod(finalp[5]) > UmbralMinimoAmount))
           Edges[edge_id].z2.push_back(Edge_parts(finalp[0], finalp[4], stod(finalp[5]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if(((finalp[0] == "zr")||(finalp[0] == "qzr")) && (stod(finalp[5]) > UmbralMinimoAmount))
    Edges[edge_id].zr.push_back(Edge_parts(finalp[0], finalp[4], stod(finalp[5]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if (((finalp[0] == "zs")||(finalp[0] == "qzs")) && (stod(finalp[6]) > UmbralMinimoAmount))
    {
        if((!pred)&&(descarga == 1))
            Edges[edge_id].zs.push_back(Edge_parts(finalp[0], finalp[5], stod(finalp[6]), -1, false,-1,-1,p,s,ne,1,-1));
        else if((!pred)&&(descarga == 2))
            Edges[edge_id].zs.push_back(Edge_parts(finalp[0], finalp[5], stod(finalp[6]), -1, false,-1,-1,p,s,ne,2,-1));
        else if((pred)&&(descarga == 2))
            Edges[edge_id].zs.push_back(Edge_parts(finalp[0], finalp[5], stod(finalp[6]), -1, false,-1,-1,p,s,ne,2,-1));
    }
    
    else if(((finalp[0] == "zc")||(finalp[0] == "qzc")) && (stod(finalp[3]) > UmbralMinimoAmount))
           Edges[edge_id].zc.push_back(Edge_parts(finalp[0],"-1", stod(finalp[3]),-1, false,-1,-1,-1,-1,-1,-1,-1));
       
    else if(((finalp[0] == "z2c")||(finalp[0] == "qz2c")) && (stod(finalp[4]) > UmbralMinimoAmount))
            Edges[edge_id].z2c.push_back(Edge_parts(finalp[0], "-1", stod(finalp[4]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if(((finalp[0] == "zrc")||(finalp[0] == "qzrc")) && (stod(finalp[4]) > UmbralMinimoAmount))
    Edges[edge_id].zrc.push_back(Edge_parts(finalp[0], "-1", stod(finalp[4]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if(finalp[0] == "y" && stod(finalp[4]) > UmbralMinimoAmount)
        Edges[edge_id].y.push_back(Edge_parts(finalp[0], finalp[3], stod(finalp[4]),-1, false,-1,-1,-1,-1,-1,-1,-1));
    
    else if(finalp[0] == "y2" && stod(finalp[5]) > UmbralMinimoAmount)
           Edges[edge_id].y2.push_back(Edge_parts(finalp[0], finalp[4], stod(finalp[5]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if(finalp[0] == "ys" && stod(finalp[5]) > UmbralMinimoAmount)
           Edges[edge_id].ys.push_back(Edge_parts(finalp[0], finalp[4], stod(finalp[5]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    adj[v].push_back(pairCC(edge_id,w)); // Add w to v’s list.
    adjb[w].push_back(pairCC(edge_id,v));   // Add v to w´s list backward
    
}

void Graph::addAtributo(int edge_id, int ne, bool pred, vector<Edge>& Edges, vector<string> &finalp, bool super, int descarga, vector<Producto>& Prod)
{
	int p,s;
    if(pred)
    { p=-2; s=-1;}
    else
    { p=-1; s=-2;}
    
    double cajasPorPallet = -1;
    if((finalp[0] == "x")||(finalp[0] == "qx")||(finalp[0] == "x2")||(finalp[0] == "qx2")||(finalp[0] == "xr" )||(finalp[0] == "qxr")||(finalp[0] == "xs" )||(finalp[0] == "qxs"))
    {
        int prod_id = get_Prod_id(finalp[1],Prod);
        cajasPorPallet = Prod[prod_id].get_CajasPallet();
    }
    
    if (((finalp[0] == "x")||(finalp[0] == "qx")) && (stod(finalp[5]) > UmbralMinimoAmount))
        Edges[edge_id].x.push_back(Edge_parts(finalp[0], finalp[1], stod(finalp[5]), stoi(finalp[2]), super,-1,-1,-1,-1,-1,-1,cajasPorPallet));
    
    else if (((finalp[0] == "x2")||(finalp[0] == "qx2")) && (stod(finalp[6]) > UmbralMinimoAmount))
        Edges[edge_id].x2.push_back(Edge_parts(finalp[0], finalp[1], stod(finalp[6]), stoi(finalp[2]), super,-1,-1,p,s,ne,-1,cajasPorPallet));
    
    else if (((finalp[0] == "xr" )||(finalp[0] == "qxr")) && (stod(finalp[6]) > UmbralMinimoAmount))
        Edges[edge_id].xr.push_back(Edge_parts(finalp[0], finalp[1], stod(finalp[6]), stoi(finalp[2]), super,-1,-1,p,s,ne,-1,cajasPorPallet));
    
    else if (((finalp[0] == "xs")||(finalp[0] == "qxs")) && (stod(finalp[7]) > UmbralMinimoAmount))
    {
        
        if((!pred)&&(descarga == 1))
            Edges[edge_id].xs.push_back(Edge_parts(finalp[0], finalp[1], stod(finalp[7]), stoi(finalp[2]),super,-1,-1,p,s,ne,1,cajasPorPallet));
        else if((!pred)&&(descarga == 2))
            Edges[edge_id].xs.push_back(Edge_parts(finalp[0], finalp[1], stod(finalp[7]), stoi(finalp[2]), super,-1,-1,p,s,ne,2,cajasPorPallet));
        else if((pred)&&(descarga == 2))
            Edges[edge_id].xs.push_back(Edge_parts(finalp[0], finalp[1], stod(finalp[7]), stoi(finalp[2]), super,-1,-1,p,s,ne,2,cajasPorPallet));
    }
    
    else if(((finalp[0] == "p")||(finalp[0] == "qp")) && (stod(finalp[4]) > UmbralMinimoAmount))
        Edges[edge_id].p.push_back(Edge_parts(finalp[0], finalp[3], stod(finalp[4]),-1, false,-1,-1,-1,-1,-1,-1,-1));
    
    else if(((finalp[0] == "p2")||(finalp[0] == "qp2")) && (stod(finalp[5]) > UmbralMinimoAmount))
        Edges[edge_id].p2.push_back(Edge_parts(finalp[0], finalp[4], stod(finalp[5]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if(((finalp[0] == "pr")||(finalp[0] == "qpr")) && (stod(finalp[5]) > UmbralMinimoAmount))
        Edges[edge_id].pr.push_back(Edge_parts(finalp[0], finalp[4], stod(finalp[5]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if(((finalp[0] == "z")||(finalp[0] == "qz")) && (stod(finalp[4]) > UmbralMinimoAmount))
        Edges[edge_id].z.push_back(Edge_parts(finalp[0], finalp[3], stod(finalp[4]),-1, false,-1,-1,-1,-1,-1,-1,-1));
    
    else if(((finalp[0] == "z2")||(finalp[0] == "qz2")) && (stod(finalp[5]) > UmbralMinimoAmount))
           Edges[edge_id].z2.push_back(Edge_parts(finalp[0], finalp[4], stod(finalp[5]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if(((finalp[0] == "zr")||(finalp[0] == "qzr")) && (stod(finalp[5]) > UmbralMinimoAmount))
    Edges[edge_id].zr.push_back(Edge_parts(finalp[0], finalp[4], stod(finalp[5]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if (((finalp[0] == "zs")||(finalp[0] == "qzs")) && (stod(finalp[6]) > UmbralMinimoAmount))
    {
        if((!pred)&&(descarga == 1))
            Edges[edge_id].zs.push_back(Edge_parts(finalp[0], finalp[5], stod(finalp[6]), -1, false,-1,-1,p,s,ne,1,-1));
        else if((!pred)&&(descarga == 2))
            Edges[edge_id].zs.push_back(Edge_parts(finalp[0], finalp[5], stod(finalp[6]), -1, false,-1,-1,p,s,ne,2,-1));
        else if((pred)&&(descarga == 2))
            Edges[edge_id].zs.push_back(Edge_parts(finalp[0], finalp[5], stod(finalp[6]), -1, false,-1,-1,p,s,ne,2,-1));
    }
    
    else if(((finalp[0] == "zc")||(finalp[0] == "qzc")) && (stod(finalp[3]) > UmbralMinimoAmount))
           Edges[edge_id].zc.push_back(Edge_parts(finalp[0],"-1", stod(finalp[3]),-1, false,-1,-1,-1,-1,-1,-1,-1));
       
    else if(((finalp[0] == "z2c")||(finalp[0] == "qz2c")) && (stod(finalp[4]) > UmbralMinimoAmount))
            Edges[edge_id].z2c.push_back(Edge_parts(finalp[0], "-1", stod(finalp[4]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if(((finalp[0] == "zrc")||(finalp[0] == "qzrc")) && (stod(finalp[4]) > UmbralMinimoAmount))
    Edges[edge_id].zrc.push_back(Edge_parts(finalp[0], "-1", stod(finalp[4]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if(finalp[0] == "y" && stod(finalp[4]) > UmbralMinimoAmount)
        Edges[edge_id].y.push_back(Edge_parts(finalp[0], finalp[3], stod(finalp[4]),-1, false,-1,-1,-1,-1,-1,-1,-1));
    
    else if(finalp[0] == "y2" && stod(finalp[5]) > UmbralMinimoAmount)
           Edges[edge_id].y2.push_back(Edge_parts(finalp[0], finalp[4], stod(finalp[5]),-1, false,-1,-1,p,s,ne,-1,-1));
    
    else if(finalp[0] == "ys" && stod(finalp[5]) > UmbralMinimoAmount)
    {
        Edges[edge_id].ys.push_back(Edge_parts(finalp[0], finalp[4], stod(finalp[5]),-1, false,-1,-1,p,s,ne,-1,-1));
    }
    
}       // end addAtributo

void Graph::Find_nodes(vector<string> finalp, string* NOF, string* NDF, string* NDFF, bool* super, bool* nodeAtrib, int* nodeDescarga)
{
    *super = false;
    *nodeAtrib = false;
    *nodeDescarga = -1;
    
    if((finalp[0] == "x")||(finalp[0] == "qx"))
    {
        *NOF = finalp[3];
        if(finalp[4].back() == 'S')
        {
            finalp[4].pop_back();
            *super = true;
        }
        *NDF = finalp[4];
        NDFF = NULL;
    }
    else if((finalp[0] == "x2")||(finalp[0] == "qx2"))
    {
        *NOF = finalp[3];
        *NDF = finalp[4];
        if(finalp[5].back() == 'S')
        {
            finalp[5].pop_back();
            *super = true;
        }
        *NDFF = finalp[5];
    }
    
    else if((finalp[0] == "xr")||(finalp[0] == "qxr"))
       {
           *NOF = finalp[3];
           *NDF = finalp[4];
           if(finalp[5].back() == 'S')
           {
               finalp[5].pop_back();
               *super = true;
           }
           *NDFF = finalp[5];
       }
    
    else if((finalp[0] == "xs")||(finalp[0] == "qxs"))
    {
        *NOF = finalp[4];
        *NDF = finalp[5];
        *NDFF = finalp[6];
        
        if(finalp[3].back() == 'S')
        {
            finalp[3].pop_back();
            *super = true;
        }
        // acá se indica donde se van a descargar estas cajas
        if(finalp[3] == finalp[5])
            *nodeDescarga = 1;
        else if(finalp[3] == finalp[6])
            *nodeDescarga = 2;
        
//      cout << "CheckDesc: " << *NOF << ":" << *NDF << ":" << *NDFF << ":" << finalp[3] << ":" << *nodeDescarga << endl;
        
    }
    
    else if((finalp[0] == "p") || (finalp[0] == "z") || (finalp[0] == "zc") || (finalp[0] == "y")||(finalp[0] == "qp") || (finalp[0] == "qz") || (finalp[0] == "qzc"))
    {
        *NOF = finalp[1];
        *NDF = finalp[2];
        NDFF = NULL;
    }
    
    else if((finalp[0] == "p2") || (finalp[0] == "z2") || (finalp[0] == "z2c") || (finalp[0] == "y2") || (finalp[0] == "pr") || (finalp[0] == "zr") || (finalp[0] == "zrc")||(finalp[0] == "qp2") || (finalp[0] == "qz2") || (finalp[0] == "qz2c") || (finalp[0] == "qpr") || (finalp[0] == "qzr") || (finalp[0] == "qzrc") || (finalp[0] == "ys"))
    {
        *NOF = finalp[1];
        *NDF = finalp[2];
        *NDFF = finalp[3];
    }
    
    else if((finalp[0] == "zs") || (finalp[0] == "qzs"))
    {
        *NOF = finalp[2];
        *NDF = finalp[3];
        *NDFF = finalp[4];
        // acá se indica donde se van a descargar esots pallets
        if(finalp[1] == finalp[3])
            *nodeDescarga = 1;
        else if(finalp[1] == finalp[4])
            *nodeDescarga = 2;
    }
    
    else if((finalp[0] == "o1") || (finalp[0] == "o2")||(finalp[0] == "qo1") || (finalp[0] == "qo2"))
    {
       *NOF = finalp[3];
       NDF = NULL;
       NDFF = NULL;
       *nodeAtrib = true;
    }
    else if((finalp[0] == "u")||(finalp[0] == "qu"))
    {
        if(finalp[3].back() == 'S')
        {
            finalp[3].pop_back();
            *super = true;
        }
       *NOF = finalp[3];
       NDF = NULL;
       NDFF = NULL;
       *nodeAtrib = true;
    }
}       // end find_nodes

// fn que actualiza la información de edgepart que es complemento de cada arco
void Graph::Actualiza_arcos_compuestos(vector<Edge>& Edges, vector<Node>& Nodes)
{
    for(unsigned int i=0; i<Edges.size(); i++)
    {
       // Tratamiento para x2 ************************************
        if(Edges[i].x2.size() > 0)
        {
            for(unsigned int k=0; k<Edges[i].x2.size(); k++)
            {
                if((Edges[i].x2[k].id_predec == -2) && (Edges[i].x2[k].id_sucesor == -2))
                {
					fprintf(stderr, "Algo malo en actualia arcos compuestos, predecesor y sucesor ambos activados.\n");
					exit(1);
                }
                if(Edges[i].x2[k].id_predec == -2)      //Tengo que revisar la secuencia de predecesores
                {
                    int nd = Edges[i].v();
                    int no = Edges[i].x2[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adjb[nd].begin(); m != adjb[nd].end(); ++m)
                    {
                        if(m->node == no)
                        {
                            for (unsigned int j=0; j<Edges[m->edge].x2.size(); j++)
                            {
                                if(CompareEdgeParts(Edges[i].x2[k], Edges[m->edge].x2[j]))
                                {
                                    Edges[i].x2[k].id_predec = m->edge;
                                    Edges[i].x2[k].id_ep = j;
                                }
                            }
                            
                        }
                    }
                
            }
                else if(Edges[i].x2[k].id_sucesor == -2)    //Tengo que revisar la secuencia de sucesores
                {
                    int no = Edges[i].w();
                    int nd = Edges[i].x2[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adj[no].begin(); m != adj[no].end(); ++m)
                    {
                        if(m->node == nd)
                        {
                            for (unsigned int j=0; j<Edges[m->edge].x2.size(); j++)
                            {
                                if(CompareEdgeParts(Edges[i].x2[k], Edges[m->edge].x2[j]))
                                {
                                    Edges[i].x2[k].id_sucesor = m->edge;
                                    Edges[i].x2[k].id_ep = j;
                                }
                            }
                            
                        }
                    }
                }
            
            }
        }           // end tratamiento de x2 *************************+
        
        // Tratamiento para xr ************************************
               if(Edges[i].xr.size() > 0)
               {
                   for(unsigned int k=0; k<Edges[i].xr.size(); k++)
                   {
                       if((Edges[i].xr[k].id_predec == -2) && (Edges[i].xr[k].id_sucesor == -2))
                       {
						   fprintf(stderr, "Algo malo en actualia arcos compuestos, predecesor y sucesor ambos activados.\n");
						   exit(1);
                       }
                       if(Edges[i].xr[k].id_predec == -2)      //Tengo que revisar la secuencia de predecesores
                       {
                           int nd = Edges[i].v();
                           int no = Edges[i].xr[k].node_id;
                           list<pairCC>::iterator m;
                           for (m = adjb[nd].begin(); m != adjb[nd].end(); ++m)
                           {
                               if(m->node == no)
                               {
                                   for (unsigned int j=0; j<Edges[m->edge].xr.size(); j++)
                                   {
                                       if(CompareEdgeParts(Edges[i].xr[k], Edges[m->edge].xr[j]))
                                       {
                                           Edges[i].xr[k].id_predec = m->edge;
                                           Edges[i].xr[k].id_ep = j;
                                       }
                                   }
                                   
                               }
                           }
                       
                   }
                       else if(Edges[i].xr[k].id_sucesor == -2)    //Tengo que revisar la secuencia de sucesores
                       {
                           int no = Edges[i].w();
                           int nd = Edges[i].xr[k].node_id;
                           list<pairCC>::iterator m;
                           for (m = adj[no].begin(); m != adj[no].end(); ++m)
                           {
                               if(m->node == nd)
                               {
                                   for (unsigned int j=0; j<Edges[m->edge].xr.size(); j++)
                                   {
                                       if(CompareEdgeParts(Edges[i].xr[k], Edges[m->edge].xr[j]))
                                       {
                                           Edges[i].xr[k].id_sucesor = m->edge;
                                           Edges[i].xr[k].id_ep = j;
                                       }
                                   }
                                   
                               }
                           }
                       }
                   
                   }
               }           // end tratamiento de xr *************************+
        
        
        // Tratamiento para xs ************************************
               if(Edges[i].xs.size() > 0)
               {
                   for(unsigned int k=0; k<Edges[i].xs.size(); k++)
                   {
                       if((Edges[i].xs[k].id_predec == -2) && (Edges[i].xs[k].id_sucesor == -2))
                       {
                           fprintf(stderr, "Algo malo en actualia arcos compuestos, predecesor y sucesor ambos activados.\n");
                           exit(1);
                       }
                       if(Edges[i].xs[k].id_predec == -2)      //Tengo que revisar la secuencia de predecesores
                       {
                           int nd = Edges[i].v();
                           int no = Edges[i].xs[k].node_id;
                           list<pairCC>::iterator m;
                           for (m = adjb[nd].begin(); m != adjb[nd].end(); ++m)
                           {
                               if(m->node == no)
                               {
                                   for (unsigned int j=0; j<Edges[m->edge].xs.size(); j++)
                                   {
                                       if(CompareEdgeParts(Edges[i].xs[k], Edges[m->edge].xs[j]))
                                       {
                                           Edges[i].xs[k].id_predec = m->edge;
                                           Edges[i].xs[k].id_ep = j;
                                       }
                                   }
                                   
                               }
                           }
                       
                   }
                       else if(Edges[i].xs[k].id_sucesor == -2)    //Tengo que revisar la secuencia de sucesores
                       {
                           int no = Edges[i].w();
                           int nd = Edges[i].xs[k].node_id;
                           list<pairCC>::iterator m;
                           for (m = adj[no].begin(); m != adj[no].end(); ++m)
                           {
                               if(m->node == nd)
                               {
                                   if(Edges[i].xs[k].descarga == 2)
                                   {
                                       for (unsigned int j=0; j<Edges[m->edge].xs.size(); j++)
                                       {
                                           if(CompareEdgeParts(Edges[i].xs[k], Edges[m->edge].xs[j]))
                                           {
                                               Edges[i].xs[k].id_sucesor = m->edge;
                                               Edges[i].xs[k].id_ep = j;
                                           }
                                       }        // end for
                                   }            // end if chequeando si tiene sucesor
                                   else if(Edges[i].xs[k].descarga == 1)
                                       Edges[i].xs[k].id_sucesor = m->edge;
                               }
                           }
                       }
                   
                   }
               }           // end tratamiento de xs *************************+
        
        
        // Tratamiento para p2 ************************************
        if(Edges[i].p2.size() > 0)
        {
            for(unsigned int k=0; k<Edges[i].p2.size(); k++)
            {
                if((Edges[i].p2[k].id_predec == -2) && (Edges[i].p2[k].id_sucesor == -2))
                {
					fprintf(stderr, "Algo malo en actualia arcos compuestos, predecesor y sucesor ambos activados.\n");
					exit(1);
                }
                if(Edges[i].p2[k].id_predec == -2)      //Tengo que revisar la secuencia de predecesores
                {
                    int nd = Edges[i].v();
                    int no = Edges[i].p2[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adjb[nd].begin(); m != adjb[nd].end(); ++m)
                    {
                        if(m->node == no)
                        {
                            for (unsigned int j=0; j<Edges[m->edge].p2.size(); j++)
                            {
                                if(CompareEdgeParts(Edges[i].p2[k], Edges[m->edge].p2[j]))
                                {
                                    Edges[i].p2[k].id_predec = m->edge;
                                    Edges[i].p2[k].id_ep = j;
                                }
                            }
                                   
                        }
                    }
                       
                }
                else if(Edges[i].p2[k].id_sucesor == -2)    //Tengo que revisar la secuencia de sucesores
                {
                    int no = Edges[i].w();
                    int nd = Edges[i].p2[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adj[no].begin(); m != adj[no].end(); ++m)
                    {
                        if(m->node == nd)
                        {
                            for (unsigned int j=0; j<Edges[m->edge].p2.size(); j++)
                            {
                                if(CompareEdgeParts(Edges[i].p2[k], Edges[m->edge].p2[j]))
                                {
                                    Edges[i].p2[k].id_sucesor = m->edge;
                                    Edges[i].p2[k].id_ep = j;
                                }
                            }
                                   
                        }
                    }
                }
                   
            }
        }           // end tratamiento de p2 *************************+
        
        // Tratamiento para pr ************************************
               if(Edges[i].pr.size() > 0)
               {
                   for(unsigned int k=0; k<Edges[i].pr.size(); k++)
                   {
                       if((Edges[i].pr[k].id_predec == -2) && (Edges[i].pr[k].id_sucesor == -2))
                       {
						   fprintf(stderr, "Algo malo en actualiza arcos compuestos, predecesor y sucesor ambos activados.\n");
						   exit(1);
                       }
                       if(Edges[i].pr[k].id_predec == -2)      //Tengo que revisar la secuencia de predecesores
                       {
                           int nd = Edges[i].v();
                           int no = Edges[i].pr[k].node_id;
                           list<pairCC>::iterator m;
                           for (m = adjb[nd].begin(); m != adjb[nd].end(); ++m)
                           {
                               if(m->node == no)
                               {
                                   for (unsigned int j=0; j<Edges[m->edge].pr.size(); j++)
                                   {
                                       if(CompareEdgeParts(Edges[i].pr[k], Edges[m->edge].pr[j]))
                                       {
                                           Edges[i].pr[k].id_predec = m->edge;
                                           Edges[i].pr[k].id_ep = j;
                                       }
                                   }
                                          
                               }
                           }
                              
                       }
                       else if(Edges[i].pr[k].id_sucesor == -2)    //Tengo que revisar la secuencia de sucesores
                       {
                           int no = Edges[i].w();
                           int nd = Edges[i].pr[k].node_id;
                           list<pairCC>::iterator m;
                           for (m = adj[no].begin(); m != adj[no].end(); ++m)
                           {
                               if(m->node == nd)
                               {
                                   for (unsigned int j=0; j<Edges[m->edge].pr.size(); j++)
                                   {
                                       if(CompareEdgeParts(Edges[i].pr[k], Edges[m->edge].pr[j]))
                                       {
                                           Edges[i].pr[k].id_sucesor = m->edge;
                                           Edges[i].pr[k].id_ep = j;
                                       }
                                   }
                                          
                               }
                           }
                       }
                          
                   }
               }           // end tratamiento de pr *************************+
               
        
        // Repetir procedmiento para z2
        if(Edges[i].z2.size() > 0)
        {
            for(unsigned int k=0; k<Edges[i].z2.size(); k++)
            {
                if((Edges[i].z2[k].id_predec == -2) && (Edges[i].z2[k].id_sucesor == -2))
                {
					fprintf(stderr, "Algo malo en actualiza arcos compuestos, predecesor y sucesor ambos activados.\n");
					exit(1);
                }
                if(Edges[i].z2[k].id_predec == -2)      //Tengo que revisar la secuencia de predecesores
                {
                    int nd = Edges[i].v();
                    int no = Edges[i].z2[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adjb[nd].begin(); m != adjb[nd].end(); ++m)
                    {
                        if(m->node == no)
                        {
                            for (unsigned int j=0; j<Edges[m->edge].z2.size(); j++)
                            {
                                if(CompareEdgeParts(Edges[i].z2[k], Edges[m->edge].z2[j]))
                                {
                                    Edges[i].z2[k].id_predec = m->edge;
                                    Edges[i].z2[k].id_ep = j;
                                }
                            }
                                   
                        }
                    }
                       
                }
                else if(Edges[i].z2[k].id_sucesor == -2)    //Tengo que revisar la secuencia de sucesores
                {
                    int no = Edges[i].w();
                    int nd = Edges[i].z2[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adj[no].begin(); m != adj[no].end(); ++m)
                    {
                        if(m->node == nd)
                        {
                            for (unsigned int j=0; j<Edges[m->edge].z2.size(); j++)
                            {
                                if(CompareEdgeParts(Edges[i].z2[k], Edges[m->edge].z2[j]))
                                {
                                    Edges[i].z2[k].id_sucesor = m->edge;
                                    Edges[i].z2[k].id_ep = j;
                                }
                            }
                                   
                        }
                    }
                }
                   
            }
        }           // end tratamiento de z2 *************************+
        
        // Repetir procedmiento para zs
        if(Edges[i].zs.size() > 0)
        {
            for(unsigned int k=0; k<Edges[i].zs.size(); k++)
            {
                if((Edges[i].zs[k].id_predec == -2) && (Edges[i].zs[k].id_sucesor == -2))
                {
                    fprintf(stderr, "Algo malo en actualiza arcos compuestos, predecesor y sucesor ambos activados.\n");
                    exit(1);
                }
                if(Edges[i].zs[k].id_predec == -2)      //Tengo que revisar la secuencia de predecesores
                {
                    int nd = Edges[i].v();
                    int no = Edges[i].zs[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adjb[nd].begin(); m != adjb[nd].end(); ++m)
                    {
                        if(m->node == no)
                        {
                            for (unsigned int j=0; j<Edges[m->edge].zs.size(); j++)
                            {
                                if(CompareEdgeParts(Edges[i].zs[k], Edges[m->edge].zs[j]))
                                {
                                    Edges[i].zs[k].id_predec = m->edge;
                                    Edges[i].zs[k].id_ep = j;
                                }
                            }
                                   
                        }
                    }
                       
                }
                else if(Edges[i].zs[k].id_sucesor == -2)    //Tengo que revisar la secuencia de sucesores
                {
                    int no = Edges[i].w();
                    int nd = Edges[i].zs[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adj[no].begin(); m != adj[no].end(); ++m)
                    {
                        if(m->node == nd)
                        {
                            if(Edges[i].zs[k].descarga == 2)
                            {
                                for (unsigned int j=0; j<Edges[m->edge].zs.size(); j++)
                                {
                                    if(CompareEdgeParts(Edges[i].zs[k], Edges[m->edge].zs[j]))
                                    {
                                        Edges[i].zs[k].id_sucesor = m->edge;
                                        Edges[i].zs[k].id_ep = j;
                                    }
                                }       // end for
                            }
                            else if(Edges[i].zs[k].descarga == 1)
                                Edges[i].zs[k].id_sucesor = m->edge;
            
                        }
                    }
                }
                   
            }
        }           // end tratamiento de zs *************************+
        
        
        // Repetir procedmiento para zr
               if(Edges[i].zr.size() > 0)
               {
                   for(unsigned int k=0; k<Edges[i].zr.size(); k++)
                   {
                       if((Edges[i].zr[k].id_predec == -2) && (Edges[i].zr[k].id_sucesor == -2))
                       {
						   fprintf(stderr, "Algo malo en actualiza arcos compuestos, predecesor y sucesor ambos activados.\n");
						   exit(1);
                       }
                       if(Edges[i].zr[k].id_predec == -2)      //Tengo que revisar la secuencia de predecesores
                       {
                           int nd = Edges[i].v();
                           int no = Edges[i].zr[k].node_id;
                           list<pairCC>::iterator m;
                           for (m = adjb[nd].begin(); m != adjb[nd].end(); ++m)
                           {
                               if(m->node == no)
                               {
                                   for (unsigned int j=0; j<Edges[m->edge].zr.size(); j++)
                                   {
                                       if(CompareEdgeParts(Edges[i].zr[k], Edges[m->edge].zr[j]))
                                       {
                                           Edges[i].zr[k].id_predec = m->edge;
                                           Edges[i].zr[k].id_ep = j;
                                       }
                                   }
                                          
                               }
                           }
                              
                       }
                       else if(Edges[i].zr[k].id_sucesor == -2)    //Tengo que revisar la secuencia de sucesores
                       {
                           int no = Edges[i].w();
                           int nd = Edges[i].zr[k].node_id;
                           list<pairCC>::iterator m;
                           for (m = adj[no].begin(); m != adj[no].end(); ++m)
                           {
                               if(m->node == nd)
                               {
                                   for (unsigned int j=0; j<Edges[m->edge].zr.size(); j++)
                                   {
                                       if(CompareEdgeParts(Edges[i].zr[k], Edges[m->edge].zr[j]))
                                       {
                                           Edges[i].zr[k].id_sucesor = m->edge;
                                           Edges[i].zr[k].id_ep = j;
                                       }
                                   }
                                          
                               }
                           }
                       }
                          
                   }
               }           // end tratamiento de zr *************************+
               
        
        // Repetir procedmiento para z2c
        if(Edges[i].z2c.size() > 0)
        {
            for(unsigned int k=0; k<Edges[i].z2c.size(); k++)
            {
                if((Edges[i].z2c[k].id_predec == -2) && (Edges[i].z2c[k].id_sucesor == -2))
                {
					fprintf(stderr, "Algo malo en actualiza arcos compuestos, predecesor y sucesor ambos activados.\n");
					exit(1);
                }
                if(Edges[i].z2c[k].id_predec == -2)      //Tengo que revisar la secuencia de predecesores
                {
                    int nd = Edges[i].v();
                    int no = Edges[i].z2c[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adjb[nd].begin(); m != adjb[nd].end(); ++m)
                    {
                        if(m->node == no)
                        {
                            for (unsigned int j=0; j<Edges[m->edge].z2c.size(); j++)
                            {
                                if(CompareEdgeParts(Edges[i].z2c[k], Edges[m->edge].z2c[j]))
                                {
                                    Edges[i].z2c[k].id_predec = m->edge;
                                    Edges[i].z2c[k].id_ep = j;
                                }
                            }
                                   
                        }
                    }
                       
                }
                else if(Edges[i].z2c[k].id_sucesor == -2)    //Tengo que revisar la secuencia de sucesores
                {
                    int no = Edges[i].w();
                    int nd = Edges[i].z2c[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adj[no].begin(); m != adj[no].end(); ++m)
                    {
                        if(m->node == nd)
                        {
                            for (unsigned int j=0; j<Edges[m->edge].z2c.size(); j++)
                            {
                                if(CompareEdgeParts(Edges[i].z2c[k], Edges[m->edge].z2c[j]))
                                {
                                    Edges[i].z2c[k].id_sucesor = m->edge;
                                    Edges[i].z2c[k].id_ep = j;
                                }
                            }
                                   
                        }
                    }
                }
                   
            }
        }           // end tratamiento de z2c *************************+
        
        // Repetir procedmiento para zrc
               if(Edges[i].zrc.size() > 0)
               {
                   for(unsigned int k=0; k<Edges[i].zrc.size(); k++)
                   {
                       if((Edges[i].zrc[k].id_predec == -2) && (Edges[i].zrc[k].id_sucesor == -2))
                       {
						   fprintf(stderr, "Algo malo en actualiza arcos compuestos, predecesor y sucesor ambos activados.\n");
						   exit(1);
                       }
                       if(Edges[i].zrc[k].id_predec == -2)      //Tengo que revisar la secuencia de predecesores
                       {
                           int nd = Edges[i].v();
                           int no = Edges[i].zrc[k].node_id;
                           list<pairCC>::iterator m;
                           for (m = adjb[nd].begin(); m != adjb[nd].end(); ++m)
                           {
                               if(m->node == no)
                               {
                                   for (unsigned int j=0; j<Edges[m->edge].zrc.size(); j++)
                                   {
                                       if(CompareEdgeParts(Edges[i].zrc[k], Edges[m->edge].zrc[j]))
                                       {
                                           Edges[i].zrc[k].id_predec = m->edge;
                                           Edges[i].zrc[k].id_ep = j;
                                       }
                                   }
                                          
                               }
                           }
                              
                       }
                       else if(Edges[i].zrc[k].id_sucesor == -2)    //Tengo que revisar la secuencia de sucesores
                       {
                           int no = Edges[i].w();
                           int nd = Edges[i].zrc[k].node_id;
                           list<pairCC>::iterator m;
                           for (m = adj[no].begin(); m != adj[no].end(); ++m)
                           {
                               if(m->node == nd)
                               {
                                   for (unsigned int j=0; j<Edges[m->edge].zrc.size(); j++)
                                   {
                                       if(CompareEdgeParts(Edges[i].zrc[k], Edges[m->edge].zrc[j]))
                                       {
                                           Edges[i].zrc[k].id_sucesor = m->edge;
                                           Edges[i].zrc[k].id_ep = j;
                                       }
                                   }
                                          
                               }
                           }
                       }
                          
                   }
               }           // end tratamiento de zrc *************************+
        
        // Repetir procedmiento para y2
        if(Edges[i].y2.size() > 0)
        {
            for(unsigned int k=0; k<Edges[i].y2.size(); k++)
            {
                if((Edges[i].y2[k].id_predec == -2) && (Edges[i].y2[k].id_sucesor == -2))
                {
					fprintf(stderr, "Algo malo en actualiza arcos compuestos, predecesor y sucesor ambos activados.\n");
					exit(1);
                }
                if(Edges[i].y2[k].id_predec == -2)      //Tengo que revisar la secuencia de predecesores
                {
                    int nd = Edges[i].v();
                    int no = Edges[i].y2[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adjb[nd].begin(); m != adjb[nd].end(); ++m)
                    {
                        if(m->node == no)
                        {
                            for (unsigned int j=0; j<Edges[m->edge].y2.size(); j++)
                            {
                                if(CompareEdgeParts(Edges[i].y2[k], Edges[m->edge].y2[j]))
                                {
                                    Edges[i].y2[k].id_predec = m->edge;
                                    Edges[i].y2[k].id_ep = j;
                                }
                            }
                                   
                        }
                    }
                       
                }
                else if(Edges[i].y2[k].id_sucesor == -2)    //Tengo que revisar la secuencia de sucesores
                {
                    int no = Edges[i].w();
                    int nd = Edges[i].y2[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adj[no].begin(); m != adj[no].end(); ++m)
                    {
                        if(m->node == nd)
                        {
                            for (unsigned int j=0; j<Edges[m->edge].y2.size(); j++)
                            {
                                if(CompareEdgeParts(Edges[i].y2[k], Edges[m->edge].y2[j]))
                                {
                                    Edges[i].y2[k].id_sucesor = m->edge;
                                    Edges[i].y2[k].id_ep = j;
                                }
                            }
                                   
                        }
                    }
                }
                   
            }
        }           // end tratamiento de y2 *************************+
        
        // Repetir procedmiento para ys
        if(Edges[i].ys.size() > 0)
        {
            for(unsigned int k=0; k<Edges[i].ys.size(); k++)
            {
                if((Edges[i].ys[k].id_predec == -2) && (Edges[i].ys[k].id_sucesor == -2))
                {
                    fprintf(stderr, "Algo malo en actualiza arcos compuestos, predecesor y sucesor ambos activados.\n");
                    exit(1);
                }
                if(Edges[i].ys[k].id_predec == -2)      //Tengo que revisar la secuencia de predecesores
                {
                    int nd = Edges[i].v();
                    int no = Edges[i].ys[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adjb[nd].begin(); m != adjb[nd].end(); ++m)
                    {
                        if(m->node == no)
                        {
                            for (unsigned int j=0; j<Edges[m->edge].ys.size(); j++)
                            {
                                if(CompareEdgeParts(Edges[i].ys[k], Edges[m->edge].ys[j]))
                                {
                                    Edges[i].ys[k].id_predec = m->edge;
                                    Edges[i].ys[k].id_ep = j;
                                }
                            }
                                   
                        }
                    }
                       
                }
                else if(Edges[i].ys[k].id_sucesor == -2)    //Tengo que revisar la secuencia de sucesores
                {
                    int no = Edges[i].w();
                    int nd = Edges[i].ys[k].node_id;
                    list<pairCC>::iterator m;
                    for (m = adj[no].begin(); m != adj[no].end(); ++m)
                    {
                        if(m->node == nd)
                        {
                            for (unsigned int j=0; j<Edges[m->edge].ys.size(); j++)
                            {
                                if(CompareEdgeParts(Edges[i].ys[k], Edges[m->edge].ys[j]))
                                {
                                    Edges[i].ys[k].id_sucesor = m->edge;
                                    Edges[i].ys[k].id_ep = j;
                                }
                            }
                                   
                        }
                    }
                }
                   
            }
        }           // end tratamiento de ys *************************+
        
    }   // end for sobre arcos
    
}   // finaliza actualiza arcos compuestos


int Graph::get_Node_id(string NF, vector<Node>& Nodes)
{
    for(unsigned int k = 0; k < Nodes.size(); k++)
    {
       if(NF.compare(Nodes[k].get_cod()) == 0)
           return(k);
    }
    return(-1);     //node ID no fue encontrado...acá hay un error
}

int Graph::checkEdge(string NO, string ND, vector<Edge>& Edges, vector<Node>& Nodes)
{
    int no = get_Node_id(NO,Nodes);
    if(no == -1)        // nodo no está en la lista de nodos usados
        return(-1);
    
    list<pairCC>::iterator i;
    for (i = adj[no].begin(); i != adj[no].end(); ++i)
    {
        if(Nodes[i->node].get_cod() == ND)
            return(i->edge);
    }
    return(-1);
}

// The main function that returns true if graph is strongly connected
bool Graph::isSC()
{
    // St1p 1: Mark all the vertices as not visited (For first DFS)
    vector<bool> visited(V);
    for (int i = 0; i < V; i++)
        visited[i] = false;
    
    // Step 2: Do DFS traversal starting from first vertex.
    DFSUtil(0, visited);
    
    cout << " fin " << endl;
    
    // If DFS traversal doesn’t visit all vertices, then return false.
    for (int i = 0; i < V; i++)
        if (visited[i] == false)
            return false;
    
    // Step 3: Create a reversed graph
    Graph gr = getTranspose();
    
    // Step 4: Mark all the vertices as not visited (For second DFS)
    for (int i = 0; i < V; i++)
        visited[i] = false;
    
    // Step 5: Do DFS for reversed graph starting from first vertex.
    // Staring Vertex must be same starting point of first DFS
    gr.DFSUtil(0, visited);
    
    // If all vertices are not visited in second DFS, then
    // return false
    for (int i = 0; i < V; i++)
        if (visited[i] == false)
            return false;
    
    return true;
}

void Graph::InOut(int node_id, string type, vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod, int Indicador, double* outgoing, double* Incoming)
{
    double InF = 0;
    double OutF = 0;
    
    list<pairCC>::iterator i;
    for (i = adj[node_id].begin(); i != adj[node_id].end(); ++i)
    {
        if(type == "x")
            OutF += Edges[i->edge].sumCajasX_camionesTodo(Prod,"-1", Indicador);
        
        else if(type == "p")
            OutF += Edges[i->edge].sumUsoX_camiones(Prod,"-1", Indicador);
        
        else if(type == "z")
            OutF += Edges[i->edge].sumPallets_camiones(Prod, Indicador);
        
        else if(type == "y")        // REVISAR !!!
        {
            if(Indicador == 1)
                OutF += Edges[i->edge].fleet_size();
            else if(Indicador == 2)
                OutF += Edges[i->edge].CamionesD.size();
            else if(Indicador == 3)
            {
                if(Edges[i->edge].Camiones2.size()>0)
                {
                    for(unsigned int k=0; k<Edges[i->edge].Camiones2.size(); k++)
                        OutF += Edges[i->edge].Camiones2[k].size();
                }
                if(Edges[i->edge].CamionesS.size()>0)
                {
                    for(unsigned int k=0; k<Edges[i->edge].CamionesS.size(); k++)
                        OutF += Edges[i->edge].CamionesS[k].size();
                }
            }
        }       //en type y
    }       // end for
    
    list<pairCC>::iterator j;
    for (j = adjb[node_id].begin(); j != adjb[node_id].end(); ++j)
    {
        if(type == "x")
            InF += Edges[j->edge].sumCajasX_camionesTodo(Prod,"-1", Indicador);
        
        else if(type == "p")
            InF += Edges[j->edge].sumUsoX_camiones(Prod,"-1", Indicador);
        
        else if(type == "z")
            InF += Edges[j->edge].sumPallets_camiones(Prod, Indicador);
        
        else if(type == "y")
        {
            if(Indicador == 1)
                InF += Edges[j->edge].fleet_size();
            else if(Indicador == 2)
                InF += Edges[j->edge].CamionesD.size();
            else if(Indicador == 3)
            {
                if(Edges[j->edge].Camiones2.size()>0)
                {
                    for(unsigned int k=0; k<Edges[j->edge].Camiones2.size(); k++)
                        InF += Edges[j->edge].Camiones2[k].size();
                }
                if(Edges[j->edge].CamionesS.size()>0)
                {
                    for(unsigned int k=0; k<Edges[j->edge].CamionesS.size(); k++)
                        InF += Edges[j->edge].CamionesS[k].size();
                }
            }
        }
    }       // end for
    
    *outgoing = OutF;
    *Incoming = InF;
    
}   // end INOut

// Indicador vale 1 si proceso Camiones2, CamionesS y CamionesD, vale 2 si proceso sólo CamionesD y vale 3 si proceso solo Camiones2 y CamionesS
void Graph::InOutXFiltrado(int node_id, string CODEProd, vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod, int Indicador, double* outgoing, double* Incoming, bool super)
{
    double InF = 0;
    double OutF = 0;
    
    list<pairCC>::iterator i;
    for (i = adj[node_id].begin(); i != adj[node_id].end(); ++i)
        OutF += Edges[i->edge].sumCajasX_camiones(Prod, CODEProd, Indicador, super);
    
    list<pairCC>::iterator j;
    for (j = adjb[node_id].begin(); j != adjb[node_id].end(); ++j)
        InF += Edges[j->edge].sumCajasX_camiones(Prod, CODEProd, Indicador, super);
    
    *outgoing = OutF;
    *Incoming = InF;
    
}   // end INOut

// Indicador vale 1 si proceso Camiones2, CamionesS y CamionesD, vale 2 si proceso sólo CamionesD y vale 3 si proceso solo Camiones2 y CamionesS
void Graph::InOutXTotalKilos(int node_id, vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod, int Indicador, double* outgoing, double* Incoming)
{
    double InF = 0;
    double OutF = 0;
    
    list<pairCC>::iterator i;
    for (i = adj[node_id].begin(); i != adj[node_id].end(); ++i)
        OutF += Edges[i->edge].sumUsoX_camiones(Prod, "-1", Indicador);
    
    list<pairCC>::iterator j;
    for (j = adjb[node_id].begin(); j != adjb[node_id].end(); ++j)
        InF += Edges[j->edge].sumUsoX_camiones(Prod, "-1", Indicador);
    
    *outgoing = OutF;
    *Incoming = InF;
    
}   // end InOutXTotalKilos

// SE PRENDE SIEMPRE CONSIDERANDO TODOS LOS CAMIONES QUE LLEGAN A ESTE NODO SUCURSAL Y QUE NO HAN SIDO ASIGNADOS. En caso de viajes P-S-S, esta fn asigna última sucursal solamente
void Graph::FillCamionesSucursal(int node_id, vector<Edge>& Edges, vector<Node>& Nodes, vector<int>& Marcados)
{
    
    if(Nodes[node_id].get_type() == 2)  //fn sólo revisa sucursales
    {
        double theta = 24 - DeltaTime;
        list<pairCC>::iterator j;
        for (j = adjb[node_id].begin(); j != adjb[node_id].end(); ++j)
        {
            for(unsigned int k=0; k< Edges[j->edge].CamionesD.size(); k++)
            {
                vector<int> IDC;
                bool Feeder = Find_camion_feeder_interplanta(IDC, Edges[j->edge].CamionesD[k], Edges, Nodes);
                int NDias = ceil(Edges[j->edge].CamionesD[k].TTotal/24);
                
                int ND0 = NDias;
                
                for(unsigned int i=0; i<Marcados.size(); i++)
                {
                    if(Marcados[i] == Edges[j->edge].CamionesD[k].get_idc())
                        NDias--;
                }
                
                if((Edges[j->edge].CamionesD[k].TTotal < theta) || (NDias == 0))     //todo se programa el mismo día cero
                {
                    Nodes[node_id].Schedule0.push_back(trioProgramacion(Edges[j->edge].CamionesD[k].get_idc(),Edges[j->edge].CamionesD[k].TTotal, Feeder,Nodes[Edges[j->edge].v()].get_cod()));
                }
                else if(NDias == 1)             //un día de atraso
                {
                    Nodes[node_id].Schedule1.push_back(trioProgramacion(Edges[j->edge].CamionesD[k].get_idc(),Edges[j->edge].CamionesD[k].TTotal, Feeder, Nodes[Edges[j->edge].v()].get_cod()));
                }
                else if(NDias == 2)
                {
                    Nodes[node_id].Schedule2.push_back(trioProgramacion(Edges[j->edge].CamionesD[k].get_idc(),Edges[j->edge].CamionesD[k].TTotal,Feeder, Nodes[Edges[j->edge].v()].get_cod()));
                }
                else if(NDias >= 3)
                {
                    Nodes[node_id].Schedule3.push_back(trioProgramacion(Edges[j->edge].CamionesD[k].get_idc(),Edges[j->edge].CamionesD[k].TTotal,Feeder, Nodes[Edges[j->edge].v()].get_cod()));
                }
            }       //revisa Camiones directos
            
            for(unsigned int k=0; k< Edges[j->edge].Camiones2.size(); k++)
            {
                for(unsigned int m=0; m< Edges[j->edge].Camiones2[k].size(); m++)
                {
                    vector<int> IDC;
                    bool Feeder = Find_camion_feeder_interplanta(IDC, Edges[j->edge].Camiones2[k][m], Edges, Nodes);
                    int NDias = ceil(Edges[j->edge].Camiones2[k][m].TTotal/24);
                    
                    for(unsigned int i=0; i<Marcados.size(); i++)
                    {
                        if(Marcados[i] == Edges[j->edge].Camiones2[k][m].get_idc())
                            NDias--;
                    }
                  
                    if((Edges[j->edge].Camiones2[k][m].TTotal < theta) || (NDias == 0))    //todo se programa el mismo día cero
                        Nodes[node_id].Schedule0.push_back(trioProgramacion(Edges[j->edge].Camiones2[k][m].get_idc(), Edges[j->edge].Camiones2[k][m].TTotal,Feeder,Nodes[Edges[j->edge].v()].get_cod()));
                    else if(NDias == 1)             //un día de atraso
                        Nodes[node_id].Schedule1.push_back(trioProgramacion(Edges[j->edge].Camiones2[k][m].get_idc(), Edges[j->edge].Camiones2[k][m].TTotal,Feeder, Nodes[Edges[j->edge].v()].get_cod()));
                    else if(NDias == 2)             //un día de atraso
                        Nodes[node_id].Schedule2.push_back(trioProgramacion(Edges[j->edge].Camiones2[k][m].get_idc(), Edges[j->edge].Camiones2[k][m].TTotal,Feeder, Nodes[Edges[j->edge].v()].get_cod()));
                    else if(NDias >= 3)             //un día de atraso
                        Nodes[node_id].Schedule3.push_back(trioProgramacion(Edges[j->edge].Camiones2[k][m].get_idc(), Edges[j->edge].Camiones2[k][m].TTotal,Feeder, Nodes[Edges[j->edge].v()].get_cod()));
                }
            }       //revisa Camiones2
            
            if(Nodes[Edges[j->edge].v()].get_type() == 2)   //sólo reviso arcos S-S
            {
                for(unsigned int k=0; k< Edges[j->edge].CamionesS.size(); k++)
                {
                    for(unsigned int m=0; m< Edges[j->edge].CamionesS[k].size(); m++)
                    {
                        vector<int> IDC;
                        bool Feeder = Find_camion_feeder_interplanta(IDC, Edges[j->edge].CamionesS[k][m], Edges, Nodes);
                        int NDias = ceil(Edges[j->edge].CamionesS[k][m].TTotal/24);
                        
                        for(unsigned int i=0; i<Marcados.size(); i++)
                        {
                            if(Marcados[i] == Edges[j->edge].CamionesS[k][m].get_idc())
                                NDias--;
                        }
                     
                        if((Edges[j->edge].CamionesS[k][m].TTotal < theta)||(NDias == 0))    //todo se programa el mismo día cero
                            Nodes[node_id].Schedule0.push_back(trioProgramacion(Edges[j->edge].CamionesS[k][m].get_idc(), Edges[j->edge].CamionesS[k][m].TTotal,Feeder, Nodes[Edges[j->edge].v()].get_cod()));
                        else if(NDias == 1)             //un día de atraso
                            Nodes[node_id].Schedule1.push_back(trioProgramacion(Edges[j->edge].CamionesS[k][m].get_idc(), Edges[j->edge].CamionesS[k][m].TTotal,Feeder, Nodes[Edges[j->edge].v()].get_cod()));
                        else if(NDias == 2)             //dos días de atraso
                            Nodes[node_id].Schedule2.push_back(trioProgramacion(Edges[j->edge].CamionesS[k][m].get_idc(), Edges[j->edge].CamionesS[k][m].TTotal,Feeder, Nodes[Edges[j->edge].v()].get_cod()));
                        else if(NDias >= 3)             //tres días de atraso
                            Nodes[node_id].Schedule3.push_back(trioProgramacion(Edges[j->edge].CamionesS[k][m].get_idc(), Edges[j->edge].CamionesS[k][m].TTotal,Feeder, Nodes[Edges[j->edge].v()].get_cod()));
                    }
                }       //revisa CamionesS
            }
            
        }       // end for
        
        // LLENA LOS CAMIONES CON LOS SCHEDULES DEFINITIVOS, PRIMERO ORDENA LOS SCHEDULES SEGÚN TTOTAL DE CAMIONES
        if(Nodes[node_id].Schedule0.size()>0)
            Nodes[node_id].Schedule0 = sortTrioP(Nodes[node_id].Schedule0);
        if(Nodes[node_id].Schedule1.size()>0)
            Nodes[node_id].Schedule1 = sortTrioP(Nodes[node_id].Schedule1);
        if(Nodes[node_id].Schedule2.size()>0)
            Nodes[node_id].Schedule2 = sortTrioP(Nodes[node_id].Schedule2);
        if(Nodes[node_id].Schedule3.size()>0)
            Nodes[node_id].Schedule3 = sortTrioP(Nodes[node_id].Schedule3);
        
        //en cada timing, tengo que programar los camiones repartidos en la TW, de ancho W
        int NCam0 = Nodes[node_id].Schedule0.size();
        if(NCam0 > 1)
        {
            double w = Nodes[node_id].getWidthTW()/(NCam0 - 1);
            for(unsigned int k=0; k< Nodes[node_id].Schedule0.size(); k++)
            {
                double DTime = k*w;
                Nodes[node_id].Schedule0[k].programacion = Nodes[node_id].getProgramacion(DTime);
            }
            //ordeno de acuerdo a las programaciones
            sort(Nodes[node_id].Schedule0.begin(),Nodes[node_id].Schedule0.end(),&CompareTrioP);
            
            
        }
        else if(NCam0 == 1)
        {
            double DTime = Nodes[node_id].getWidthTW()/2;   //un camión, lo pongo en la mitad de la ventana
            Nodes[node_id].Schedule0[0].programacion = Nodes[node_id].getProgramacion(DTime);
        }
        
        int NCam1 = Nodes[node_id].Schedule1.size();
        if(NCam1 > 1)
        {
            double w = Nodes[node_id].getWidthTW()/(NCam1 - 1);
            for(unsigned int k=0; k< Nodes[node_id].Schedule1.size(); k++)
            {
                double DTime = k*w;
                Nodes[node_id].Schedule1[k].programacion = Nodes[node_id].getProgramacion(DTime) + 24*3600;
            }
            //ordeno de acuerdo a las programaciones
            sort(Nodes[node_id].Schedule1.begin(),Nodes[node_id].Schedule1.end(),&CompareTrioP);
        }
        else if(NCam1 == 1)
        {
            double DTime = Nodes[node_id].getWidthTW()/2;   //un camión, lo pongo en la mitad de la ventana
            Nodes[node_id].Schedule1[0].programacion = Nodes[node_id].getProgramacion(DTime) + 24*3600;
        }
            
        int NCam2 = Nodes[node_id].Schedule2.size();
        if(NCam2 > 1)
        {
            double w = Nodes[node_id].getWidthTW()/(NCam2 - 1);
            for(unsigned int k=0; k< Nodes[node_id].Schedule2.size(); k++)
            {
                double DTime = k*w;
                Nodes[node_id].Schedule2[k].programacion = Nodes[node_id].getProgramacion(DTime) + 2*24*3600;
            }
            //ordeno de acuerdo a las programaciones
            sort(Nodes[node_id].Schedule2.begin(),Nodes[node_id].Schedule2.end(),&CompareTrioP);
        }
        else if(NCam2 == 1)
        {
            double DTime = Nodes[node_id].getWidthTW()/2;   //un camión, lo pongo en la mitad de la ventana
            Nodes[node_id].Schedule2[0].programacion = Nodes[node_id].getProgramacion(DTime) + 2*24*3600;
        }
        
        int NCam3 = Nodes[node_id].Schedule3.size();
        if(NCam3 > 1)
        {
            double w = Nodes[node_id].getWidthTW()/(NCam3 - 1);
            for(unsigned int k=0; k< Nodes[node_id].Schedule3.size(); k++)
            {
                double DTime = k*w;
                Nodes[node_id].Schedule3[k].programacion = Nodes[node_id].getProgramacion(DTime) + 3*24*3600;
            }
            //ordeno de acuerdo a las programaciones
            sort(Nodes[node_id].Schedule3.begin(),Nodes[node_id].Schedule3.end(),&CompareTrioP);
        }
        else if(NCam3 == 1)
        {
            double DTime = Nodes[node_id].getWidthTW()/2;   //un camión, lo pongo en la mitad de la ventana
            Nodes[node_id].Schedule3[0].programacion = Nodes[node_id].getProgramacion(DTime) + 3*24*3600;
        }

    }   // en if chequeando que nodo es sucursal

}           // en fn FillCamionesSucursal

void Graph::AjustaItinerarios(vector<Edge>& Edges, vector<Node>& Nodes)
{
    for(unsigned int k=0; k<Nodes.size(); k++)
    {
        if(Nodes[k].get_type() == 2)
        {
            for(unsigned int j=0; j<Nodes[k].Schedule0.size(); j++)
            {
                time_t RedonT = Nodes[k].CorrigeTiempoAsignacion(Nodes[k].Schedule0[j].programacion);
                Nodes[k].Schedule0[j].programacion = RedonT;
            }
            for(unsigned int j=0; j<Nodes[k].Schedule1.size(); j++)
            {
                time_t RedonT = Nodes[k].CorrigeTiempoAsignacion(Nodes[k].Schedule1[j].programacion);
                Nodes[k].Schedule1[j].programacion = RedonT;
            }
            for(unsigned int j=0; j<Nodes[k].Schedule2.size(); j++)
            {
                time_t RedonT = Nodes[k].CorrigeTiempoAsignacion(Nodes[k].Schedule2[j].programacion);
                Nodes[k].Schedule2[j].programacion = RedonT;
            }
            for(unsigned int j=0; j<Nodes[k].Schedule3.size(); j++)
            {
                time_t RedonT = Nodes[k].CorrigeTiempoAsignacion(Nodes[k].Schedule3[j].programacion);
                Nodes[k].Schedule3[j].programacion = RedonT;
            }
        }       // end check nodos de tipo 2
        
    }   // end for recorriendo nodos
}

//dada una programación en Nodos destino final, acá se programa las salidas de planta de tales camiones
void Graph::FillCamionesPlanta(vector<Edge>& Edges, vector<Node>& Nodes)
{
    for(unsigned int i=0; i<Nodes.size();i++)
    {
        if(Nodes[i].get_type() == 2)    //nodo sucursal
        {
            for(unsigned int k=0; k<Nodes[i].Schedule0.size();k++)      //SCHEDULE0 ++++++++++++++++++++++++++
            {
                vector<camion_identificador> ff = Find_camion(Nodes[i].Schedule0[k].camion_id, Edges);
                
                if(ff.size() == 1)
                {
                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule0[k].ttotal, Nodes[i].Schedule0[k].TieneCamionFeeder, Nodes[i].get_cod()));
                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Nodes[i].Schedule0[k].programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                    
                }
                else if(ff.size() == 2)
                {
                    //codición extra en caso de CamionesS
                    if((Edges[ff[0].edge_id].v() != i)&&(Edges[ff[1].edge_id].v() != i))
                    {
                        if(Edges[ff[0].edge_id].w() == i)   // arco en ff[0] es el último (P-S) o (S-S)
                        {
                            Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule0[k].ttotal, Nodes[i].Schedule0[k].TieneCamionFeeder, Nodes[i].get_cod()));
                            Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Nodes[i].Schedule0[k].programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                            
                            Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule0[k].ttotal, Nodes[i].Schedule0[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                            Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                        }
                        else
                        {
                            Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule0[k].ttotal, Nodes[i].Schedule0[k].TieneCamionFeeder, Nodes[i].get_cod()));
                            Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Nodes[i].Schedule0[k].programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                            
                            Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule0[k].ttotal, Nodes[i].Schedule0[k].TieneCamionFeeder,Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                            Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                        }
                        
                    }   // end if descartando caso arcps P-S
                    
                }       //caso dos etapas
                
            }       //fin for schedule 0
            
            for(unsigned int k=0; k<Nodes[i].Schedule1.size();k++)      //SCHEDULE1++++++++++++++++++++++++
            {
                vector<camion_identificador> ff = Find_camion(Nodes[i].Schedule1[k].camion_id, Edges);
                
                if(ff.size() == 1)
                {
                    time_t Programacion = Nodes[i].Schedule1[k].programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                    bool dentroTW;
                    int dia = Nodes[Edges[ff[0].edge_id].v()].DiaProgramacion(Programacion, &dentroTW);
                    if(dia == 0)
                    {
                        Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule1[k].ttotal, Nodes[i].Schedule1[k].TieneCamionFeeder, Nodes[i].get_cod()));
                        Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Programacion;
                    }
                    else if(dia == 1)
                    {
                        Nodes[Edges[ff[0].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule1[k].ttotal, Nodes[i].Schedule1[k].TieneCamionFeeder, Nodes[i].get_cod()));
                        Nodes[Edges[ff[0].edge_id].v()].Schedule1.back().programacion = Programacion;
                    }
                    
                }
                else if(ff.size() == 2)
                {
                    //codición extra en caso de CamionesS
                    if((Edges[ff[0].edge_id].v() != i)&&(Edges[ff[1].edge_id].v() != i))
                    {
                        if(Edges[ff[0].edge_id].w() == i)   // arco en ff[0] es el último (P-S) o (S-S)
                        {
                            time_t Programacion = Nodes[i].Schedule1[k].programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                            bool dentroTW;
                            int dia = Nodes[Edges[ff[0].edge_id].v()].DiaProgramacion(Programacion, &dentroTW);
                            
                            if(dia == 0)
                            {
                                Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule1[k].ttotal, Nodes[i].Schedule1[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Programacion;
                            
                                Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule1[k].ttotal, Nodes[i].Schedule1[k].TieneCamionFeeder,Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                            }
                            else if(dia == 1)
                            {
                                Nodes[Edges[ff[0].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule1[k].ttotal, Nodes[i].Schedule1[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[0].edge_id].v()].Schedule1.back().programacion = Programacion;
                                
                                time_t Programacion2 = Programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                                bool dentroTW;
                                int dia2 = Nodes[Edges[ff[1].edge_id].v()].DiaProgramacion(Programacion2, &dentroTW);
                                
                                if(dia2 == 0)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule1[k].ttotal, Nodes[i].Schedule1[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Programacion2;
                                }
                                else if(dia2 == 1)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule1[k].ttotal, Nodes[i].Schedule1[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule1.back().programacion = Programacion2;
                                }
                            
                            }
                            
                        }       // end if
                        else
                        {
                            time_t Programacion = Nodes[i].Schedule1[k].programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                            bool dentroTW;
                            int dia = Nodes[Edges[ff[1].edge_id].v()].DiaProgramacion(Programacion, &dentroTW);
                            
                            if(dia == 0)
                            {
                                Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule1[k].ttotal, Nodes[i].Schedule1[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Programacion;
                            
                                Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule1[k].ttotal, Nodes[i].Schedule1[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                            }
                            else if(dia == 1)
                            {
                                Nodes[Edges[ff[1].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule1[k].ttotal, Nodes[i].Schedule1[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[1].edge_id].v()].Schedule1.back().programacion = Programacion;
                                
                                time_t Programacion2 = Programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                                bool dentroTW;
                                int dia2 = Nodes[Edges[ff[0].edge_id].v()].DiaProgramacion(Programacion2, &dentroTW);
                                
                                if(dia2 == 0)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule1[k].ttotal, Nodes[i].Schedule1[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Programacion2;
                                }
                                else if(dia2 == 1)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule1[k].ttotal, Nodes[i].Schedule1[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule1.back().programacion = Programacion2;
                                }
                            
                            }
                            
                        }       // end if
                        
                    }   // end if descartando caso arcps P-S
                    
                }       //caso dos etapas
                
            }       //fin for schedule 1
            
            for(unsigned int k=0; k<Nodes[i].Schedule2.size();k++)      //SCHEDULE2++++++++++++++++++++++++
            {
                vector<camion_identificador> ff = Find_camion(Nodes[i].Schedule2[k].camion_id, Edges);
                
                if(ff.size() == 1)
                {
                    time_t Programacion = Nodes[i].Schedule2[k].programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                    bool dentroTW;
                    int dia = Nodes[Edges[ff[0].edge_id].v()].DiaProgramacion(Programacion, &dentroTW);
                    if(dia == 0)
                    {
                        Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[i].get_cod()));
                        Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Programacion;
                    }
                    else if(dia == 1)
                    {
                        Nodes[Edges[ff[0].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[i].get_cod()));
                        Nodes[Edges[ff[0].edge_id].v()].Schedule1.back().programacion = Programacion;
                    }
                    else if(dia == 2)
                    {
                        Nodes[Edges[ff[0].edge_id].v()].Schedule2.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[i].get_cod()));
                        Nodes[Edges[ff[0].edge_id].v()].Schedule2.back().programacion = Programacion;
                    }
                    
                }
                else if(ff.size() == 2)
                {
                    //codición extra en caso de CamionesS
                    if((Edges[ff[0].edge_id].v() != i)&&(Edges[ff[1].edge_id].v() != i))
                    {
                        if(Edges[ff[0].edge_id].w() == i)   // arco en ff[0] es el último (P-S) o (S-S)
                        {
                            time_t Programacion = Nodes[i].Schedule2[k].programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                            bool dentroTW;
                            int dia = Nodes[Edges[ff[0].edge_id].v()].DiaProgramacion(Programacion, &dentroTW);
                            
                            if(dia == 0)
                            {
                                Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Programacion;
                            
                                Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder,Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                            }
                            else if(dia == 1)
                            {
                                Nodes[Edges[ff[0].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[0].edge_id].v()].Schedule1.back().programacion = Programacion;
                                
                                time_t Programacion2 = Programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                                bool dentroTW;
                                int dia2 = Nodes[Edges[ff[1].edge_id].v()].DiaProgramacion(Programacion2, &dentroTW);
                                
                                if(dia2 == 0)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Programacion2;
                                }
                                else if(dia2 == 1)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule1.back().programacion = Programacion2;
                                }
                            
                            }
                            
                            else if(dia == 2)
                            {
                                Nodes[Edges[ff[0].edge_id].v()].Schedule2.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[0].edge_id].v()].Schedule2.back().programacion = Programacion;
                                
                                time_t Programacion2 = Programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                                bool dentroTW;
                                int dia2 = Nodes[Edges[ff[1].edge_id].v()].DiaProgramacion(Programacion2, &dentroTW);
                                
                                if(dia2 == 0)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Programacion2;
                                }
                                else if(dia2 == 1)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule1.back().programacion = Programacion2;
                                }
                                else if(dia2 == 2)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule2.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule2.back().programacion = Programacion2;
                                }
                            
                            }
                            
                        }       // end if
                        else
                        {
                            time_t Programacion = Nodes[i].Schedule2[k].programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                            bool dentroTW;
                            int dia = Nodes[Edges[ff[1].edge_id].v()].DiaProgramacion(Programacion, &dentroTW);
                            
                            if(dia == 0)
                            {
                                Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Programacion;
                            
                                Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                            }
                            else if(dia == 1)
                            {
                                Nodes[Edges[ff[1].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[1].edge_id].v()].Schedule1.back().programacion = Programacion;
                                
                                time_t Programacion2 = Programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                                bool dentroTW;
                                int dia2 = Nodes[Edges[ff[0].edge_id].v()].DiaProgramacion(Programacion2, &dentroTW);
                                
                                if(dia2 == 0)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Programacion2;
                                }
                                else if(dia2 == 1)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule1.back().programacion = Programacion2;
                                }
                            
                            }
                            
                            else if(dia == 2)
                            {
                                Nodes[Edges[ff[1].edge_id].v()].Schedule2.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[1].edge_id].v()].Schedule2.back().programacion = Programacion;
                                
                                time_t Programacion2 = Programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                                bool dentroTW;
                                int dia2 = Nodes[Edges[ff[0].edge_id].v()].DiaProgramacion(Programacion2, &dentroTW);
                                
                                if(dia2 == 0)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Programacion2;
                                }
                                else if(dia2 == 1)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule1.back().programacion = Programacion2;
                                }
                                else if(dia2 == 2)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule2.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule2[k].ttotal, Nodes[i].Schedule2[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule2.back().programacion = Programacion2;
                                }
                            
                            }
                            
                        }       // end if
                        
                    }   // end if descartando caso arcps P-S
                    
                }       //caso dos etapas
                
            }       //fin for schedule 2
            
            for(unsigned int k=0; k<Nodes[i].Schedule3.size();k++)      //SCHEDULE3++++++++++++++++++++++++
            {
                vector<camion_identificador> ff = Find_camion(Nodes[i].Schedule3[k].camion_id, Edges);
                
                if(ff.size() == 1)
                {
                    time_t Programacion = Nodes[i].Schedule3[k].programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                    bool dentroTW;
                    int dia = Nodes[Edges[ff[0].edge_id].v()].DiaProgramacion(Programacion, &dentroTW);
                    if(dia == 0)
                    {
                        Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[i].get_cod()));
                        Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Programacion;
                    }
                    else if(dia == 1)
                    {
                        Nodes[Edges[ff[0].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[i].get_cod()));
                        Nodes[Edges[ff[0].edge_id].v()].Schedule1.back().programacion = Programacion;
                    }
                    else if(dia == 2)
                    {
                        Nodes[Edges[ff[0].edge_id].v()].Schedule2.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[i].get_cod()));
                        Nodes[Edges[ff[0].edge_id].v()].Schedule2.back().programacion = Programacion;
                    }
                    else if(dia == 3)
                    {
                        Nodes[Edges[ff[0].edge_id].v()].Schedule3.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[i].get_cod()));
                        Nodes[Edges[ff[0].edge_id].v()].Schedule3.back().programacion = Programacion;
                    }
                    
                }
                else if(ff.size() == 2)
                {
                    //codición extra en caso de CamionesS
                    if((Edges[ff[0].edge_id].v() != i)&&(Edges[ff[1].edge_id].v() != i))
                    {
                        if(Edges[ff[0].edge_id].w() == i)   // arco en ff[0] es el último (P-S) o (S-S)
                        {
                            time_t Programacion = Nodes[i].Schedule3[k].programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                            bool dentroTW;
                            int dia = Nodes[Edges[ff[0].edge_id].v()].DiaProgramacion(Programacion, &dentroTW);
                            
                            if(dia == 0)
                            {
                                Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Programacion;
                            
                                Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder,Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                            }
                            else if(dia == 1)
                            {
                                Nodes[Edges[ff[0].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[0].edge_id].v()].Schedule1.back().programacion = Programacion;
                                
                                time_t Programacion2 = Programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                                bool dentroTW;
                                int dia2 = Nodes[Edges[ff[1].edge_id].v()].DiaProgramacion(Programacion2, &dentroTW);
                                
                                if(dia2 == 0)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Programacion2;
                                }
                                else if(dia2 == 1)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule1.back().programacion = Programacion2;
                                }
                            
                            }
                            
                            else if(dia == 2)
                            {
                                Nodes[Edges[ff[0].edge_id].v()].Schedule2.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[0].edge_id].v()].Schedule2.back().programacion = Programacion;
                                
                                time_t Programacion2 = Programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                                bool dentroTW;
                                int dia2 = Nodes[Edges[ff[1].edge_id].v()].DiaProgramacion(Programacion2, &dentroTW);
                                
                                if(dia2 == 0)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Programacion2;
                                }
                                else if(dia2 == 1)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder,Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule1.back().programacion = Programacion2;
                                }
                                else if(dia2 == 2)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule2.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule2.back().programacion = Programacion2;
                                }
                            
                            }
                            
                            else if(dia == 3)
                            {
                                Nodes[Edges[ff[0].edge_id].v()].Schedule3.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[0].edge_id].v()].Schedule3.back().programacion = Programacion;
                                
                                time_t Programacion2 = Programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                                bool dentroTW;
                                int dia2 = Nodes[Edges[ff[1].edge_id].v()].DiaProgramacion(Programacion2, &dentroTW);
                                
                                if(dia2 == 0)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Programacion2;
                                }
                                else if(dia2 == 1)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule1.back().programacion = Programacion2;
                                }
                                else if(dia2 == 2)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule2.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule2.back().programacion = Programacion2;
                                }
                                else if(dia2 == 3)
                                {
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule3.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[0].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[1].edge_id].v()].Schedule3.back().programacion = Programacion2;
                                }
                                
                            }
                            
                        }       // end if
                        
                        else
                        {
                            time_t Programacion = Nodes[i].Schedule3[k].programacion - (Edges[ff[1].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                            bool dentroTW;
                            int dia = Nodes[Edges[ff[1].edge_id].v()].DiaProgramacion(Programacion, &dentroTW);
                            
                            if(dia == 0)
                            {
                                Nodes[Edges[ff[1].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[1].edge_id].v()].Schedule0.back().programacion = Programacion;
                            
                                Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[1].edge_id].v()].getTcarga())*3600;
                            }
                            else if(dia == 1)
                            {
                                Nodes[Edges[ff[1].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[1].edge_id].v()].Schedule1.back().programacion = Programacion;
                                
                                time_t Programacion2 = Programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                                bool dentroTW;
                                int dia2 = Nodes[Edges[ff[0].edge_id].v()].DiaProgramacion(Programacion2, &dentroTW);
                                
                                if(dia2 == 0)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Programacion2;
                                }
                                else if(dia2 == 1)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule1.back().programacion = Programacion2;
                                }
                            }
                            
                            else if(dia == 2)
                            {
                                Nodes[Edges[ff[1].edge_id].v()].Schedule2.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[1].edge_id].v()].Schedule2.back().programacion = Programacion;
                                
                                time_t Programacion2 = Programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                                bool dentroTW;
                                int dia2 = Nodes[Edges[ff[0].edge_id].v()].DiaProgramacion(Programacion2, &dentroTW);
                                
                                if(dia2 == 0)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Programacion2;
                                }
                                else if(dia2 == 1)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule1.back().programacion = Programacion2;
                                }
                                else if(dia2 == 2)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule2.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule2.back().programacion = Programacion2;
                                }
                            }
                            
                            else if(dia == 3)
                            {
                                Nodes[Edges[ff[1].edge_id].v()].Schedule3.push_back(trioProgramacion(ff[1].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[i].get_cod()));
                                Nodes[Edges[ff[1].edge_id].v()].Schedule3.back().programacion = Programacion;
                                
                                time_t Programacion2 = Programacion - (Edges[ff[0].edge_id].getTViaje() + Nodes[Edges[ff[0].edge_id].v()].getTcarga())*3600;
                                bool dentroTW;
                                int dia2 = Nodes[Edges[ff[0].edge_id].v()].DiaProgramacion(Programacion2, &dentroTW);
                                
                                if(dia2 == 0)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule0.back().programacion = Programacion2;
                                }
                                else if(dia2 == 1)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule1.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule1.back().programacion = Programacion2;
                                }
                                else if(dia2 == 2)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule2.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule2.back().programacion = Programacion2;
                                }
                                else if(dia2 == 3)
                                {
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule3.push_back(trioProgramacion(ff[0].camion_id, Nodes[i].Schedule3[k].ttotal, Nodes[i].Schedule3[k].TieneCamionFeeder, Nodes[Edges[ff[1].edge_id].v()].get_cod()));
                                    Nodes[Edges[ff[0].edge_id].v()].Schedule3.back().programacion = Programacion2;
                                }

                            }
                            
                        }       // end if
                        
                    }   // end if descartando caso arcps P-S
                    
                }       //caso dos etapas
                
            }       //fin for schedule 3
            
            
        }       // END IF NODES TYPE 2
        
            //REPETIR PARA TODOS LOS SCHEDULES
    }       //analizando a partir de sucursales ya programadas
}


struct restrInterplanta
{
    int Cam_id;
    time_t Constraint;
    int nodo_programacion;
    restrInterplanta(int cid, time_t Pr, int np): Cam_id(cid),Constraint(Pr), nodo_programacion(np) {}
};

int Graph::FindEdgeFeeder(int node_id, int camion_id, int* pos, vector<Edge>& Edges)
{
    list<pairCC>::iterator i;
    for (i = adjb[node_id].begin(); i != adjb[node_id].end(); ++i)
    {
        for(unsigned int j=0; j< Edges[i->edge].CamionesD.size(); j++)
        {
            if(Edges[i->edge].CamionesD[j].get_idc() == camion_id)
            {
                *pos = j;
                return(i->edge);
            }
        }
    }
    return(-1);
}

Camion Graph::FindCamionSaliente(int node_id, int camion_id, vector<Edge>& Edges)
{
    list<pairCC>::iterator i;
    for (i = adj[node_id].begin(); i != adj[node_id].end(); ++i)
    {
        for(unsigned int j=0; j< Edges[i->edge].CamionesD.size(); j++)
        {
            if(camion_id == Edges[i->edge].CamionesD[j].get_idc())
                return(Edges[i->edge].CamionesD[j]);
        }
        for(unsigned int j=0; j< Edges[i->edge].Camiones2.size(); j++)
        {
            for(unsigned int k=0; k< Edges[i->edge].Camiones2[j].size(); k++)
            {
                if(camion_id == Edges[i->edge].Camiones2[j][k].get_idc())
                    return(Edges[i->edge].Camiones2[j][k]);
            }
            
        }
        for(unsigned int j=0; j< Edges[i->edge].CamionesS.size(); j++)
        {
            for(unsigned int k=0; k< Edges[i->edge].CamionesS[j].size(); k++)
            {
                if(camion_id == Edges[i->edge].CamionesS[j][k].get_idc())
                    return(Edges[i->edge].CamionesS[j][k]);
            }
            
        }
    }   // end for
    Camion Dummy(-1000);
    return(Dummy);
}       // end función

// finalmente programo los camiones feeder
void Graph::FillCamionesFeeder(vector<Edge>& Edges, vector<Node>& Nodes)
{
    vector<restrInterplanta> Feeders;
    for(unsigned int k=0; k<Nodes.size(); k++)
    {
        if(Nodes[k].get_type() == 1)    //nodo planta, acá debe sincronizarse los feeders
        {
            for(unsigned int pp=0; pp<Nodes[k].Schedule0.size(); pp++)
            {
                vector<int> Cam_id;
                bool tieneFeeder = Find_camion_feeder_interplanta(Cam_id, FindCamionSaliente(k, Nodes[k].Schedule0[pp].camion_id, Edges), Edges, Nodes);
                
                if(tieneFeeder)
                {
                    bool cond = false;
                    for(unsigned int m=0; m < Cam_id.size(); m++)
                    {
                        for(unsigned int l=0; l< Feeders.size(); l++)
                        {
                            if(Cam_id[m] == Feeders[l].Cam_id)
                            {
                                cond = true;
                                if(Nodes[k].Schedule0[pp].programacion < Feeders[l].Constraint)
                                    Feeders[l].Constraint = Nodes[k].Schedule0[pp].programacion;
                            }
                        }       // end for
                        if(!cond)
                            Feeders.push_back(restrInterplanta(Cam_id[m],Nodes[k].Schedule0[pp].programacion,k));
                    }           // end for
                }
            }   // end for schedule0
            
        }   // end if recorriendo plantas
    }       // end for chequeando nodos
    
    // ahora procedemos a programar estos camiones interplanta
    for(unsigned int i=0; i< Feeders.size(); i++)
    {
        int posD;
        int edgeF = FindEdgeFeeder(Feeders[i].nodo_programacion, Feeders[i].Cam_id, &posD, Edges);
        
        if(edgeF != -1)
        {
            double Ttotal = Edges[edgeF].CamionesD[posD].TTotal;
            Nodes[Edges[edgeF].w()].Schedule0.push_back(trioProgramacion(Feeders[i].Cam_id, Ttotal, 0, Nodes[Edges[edgeF].v()].get_cod()));
            Nodes[Edges[edgeF].w()].Schedule0.back().programacion = Feeders[i].nodo_programacion - (Nodes[Edges[edgeF].w()].getTcarga() + Nodes[Edges[edgeF].w()].getTdescarga())*3600;
            
            Nodes[Edges[edgeF].v()].Schedule0.push_back(trioProgramacion(Feeders[i].Cam_id, Ttotal, 0, Nodes[Edges[edgeF].w()].get_cod()));
            Nodes[Edges[edgeF].v()].Schedule0.back().programacion = Nodes[Edges[edgeF].w()].Schedule0.back().programacion - (Edges[edgeF].getTViaje() + Nodes[Edges[edgeF].v()].getTcarga())*3600;
        }
    }
}           // end función fillCamionesFeeders

string Graph::PrintLabels1(vector<Edge>& Edges, vector<Node>& Nodes)
{
    stringstream s;
    s << "Graph N: " << Nodes.size() << endl;
    int kk = 0;
    int pp = 0;
    for(unsigned int v=0; v < V; v++)
    {
        list<pairCC>::iterator i;
        for (i = adj[v].begin(); i != adj[v].end(); ++i)
        {
            if(Edges[i->edge].ArcUsed())
            {
                s << "E:" << i->edge << "  TV: " << Edges[i->edge].getTViaje() << " NO: " << Nodes[Edges[i->edge].v()].get_cod() << " ND: " << Nodes[Edges[i->edge].w()].get_cod() << " xsize: " << Edges[i->edge].x.size() << " xssize: " << Edges[i->edge].xs.size() << " x2size: " << Edges[i->edge].x2.size() << " xrsize: " << Edges[i->edge].xr.size() << " ysize: " << Edges[i->edge].y.size() << " y2size: " << Edges[i->edge].y2.size() << " yssize: " << Edges[i->edge].ys.size() << " psize: " << Edges[i->edge].p.size() << " p2size: " << Edges[i->edge].p2.size() << " prsize: " << Edges[i->edge].pr.size() << " zsize: " << Edges[i->edge].z.size() << " z2size: " << Edges[i->edge].z2.size() << " zrsize: " << Edges[i->edge].zr.size() << " zssize: " << Edges[i->edge].zs.size() <<endl;
                pp++;
            }
            kk++;
        }
    }
    s << "Numero de arcos: " << kk << " usados: " << pp << endl;
    s << endl;
    s << "Red backwards" << endl;
    kk = 0;
    pp = 0;
    for(unsigned int w=0; w < V; w++)
    {
        list<pairCC>::iterator i;
        for (i = adjb[w].begin(); i != adjb[w].end(); ++i)
        {
            if(Edges[i->edge].ArcUsed())
            {
                s << "E:" << i->edge << "  NO: " << Nodes[Edges[i->edge].v()].get_cod() << " ND: " << Nodes[Edges[i->edge].w()].get_cod() << " xsize: " << Edges[i->edge].x.size() << " xssize: " << Edges[i->edge].xs.size() << " x2size: " << Edges[i->edge].x2.size() << " xrsize: " << Edges[i->edge].xr.size() << " ysize: " << Edges[i->edge].y.size() << " y2size: " << Edges[i->edge].y2.size() << " yssize: " << Edges[i->edge].ys.size() << " psize: " << Edges[i->edge].p.size() << " p2size: " << Edges[i->edge].p2.size() << " prsize: " << Edges[i->edge].pr.size() << " zsize: " << Edges[i->edge].z.size() << " z2size: " << Edges[i->edge].z2.size() << " zrsize: " << Edges[i->edge].zr.size() << " zssize: " << Edges[i->edge].zs.size() <<endl;
                pp++;
            }
            kk++;
        }
    }
    s << "Numero de arcos: " << kk << " usados: " << pp << endl;
    return s.str();
}

// imprime los labels usando la estructura Edges
string Graph::PrintLabels(vector<Edge>& Edges, vector<Node>& Nodes)
{
    stringstream s;
    s << "Graph N: " << Nodes.size() << " A: " << Edges.size() << endl;
    
    for(unsigned  int k= 0; k<Edges.size(); k++)
    {
        if(Edges[k].ArcUsed())
        {
            s << "E:" << k << "  NO: " << Nodes[Edges[k].v()].get_cod() << " ND: " << Nodes[Edges[k].w()].get_cod() << " xsize: " << Edges[k].x.size() << " x2size: " << Edges[k].x2.size() << " xrsize: " << Edges[k].xr.size() << " xssize: " << Edges[k].xs.size() << " ysize: " << Edges[k].y.size() << " y2size: " << Edges[k].y2.size() << " yssize: " << Edges[k].ys.size() << " psize: " << Edges[k].p.size() << " p2size: " << Edges[k].p2.size() << " prsize: " << Edges[k].pr.size() << " zsize: " << Edges[k].z.size() << " z2size: " << Edges[k].z2.size() << " zrsize: " << Edges[k].zr.size() << " zssize: " << Edges[k].zs.size() << endl;
        }
    }
    return s.str();
}

struct RutaPrint
{
    string Secuencia;
    vector<vector<double>> carga1;       //guarda la carga en planta 1 por [estado,sector]
    vector<vector<double>> carga2;       // IDEM PLARA PLANTA EN SEGUNDA CAPA
    string tipo_camion;
    int camion_id;                      //camion ID único
    string planta1;
    string planta2;
    double costo0;
    double costo1;
    string ClasifCamion;      // interplanta o primario
    
    RutaPrint(string sec, string tipoc, int cam_id, size_t nsec, size_t nest, string clasifc): Secuencia(sec), tipo_camion(tipoc), camion_id(cam_id), ClasifCamion(clasifc)
    {
        planta1 = "-1";
        planta2 = "-1";
        costo0 = 0;
        costo1 = 0;
        carga1.clear();
        carga2.clear();
        carga1.resize(carga1.size() + nest);
        carga2.resize(carga2.size() + nest);
        for(unsigned int k=0; k<nest; k++)
        {
            for(unsigned int l=0; l<nsec; l++)
            {
                carga1[k].push_back(0.0);
                carga2[k].push_back(0.0);
            }
        }
    }       //termina el constructor de esta estructura
    // actualiza la secuencia cuando encuentra el siguiente arco
    void actualiza_secuencia(string lastPart)
    { Secuencia = Secuencia + lastPart;}
    bool separador()        // indica si tiene separador o no el camión
    {
        vector<int> sep;
        for(unsigned int i=0; i<carga1.size(); i++)
        {
            sep.push_back(0);
            for(unsigned int j=0; j<carga1[i].size(); j++)
            {
                if(carga1[i][j] > 0)
                    sep.back() = 1;
            }
        }
        vector<int> sep2;
        for(unsigned int i=0; i<carga2.size(); i++)
        {
            sep2.push_back(0);
            for(unsigned int j=0; j<carga2[i].size(); j++)
            {
                if(carga2[i][j] > 0)
                    sep2.back() = 1;
            }
        }
        // caso particular refrigerado y congelado solamente
        if((sep[0]+sep2[0] >= 1)&&(sep[1]+sep2[1] >= 1))
            return(true);
        else
            return(false);
    }   //end separador
    
    bool check_carga(int planta)    //chequea si hay carga ya sea en planta1 o planta2
    {
        if(planta == 1)
        {
            for(unsigned int i=0; i<carga1.size(); i++)
            {
                for(unsigned int j=0; j<carga1[i].size(); j++)
                {
                    if(carga1[i][j] > 0)
                        return(true);
                }
            }
        }       // end if
        else if(planta == 2)
        {
            for(unsigned int i=0; i<carga2.size(); i++)
            {
                for(unsigned int j=0; j<carga2[i].size(); j++)
                {
                    if(carga2[i][j] > 0)
                        return(true);
                }
            }
        }
        return(false);
    }   // end fn
    
    //encuentra el id del edge que parte en p en secuencia
    int Find_Edge(vector<Edge>& Edges, vector<Node>& Nodes, string p)
    {
        vector<string> row;
        string topic;
        istringstream s(Secuencia);
        while (getline(s, topic, '-'))
            row.push_back(topic);
        
        if(row.size()>1)
        {
            for(unsigned int k=0; k<(row.size()-1); k++)
            {
                if(row[k] == p)
                {
                    string Nf = row[k+1];
                    int edge_id = get_Edge_id(p,Nf,Edges,Nodes);
                    return(edge_id);
                }
                
            }   //end for
        }
        return(-1);     //no lo encontró...raro sería
    }
};

vector<camion_identificador> Graph::Find_camion(int camion_id, vector<Edge>& Edges)
{
    vector<camion_identificador> CI;
    CI.clear();
    for(unsigned int k=0; k<Edges.size(); k++)
    {
        for(unsigned int j=0; j<Edges[k].CamionesD.size(); j++)
        {
            if(Edges[k].CamionesD[j].get_idc() == camion_id)
            {
                CI.push_back(camion_identificador(camion_id, k, 1, j,-1));
                return(CI);
            }
        }   // end for CamionesD
        
        for(unsigned int m=0; m<Edges[k].Camiones2.size(); m++)
        {
            for(unsigned int l=0; l<Edges[k].Camiones2[m].size(); l++)
            {
                if(Edges[k].Camiones2[m][l].get_idc() == camion_id)
                    CI.push_back(camion_identificador(camion_id, k, 2, m, l));
            }
        }       // end doble for para Camiones2
        
        for(unsigned int m=0; m<Edges[k].CamionesS.size(); m++)
        {
            for(unsigned int l=0; l<Edges[k].CamionesS[m].size(); l++)
            {
                if(Edges[k].CamionesS[m][l].get_idc() == camion_id)
                    CI.push_back(camion_identificador(camion_id, k, 3, m, l));
            }
        }       // end doble for para CamionesS
        
    }
    return(CI);
}                   // end función que identifica arcos de cada camión

//id en vector de Nodes de planta de carga 1 de este camión
int Graph::NodeID_planta1(int camion_id, vector<Edge>& Edges, vector<Node>& Nodes)
{
    vector<camion_identificador> mmm = Find_camion(camion_id, Edges);
    if(mmm.size()==1)
        return(Edges[mmm[0].edge_id].v());
    else if(mmm.size()==2)
    {
        if(Edges[mmm[0].edge_id].w() == Edges[mmm[1].edge_id].v())
            return(Edges[mmm[0].edge_id].v());
        else if(Edges[mmm[1].edge_id].w() == Edges[mmm[0].edge_id].v())
            return(Edges[mmm[1].edge_id].v());
    }
    return(-1);
}                   //NodeID_planta1

vector<int> Graph::NodesID(int camion_id, vector<Edge>& Edges, vector<Node>& Nodes)
{
    vector<int> Aux;
    Aux.clear();
    vector<camion_identificador> mmm = Find_camion(camion_id, Edges);
    if(mmm.size()==1)
    {
        Aux.push_back(Edges[mmm[0].edge_id].v());
        Aux.push_back(Edges[mmm[0].edge_id].w());
    }
    else if(mmm.size()==2)
    {
        if(Edges[mmm[0].edge_id].w() == Edges[mmm[1].edge_id].v())
        {
            Aux.push_back(Edges[mmm[0].edge_id].v());
            Aux.push_back(Edges[mmm[0].edge_id].w());
            Aux.push_back(Edges[mmm[1].edge_id].w());
        }
        else if(Edges[mmm[1].edge_id].w() == Edges[mmm[0].edge_id].v())
        {
            Aux.push_back(Edges[mmm[1].edge_id].v());
            Aux.push_back(Edges[mmm[1].edge_id].w());
            Aux.push_back(Edges[mmm[0].edge_id].w());
        }
    }
    return(Aux);
}

//imprime la ruta completa de in camión en particular
string Graph::PrintRutaCamion(int camion_id, vector<Edge>& Edges, vector<Node>& Nodes)
{
    stringstream s;
    vector<int> NodesSeq = NodesID(camion_id,Edges,Nodes);
    for(unsigned int i=0; i<NodesSeq.size(); i++)
    {
        s << Nodes[NodesSeq[i]].get_cod();
        if(i < (NodesSeq.size()-1))
           s << "-";
    }
    return s.str();
}

string Graph::GetInOutCapacidades(int node_id, vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod, vector<Familia>& FA)
{
    stringstream s;
    
    vector<InfoCapac> DataCapacidades;
    DataCapacidades.clear();
    
    //arcos saliendo desde node_id
    list<pairCC>::iterator i;
    for (i = adj[node_id].begin(); i != adj[node_id].end(); ++i)
    {
        if(Edges[i->edge].CamionesSize() > 0)
        {
            vector<InfoCapac> AC = Edges[i->edge].DetalleAnalisisCapacidad(true, Nodes, Prod, FA, Edges);
            DataCapacidades.insert(DataCapacidades.end(), AC.begin(), AC.end());
        }
    }
    
    list<pairCC>::iterator j;
    for (j = adjb[node_id].begin(); j != adjb[node_id].end(); ++j)
    {
        if(Edges[j->edge].CamionesSize() > 0)
        {
            vector<InfoCapac> AD = Edges[j->edge].DetalleAnalisisCapacidad(false, Nodes, Prod, FA, Edges);
            DataCapacidades.insert(DataCapacidades.end(), AD.begin(), AD.end());
        }
    }
    
    //se imprimen líneas de carga y descarga correspondientes a este nodo
    for(unsigned int k=0; k<DataCapacidades.size(); k++)
    {
        s << DataCapacidades[k].camion_id << ";" << DataCapacidades[k].stype << ";" << DataCapacidades[k].TipoViaje << ";" << DataCapacidades[k].nodoOperacion << ";";
        s << PrintRutaCamion(DataCapacidades[k].camion_id, Edges,Nodes) << ";";
        
        double TCD = -1;
        if(DataCapacidades[k].tipoOperacion == "carga")
            TCD = Nodes[node_id].getTcarga();
        else if(DataCapacidades[k].tipoOperacion == "descarga")
            TCD = Nodes[node_id].getTdescarga();
        int pos;
        int sch = Nodes[node_id].findCamionSchedule(DataCapacidades[k].camion_id, &pos);
        time_t tinicio = 0;
        time_t tfinal = 0;
        if(sch == 0)
            tinicio = Nodes[node_id].Schedule0[pos].programacion;
        else if(sch == 1)
            tinicio = Nodes[node_id].Schedule1[pos].programacion;
        else if(sch == 2)
            tinicio = Nodes[node_id].Schedule2[pos].programacion;
        else if(sch == 3)
            tinicio = Nodes[node_id].Schedule3[pos].programacion;
   
        tfinal = tinicio + TCD*3600;
        
        s << tinicio << ";" << tfinal << ";";
        if(DataCapacidades[k].separador)
            s << "S;";
        else
            s << ";";
        if(DataCapacidades[k].compartido)
            s << "C;";
        else
            s << ";";
        s << DataCapacidades[k].sector << ";" << DataCapacidades[k].estado << ";" << DataCapacidades[k].npallets << ";" << DataCapacidades[k].nkilos << ";" << DataCapacidades[k].tipoOperacion << ";" << endl;
        
    }   // end for
    
    return s.str();
}

//cambia los atributos de los camiones dentro de los ejes
void Graph::Actualiza_tiempos_totales(vector<Edge>& Edges, vector<Node>& Nodes, int IdLastCamion)
{
    //recorriendo todos los camiones
    for(unsigned int j=1;j<=IdLastCamion; j++)
    {
        vector<camion_identificador> ff = Find_camion(j,Edges);
        if(ff.size() == 1)
        {
            if(ff[0].CamArray_type != 1)
            {
                cout << "Error dentro de Actualiza_tiempos_totales" << endl;
                exit(1);
            }
            int edge_id = ff[0].edge_id;
            int CamD_id = ff[0].CamArray_id;
            Edges[edge_id].CamionesD[CamD_id].TTotal = Nodes[Edges[edge_id].v()].getTcarga() + Edges[edge_id].getTViaje();
            if(Edges[edge_id].CamionesD[CamD_id].ClasifCamion == "interplanta")
                Edges[edge_id].CamionesD[CamD_id].TTotal += Nodes[Edges[edge_id].w()].getTdescarga();
        }
        else if(ff.size() == 2)
        {
            if(ff[0].CamArray_type == 2)    // en Camiones2
            {
                int edge_ida = ff[0].edge_id;
                int edge_idb = ff[1].edge_id;
                int Cam2_ida = ff[0].CamArray_id;
                int Cam2_id2a = ff[0].CamArray_id2;
                int Cam2_idb = ff[1].CamArray_id;
                int Cam2_id2b = ff[1].CamArray_id2;
                
                double TT = Nodes[Edges[edge_ida].v()].getTcarga() + Nodes[Edges[edge_idb].v()].getTcarga() + Edges[edge_ida].getTViaje() + Edges[edge_idb].getTViaje();
                Edges[edge_ida].Camiones2[Cam2_ida][Cam2_id2a].TTotal = TT;
                Edges[edge_idb].Camiones2[Cam2_idb][Cam2_id2b].TTotal = TT;
            }
            else if(ff[0].CamArray_type == 3)   // en CamionesS
            {
                int edge_ida = ff[0].edge_id;
                int edge_idb = ff[1].edge_id;
                int CamS_ida = ff[0].CamArray_id;
                int CamS_id2a = ff[0].CamArray_id2;
                int CamS_idb = ff[1].CamArray_id;
                int CamS_id2b = ff[1].CamArray_id2;
                
                double TT = Edges[edge_ida].getTViaje() + Edges[edge_idb].getTViaje();
                if(Nodes[Edges[edge_ida].v()].get_type() == 1)
                    TT += Nodes[Edges[edge_ida].v()].getTcarga() + Nodes[Edges[edge_idb].v()].getTdescarga();
                else
                    TT += Nodes[Edges[edge_ida].v()].getTdescarga() + Nodes[Edges[edge_idb].v()].getTcarga();
                
                Edges[edge_ida].CamionesS[CamS_ida][CamS_id2a].TTotal = TT;
                Edges[edge_idb].CamionesS[CamS_idb][CamS_id2b].TTotal = TT;
            }
        }       // end else chequeando size =2 camion viajando en dos arcos
            
    }           // end for
    
}   // end fn Actualiza Tiempos Totales

// busca y entrega el ID de todos los camiones de consolidación que elimentan a Camion CM
bool Graph::Find_camion_feeder_interplanta(vector<int>& IDcamiones, Camion CM, vector<Edge>& Edges, vector<Node>& Nodes)
{
    bool cond = false;
    IDcamiones.clear();
    vector<int>::iterator it;
    if(CM.carga.size()>0)
    {
        for(unsigned int k=0; k<CM.carga.size(); k++)
        {
            int id_pallet = CM.carga[k].getid_pallet();
            for(unsigned int i=0; i<Edges.size(); i++)
            {
                if((Nodes[Edges[i].v()].get_type() == 1) && (Nodes[Edges[i].w()].get_type() == 1))
                {
                    if(Edges[i].CamionesD.size()>0)     //potenciales camiones interplanta
                    {
                        for(unsigned int j=0; j<Edges[i].CamionesD.size(); j++)
                        {
                            if(Edges[i].CamionesD[j].carga.size()>0)
                            {
                                for(unsigned int m=0; m<Edges[i].CamionesD[j].carga.size(); m++)
                                {
                                    if(Edges[i].CamionesD[j].carga[m].getid_pallet() == id_pallet)  //encontró camción interplanta suministrando a este camión
                                    {
                                        it = find(IDcamiones.begin(),IDcamiones.end(),Edges[i].CamionesD[j].get_idc());
                                        if((it == IDcamiones.end()) && (Edges[i].CamionesD[j].get_idc() != CM.get_idc()) && (id_pallet != -100))
                                        {
                                            IDcamiones.push_back(Edges[i].CamionesD[j].get_idc());
                                            cond = true;
                                        }
                                    }
                                }   //end for chequeando caga de camiones
                            }
                        }           // end for camiones directos interplanta
                    }
                }
                
            }   // end for recorriendo edges
            
        }   // end for recorriendo palleets en CM
        
    }   // end chequeando si tengo carga o no
    
    if(IDcamiones.size()>0)
        sort(IDcamiones.begin(),IDcamiones.end());
    
   return(cond);         //false si no encuentra camión alimentador
}

//función que llena vector de cajas de este producto en en matriz de origenes, primera fila no supermercado, segunda fila si supermercado, columnas identifican plantas de origen, primario es false viaje es interplanta
vector<vector<int>> Graph::IdentificaOrigen(string CodProducto, string ND, set<string>& Plantas, vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod, bool* primario)
{
    
    //inicializa matriz de cajas
    vector<vector<int>> Ncajas;
    Ncajas.resize(Ncajas.size() + 2);
    for(unsigned int i=0; i<Plantas.size(); i++)
    {
        Ncajas[0].push_back(0);
        Ncajas[1].push_back(0);
    }
    
    int node_id = get_Node_id(ND,Nodes);
    // identificando arcos donde ND es destino
    list<pairCC>::iterator j;
    for (j = adjb[node_id].begin(); j != adjb[node_id].end(); ++j)
    {
        if(Nodes[node_id].get_type() == 1)      //caso que nodo analizado sea PLanta, solo me interesan productos consolidados, no supermercado
        {
            *primario = false;
            string NO = Nodes[Edges[j->edge].v()].get_cod();
           
            set<string>::iterator it = Plantas.find(NO);
            if(it == Plantas.end())        //no se encontró planta, esto no debería ocurrir
            {
                cerr << "No se encontró planta, error en IdentificaOrigen" << endl;
                exit(1);
            }
            long pos_id = distance(Plantas.begin(),it);     //posición en Plantas de planta origen
            for(unsigned int i=0; i< Edges[j->edge].CamionesD.size(); i++)
            {
                for(unsigned int m=0; m<Edges[j->edge].CamionesD[i].carga.size(); m++)
                {
                    for(unsigned int p=0; p<Edges[j->edge].CamionesD[i].carga[m].BC.size(); p++)
                    {
                        if(Edges[j->edge].CamionesD[i].carga[m].BC[p].getProduct(Prod) == CodProducto)
                        {
                            Ncajas[0][pos_id] += Edges[j->edge].CamionesD[i].carga[m].BC[p].getCajas();
                        }
                    }
                }
            }
            
        }       // end if caso que sea planta-planta
 
         else if(Nodes[node_id].get_type() == 2)     //nodo destino, por lo que miro supermercado y no supermercado
        {
            *primario = true;
            string NO = Nodes[Edges[j->edge].v()].get_cod();
            
            set<string>::iterator it = Plantas.find(NO);
            if(it == Plantas.end())        //si el nodo origen es sucursal, estamos en caso Sucursal-Sucursal, es decir el segundo arco de P-S-S
            {
                for(unsigned int i=0; i< Edges[j->edge].CamionesS.size(); i++)
                {
                    for(unsigned int w=0; w<Edges[j->edge].CamionesS[i].size(); w++)
                    {
                        for(unsigned int m=0; m<Edges[j->edge].CamionesS[i][w].carga.size(); m++)
                        {
                            //identificando planta de origen de este pallet
                            int posPE = Edges[j->edge].CamionesS[i][w].carga[m].get_prev_edge();
                            string NOP;
                            if(posPE == -1)
                                NOP = Nodes[Edges[j->edge].v()].get_cod();
                            else
                                NOP = Nodes[Edges[posPE].v()].get_cod();
                            
                            set<string>::iterator it2 = Plantas.find(NOP);
                            if(it2 == Plantas.end())        //no se encontró planta, esto no debería ocurrir
                            {
                                cerr << "No se encontró planta, error en IdentificaOrigen" << endl;
                                exit(1);
                            }
                            
                            long pos_idP = distance(Plantas.begin(),it2);     //posición en Plantas de planta origen
                            for(unsigned int p=0; p<Edges[j->edge].CamionesS[i][w].carga[m].BC.size(); p++)
                            {
                                if(Edges[j->edge].CamionesS[i][w].carga[m].BC[p].getProduct(Prod) == CodProducto)
                                {
                                    
                                    if(Edges[j->edge].CamionesS[i][w].carga[m].BC[p].getSuper())
                                    {
                                        Ncajas[1][pos_idP] += Edges[j->edge].CamionesS[i][w].carga[m].BC[p].getCajas(); //caso supermercado
                                    }
                                    else
                                    {
                                        Ncajas[0][pos_idP] += Edges[j->edge].CamionesS[i][w].carga[m].BC[p].getCajas(); //no supermercado
                                    }
                                }
                            }
                        }
                    }
                }       // end for camionesS
                
            }       // en if caso CamionesS en arco S-S
            else    // existe planta origen, estamos en arco P-S
            {
                long pos_id = distance(Plantas.begin(),it);     //posición en Plantas de planta origen
                for(unsigned int i=0; i< Edges[j->edge].CamionesD.size(); i++)
                {
                    for(unsigned int m=0; m<Edges[j->edge].CamionesD[i].carga.size(); m++)
                    {
                        for(unsigned int p=0; p<Edges[j->edge].CamionesD[i].carga[m].BC.size(); p++)
                        {
                            if(Edges[j->edge].CamionesD[i].carga[m].BC[p].getProduct(Prod) == CodProducto)
                            {
                                
                                if(Edges[j->edge].CamionesD[i].carga[m].BC[p].getSuper())
                                {
                                    Ncajas[1][pos_id] += Edges[j->edge].CamionesD[i].carga[m].BC[p].getCajas(); //caso supermercado
                                }
                                else
                                {
                                    Ncajas[0][pos_id] += Edges[j->edge].CamionesD[i].carga[m].BC[p].getCajas(); //no supermercado
                                }
                            }
                        }
                    }
                }       // end for para camiones D
                
                // camiones2 arco P-S
                for(unsigned int i=0; i< Edges[j->edge].Camiones2.size(); i++)
                {
                    for(unsigned int w=0; w<Edges[j->edge].Camiones2[i].size(); w++)
                    {
                        for(unsigned int m=0; m<Edges[j->edge].Camiones2[i][w].carga.size(); m++)
                        {
                            //identificando planta de origen de este pallet, si no existe prev edge es un pallet que se cargó en el origen de este nodo
                            //acá corrigiendo cuando el pallet viene de un interplanta, en ese caso se carga en el origen de este arco p-s
                            int posPE = Edges[j->edge].Camiones2[i][w].carga[m].get_prev_edge();
                            string NOP;
                            bool cond = PalletContinuaEnMismoCamionY2V55d2(
                                Edges, Edges[j->edge].Camiones2[i][w], Edges[j->edge].Camiones2[i][w].carga[m]);
                            if(posPE == -1)
                                NOP = Nodes[Edges[j->edge].v()].get_cod();
                            else
                            {
                                if(cond)
                                    NOP = Nodes[Edges[posPE].v()].get_cod();
                                else
                                    NOP = Nodes[Edges[j->edge].v()].get_cod();
                            }
                            
                            set<string>::iterator it2 = Plantas.find(NOP);
                            if(it2 == Plantas.end())        //no se encontró planta, esto no debería ocurrir
                            {
                                cerr << "No se encontró planta, error en IdentificaOrigen" << endl;
                                exit(1);
                            }
                            
                            long pos_idP = distance(Plantas.begin(),it2);     //posición en Plantas de planta origen
                            for(unsigned int p=0; p<Edges[j->edge].Camiones2[i][w].carga[m].BC.size(); p++)
                            {
                                if(Edges[j->edge].Camiones2[i][w].carga[m].BC[p].getProduct(Prod) == CodProducto)
                                {
            
                                    if(Edges[j->edge].Camiones2[i][w].carga[m].BC[p].getSuper())
                                    {
                                        Ncajas[1][pos_idP] += Edges[j->edge].Camiones2[i][w].carga[m].BC[p].getCajas(); //caso supermercado
                                    }
                                    else
                                    {
                                        Ncajas[0][pos_idP] += Edges[j->edge].Camiones2[i][w].carga[m].BC[p].getCajas(); //no supermercado
                                    }
                                }
                            }
                        }
                    }
                }       // end for camiones2
                
                if(Edges[j->edge].CamionesS.size()>0)
                {
                    for(unsigned int i=0; i< Edges[j->edge].CamionesS.size(); i++)
                    {
                        for(unsigned int w=0; w<Edges[j->edge].CamionesS[i].size(); w++)
                        {
                            for(unsigned int m=0; m<Edges[j->edge].CamionesS[i][w].carga.size(); m++)
                            {
                                for(unsigned int p=0; p<Edges[j->edge].CamionesS[i][w].carga[m].BC.size(); p++)
                                {
                                    if((Edges[j->edge].CamionesS[i][w].carga[m].BC[p].getProduct(Prod) == CodProducto)&&(Edges[j->edge].CamionesS[i][w].carga[m].get_descarga() == 1))
                                    {
                                        if(Edges[j->edge].CamionesS[i][w].carga[m].BC[p].getSuper())
                                            Ncajas[1][pos_id] += Edges[j->edge].CamionesS[i][w].carga[m].BC[p].getCajas(); //caso supermercado
                                        else
                                            Ncajas[0][pos_id] += Edges[j->edge].CamionesS[i][w].carga[m].BC[p].getCajas(); //no supermercado
                                    }
                                }
                            }
                        }
                    }       // end for camionesS
                    
                }   // end if caso CamionesS en arco P-S
                
            }       // end else

        }       // end else-if nodos tipo 2
    
    }       // end for identificando arcos accediendo
    
    return(Ncajas);
    
}   // end fn

// SalidaDetalle3: mismo recorrido operacional que IdentificaOrigen, sin agregar camiones.
// Llave = ID global del camion; valor = [no-supermercado, supermercado] x [planta].
// No modifica cargas, rutas ni la implementacion historica IdentificaOrigen().
map<int, vector<vector<int>>> Graph::IdentificaOrigenPorCamion(
    string CodProducto, string ND, set<string>& Plantas, vector<Edge>& Edges,
    vector<Node>& Nodes, vector<Producto>& Prod, bool* primario)
{
    map<int, vector<vector<int>>> porCamion;
    const size_t numPlantas = Plantas.size();
    const int node_id = get_Node_id(ND, Nodes);
    *primario = Nodes[node_id].get_type() == 2;

    // Agrega un pallet exactamente donde la funcion original lo cuenta.
    auto agregar = [&](Camion& camion, Pallet& pallet, size_t posPlanta,
                       bool ignorarSupermercado, bool soloDescargaUno) {
        if (soloDescargaUno && pallet.get_descarga() != 1) return;
        for (size_t b = 0; b < pallet.BC.size(); ++b) {
            Bunch_cajas& bc = pallet.BC[b];
            if (bc.getProduct(Prod) != CodProducto) continue;
            const int clase = (!ignorarSupermercado && bc.getSuper()) ? 1 : 0;
            vector<vector<int>>& cajas = porCamion[camion.get_idc()];
            if (cajas.empty()) cajas.assign(2, vector<int>(numPlantas, 0));
            cajas[clase][posPlanta] += bc.getCajas();
        }
    };

    auto posOrigen = [&](const string& origen) -> size_t {
        set<string>::iterator it = Plantas.find(origen);
        if (it == Plantas.end())
            throw runtime_error("SalidaDetalle3: planta de origen no encontrada: " + origen);
        return static_cast<size_t>(distance(Plantas.begin(), it));
    };

    for (list<pairCC>::iterator j = adjb[node_id].begin();
         j != adjb[node_id].end(); ++j) {
        Edge& edge = Edges[j->edge];
        const int tipo = Nodes[node_id].get_type();
        if (tipo == 1) { // interplanta: solo CamionesD, sin supermercado
            const size_t origen = posOrigen(Nodes[edge.v()].get_cod());
            for (size_t c = 0; c < edge.CamionesD.size(); ++c) {
                Camion& camion = edge.CamionesD[c];
                for (size_t p = 0; p < camion.carga.size(); ++p)
                    agregar(camion, camion.carga[p], origen, true, false);
            }
        } else if (tipo == 2) {
            const string origenArco = Nodes[edge.v()].get_cod();
            const set<string>::iterator it = Plantas.find(origenArco);
            if (it == Plantas.end()) { // S-S: CamionesS, origen del pallet via prev_edge
                for (size_t i = 0; i < edge.CamionesS.size(); ++i)
                    for (size_t c = 0; c < edge.CamionesS[i].size(); ++c) {
                        Camion& camion = edge.CamionesS[i][c];
                        for (size_t p = 0; p < camion.carga.size(); ++p) {
                            Pallet& pallet = camion.carga[p];
                            const int prev = pallet.get_prev_edge();
                            const string origen = (prev == -1)
                                ? origenArco : Nodes[Edges[prev].v()].get_cod();
                            agregar(camion, pallet, posOrigen(origen), false, false);
                        }
                    }
            } else { // P-S: CamionesD, Camiones2 y descarga 1 de CamionesS
                const size_t origen = static_cast<size_t>(distance(Plantas.begin(), it));
                for (size_t c = 0; c < edge.CamionesD.size(); ++c) {
                    Camion& camion = edge.CamionesD[c];
                    for (size_t p = 0; p < camion.carga.size(); ++p)
                        agregar(camion, camion.carga[p], origen, false, false);
                }
                for (size_t i = 0; i < edge.Camiones2.size(); ++i)
                    for (size_t c = 0; c < edge.Camiones2[i].size(); ++c) {
                        Camion& camion = edge.Camiones2[i][c];
                        for (size_t p = 0; p < camion.carga.size(); ++p) {
                            Pallet& pallet = camion.carga[p];
                            const int prev = pallet.get_prev_edge();
                            const bool mismoPrev = PalletContinuaEnMismoCamionY2V55d2(Edges, camion, pallet);
                            const string planta = (prev == -1 || !mismoPrev)
                                ? origenArco : Nodes[Edges[prev].v()].get_cod();
                            agregar(camion, pallet, posOrigen(planta), false, false);
                        }
                    }
                for (size_t i = 0; i < edge.CamionesS.size(); ++i)
                    for (size_t c = 0; c < edge.CamionesS[i].size(); ++c) {
                        Camion& camion = edge.CamionesS[i][c];
                        for (size_t p = 0; p < camion.carga.size(); ++p)
                            agregar(camion, camion.carga[p], origen, false, true);
                    }
            }
        }
    }
    return porCamion;
}

// imprime los labels usando la estructura Edges
string Graph::PrintRutas(vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod, vector<string>& sectores)
{
    stringstream s;
    vector<RutaPrint> Resultados;
 //   s << "Rutas asignación " << endl;
    
    vector<string> estados = {"Refrigerado","Congelado"};
    size_t Nsectores = sectores.size();
    size_t Nestados = estados.size();

    for(unsigned int i=0; i<Edges.size(); i++)
    {
        if((Nodes[Edges[i].v()].get_type() == 1) && (Nodes[Edges[i].w()].get_type() == 1))
        {
            if(Edges[i].CamionesD.size()>0)
            {
                for(unsigned int j=0; j<Edges[i].CamionesD.size(); j++)
                {
                    string sec0 = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                    Resultados.push_back(RutaPrint(sec0,Edges[i].CamionesD[j].get_stype(),Edges[i].CamionesD[j].get_idc(),Nsectores,Nestados, Edges[i].CamionesD[j].ClasifCamion));
                    Resultados.back().planta1 = Nodes[Edges[i].v()].get_cod();
                    Resultados.back().costo0 = Edges[i].getCostT(Edges[i].CamionesD[j].get_stype());
                    
                    if(Edges[i].CamionesD[j].carga.size()>0)
                    {
                        for(unsigned int k=0; k<Edges[i].CamionesD[j].carga.size(); k++)
                        {
                            if(Edges[i].CamionesD[j].carga[k].BC.size()>0)
                            {
                                for(unsigned int m=0; m<Edges[i].CamionesD[j].carga[k].BC.size(); m++)
                                {
                                    for(unsigned z=0; z<sectores.size(); z++)
                                    {
                                        if(Edges[i].CamionesD[j].carga[k].BC[m].getEstado(Prod) == estados[0])
                                        {
                                            if((Edges[i].CamionesD[j].carga[k].BC[m].getSector(Prod) == sectores[z]))
                                                Resultados.back().carga1[0][z] += Edges[i].CamionesD[j].carga[k].BC[m].ocupBunch(Prod);
                                        }
                                        else if(Edges[i].CamionesD[j].carga[k].BC[m].getEstado(Prod) == estados[1])
                                        {
                                            if((Edges[i].CamionesD[j].carga[k].BC[m].getSector(Prod) == sectores[z]))
                                                Resultados.back().carga1[1][z] += Edges[i].CamionesD[j].carga[k].BC[m].ocupBunch(Prod);
                                        }
                                    }       // end for z
                    
                                }   // end for m
                            }
                                
                        }       // end for k
                    }
                    
                }           // end for j
                            
            }       // end if CamionesD
            
            // caso de Camiones2 (planta a planta) ++++++++++++++++++++++++++++++++++
            if(Edges[i].Camiones2.size() > 0)
            {
                for(unsigned int j=0; j<Edges[i].Camiones2.size(); j++)
                {
                    string sec0 = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                    
                    if(Edges[i].Camiones2[j].size()>0)
                    {
                        for(unsigned int l=0; l<Edges[i].Camiones2[j].size(); l++)
                        {
                            Resultados.push_back(RutaPrint(sec0,Edges[i].Camiones2[j][l].get_stype(),Edges[i].Camiones2[j][l].get_idc(),Nsectores,Nestados, Edges[i].Camiones2[j][l].ClasifCamion));
                            Resultados.back().planta1 = Nodes[Edges[i].v()].get_cod();
                            
                            Resultados.back().costo0 = Edges[i].getCostT(Edges[i].Camiones2[j][l].get_stype());
                            
                            if(Edges[i].Camiones2[j][l].carga.size()>0)
                            {
                                for(unsigned int k=0; k<Edges[i].Camiones2[j][l].carga.size(); k++)
                                {
                                    if(Edges[i].Camiones2[j][l].carga[k].BC.size()>0)
                                    {
                                        for(unsigned int m=0; m<Edges[i].Camiones2[j][l].carga[k].BC.size(); m++)
                                        {
                                            for(unsigned z=0; z<sectores.size(); z++)
                                            {
                                                if(Edges[i].Camiones2[j][l].carga[k].BC[m].getEstado(Prod) == estados[0])
                                                {
                                                    if((Edges[i].Camiones2[j][l].carga[k].BC[m].getSector(Prod) == sectores[z]))
                                                        Resultados.back().carga1[0][z] += Edges[i].Camiones2[j][l].carga[k].BC[m].ocupBunch(Prod);
                                                }
                                                else if(Edges[i].Camiones2[j][l].carga[k].BC[m].getEstado(Prod) == estados[1])
                                                {
                                                    if((Edges[i].Camiones2[j][l].carga[k].BC[m].getSector(Prod) == sectores[z]))
                                                        Resultados.back().carga1[1][z] += Edges[i].Camiones2[j][l].carga[k].BC[m].ocupBunch(Prod);
                                                }
                                            }   // end for z
                                    
                                        }   // end for m
                                    }
                                    
                                }       // end for k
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
                for(unsigned int j=0; j<Edges[i].CamionesD.size(); j++)
                {
                    string sec0 = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                    Resultados.push_back(RutaPrint(sec0,Edges[i].CamionesD[j].get_stype(),Edges[i].CamionesD[j].get_idc(),Nsectores,Nestados, Edges[i].CamionesD[j].ClasifCamion));
                    Resultados.back().planta1 = Nodes[Edges[i].v()].get_cod();
                    
                    Resultados.back().costo0 = Edges[i].getCostT(Edges[i].CamionesD[j].get_stype());
                    
                    if(Edges[i].CamionesD[j].carga.size()>0)
                    {
                        for(unsigned int k=0; k<Edges[i].CamionesD[j].carga.size(); k++)
                        {
                            if(Edges[i].CamionesD[j].carga[k].BC.size()>0)
                            {
                                for(unsigned int m=0; m<Edges[i].CamionesD[j].carga[k].BC.size(); m++)
                                {
                                    for(unsigned z=0; z<sectores.size(); z++)
                                    {
                                        if(Edges[i].CamionesD[j].carga[k].BC[m].getEstado(Prod) == estados[0])
                                        {
                                            if((Edges[i].CamionesD[j].carga[k].BC[m].getSector(Prod) == sectores[z]))
                                                Resultados.back().carga1[0][z] += Edges[i].CamionesD[j].carga[k].BC[m].ocupBunch(Prod);
                                        }
                                        else if(Edges[i].CamionesD[j].carga[k].BC[m].getEstado(Prod) == estados[1])
                                        {
                                            if((Edges[i].CamionesD[j].carga[k].BC[m].getSector(Prod) == sectores[z]))
                                                Resultados.back().carga1[1][z] += Edges[i].CamionesD[j].carga[k].BC[m].ocupBunch(Prod);
                                        }
                                    }
                    
                                }   // end for m
                            }
                            
                        }       // end for k
                    }
                    
                }           // end for j
                            
            }       // end if CamionesD
            
            //caso CamionesS primer tramo, en estos camiones todo se carga en planta única, que queda en planta 1
            if(Edges[i].CamionesS.size() > 0)
            {
                for(unsigned int j=0; j<Edges[i].CamionesS.size(); j++)
                {
                    string sec0 = Nodes[Edges[i].v()].get_cod() + "-" + Nodes[Edges[i].w()].get_cod();
                    
                    if(Edges[i].CamionesS[j].size()>0)
                    {
                        for(unsigned int l=0; l<Edges[i].CamionesS[j].size(); l++)
                        {
                            Resultados.push_back(RutaPrint(sec0,Edges[i].CamionesS[j][l].get_stype(),Edges[i].CamionesS[j][l].get_idc(),Nsectores,Nestados, Edges[i].CamionesS[j][l].ClasifCamion));
                            Resultados.back().planta1 = Nodes[Edges[i].v()].get_cod();      //acá se carga todo el producto
                            Resultados.back().costo0 = Edges[i].getCostT(Edges[i].CamionesS[j][l].get_stype());
                            
                            if(Edges[i].CamionesS[j][l].carga.size()>0)
                            {
                                for(unsigned int k=0; k<Edges[i].CamionesS[j][l].carga.size(); k++)
                                {
                                    if(Edges[i].CamionesS[j][l].carga[k].BC.size()>0)
                                    {
                                        for(unsigned int m=0; m<Edges[i].CamionesS[j][l].carga[k].BC.size(); m++)
                                        {
                                            for(unsigned z=0; z<sectores.size(); z++)
                                            {
                                                if(Edges[i].CamionesS[j][l].carga[k].BC[m].getEstado(Prod) == estados[0])
                                                {
                                                    if((Edges[i].CamionesS[j][l].carga[k].BC[m].getSector(Prod) == sectores[z]))
                                                        Resultados.back().carga1[0][z] += Edges[i].CamionesS[j][l].carga[k].BC[m].ocupBunch(Prod);
                                                }
                                                else if(Edges[i].CamionesS[j][l].carga[k].BC[m].getEstado(Prod) == estados[1])
                                                {
                                                    if((Edges[i].CamionesS[j][l].carga[k].BC[m].getSector(Prod) == sectores[z]))
                                                        Resultados.back().carga1[1][z] += Edges[i].CamionesS[j][l].carga[k].BC[m].ocupBunch(Prod);
                                                }
                                            }   // end for z
                                    
                                        }   // end for m
                                    }
                                }       // end for k
                            }
                        }       // end for l
                    }
                    
                }           // end for j
                
            }       // enc caso CamionesS, tramo P-S
            
            // caso de Camiones2 (planta a sucursal) ++++++++++++++++++++++++++++++++++
            if(Edges[i].Camiones2.size() > 0)
            {
                for(unsigned int j=0; j<Edges[i].Camiones2.size(); j++)
                {
                    string sec0 = "-" + Nodes[Edges[i].w()].get_cod();
                    if(Edges[i].Camiones2[j].size()>0)
                    {
                        for(unsigned int l=0; l<Edges[i].Camiones2[j].size(); l++)
                        {
                            int ii,jj;
                            int id_camion = Edges[i].Camiones2[j][l].get_idc();
                            int prev_edge = Edges[i].Camiones2[j][l].get_prev();
                            Edges[prev_edge].searchCamion(id_camion, &ii, &jj);
                            bool cond = true;
                            int theta = 0;
                            while(cond)
                            {
                                if(Resultados[theta].camion_id == id_camion)
                                    cond = false;
                                theta++;
                            }
                            int idPP = theta-1;
                            Resultados[idPP].actualiza_secuencia(sec0);
                            Resultados[idPP].planta2 = Nodes[Edges[i].v()].get_cod();
                            
                            /*if(Edges[i].Camiones2[j][l].get_stype() == "Truck1")
                                Resultados[idPP].costo1 = Edges[i].getCostT1();
                            else if(Edges[i].Camiones2[j][l].get_stype() == "Truck2")
                                Resultados[idPP].costo1 = Edges[i].getCostT2();*/
                            Resultados[idPP].costo1 = Edges[i].getCostT(Edges[i].Camiones2[j][l].get_stype());
                            
                            int iii,jjj,kkk;
                            bool rr;
                            
                            if(Edges[i].Camiones2[j][l].carga.size()>0)
                            {
                                for(unsigned int k=0; k<Edges[i].Camiones2[j][l].carga.size(); k++)
                                {
                                    bool condPP = PalletContinuaEnMismoCamionY2V55d2(
                                        Edges, Edges[i].Camiones2[j][l], Edges[i].Camiones2[j][l].carga[k]);
                                    if(!condPP)
                                    {
                                        if(Edges[i].Camiones2[j][l].carga[k].BC.size()>0)
                                        {
                                            for(unsigned int m=0; m<Edges[i].Camiones2[j][l].carga[k].BC.size(); m++)
                                            {
                                                for(unsigned z=0; z<sectores.size(); z++)
                                                {
                                                    if(Edges[i].Camiones2[j][l].carga[k].BC[m].getEstado(Prod) == estados[0])
                                                    {
                                                        if((Edges[i].Camiones2[j][l].carga[k].BC[m].getSector(Prod) == sectores[z]))
                                                            Resultados[idPP].carga2[0][z] += Edges[i].Camiones2[j][l].carga[k].BC[m].ocupBunch(Prod);
                                                    }
                                                    else if(Edges[i].Camiones2[j][l].carga[k].BC[m].getEstado(Prod) == estados[1])
                                                    {
                                                        if((Edges[i].Camiones2[j][l].carga[k].BC[m].getSector(Prod) == sectores[z]))
                                                            Resultados[idPP].carga2[1][z] += Edges[i].Camiones2[j][l].carga[k].BC[m].ocupBunch(Prod);
                                                    }
                                                }   // end for z
                                                                          
                                            }   // end for m
                                        }
                                        
                                    }       // end cond se carga sólo si no venía antes
                                    
                                }       // end for k
                            }

                        }       // end for l
                    }
                }           // end for j
                    
                    
            }       // end if Camiones2 size > 0
   
        }   // end if para Camiones2 en arco Planta a sucursal
            
    }       // end for i recorriendo todos los arcos
    
    for(unsigned int i=0; i<Edges.size(); i++)
    {
        if((Nodes[Edges[i].v()].get_type() == 2) && (Nodes[Edges[i].w()].get_type() == 2))  //acá se completan las rutas asociadas a viajes combinados. Toda la carga ya se registró en primer tramo
        {
            // caso de CamionesS (sucursal a sucursal) ++++++++++++++++++++++++++++++++++
            if(Edges[i].CamionesS.size() > 0)
            {
                for(unsigned int j=0; j<Edges[i].CamionesS.size(); j++)
                {
                    string sec0 = "-" + Nodes[Edges[i].w()].get_cod();
                    if(Edges[i].CamionesS[j].size()>0)
                    {
                        for(unsigned int l=0; l<Edges[i].CamionesS[j].size(); l++)
                        {
                            int ii,jj;
                            int id_camion = Edges[i].CamionesS[j][l].get_idc();
                            int prev_edge = Edges[i].CamionesS[j][l].get_prev();
                            Edges[prev_edge].searchCamionS(id_camion, &ii, &jj);
                            bool cond = true;
                            int theta = 0;
                            while(cond)
                            {
                                if(Resultados[theta].camion_id == id_camion)
                                    cond = false;
                                theta++;
                            }
                            int idPP = theta-1;
                            Resultados[idPP].actualiza_secuencia(sec0);
       //                   Resultados[idPP].planta2 = Nodes[Edges[i].v()].get_cod();
                            Resultados[idPP].costo1 = Edges[i].getCostT(Edges[i].CamionesS[j][l].get_stype());

                        }       // end for l
                    }           // end if

                }           // end for j
            }               // end if CamionesS size

        }   // end if arcos S-S
    }       // end for i recorriendo todos los arcos
    
    // Ahora se imprimen los resultados
    s << setiosflags(ios_base::fixed);
    for(unsigned int i=0; i<Resultados.size(); i++)
    {
        int sep = Resultados[i].separador();
  //      cout << "i: " << i << "  Res size: " << Resultados.size() << "  Check1: " << Resultados[i].check_carga(1) << "  Check2: " << Resultados[i].check_carga(2) << endl;
        if(Resultados[i].check_carga(1))
        {
            string FEEDC = "";      //se crea string vacío
            int edge_id = Resultados[i].Find_Edge(Edges,Nodes,Resultados[i].planta1);
            if(edge_id == -1)
            {
                cerr << "error, edge id no identificado con carga positiva" << endl;
                exit(-1);
            }

    //        cout << "Sec1: " << Resultados[i].Secuencia << " P1: " << Resultados[i].planta1 << "  edge: " << edge_id << endl;
            
            vector<int> CamionesID;
            int m,n;
            int CamFeed = Edges[edge_id].searchCamionTotal(Resultados[i].camion_id, &m, &n);
            bool cond = false;
            if(CamFeed == 1)    //encontró camión en CamionesD
                cond = Find_camion_feeder_interplanta(CamionesID, Edges[edge_id].CamionesD[m], Edges, Nodes);
            else if(CamFeed == 2)
                cond = Find_camion_feeder_interplanta(CamionesID, Edges[edge_id].Camiones2[m][n], Edges, Nodes);
            else if(CamFeed == 3)
                cond = Find_camion_feeder_interplanta(CamionesID, Edges[edge_id].CamionesS[m][n], Edges, Nodes);
            
            
            if(cond)
            {
                FEEDC.append(Resultados[i].planta1);
                FEEDC += "(";
                if(CamionesID.size()>1)
                {
                    for(unsigned kk=0; kk<(CamionesID.size()-1); kk++)
                        FEEDC += to_string(CamionesID[kk]) + "-";
                }
                FEEDC += to_string(CamionesID[CamionesID.size()-1]) + ")";
            }
                
            for(unsigned int j=0; j<Resultados[i].carga1.size(); j++)
            {
                for(unsigned int k=0; k<Resultados[i].carga1[j].size(); k++)
                {
                    if(Resultados[i].carga1[j][k] > 0)
                        s << Resultados[i].Secuencia << ";" << Resultados[i].planta1 << ";" << Resultados[i].tipo_camion << ";" << Resultados[i].camion_id << ";" << sectores[k] << ";" << estados[j] << ";" << setprecision(NDEC) << Resultados[i].carga1[j][k] << ";" << setprecision(0) << sep << ";" << Resultados[i].costo0 + Resultados[i].costo1 << ";" << Resultados[i].ClasifCamion << ";" << FEEDC << ";" << endl;
                }   // end for
                    
            }       // end for carga1
        }
        if(Resultados[i].check_carga(2))
        {
            string FEEDC = "";      //se crea string vacío
            int edge_id = Resultados[i].Find_Edge(Edges,Nodes,Resultados[i].planta2);
            if(edge_id == -1)
            {
                cerr << "error, edge id no identificado con carga positiva" << endl;
                exit(-1);
            }
            
  //          cout << "Sec2: " << Resultados[i].Secuencia << " P2: " << Resultados[i].planta2 << "  edge: " << edge_id << endl;
            
            vector<int> CamionesID;
            int m,n;
            int CamFeed = Edges[edge_id].searchCamionTotal(Resultados[i].camion_id, &m, &n);
            bool cond = false;
            if(CamFeed == 1)    //encontró camión en CamionesD
                cond = Find_camion_feeder_interplanta(CamionesID, Edges[edge_id].CamionesD[m], Edges, Nodes);
            else if(CamFeed == 2)
                cond = Find_camion_feeder_interplanta(CamionesID, Edges[edge_id].Camiones2[m][n], Edges, Nodes);
            else if(CamFeed == 3)
                cond = Find_camion_feeder_interplanta(CamionesID, Edges[edge_id].CamionesS[m][n], Edges, Nodes);
            if(cond)
            {
                FEEDC.append(Resultados[i].planta1);
                FEEDC += "(";
                if(CamionesID.size()>1)
                {
                    for(unsigned kk=0; kk<(CamionesID.size()-1); kk++)
                        FEEDC += to_string(CamionesID[kk]) + "-";
                }
                FEEDC += to_string(CamionesID[CamionesID.size()-1]) + ")";
            }
            
            for(unsigned int j=0; j<Resultados[i].carga2.size(); j++)
            {
                for(unsigned int k=0; k<Resultados[i].carga2[j].size(); k++)
                {
                    if(Resultados[i].carga2[j][k] > 0)
                        s << Resultados[i].Secuencia << ";" << Resultados[i].planta2 << ";" << Resultados[i].tipo_camion << ";" << Resultados[i].camion_id << ";" << sectores[k] << ";" << estados[j] << ";" << setprecision(NDEC) << Resultados[i].carga2[j][k] << ";" << setprecision(0) << sep << ";" << Resultados[i].costo0 + Resultados[i].costo1 << ";" << Resultados[i].ClasifCamion << ";" << FEEDC << ";" << endl;
                }
                    
            }       // end carga2
        }
       
    }
    
    return s.str();
}

//cuenta el número de cajas generadas
string Graph::PrintCuadratura(vector<Edge>& Edges, vector<Node>& Nodes, vector<Producto>& Prod)
{
    stringstream s;
    s << setiosflags(ios_base::fixed);
    
    for(unsigned int k = 0; k < V; k++)
    {
        string code_destino = Nodes[k].get_cod();
        for(unsigned int m=0; m<Prod.size(); m++)
        {
            list<pairCC>::iterator j;
            double sumP = 0;
            for(j = adjb[k].begin(); j != adjb[k].end(); ++j)
            {
                sumP += Edges[j->edge].Cajas_producto(Prod[m].get_code(), Nodes, Prod);
            }
            if(sumP > 0)
                s << code_destino << ";" << Prod[m].get_code() << ";" << setprecision(NDEC) << sumP << ";" << endl;
        }       // end for m
        
    }   // end for k
    return s.str();
}
 
 
#endif


