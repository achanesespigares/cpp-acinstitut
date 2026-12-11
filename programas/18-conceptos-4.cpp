#include <concepts>
#include <print>

void describir(std::integral auto x) {
    std::println("{} es un entero", x);
}

void describir(std::floating_point auto x) {
    std::println("{} es un real", x);
}

int main() {
    describir(7);
    describir(7.5);
    describir('a');
}
