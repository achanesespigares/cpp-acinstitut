#include <print>

int main() {
    int a{1};
    int b{2};
    a = b;
    b = a;
    std::println("{} {}", a, b);
    int c{1};
    int d{2};
    int copia{c};
    c = d;
    d = copia;
    std::println("{} {}", c, d);
}
