#include <print>
#include <vector>

int main() {
    const std::vector<int> entradas{120, 95, 140};
    std::println("La cuarta noche: {}", entradas.at(3));
}
