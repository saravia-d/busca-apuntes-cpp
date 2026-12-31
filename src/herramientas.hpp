#ifndef APUNTES_HERRAMIENTAS_HPP
#define APUNTES_HERRAMIENTAS_HPP

#include "apuntes/buscador.hpp"

#include <iosfwd>

namespace apuntes {

void generar_demo(const std::filesystem::path& destino, std::size_t cantidad);
void benchmark(const Catalogo& catalogo, std::size_t repeticiones, std::ostream& reporte);

}  // namespace apuntes

#endif
