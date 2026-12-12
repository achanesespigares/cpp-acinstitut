#include <array>
#include <print>

constexpr std::array<int, 10> primeros_primos() {
    std::array<int, 10> primos{};
    int n = 0;
    for (int c = 2; n < 10; c++) {
        bool es_primo = true;
        for (int d = 2; d * d <= c; d++) {
            if (c % d == 0) {
                es_primo = false;
            }
        }
        if (es_primo) {
            primos[n] = c;
            n++;
        }
    }
    return primos;
}

int main() {
    constexpr auto primos = primeros_primos();
    static_assert(primos[9] == 29);
    std::println("{}", primos);
}
