#ifndef AGROSUPER_CAMIONES_BOLSA_TARIFAS_HPP
#define AGROSUPER_CAMIONES_BOLSA_TARIFAS_HPP

// Tabla unica de costos por arco para seleccion de ruta e indicadores.
// Se lee desde el exportCPP efectivo; NO se asumen costos desde el grafo MIP.
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace BolsaTarifas {

static const char* const TIPO_BOLSA = "26P";
typedef std::tuple<std::string,std::string,std::string> Clave;
typedef std::map<Clave,double> Tabla;

static std::string CompactarTipo(std::string s) {
    s.erase(std::remove_if(s.begin(),s.end(),[](char c){return c==' ' || c=='\t';}),s.end());
    return s;
}

static Tabla Leer(const ImportPython& datos) {
    Tabla precios;
    size_t nro=0;
    for(const std::string& linea:datos.lineas()) {
        ++nro;
        if(linea.compare(0,7,"dataCV:")!=0)continue;
        const std::vector<std::string> c=BolsaEntradaV1::Separar(linea.substr(7),';');
        if(c.size()<4)throw std::runtime_error("BOLSA TARIFAS: dataCV incompleto en linea "+std::to_string(nro));
        const std::string tipo=CompactarTipo(c[2]);
        if(tipo!=TIPO_BOLSA)continue;
        const Clave k(BolsaEntradaV1::Recortar(c[0]),BolsaEntradaV1::Recortar(c[1]),tipo);
        const double precio=BolsaEntradaV1::Numero(c[3],"dataCV linea "+std::to_string(nro));
        if(precio<0)throw std::runtime_error("BOLSA TARIFAS: costo negativo en linea "+std::to_string(nro));
        const Tabla::const_iterator it=precios.find(k);
        if(it!=precios.end() && std::fabs(it->second-precio)>1e-6)
            throw std::runtime_error("BOLSA TARIFAS: costos contradictorios para un mismo arco/tipo");
        precios[k]=precio;
    }
    if(precios.empty())throw std::runtime_error("BOLSA TARIFAS: faltan precios 26P en exportCPP");
    return precios;
}

static bool Precio(const Tabla& tabla,const std::string& origen,
                   const std::string& destino,double& precio) {
    if(origen.size()<3 || destino.size()<3)return false;
    const Tabla::const_iterator it=tabla.find(Clave(origen.substr(2),destino.substr(2),TIPO_BOLSA));
    if(it==tabla.end())return false;
    precio=it->second;
    return true;
}

} // namespace BolsaTarifas
#endif
