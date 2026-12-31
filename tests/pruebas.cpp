#include "apuntes/buscador.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

namespace fs = std::filesystem;
std::size_t comprobaciones = 0;

void exigir(bool correcto, std::string_view nombre) {
    if (!correcto) throw std::runtime_error("Falló: " + std::string(nombre));
    ++comprobaciones;
}

class CarpetaTemporal {
public:
    CarpetaTemporal() {
        const auto sello = std::chrono::steady_clock::now().time_since_epoch().count();
        ruta_ = fs::temp_directory_path() / ("busca-apuntes-prueba-" + std::to_string(sello));
        if (!fs::create_directory(ruta_)) throw std::runtime_error("No se creó la carpeta de prueba.");
    }

    ~CarpetaTemporal() {
        std::error_code error;
        fs::remove_all(ruta_, error);
    }

    const fs::path& ruta() const { return ruta_; }

private:
    fs::path ruta_;
};

void escribir(const fs::path& ruta, std::string_view datos) {
    std::ofstream archivo(ruta, std::ios::binary);
    archivo << datos;
    archivo.close();
    if (!archivo) throw std::runtime_error("No se pudo escribir un caso de prueba.");
}

}  // namespace

int main() {
    try {
        const CarpetaTemporal temporal;
        const auto& raiz = temporal.ruta();
        fs::create_directory(raiz / "sub");
        escribir(raiz / "a.TXT", "\xef\xbb\xbf" "CAFÉ y caña.\r\nCafé.\r\n");
        escribir(raiz / "sub/b.md", "La caña crece.\ncafé y café.\n");
        escribir(raiz / "c.md", "La cana es distinta de la caña.\n");
        escribir(raiz / "vacio.md", "");
        escribir(raiz / "ignorado.pdf", "Café café café.");
        escribir(raiz / fs::path(u8"árbol.MD"), std::string(180, 'x') + " recursión "
                 + std::string(200, 'y') + '\n');
        escribir(raiz / "mal_utf8.txt", "cafe\xff" "colas\n");
        std::error_code error_enlace;
        fs::create_symlink(raiz / "a.TXT", raiz / "enlace.md", error_enlace);

        const apuntes::Catalogo catalogo(raiz);
        const apuntes::Indice indice(catalogo);
        exigir(catalogo.archivos().size() == 6, "subcarpetas, extensiones y enlaces");
        const auto cafe = indice.buscar("CaFé", 20);
        exigir(cafe.size() == 3 && cafe[0].archivo == "a.TXT" && cafe[1].archivo == "sub/b.md",
               "mayúsculas, tildes y orden de desempate");
        exigir(cafe[0].linea == 1 && cafe[0].fragmento == "CAFÉ y caña.",
               "BOM, CRLF, línea y texto original");
        exigir(cafe[0].coincidencias == 2 && cafe[1].coincidencias == 2 && cafe[2].coincidencias == 1,
               "frecuencia de cada nota");
        exigir(indice.buscar("CAÑA", 20).size() == 3 && indice.buscar("cana", 20).size() == 1,
               "ñ compuesta, ñ descompuesta y n");
        exigir(indice.buscar("cafe cafe caña") == indice.buscar("caña café"), "términos únicos");
        const auto dos_terminos = indice.buscar("CAÑA café");
        exigir(dos_terminos.size() == 2 && dos_terminos[1].linea == 1 &&
               dos_terminos[1].coincidencias == 3, "intersección en líneas diferentes");
        exigir(indice.buscar("recursion").front().archivo == "árbol.MD", "ruta y consulta UTF-8");
        const auto extracto = indice.buscar("recursión").front().fragmento;
        exigir(extracto.starts_with("…") && extracto.ends_with("…") &&
               extracto.find("recursión") != std::string::npos, "fragmento centrado en la coincidencia");
        exigir(indice.buscar("cafe colas").size() == 1, "separación de bytes UTF-8 inválidos");
        exigir(indice.buscar("???").empty() && indice.buscar("astronomía").empty(), "consulta vacía o ausente");
        exigir(indice.buscar("cafÉ", 1).size() == 1 && indice.buscar("café", 0).empty(), "límite");
        for (const auto* consulta : {"cafe", "CAÑA", "cafe caña", "CAFE cafe", "cafe colas",
                                     "cana", "recursión", "CAFE desconocido", ""}) {
            exigir(indice.buscar(consulta, 20) == apuntes::buscar_lineal(catalogo, consulta, 20),
                   "coincidencia del recorrido y el índice");
        }

        const auto vacia = raiz / "sin-notas";
        fs::create_directory(vacia);
        const apuntes::Catalogo catalogo_vacio(vacia);
        exigir(apuntes::Indice(catalogo_vacio).buscar("café").empty(), "carpeta vacía");

        bool fallo_esperado = false;
        try {
            const apuntes::Catalogo inexistente(raiz / "inexistente");
        } catch (const std::runtime_error&) {
            fallo_esperado = true;
        }
        exigir(fallo_esperado, "error para una carpeta inexistente");
        std::cout << comprobaciones << " comprobaciones superadas.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
