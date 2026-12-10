#include <print>

int aforo(int filas, int butacas) {
    return filas * butacas;
}

int main() {
    const int sala{aforo(20, 12)};
    std::println("Caben {} personas", sala);
}
