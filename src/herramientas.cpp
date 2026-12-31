#include "herramientas.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace apuntes {
namespace {

struct Tema {
    std::string_view carpeta;
    std::string_view titulo;
    std::string_view idea;
    std::string_view ejercicio;
};

constexpr std::array temas{
    Tema{"estructuras", "Listas enlazadas", "Una lista mantiene el orden a través de enlaces entre nodos.",
         "Simula insertar y borrar el primer nodo. Revisa memoria y punteros."},
    Tema{"colas", "Colas de prioridad", "Una cola ordena la atención de eventos por su prioridad.",
         "Prueba una secuencia de inserciones con prioridades repetidas."},
    Tema{"grafos", "Grafos y caminos", "Un grafo separa los vértices de sus relaciones.",
         "Compara caminos mínimos cuando las aristas tienen pesos distintos."},
    Tema{"automatas", "Autómatas finitos", "Un autómata cambia de estado al leer un símbolo.",
         "Escribe casos de aceptación y rechazo de una expresión regular."},
    Tema{"bases-datos", "Transacciones SQL", "Una transacción agrupa operaciones que deben completarse juntas.",
         "Verifica que una reserva concurrente conserve sólo una plaza."},
    Tema{"cpp", "Memoria en C++", "La vida útil de un objeto determina cuándo sus recursos están disponibles.",
         "Representa el mismo conjunto mediante un vector y una lista."},
    Tema{"requisitos", "Requisitos de software", "Cada requisito debe poder verificarse con un criterio observable.",
         "Describe los casos de error de una consulta sin resultados."},
    Tema{"recursion", "Recursión y árboles", "La recursión delega un subproblema y termina en un caso base.",
         "Dibuja las llamadas de un recorrido de árbol vacío y de un árbol de tres nodos."},
    Tema{"videojuegos", "Colisión en juegos 2D", "Un ciclo de simulación actualiza posiciones y comprueba colisiones.",
         "Compara el movimiento con y sin un obstáculo en el mapa."},
    Tema{"accesibilidad", "Accesibilidad y reanudación", "Un hito ayuda a recuperar el contexto al volver de una interrupción.",
         "Prueba un recordatorio opcional en un flujo dividido en varias etapas."},
    Tema{"pruebas", "Pruebas de regresión", "Una prueba registra una entrada y el resultado que se espera conservar.",
         "Compara dos implementaciones con archivos vacíos, repetidos y grandes."},
    Tema{"calculo", "Series y aproximaciones", "Una suma parcial permite examinar el comportamiento de una serie.",
         "Compara aproximaciones con cinco y con veinte términos."},
};

constexpr std::array<std::string_view, 7> situaciones{
    "Considera una implementación directa y mide su comportamiento.",
    "Anota los casos que cambian el resultado cuando falta un dato.",
    "Escribe un ejemplo manual antes de evaluar el conjunto completo.",
    "Identifica la entrada, la salida y la condición de corrección.",
    "Comprueba los límites con una entrada pequeña y una entrada que se repite.",
    "Registra qué supuestos se mantienen a lo largo del procedimiento.",
    "Dibuja un paso intermedio y compáralo con el resultado final.",
};

constexpr std::array<std::string_view, 12> consultas{
    "listas", "memoria", "autómatas", "colisión", "regresión", "accesibilidad interrupcion",
    "expresion regular", "caminos mínimos", "transacción reserva", "recursión árbol",
    "casos entrada", "nebulosa criovolcánica",
};

using Reloj = std::chrono::steady_clock;

template <typename F>
auto medir(F calcular) {
    const auto inicio = Reloj::now();
    auto resultado = calcular();
    const auto tiempo = std::chrono::duration<double, std::milli>(Reloj::now() - inicio).count();
    return std::pair{std::move(resultado), tiempo};
}

double percentil(const std::vector<double>& tiempos_ordenados, double fraccion) {
    const double posicion = fraccion * static_cast<double>(tiempos_ordenados.size() - 1);
    const auto inferior = static_cast<std::size_t>(posicion);
    const auto superior = static_cast<std::size_t>(std::ceil(posicion));
    return tiempos_ordenados[inferior] + (posicion - static_cast<double>(inferior)) *
           (tiempos_ordenados[superior] - tiempos_ordenados[inferior]);
}

}  // namespace

