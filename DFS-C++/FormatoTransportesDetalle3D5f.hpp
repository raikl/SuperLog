#ifndef AGROSUPER_FORMATO_TRANSPORTES_DETALLE_3D5F_HPP
#define AGROSUPER_FORMATO_TRANSPORTES_DETALLE_3D5F_HPP
// Formato SAP historico: 18 columnas, seguidas por el ';' final.
// Solo normaliza delimitadores vacios sobrantes/faltantes, sin alterar
// ID, nodos, horarios, marcas, ni ningun valor de carga.
// Se ejecuta en el propio generador C++; no requiere posprocesamiento.
#include <string>
#include <vector>
#include <sstream>
#include <stdexcept>
namespace FormatoTransportesDetalle3D5f {
static const size_t COLUMNAS_CON_DELIMITADOR_FINAL = 19;
static std::vector<std::string> Partir(const std::string& linea) {
    std::vector<std::string> v;
    std::istringstream s(linea);
    std::string campo;
    while(std::getline(s,campo,';')) {
        if(!campo.empty() && campo[campo.size()-1]=='\r')campo.pop_back();
        v.push_back(campo);
    }
    if(!linea.empty() && linea[linea.size()-1]==';')v.push_back("");
    return v;
}
static std::string Unir(const std::vector<std::string>& v) {
    std::ostringstream s;
    for(size_t i=0;i<v.size();++i) {if(i)s<<';';s<<v[i];}
    return s.str();
}
static void VerificarCabecera(const std::string& linea) {
    const std::vector<std::string> c=Partir(linea);
    if(c.size()!=COLUMNAS_CON_DELIMITADOR_FINAL || c[0]!="CorrCamion" ||
       c[1]!="Nodo" || c[17]!="Vacun" || !c[18].empty())
        throw std::runtime_error("3D5f: cabecera historica de transportes-detalle incompatible");
}
static std::string NormalizarFila(const std::string& linea) {
    std::vector<std::string> c=Partir(linea);
    if(c.size()<2 || c[0].empty() || c[1].empty())
        throw std::runtime_error("3D5f: registro incompleto en transportes-detalle");
    // No borrar jamas un dato fuera del esquema: en ese caso abortar la publicacion.
    if(c.size()>COLUMNAS_CON_DELIMITADOR_FINAL) {
        for(size_t i=COLUMNAS_CON_DELIMITADOR_FINAL;i<c.size();++i)
            if(!c[i].empty())
                throw std::runtime_error("3D5f: contenido adicional en transportes-detalle");
    }
    if(c.size()>=COLUMNAS_CON_DELIMITADOR_FINAL && !c[18].empty())
        throw std::runtime_error("3D5f: columna final inesperada en transportes-detalle");
    c.resize(COLUMNAS_CON_DELIMITADOR_FINAL,"");
    return Unir(c);
}
} // namespace FormatoTransportesDetalle3D5f
#endif
