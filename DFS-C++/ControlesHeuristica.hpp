// AGROSUPER 3D.5g - consolidacion estructural de headers (sin cambios en la heuristica).
// Cada seccion conserva sus namespaces, rutinas y guardas de inclusion originales.
// No reordenar secciones: respetan el orden de dependencias de DFS.cpp.
#pragma once


// ========================================================================
// SECCION: ControlTermicoR4V54d.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_CONTROL_TERMICO_R4_V54D_HPP
#define AGROSUPER_CONTROL_TERMICO_R4_V54D_HPP
// V5.4d: validacion preventiva ANTES de comprometer un pallet adicional R4.
// Opera exclusivamente sobre el camion seleccionado; NO modifica la carga.
// Los dummy -100 ocupan posiciones congeladas por pertenecer a una familia congelada.
// En esta version R4 crea UN pallet por iteracion. No se crean pares atomicos nuevos.
#include <string>
#include <vector>
#include <fstream>
#include <map>
#include <sstream>
namespace V54d {
struct ControlR4 {
    bool valido;
    std::string causa;
    int congeladosAntes, frescosAntes, congeladosDespues, frescosDespues;
    ControlR4():valido(true),congeladosAntes(0),frescosAntes(0),congeladosDespues(0),frescosDespues(0){}
};
inline ControlR4 EvaluarTermico(Camion& camion, bool nuevoCongelado, std::vector<Familia>& familias) {
    ControlR4 r;
    r.congeladosAntes=camion.nPalletsC(familias);
    r.frescosAntes=camion.nPallets()-r.congeladosAntes;
    r.congeladosDespues=r.congeladosAntes+(nuevoCongelado?1:0);
    r.frescosDespues=r.frescosAntes+(nuevoCongelado?0:1);
    if(nuevoCongelado && camion.Fresco1capa) {
        r.valido=false; r.causa="FRESCO_HEREDADO_NO_ADMITE_CONGELADO";
    } else if(nuevoCongelado && camion.get_prev()!=-1 && r.frescosAntes>0) {
        // Control independiente de Fresco1capa: puede estar desactualizado luego de recargas.
        r.valido=false; r.causa="FRESCO_PRESENTE_EN_CAMION_CONTINUANTE";
    } else if(nuevoCongelado && r.congeladosDespues%2 != 0) {
        // R4 inserta pallets individualmente: NO dar por factible una pareja futura.
        r.valido=false; r.causa="CONGELADOS_QUEDARIAN_IMPARES";
    } else if(r.congeladosDespues>0 && r.frescosDespues>0 &&
              (r.congeladosDespues<camion.minPalletsC ||
               (camion.maxPalletsC>=0 && r.congeladosDespues>camion.maxPalletsC))) {
        r.valido=false; r.causa="SEPARADOR_FUERA_DE_RANGO";
    }
    return r;
}
struct IntentoR4 {
    int arco, camion, prev, esCongelado, frescos, congelados;
    std::string resultado;
};
inline std::vector<IntentoR4>& Intentos() {static std::vector<IntentoR4> registros; return registros;}
inline void RegistrarBloqueo(int arco, Camion& camion, bool cong, const ControlR4& r) {
    IntentoR4 a;
    a.arco=arco;a.camion=camion.get_idc();a.prev=camion.get_prev();
    a.esCongelado=cong?1:0;a.frescos=r.frescosAntes;a.congelados=r.congeladosAntes;
    a.resultado=r.causa;Intentos().push_back(a);
}
inline void GuardarBloqueos(const std::string& ioPATH) {
    std::ofstream out((ioPATH+"/AUDIT_R4_BLOQUEOS_V54d.csv").c_str(),std::ios::trunc);
    out<<"arco;camion;prev_edge;intento_congelado;congelados_antes;frescos_antes;motivo\n";
    for(size_t i=0;i<Intentos().size();++i) {
        const IntentoR4& r=Intentos()[i];
        out<<r.arco<<';'<<r.camion<<';'<<r.prev<<';'<<r.esCongelado<<';'
           <<r.congelados<<';'<<r.frescos<<';'<<r.resultado<<'\n';
    }
}
} // namespace V54d
#endif

