#include <algorithm>
#include <array>
#include <print>
#include <string>

struct Espectador {
    std::string nombre;
    int entradas;
};

int main() {
    const std::array<Espectador, 3> sala{{{"Luis", 3}, {"Ana", 1}, {"Marta", 4}}};
    const auto mejor = std::ranges::max_element(sala, {}, &Espectador::entradas);
    std::println("{} tiene más: {}", mejor->nombre, mejor->entradas);
    const auto ana = std::ranges::find(sala, "Ana", &Espectador::nombre);
    std::println("Ana tiene {}", ana->entradas);
}
