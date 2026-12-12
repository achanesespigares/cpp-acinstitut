#include <array>
#include <print>
#include <vector>

constexpr int butacas(int filas, int por_fila) {
    return filas * por_fila;
}

constexpr int con_iva(int centimos) {
    return centimos * 121 / 100;
}
static_assert(con_iva(100) == 121);
static_assert(con_iva(1000) == 1210);

constexpr long factorial(int n) {
    long r = 1;
    for (int i = 2; i <= n; i++) {
        r *= i;
    }
    return r;
}
static_assert(factorial(10) == 3628800);

constexpr int suma() {
    std::vector<int> v{1, 2, 3};
    int s = 0;
    for (const int x : v) {
        s += x;
    }
    return s;
}
static_assert(suma() == 6);

constexpr int avisa(int x) {
    if (x < 0) {
        std::println("negativo");
        return 0;
    }
    return x;
}
static_assert(avisa(5) == 5);

int main() {
    const int f = 3;
    constexpr int d = butacas(f, 4);
    std::array<int, butacas(3, 4)> sala{};
    static_assert(sala.size() == 12);
    std::array<int, butacas(2, 3)> otra{};
    std::println("{} {} {} {}", d, sala.size(), otra.size(), factorial(20));
}
