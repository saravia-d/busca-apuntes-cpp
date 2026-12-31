#include "apuntes/buscador.hpp"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace apuntes {
namespace {

namespace fs = std::filesystem;

std::string nombre_utf8(const fs::path& ruta) {
    const auto texto = ruta.generic_u8string();
    return {texto.begin(), texto.end()};
}

bool es_continuacion(char c) {
    return (static_cast<unsigned char>(c) & 0xc0) == 0x80;
}

// Los bytes inválidos separan tokens y siempre dejan avanzar el cursor.
char32_t leer_utf8(std::string_view texto, std::size_t& i) {
    const auto inicio = static_cast<unsigned char>(texto[i++]);
    if (inicio < 0x80) return inicio;

    std::size_t largo = 0;
    char32_t valor = 0;
    char32_t minimo = 0;
    if (inicio >= 0xc2 && inicio <= 0xdf) {
        largo = 1;
        valor = inicio & 0x1f;
        minimo = 0x80;
    } else if (inicio >= 0xe0 && inicio <= 0xef) {
        largo = 2;
        valor = inicio & 0x0f;
        minimo = 0x800;
    } else if (inicio >= 0xf0 && inicio <= 0xf4) {
        largo = 3;
        valor = inicio & 0x07;
        minimo = 0x10000;
    } else {
        return U'\ufffd';
    }

    if (largo > texto.size() - i) return U'\ufffd';
    for (std::size_t k = 0; k < largo; ++k) {
        if (!es_continuacion(texto[i + k])) return U'\ufffd';
        valor = (valor << 6) | (static_cast<unsigned char>(texto[i + k]) & 0x3f);
    }
    if (valor < minimo || valor > 0x10ffff || (valor >= 0xd800 && valor <= 0xdfff)) {
        return U'\ufffd';
    }
    i += largo;
    return valor;
}

char letra_ascii(char32_t c) {
    if (c >= U'A' && c <= U'Z') return static_cast<char>(c + U'a' - U'A');
    if ((c >= U'a' && c <= U'z') || (c >= U'0' && c <= U'9')) {
        return static_cast<char>(c);
    }
    switch (c) {
        case U'á': case U'Á': return 'a';
        case U'é': case U'É': return 'e';
        case U'í': case U'Í': return 'i';
        case U'ó': case U'Ó': return 'o';
        case U'ú': case U'Ú': case U'ü': case U'Ü': return 'u';
        default: return '\0';
    }
}

template <typename F>
void por_palabra(std::string_view texto, F registrar) {
    std::string palabra;
    std::size_t comienzo = 0;
    const auto emitir = [&] {
        if (!palabra.empty()) {
            registrar(palabra, comienzo);
            palabra.clear();
        }
    };

    std::size_t i = 0;
    while (i < texto.size()) {
        const auto posicion = i;
        const auto c = leer_utf8(texto, i);
        if (palabra.empty()) comienzo = posicion;

        if (const char letra = letra_ascii(c); letra != '\0') {
            palabra.push_back(letra);
        } else if (c == U'ñ' || c == U'Ñ') {
            palabra += "ñ";
        } else if (c == U'\u0303' && !palabra.empty() && palabra.back() == 'n') {
            palabra.pop_back();
            palabra += "ñ";
        } else if (c != U'\u0301' && c != U'\u0308') {
            emitir();
        }
    }
    emitir();
}

std::vector<std::string> terminos(std::string_view consulta) {
    std::vector<std::string> palabras;
    por_palabra(consulta, [&](const std::string& palabra, std::size_t) { palabras.push_back(palabra); });
    std::sort(palabras.begin(), palabras.end());
    palabras.erase(std::unique(palabras.begin(), palabras.end()), palabras.end());
    return palabras;
}

std::vector<std::string> leer_lineas(const fs::path& ruta) {
    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo) throw std::runtime_error("No se pudo leer " + nombre_utf8(ruta));
    std::vector<std::string> lineas;
    std::string linea;
    while (std::getline(archivo, linea)) {
        if (lineas.empty() && linea.starts_with("\xef\xbb\xbf")) linea.erase(0, 3);
        if (!linea.empty() && linea.back() == '\r') linea.pop_back();
        lineas.push_back(std::move(linea));
    }
    if (archivo.bad() || !archivo.eof()) {
        throw std::runtime_error("Error de lectura en " + nombre_utf8(ruta));
    }
    return lineas;
}

std::string fragmento_de(std::string_view linea, std::size_t posicion) {
    constexpr std::size_t contexto_izquierdo = 42;
    constexpr std::size_t contexto_derecho = 96;
    std::size_t desde = posicion > contexto_izquierdo ? posicion - contexto_izquierdo : 0;
    std::size_t hasta = posicion + std::min(linea.size() - posicion, contexto_derecho);
    while (desde > 0 && es_continuacion(linea[desde])) --desde;
    while (hasta < linea.size() && es_continuacion(linea[hasta])) ++hasta;

    std::string fragmento;
    if (desde != 0) fragmento += "…";
    fragmento += linea.substr(desde, hasta - desde);
    if (hasta < linea.size()) fragmento += "…";
    return fragmento;
}

