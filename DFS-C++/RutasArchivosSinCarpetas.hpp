#ifndef AGROSUPER_RUTAS_ARCHIVOS_SIN_CARPETAS_HPP
#define AGROSUPER_RUTAS_ARCHIVOS_SIN_CARPETAS_HPP
// Las etapas mantienen archivos independientes en una sola carpeta fisica:
// SALIDA_FINAL. Cada "directorio" historico se convierte en prefijo de archivo.
// NO se crean directorios de staging, respaldo ni auditoria.
#include <filesystem>
#include <stdexcept>
#include <string>
namespace RutasArchivosSinCarpetas {
inline std::string Prefijo(const std::string& etapa) {
    if(etapa == "SALIDAS_BOLSA_ETAPA3C1") return "__AGRO_C1__";
    if(etapa == "SALIDAS_BOLSA_ETAPA3C2") return "__AGRO_C2__";
    if(etapa == "SALIDAS_BOLSA_FLOTA_EFECTIVA") return "__AGRO_D2__";
    if(etapa == "_STAGING_PUBLICACION_3D3_") return "__AGRO_D3S__";
    if(etapa == "_RESPALDO_PRE_BOLSA_3D3_") return "__AGRO_D3B__";
    if(etapa == "_STAGING_3D5_") return "__AGRO_D5__";
    if(etapa == "SALIDAS_OPERACIONALES_3D5") return "__AGRO_OP__";
    return "";
}
inline bool EsEtapa(const std::string& dir) {
    const auto n=std::filesystem::path(dir).filename().string();
    return n.rfind("__AGRO_",0)==0 && n.size()>=10 && n.substr(n.size()-2)=="__";
}
inline std::string Etapa(const std::string& raiz, const std::string& nombre) {
    const std::string prefijo=Prefijo(nombre);
    if(prefijo.empty()) throw std::runtime_error("AGROSUPER: etapa de archivos no registrada: "+nombre);
    return raiz+"/"+prefijo;
}
inline std::string Archivo(const std::string& dir, const std::string& nombre) {
    if(EsEtapa(dir)) return dir+nombre;
    if(!Prefijo(nombre).empty()) return Etapa(dir,nombre);
    return dir+"/"+nombre;
}
inline void VerificarEtapa(const std::string& alias) {
    if(!EsEtapa(alias) || !std::filesystem::is_directory(std::filesystem::path(alias).parent_path()))
        throw std::runtime_error("AGROSUPER: raiz de etapa no disponible: "+alias);
}
} // namespace
#endif
