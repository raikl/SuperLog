#ifndef AGROSUPER_AUDITORIA_SIN_ARCHIVOS_HPP
#define AGROSUPER_AUDITORIA_SIN_ARCHIVOS_HPP
// Descartar CSV de DIAGNOSTICO no consumidos por otras etapas.
// Los conteos, conciliaciones y excepciones se siguen calculando normalmente.
// Sin archivos auxiliares para estos reportes en ejecucion de produccion.
#include <ostream>
#include <streambuf>
namespace Agrosuper {
class DescartarBuffer final : public std::streambuf {
protected:
    int_type overflow(int_type c) override { return traits_type::not_eof(c); }
    std::streamsize xsputn(const char*, std::streamsize n) override { return n; }
};
class AuditoriaSinArchivos final : public std::ostream {
    DescartarBuffer buffer_;
public:
    AuditoriaSinArchivos() : std::ostream(nullptr) { rdbuf(&buffer_); }
};
} // namespace Agrosuper
#endif
