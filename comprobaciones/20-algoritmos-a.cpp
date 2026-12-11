#include <algorithm>
#include <array>
#include <numeric>
#include <print>
#include <ranges>
#include <string>
#include <vector>

struct Espectador {
    std::string nombre;
    int entradas;
};

int main() {
    const std::array<Espectador, 3> sala{{{"Luis", 3}, {"Ana", 1}, {"Marta", 4}}};
    std::println("ejercicio 1: {}", std::ranges::min_element(sala, {}, &Espectador::entradas)->nombre);
    std::vector<Espectador> cuatro{{"Luis", 3}, {"Ana", 1}, {"Marta", 4}, {"Pepe", 2}};
    std::ranges::sort(cuatro, std::ranges::greater{}, &Espectador::entradas);
    for (const auto& e : cuatro) {
        std::print("{} {}, ", e.nombre, e.entradas);
    }
    std::println("");
    const std::vector<int> filas{10, 12, 15, 20, 23, 30};
    std::println("ejercicio 2: {} {} {}", std::ranges::lower_bound(filas, 5) - filas.begin(), std::ranges::lower_bound(filas, 40) - filas.begin(), std::ranges::binary_search(filas, 21));
    std::vector<int> v3{3, 1, 3, 2, 1};
    v3.erase(std::ranges::unique(v3).begin(), v3.end());
    std::println("ejercicio 3: {}", v3);
    const std::vector<int> e{1, 4, 2, 5, 3, 6};
    std::println("ejercicio 4: {}", std::ranges::count_if(e, [](int x) { return x % 2 == 0; }));
    std::print("ejercicio 5:");
    for (const int n : e | std::views::filter([](int x) { return x > 2; }) | std::views::take(3) | std::views::transform([](int x) { return x * 2; })) {
        std::print(" {}", n);
    }
    std::println("");
    for (int t = 1; t <= 2; t++) {
        int llamadas = 0;
        const auto mas_de_dos = [&llamadas](int x) { llamadas++; return x > 2; };
        for (const int n : e | std::views::filter(mas_de_dos) | std::views::take(t)) {
            std::print("{} ", n);
        }
        std::println("take({}): {} llamadas", t, llamadas);
    }
    int llamadas = 0;
    const auto g = e | std::views::filter([&llamadas](int x) { llamadas++; return x > 2; }) | std::ranges::to<std::vector>();
    std::println("to: {} llamadas, {} elementos, capacidad {}", llamadas, g.size(), g.capacity());
    std::println("{} {}", std::ranges::fold_left(g, 0, std::plus{}), std::accumulate(g.begin(), g.end(), 0));
    std::vector<int> w{1, 2, 3, 4, 5, 6};
    std::erase_if(w, [](int x) { return x % 2 == 0; });
    std::println("{} {}", w, std::views::iota(1, 6));
    std::vector<std::string> nombres{"Luis", "Ana", "Luis", "Marta", "Ana"};
    std::ranges::sort(nombres);
    const auto fin = std::ranges::unique(nombres).begin();
    std::println("{} {}", nombres.size(), fin - nombres.begin());
}
