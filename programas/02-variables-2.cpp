#include <print>

int main() {
    int puntos{10};
    puntos = puntos + 2;
    puntos += 5;
    std::println("{}", puntos);
}