void completar_ranking(std::vector<Resultado>& resultados, std::size_t limite) {
    std::sort(resultados.begin(), resultados.end(), [](const auto& a, const auto& b) {
        if (a.coincidencias != b.coincidencias) return a.coincidencias > b.coincidencias;
        return a.archivo < b.archivo;
    });
    if (resultados.size() > limite) resultados.resize(limite);
}

bool es_nota(const fs::directory_entry& entrada) {
    if (!fs::is_regular_file(entrada.symlink_status())) return false;
    auto extension = nombre_utf8(entrada.path().extension());
    for (auto& c : extension) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 'a' - 'A');
    }
    return extension == ".txt" || extension == ".md";
}

}  // namespace

Catalogo::Catalogo(const fs::path& raiz) : raiz_(fs::absolute(raiz).lexically_normal()) {
    if (!fs::is_directory(raiz_)) {
        throw std::runtime_error("La ruta debe ser una carpeta existente: " + nombre_utf8(raiz_));
    }
    for (const auto& entrada : fs::recursive_directory_iterator(raiz_)) {
        if (es_nota(entrada)) archivos_.push_back(entrada.path().lexically_relative(raiz_));
    }
    std::sort(archivos_.begin(), archivos_.end());
}

Indice::Indice(const Catalogo& catalogo) {
    notas_.reserve(catalogo.archivos().size());
    for (const auto& archivo : catalogo.archivos()) {
        const std::size_t id = notas_.size();
        notas_.push_back({nombre_utf8(archivo), leer_lineas(catalogo.raiz() / archivo)});
        const auto& lineas = notas_.back().lineas;
        for (std::size_t i = 0; i < lineas.size(); ++i) {
            por_palabra(lineas[i], [&](const std::string& palabra, std::size_t columna) {
                auto& entradas = vocabulario_[palabra];
                if (entradas.empty() || entradas.back().nota != id) {
                    entradas.push_back({id, 1, i, columna});
                } else {
                    ++entradas.back().frecuencia;
                }
            });
        }
    }
}

std::vector<Resultado> Indice::buscar(std::string_view consulta, std::size_t limite) const {
    const auto palabras = terminos(consulta);
    if (palabras.empty() || limite == 0) return {};
    std::vector<const std::vector<Aparicion>*> listas;
    listas.reserve(palabras.size());
    for (const auto& palabra : palabras) {
        const auto encontrada = vocabulario_.find(palabra);
        if (encontrada == vocabulario_.end()) return {};
        listas.push_back(&encontrada->second);
    }
    std::sort(listas.begin(), listas.end(), [](const auto* a, const auto* b) {
        return a->size() < b->size();
    });

    auto candidatas = *listas.front();
    for (std::size_t i = 1; i < listas.size() && !candidatas.empty(); ++i) {
        // Cada lista está ordenada por nota. La intersección conserva ese orden.
        const auto& siguiente = *listas[i];
        auto otra = siguiente.begin();
        auto salida = candidatas.begin();
        for (auto candidata : candidatas) {
            while (otra != siguiente.end() && otra->nota < candidata.nota) ++otra;
            if (otra == siguiente.end()) break;
            if (otra->nota != candidata.nota) continue;
            candidata.frecuencia += otra->frecuencia;
            if (std::pair{otra->linea, otra->columna} < std::pair{candidata.linea, candidata.columna}) {
                candidata.linea = otra->linea;
                candidata.columna = otra->columna;
            }
            *salida++ = candidata;
        }
        candidatas.erase(salida, candidatas.end());
    }

    std::vector<Resultado> resultados;
    resultados.reserve(candidatas.size());
    for (const auto& candidata : candidatas) {
        const auto& nota = notas_[candidata.nota];
        resultados.push_back({nota.nombre, candidata.linea + 1, candidata.frecuencia,
                               fragmento_de(nota.lineas[candidata.linea], candidata.columna)});
    }
    completar_ranking(resultados, limite);
    return resultados;
}

std::vector<Resultado> buscar_lineal(const Catalogo& catalogo, std::string_view consulta,
                                    std::size_t limite) {
    const auto palabras = terminos(consulta);
    if (palabras.empty() || limite == 0) return {};

    std::unordered_map<std::string, std::size_t> frecuencias;
    for (const auto& palabra : palabras) frecuencias.emplace(palabra, 0);

    std::vector<Resultado> resultados;
    for (const auto& archivo : catalogo.archivos()) {
        for (auto& entrada : frecuencias) entrada.second = 0;
        const auto lineas = leer_lineas(catalogo.raiz() / archivo);
        std::size_t total = 0;
        std::size_t presentes = 0;
        std::size_t primera_linea = 0;
        std::size_t primera_columna = 0;
        for (std::size_t i = 0; i < lineas.size(); ++i) {
            por_palabra(lineas[i], [&](const std::string& palabra, std::size_t columna) {
                const auto encontrada = frecuencias.find(palabra);
                if (encontrada == frecuencias.end()) return;
                if (total++ == 0) {
                    primera_linea = i;
                    primera_columna = columna;
                }
                if (encontrada->second++ == 0) ++presentes;
            });
        }
        if (presentes == palabras.size()) {
            resultados.push_back({nombre_utf8(archivo), primera_linea + 1, total,
                                  fragmento_de(lineas[primera_linea], primera_columna)});
        }
    }
    completar_ranking(resultados, limite);
    return resultados;
}

}  // namespace apuntes
