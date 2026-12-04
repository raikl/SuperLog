#ifndef AGROSUPER_SALIDA_FINAL_HPP
#define AGROSUPER_SALIDA_FINAL_HPP
// Una sola carpeta fisica: SALIDA_FINAL. Ningun directorio temporal.
// Los archivos intermedios de auditoria y etapas usan prefijos dentro de
// SALIDA_FINAL y se retiran solo despues de comprobar las 28 salidas.
// Ante un error, se CONSERVA SALIDA_FINAL con marca INCOMPLETA:
// ninguna carpeta se borra recursivamente, ni en Mac ni en Windows.
#include <filesystem>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
namespace SalidaFinal {
namespace fs = std::filesystem;
class Sesion {
    fs::path destino_;
    bool publicada_ = false;
public:
    explicit Sesion(const std::string& ruta) {
        const fs::path p(ruta);
        if(p.filename() != "SALIDA_FINAL")
            throw std::runtime_error("La salida debe llamarse exactamente SALIDA_FINAL");
        destino_=fs::absolute(p).lexically_normal();
        std::error_code ec;
        // El directorio padre debe existir, para no generar carpetas extra.
        if(!fs::is_directory(destino_.parent_path()))
            throw std::runtime_error("No existe carpeta padre para SALIDA_FINAL: "+destino_.parent_path().string());
        std::ofstream marcador((destino_/"_EJECUCION_INCOMPLETA.txt").string(),std::ios::binary);
        if(!marcador) {
            fs::remove(destino_,ec);
            throw std::runtime_error("No se puede marcar la ejecucion como incompleta");
        }
        marcador<<"AGROSUPER: EJECUCION EN CURSO. NO UTILIZAR SALIDAS.\n";
    }
    Sesion(const Sesion&) = delete;
    Sesion& operator=(const Sesion&) = delete;
    ~Sesion() noexcept = default;
    // La carpeta de una corrida fallida permanece marcada como INCOMPLETA.
    // No borrar recursivamente: cualquier limpieza debe ser manual y verificada.

    std::string DirectorioTrabajo() const { return destino_.string(); }
    std::string Destino() const { return destino_.string(); }
    void Publicar(const std::vector<std::string>& originales) {
        if(publicada_)throw std::runtime_error("SALIDA_FINAL ya fue publicada");
        std::vector<std::string> nombres=originales;
        nombres.push_back("InfactibilidadesCamionesBolsa.txt");
        const std::set<std::string> conjunto(nombres.begin(),nombres.end());
        if(nombres.size()!=28 || conjunto.size()!=28)
            throw std::runtime_error("Esquema incorrecto: se esperan exactamente 28 salidas");
        // Comprobar los 28 completos antes de retirar cualquier auditoria.
        for(const auto& n:nombres) {
            const fs::path archivo=destino_/n;
            std::error_code ec;
            if(!fs::is_regular_file(archivo,ec) || ec || fs::file_size(archivo,ec)==0 || ec)
                throw std::runtime_error("Salida ausente o vacia: "+n);
        }
        // Quitar SOLO archivos auxiliares. No hay subcarpetas.
        for(const auto& entry:fs::directory_iterator(destino_)) {
            if(!entry.is_regular_file())
                throw std::runtime_error("Directorio inesperado dentro de SALIDA_FINAL: "+entry.path().string());
            const auto nombre=entry.path().filename().string();
            if(conjunto.find(nombre)==conjunto.end() && nombre!="_EJECUCION_INCOMPLETA.txt") {
                std::error_code ec;
                if(!fs::remove(entry.path(),ec) || ec)
                    throw std::runtime_error("No se pudo limpiar archivo auxiliar: "+nombre);
            }
        }
        std::size_t encontrados=0;
        for(const auto& entry:fs::directory_iterator(destino_)) {
            const auto nombre=entry.path().filename().string();
            if(nombre=="_EJECUCION_INCOMPLETA.txt")continue;
            if(!entry.is_regular_file() || conjunto.count(nombre)==0)
                throw std::runtime_error("Archivo inesperado en SALIDA_FINAL: "+nombre);
            ++encontrados;
        }
        if(encontrados!=28)throw std::runtime_error("SALIDA_FINAL no contiene exactamente 28 TXT");
        std::error_code ec;
        if(!fs::remove(destino_/"_EJECUCION_INCOMPLETA.txt",ec) || ec)
            throw std::runtime_error("No se pudo retirar marca de ejecucion incompleta");
        publicada_=true;
    }
};
} // namespace SalidaFinal
#endif
