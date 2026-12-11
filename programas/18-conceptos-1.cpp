#include <concepts>
#include <print>

template <std::totally_ordered T>
T mayor(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

struct Color {
    int rojo;
    int verde;
    int azul;
};

int main() {
    const Color rojo{255, 0, 0};
    const Color azul{0, 0, 255};
    const Color c = mayor(rojo, azul);
    std::println("{} {} {}", c.rojo, c.verde, c.azul);
}
