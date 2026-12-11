#include <print>
#include <string>
#include <variant>
#include <vector>

using Sitio = std::variant<int, std::string>;

struct Anunciar {
    void operator()(int butaca) const {
        std::println("Butaca {}", butaca);
    }
    void operator()(const std::string& zona) const {
        std::println("Zona {}", zona);
    }
};

int main() {
    const std::vector<Sitio> entradas{12, "anfiteatro", 7};
    for (const Sitio& entrada : entradas) {
        std::visit(Anunciar{}, entrada);
    }
}
