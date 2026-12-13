#include <print>
#include <vector>

int primera_por_copia(std::vector<int> filas) {
    return filas[0];
}

int primera_prestada(const std::vector<int>& filas) {
    return filas[0];
}

int main() {
    const std::vector<int> filas{10, 20, 30, 40, 50};
    const int a = primera_por_copia(filas);
    const int b = primera_prestada(filas);
    std::println("{} {}", a, b);
}
