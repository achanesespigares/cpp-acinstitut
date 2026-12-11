#include <print>
#include <vector>

int main() {
    std::vector<int> notas{7, 9};
    int& primera = notas[0];
    std::println("primera: {}", primera);
    notas.push_back(6);
    std::println("notas: {}", notas);
}
