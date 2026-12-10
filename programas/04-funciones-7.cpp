#include <print>

int main() {
    std::println("Caben {}", aforo(20, 12));
}

int aforo(int filas, int butacas) {
    return filas * butacas;
}
