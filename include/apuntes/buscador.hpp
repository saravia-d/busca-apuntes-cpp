#ifndef APUNTES_BUSCADOR_HPP
#define APUNTES_BUSCADOR_HPP

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace apuntes {

struct Resultado {
    std::string archivo;
    std::size_t linea;
    std::size_t coincidencias;
    std::string fragmento;

    bool operator==(const Resultado&) const = default;
};

class Catalogo {
public:
    explicit Catalogo(const std::filesystem::path& raiz);
    const std::filesystem::path& raiz() const noexcept { return raiz_; }
    const std::vector<std::filesystem::path>& archivos() const noexcept { return archivos_; }

private:
    std::filesystem::path raiz_;
    std::vector<std::filesystem::path> archivos_;
};

class Indice {
public:
    explicit Indice(const Catalogo& catalogo);

    std::vector<Resultado> buscar(std::string_view consulta, std::size_t limite = 5) const;
    std::size_t palabras_distintas() const noexcept { return vocabulario_.size(); }

private:
    struct Nota {
        std::string nombre;
        std::vector<std::string> lineas;
    };

    struct Aparicion {
        std::size_t nota;
        std::size_t frecuencia;
        std::size_t linea;
        std::size_t columna;
    };

    std::vector<Nota> notas_;
    std::unordered_map<std::string, std::vector<Aparicion>> vocabulario_;
};

std::vector<Resultado> buscar_lineal(const Catalogo& catalogo, std::string_view consulta,
                                    std::size_t limite = 5);

}  // namespace apuntes

#endif
