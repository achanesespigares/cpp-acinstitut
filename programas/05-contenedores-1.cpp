#include <print>
#include <vector>

int main() {
    const std::vector<int> entradas{120, 95, 140};
    std::println("{} noches", entradas.size());
    std::println("La segunda noche: {}", entradas[1]);
    int total{0};
    for (const int n : entradas) {
        total += n;
    }
    std::println("En total, {}", total);
}
