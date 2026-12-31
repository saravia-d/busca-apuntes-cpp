#include "apuntes/buscador.hpp"
#include "herramientas.hpp"

#include <charconv>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

constexpr std::string_view ayuda =
    "Busca Apuntes · Buscador local en UTF-8\n\n"
    "  busca-apuntes buscar CARPETA \"CONSULTA\" [--lineal]\n"
    "  busca-apuntes sesion CARPETA\n"
    "  busca-apuntes generar-demo CARPETA_NUEVA [CANTIDAD]\n"
    "  busca-apuntes benchmark CARPETA [REPETICIONES]\n"
    "  busca-apuntes --help\n";

#ifdef _WIN32
class ConsolaUtf8 {
public:
    ConsolaUtf8() {
        SetConsoleCP(CP_UTF8);
        SetConsoleOutputCP(CP_UTF8);
    }

    ~ConsolaUtf8() {
        std::cout.flush();
        std::cerr.flush();
        if (entrada_ != 0) SetConsoleCP(entrada_);
        if (salida_ != 0) SetConsoleOutputCP(salida_);
    }

private:
    UINT entrada_ = GetConsoleCP();
    UINT salida_ = GetConsoleOutputCP();
};
#endif

std::filesystem::path ruta_utf8(std::string_view texto) {
    return std::filesystem::path(std::u8string(texto.begin(), texto.end()));
}

std::size_t numero_positivo(std::string_view texto) {
    std::size_t valor = 0;
    const auto* fin = texto.data() + texto.size();
    const auto [leido, error] = std::from_chars(texto.data(), fin, valor);
    if (error != std::errc{} || leido != fin || valor == 0) {
        throw std::invalid_argument("Se espera un entero positivo: " + std::string(texto));
    }
    return valor;
}

// Evita presentar secuencias de control de las notas en la terminal.
std::string visible(std::string texto) {
    for (auto& c : texto) {
        const auto byte = static_cast<unsigned char>(c);
        if (byte < 32 || byte == 127) c = ' ';
    }
    return texto;
}

void mostrar(const std::vector<apuntes::Resultado>& resultados) {
    if (resultados.empty()) {
        std::cout << "Sin coincidencias.\n";
        return;
    }
    for (const auto& r : resultados) {
        std::cout << visible(r.archivo) << ':' << r.linea << "  (" << r.coincidencias
                  << " coincidencias)\n  " << visible(r.fragmento) << '\n';
    }
}

int ejecutar(const std::vector<std::string>& argumentos) {
    if (argumentos.empty() || (argumentos.size() == 1 && argumentos.front() == "--help")) {
        std::cout << ayuda;
        return 0;
    }
    const auto& orden = argumentos.front();
    const auto cantidad = argumentos.size();

    if (orden == "buscar" && (cantidad == 3 || (cantidad == 4 && argumentos[3] == "--lineal"))) {
        const apuntes::Catalogo catalogo(ruta_utf8(argumentos[1]));
        const auto& consulta = argumentos[2];
        mostrar(cantidad == 4 ? apuntes::buscar_lineal(catalogo, consulta)
                             : apuntes::Indice(catalogo).buscar(consulta));
    } else if (orden == "sesion" && cantidad == 2) {
        const apuntes::Catalogo catalogo(ruta_utf8(argumentos[1]));
        const apuntes::Indice indice(catalogo);
        std::cout << catalogo.archivos().size() << " apuntes indexados. Escribe /salir para terminar.\n";
        for (std::string consulta; std::cout << "> " && std::getline(std::cin, consulta);) {
            if (consulta == "/salir") break;
            if (!consulta.empty()) mostrar(indice.buscar(consulta));
        }
    } else if (orden == "generar-demo" && (cantidad == 2 || cantidad == 3)) {
        const auto notas = cantidad == 3 ? numero_positivo(argumentos[2]) : 1000;
        apuntes::generar_demo(ruta_utf8(argumentos[1]), notas);
        std::cout << "Demo lista con " << notas << " apuntes sintéticos.\n";
    } else if (orden == "benchmark" && (cantidad == 2 || cantidad == 3)) {
        const auto repeticiones = cantidad == 3 ? numero_positivo(argumentos[2]) : 3;
        const apuntes::Catalogo catalogo(ruta_utf8(argumentos[1]));
        apuntes::benchmark(catalogo, repeticiones, std::cout);
    } else {
        std::cerr << ayuda;
        return 2;
    }
    return 0;
}

}  // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[]) {
    const ConsolaUtf8 consola;
    const auto argumento_utf8 = [](const wchar_t* dato) {
        const auto texto = std::filesystem::path(dato).u8string();
        return std::string(texto.begin(), texto.end());
    };
#else
int main(int argc, char* argv[]) {
    const auto argumento_utf8 = [](const char* dato) { return std::string(dato); };
#endif
    try {
        std::vector<std::string> argumentos;
        argumentos.reserve(static_cast<std::size_t>(argc > 0 ? argc - 1 : 0));
        for (int i = 1; i < argc; ++i) argumentos.push_back(argumento_utf8(argv[i]));
        return ejecutar(argumentos);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << visible(error.what()) << '\n';
        return 1;
    }
}
