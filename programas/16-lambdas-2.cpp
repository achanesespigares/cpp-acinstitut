#include <algorithm>
#include <print>
#include <vector>

int main() {
    const std::vector<int> aforos{120, 80, 300, 45};
    const int minimo = 100;
    const auto grande = [minimo](int aforo) {
        return aforo >= minimo;
    };
    const auto cuantas = std::ranges::count_if(aforos, grande);
    std::println("{} salas grandes", cuantas);
}