// ========================================================================
// SECCION: ControlParejaR4V55c.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_CONTROL_PAREJA_R4_V55C_HPP
#define AGROSUPER_CONTROL_PAREJA_R4_V55C_HPP
// V5.5c: R4 puede evaluar UN pallet congelado real + UN dummy -100 de familia 4.
// No acepta estados intermedios con numero impar de posiciones congeladas.
// NO modifica camiones al evaluar. El dummy no lleva cajas ni peso.
#include <vector>
#include <string>
#include <fstream>
namespace V55c {
static const int ID_DUMMY = -100;
static const int FAMILIA_DUMMY = 4;
struct ControlPareja {
    bool valido;
    std::string causa;
    int congeladosAntes, frescosAntes, congeladosDespues, posicionesDespues;
    ControlPareja(): valido(false), congeladosAntes(0), frescosAntes(0), congeladosDespues(0), posicionesDespues(0) {}
};
// pesoReal es el peso del pallet congelado ya construido, no del dummy.
inline ControlPareja EvaluarPareja(Camion& c, double pesoReal,
                                    std::vector<Familia>& fa) {
    ControlPareja r;
    r.posicionesDespues=c.nPallets()+2;
    if(fa.size()<=FAMILIA_DUMMY || !fa[FAMILIA_DUMMY].congelado) {
        r.causa="FAMILIA_DUMMY_NO_CONGELADA";return r;
    }
    for(size_t i=0;i<c.carga.size();++i) {
        int f=c.carga[i].familia;
        if(f<0 || f>=(int)fa.size()) {r.causa="FAMILIA_CAMION_INVALIDA";return r;}
    }
    r.congeladosAntes=c.nPalletsC(fa);
    r.frescosAntes=c.nPallets()-r.congeladosAntes;
    r.congeladosDespues=r.congeladosAntes+2;
    if(c.Fresco1capa) {r.causa="FRESCO_HEREDADO_NO_ADMITE_CONGELADO";return r;}
    if(c.get_prev()!=-1 && r.frescosAntes>0) {
        r.causa="FRESCO_PRESENTE_EN_CAMION_CONTINUANTE";return r;
    }
    if(c.sobreCargaP(2)) {r.causa="SIN_DOS_POSICIONES";return r;}
    if(pesoReal < -1e-8 || c.peso+pesoReal > c.capacK+1e-8) {
        r.causa="PESO_INSUFICIENTE";return r;
    }
    if(r.congeladosDespues%2 != 0) {r.causa="CONGELADOS_IMPARES";return r;}
    if(r.frescosAntes>0 &&
       (r.congeladosDespues<c.minPalletsC ||
        (c.maxPalletsC>=0 && r.congeladosDespues>c.maxPalletsC))) {
        r.causa="SEPARADOR_FUERA_DE_RANGO";return r;
    }
    r.valido=true;r.causa="OK";return r;
}
// Compromiso atomico a nivel de Camion: si algo falla, no altera la carga.
// La estructura cargaP del arco se actualiza por el llamador tras confirmar.
inline bool ComprometerPareja(Camion& camion, Pallet real,
                              std::vector<Familia>& fa) {
    Camion prueba=camion;
    prueba.computePesoOcupacion();
    ControlPareja r=EvaluarPareja(prueba, real.peso, fa);
    if(!r.valido || real.familia<0 || real.familia>=(int)fa.size() ||
       !fa[real.familia].congelado || real.getid_pallet()==ID_DUMMY)
        return false;
    Pallet nuevo=real;
    nuevo.set_camion(prueba.get_idc());
    prueba.carga.push_back(nuevo);
    Pallet dummy(ID_DUMMY,FAMILIA_DUMMY,-1,-1,-1);
    dummy.set_camion(prueba.get_idc());
    prueba.carga.push_back(dummy);
    if(real.familia<(int)prueba.PalletsPorFamilia.size())
        ++prueba.PalletsPorFamilia[real.familia];
    if(FAMILIA_DUMMY<(int)prueba.PalletsPorFamilia.size())
        ++prueba.PalletsPorFamilia[FAMILIA_DUMMY];
    prueba.computePesoOcupacion();
    if(prueba.sobreCargaP(0) || prueba.peso>prueba.capacK+1e-8 ||
       prueba.nPalletsC(fa)%2!=0)
        return false;
    camion=prueba;
    return true;
}
struct Registro {
    int arco, camion, previo, congeladosAntes, frescosAntes, posicionesAntes;
    int idPalletReal;
    double cajas, pesoReal;
    std::string resultado;
};
inline std::vector<Registro>& Eventos() {static std::vector<Registro> x;return x;}
inline void Registrar(int arco, Camion& c, std::vector<Familia>& fa,
                      const std::string& resultado, int idPalletReal=-1,
                      double cajas=0, double peso=0) {
    Registro r;
    r.arco=arco;r.camion=c.get_idc();r.previo=c.get_prev();
    r.posicionesAntes=c.nPallets();r.congeladosAntes=c.nPalletsC(fa);
    r.frescosAntes=r.posicionesAntes-r.congeladosAntes;
    r.idPalletReal=idPalletReal;r.cajas=cajas;r.pesoReal=peso;
    r.resultado=resultado;Eventos().push_back(r);
}
inline void Guardar(const std::string& ruta) {
    std::ofstream out((ruta+"/AUDIT_R4_PAREJAS_V55c.csv").c_str(),std::ios::trunc);
    out<<"arco;camion;prev_edge;posiciones_antes;congelados_antes;frescos_antes;"
          "pallet_real;dummy_id;cajas_originales;peso_real;resultado\n";
    for(size_t i=0;i<Eventos().size();++i) {
        const Registro& r=Eventos()[i];
        out<<r.arco<<';'<<r.camion<<';'<<r.previo<<';'<<r.posicionesAntes<<';'
           <<r.congeladosAntes<<';'<<r.frescosAntes<<';'<<r.idPalletReal<<';'
           <<ID_DUMMY<<';'<<r.cajas<<';'<<r.pesoReal<<';'<<r.resultado<<'\n';
    }
}
} // V55c
#endif

