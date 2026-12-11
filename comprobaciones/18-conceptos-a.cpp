#include <concepts>
#include <print>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
void describir(std::integral auto x) { std::println("{} es un entero", x); }
void describir(std::floating_point auto x) { std::println("{} es un real", x); }
void tipo(std::integral auto) { std::println("entero"); }
void tipo(std::signed_integral auto) { std::println("entero con signo"); }
template <typename T> concept Sumable = requires(const T& a, const T& b) { a + b; };
struct Color { int rojo; int verde; int azul; };
int main() {
    describir(7L); describir(2.5f); describir(true);
    tipo(7); tipo(7u); tipo('a');
    std::println("{} {} {} {} {}", std::totally_ordered<int>, std::totally_ordered<std::string>, std::totally_ordered<std::vector<int>>, std::totally_ordered<Color>, std::totally_ordered<bool>);
    std::println("{} {}", Sumable<std::string>, Sumable<Color>);
    std::vector<double> v{3.0, std::nan(""), 1.0, 2.0};
    std::ranges::sort(v);
    std::println("{}", v);
}
