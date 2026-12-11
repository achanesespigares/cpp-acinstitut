#include <algorithm>
#include <print>

struct Color {
    int rojo;
    int verde;
    int azul;
};

Color operator+(const Color& a, const Color& b) {
    Color mezcla{};
    mezcla.rojo = std::min(a.rojo + b.rojo, 255);
    mezcla.verde = std::min(a.verde + b.verde, 255);
    mezcla.azul = std::min(a.azul + b.azul, 255);
    return mezcla;
}

int main() {
    const Color rojo{255, 0, 0};
    const Color verde{0, 255, 0};
    const Color amarillo = rojo + verde;
    std::println("amarillo: {} {} {}", amarillo.rojo, amarillo.verde, amarillo.azul);
}