// ========================================================================
// SECCION: ControlDummyV55d0d.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef AGROSUPER_CONTROL_DUMMY_V55D0D_HPP
#define AGROSUPER_CONTROL_DUMMY_V55D0D_HPP
// V5.5d0d: comprobacion defensiva de la invariante global.
// Este archivo se incluye despues de Graph_structDFS.hpp (definiciones Pallet/Camion).
#include <vector>
#include <string>
#include <sstream>
#include <stdexcept>
#include <cmath>
namespace V55d0d {
inline bool DummyVacio(Pallet& p) {
    return p.getid_pallet() != -100 ||
        (p.BC.empty() && std::fabs(p.peso) <= 1e-8 && std::fabs(p.ocupacion) <= 1e-8);
}
inline void ExigirDummiesVaciosUnVector(int arco, const std::string& fase, std::vector<Camion>& cams) {
    for(size_t c=0; c<cams.size(); ++c) {
        for(size_t p=0; p<cams[c].carga.size(); ++p) {
            Pallet& pal=cams[c].carga[p];
            if(!DummyVacio(pal)) {
                std::ostringstream s;
                s << "V5.5d0d ERROR FATAL DUMMY_CON_CAJAS_O_PESO"
                  << " arco=" << arco << " etapa=" << fase
                  << " camion=" << cams[c].get_idc()
                  << " posicion=" << p << " bunches=" << pal.BC.size()
                  << " peso=" << pal.peso << " ocupacion=" << pal.ocupacion;
                throw std::runtime_error(s.str());
            }
        }
    }
}
inline void ExigirDummiesVacios(int arco, const std::string& fase,
                                std::vector<Camion>& primarios, std::vector<Camion>& consolidados) {
    ExigirDummiesVaciosUnVector(arco, fase+"_primarios", primarios);
    ExigirDummiesVaciosUnVector(arco, fase+"_consolidados", consolidados);
}
}
#endif

// ========================================================================
// SECCION: ControlConcentracionV55d2.hpp (origen conservado literalmente salvo includes internos)
// ========================================================================
#ifndef CONTROL_CONCENTRACION_V55D2_HPP
#define CONTROL_CONCENTRACION_V55D2_HPP
#include <cmath>
#include <stdexcept>
namespace V55d2Concentracion {
inline double Umbral(double cajasPorPalletDestino, double fraccion, bool cajasEnteras) {
    if(!(cajasPorPalletDestino>0.0) || !std::isfinite(cajasPorPalletDestino))
        throw std::runtime_error("CPP ERROR FATAL: capacidad producto-destino invalida");
    if(!(fraccion>=0.0) || fraccion>1.0 || !std::isfinite(fraccion))
        throw std::runtime_error("CPP ERROR FATAL: umbral conservador invalido");
    const double n=fraccion*cajasPorPalletDestino;
    return cajasEnteras ? std::ceil(n-1e-9) : n;
}
inline bool Acepta(double cajas, double cpp, double fraccion, bool cajasEnteras) {
    return cajas + 1e-9 >= Umbral(cpp,fraccion,cajasEnteras);
}
}
#endif
