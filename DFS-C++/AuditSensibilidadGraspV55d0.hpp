#ifndef AUDIT_SENSIBILIDAD_GRASP_V55D0_HPP
#define AUDIT_SENSIBILIDAD_GRASP_V55D0_HPP
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>

// Instrumentacion solo diagnostica; sin influencia en GRASP ni el RNG.
namespace V55d0 {
struct Registro {
    int arco, origen, destino, descarga, grupos, iter_base, iter_plan, iter_ejecutadas;
    int mejor_iter;
    double demanda_peq, demanda_kg, demanda_cajas;
    double cuad_peq, cuad_kg, cuad_cajas, severidad_mezcla;
    double segundos_grasp;
    std::string fase;
};
inline std::vector<Registro>& Registros() {
    static std::vector<Registro> registros;
    return registros;
}
inline void Registrar(const Registro& r) { Registros().push_back(r); }
inline void Guardar(const std::string& carpeta) {
    std::ofstream f((carpeta + "/AUDIT_GRASP_REPLICAS_V55d0.csv").c_str());
    f << "arco;filtro_origen;filtro_destino;descarga;grupos;iter_base;iter_plan;iter_ejecutadas;mejor_iter;fase;demanda_peq;demanda_kg;demanda_cajas;cuad_peq;cuad_kg;cuad_cajas;mezcla;segundos_grasp\n";
    f << std::setprecision(14);
    for(const Registro& r : Registros()) {
        f << r.arco << ';' << r.origen << ';' << r.destino << ';' << r.descarga << ';'
          << r.grupos << ';' << r.iter_base << ';' << r.iter_plan << ';' << r.iter_ejecutadas << ';'
          << r.mejor_iter << ';' << r.fase << ';'
          << r.demanda_peq << ';' << r.demanda_kg << ';' << r.demanda_cajas << ';'
          << r.cuad_peq << ';' << r.cuad_kg << ';' << r.cuad_cajas << ';'
          << r.severidad_mezcla << ';' << r.segundos_grasp << '\n';
    }
}
}
#endif
