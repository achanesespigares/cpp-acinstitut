#include <print>

int main() {
    const int edad{9};
    int precio{20};
    if (edad < 18) {
        precio = 8;
    } else if (edad < 12) {
        precio = 5;
    }
    std::println("{}", precio);
    for (int i{1}; i <= 10; ++i) {
        std::println("7 x {} = {}", i, 7 * i);
    }
    long long n{27};
    int pasos{0};
    while (n != 1) {
        if (n % 2 == 0) {
            n = n / 2;
        } else {
            n = 3 * n + 1;
        }
        pasos += 1;
    }
    std::println("{} pasos", pasos);
    for (int k{2}; k < 1000; ++k) {
        int suma{0};
        for (int d{1}; d < k; ++d) {
            if (k % d == 0) {
                suma += d;
            }
        }
        if (suma == k) {
            std::println("{}", k);
        }
    }
    int a{0}, b{0}, c{0};
    for (int i{0}; i < 5; ++i) { a += 1; }
    for (int i{0}; i <= 5; ++i) { b += 1; }
    for (int i{0}; i < 10; i += 3) { c += 1; }
    std::println("{} {} {}", a, b, c);
}