void generar_demo(const std::filesystem::path& destino, std::size_t cantidad) {
    if (!std::filesystem::create_directory(destino)) {
        throw std::runtime_error("Usa una carpeta nueva para la demo.");
    }
    for (const auto& tema : temas) {
        std::filesystem::create_directory(destino / tema.carpeta);
    }

    for (std::size_t i = 0; i < cantidad; ++i) {
        const auto& tema = temas[i % temas.size()];
        const auto& relacionado = temas[(i + 1 + i / temas.size() % 5) % temas.size()];
        const auto extension = (i % 4 == 0) ? ".txt" : ".md";
        const auto ruta = destino / tema.carpeta / ("nota-" + std::to_string(100001 + i) + extension);
        std::ofstream archivo(ruta, std::ios::binary);
        archivo << "# " << tema.titulo << " · práctica " << i + 1 << "\n\n"
                << "Nota sintética para la demostración del buscador.\n\n"
                << tema.idea << '\n'
                << situaciones[(i * 5 + 2) % situaciones.size()] << "\n\n"
                << "## Ejercicio\n"
                << tema.ejercicio << '\n'
                << "Tema relacionado: " << relacionado.titulo << ". " << relacionado.idea << "\n\n"
                << "## Verificación\n"
                << situaciones[(i * 3 + 1) % situaciones.size()] << '\n'
                << "Antes de cerrar, registra el resultado y la pregunta pendiente de la práctica "
                << i + 1 << ".\n";
        archivo.close();
        if (!archivo) {
            throw std::runtime_error("Falló la escritura de la demo tras " + std::to_string(i) +
                                     " notas. Los archivos escritos quedaron en la carpeta indicada.");
        }
    }
}

void benchmark(const Catalogo& catalogo, std::size_t repeticiones, std::ostream& reporte) {
    if (catalogo.archivos().empty()) {
        throw std::runtime_error("El benchmark necesita una carpeta con apuntes .txt o .md.");
    }
    if (repeticiones == 0) throw std::invalid_argument("Indica al menos una repetición.");

    std::vector<double> construcciones;
    std::vector<double> tiempos_lineales;
    std::vector<double> tiempos_indice;
    std::size_t vocabulario = 0;
    const auto todos = catalogo.archivos().size();

    for (std::size_t r = 0; r < repeticiones; ++r) {
        auto [indice, construccion] = medir([&] { return Indice(catalogo); });
        construcciones.push_back(construccion);
        vocabulario = indice.palabras_distintas();

        for (std::size_t i = 0; i < consultas.size(); ++i) {
            const auto consulta = consultas[i];
            const auto lineal = [&] {
                return medir([&] { return buscar_lineal(catalogo, consulta, todos); });
            };
            const auto indexada = [&] {
                return medir([&] { return indice.buscar(consulta, todos); });
            };

            // Alterna el orden y compara cada resultado completo, incluido su orden.
            const bool lineal_primero = (r + i) % 2 == 0;
            auto primero = lineal_primero ? lineal() : indexada();
            auto segundo = lineal_primero ? indexada() : lineal();
            if (primero.first != segundo.first) {
                throw std::runtime_error("Los algoritmos discreparon para: " + std::string(consulta));
            }
            tiempos_lineales.push_back(lineal_primero ? primero.second : segundo.second);
            tiempos_indice.push_back(lineal_primero ? segundo.second : primero.second);
        }
    }

    std::sort(construcciones.begin(), construcciones.end());
    std::sort(tiempos_lineales.begin(), tiempos_lineales.end());
    std::sort(tiempos_indice.begin(), tiempos_indice.end());
    const auto costo = percentil(construcciones, 0.50);
    const auto lineal = percentil(tiempos_lineales, 0.50);
    const auto indexada = percentil(tiempos_indice, 0.50);
    reporte << "Apuntes: " << todos << '\n'
            << "Términos distintos del índice: " << vocabulario << '\n'
            << "Consultas: " << consultas.size() << " × " << repeticiones << " repeticiones\n"
            << "Resultados completos idénticos: " << tiempos_lineales.size() << '/'
            << tiempos_lineales.size() << "\n\n"
            << std::fixed << std::setprecision(4)
            << "Construcción del índice (mediana, ms): " << costo << '\n'
            << "Búsqueda lineal (mediana, ms):         " << lineal << '\n'
            << "Búsqueda lineal (p95, ms):             " << percentil(tiempos_lineales, 0.95) << '\n'
            << "Búsqueda indexada (mediana, ms):       " << indexada << '\n'
            << "Búsqueda indexada (p95, ms):           " << percentil(tiempos_indice, 0.95) << '\n';
    if (lineal > indexada) {
        reporte << "Umbral aproximado de amortización: " << std::setprecision(0)
                << std::ceil(costo / (lineal - indexada)) << " consultas\n";
    } else {
        reporte << "El índice no redujo la mediana de búsqueda en esta medición.\n";
    }
}

}  // namespace apuntes
