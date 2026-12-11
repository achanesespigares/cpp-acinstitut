#include <algorithm>
#include <print>

struct Color {
    int rojo;
    int verde;
    int azul;

    Color& operator+=(const Color& otro) {
        rojo = std::min(rojo + otro.rojo, 255);
        verde = std::min(verde + otro.verde, 255);
        azul = std::min(azul + otro.azul, 255);
        return *this;
    }
};

Color operator+(Color a, const Color& b) {
    a += b;
    return a;
}

int main() {
    Color escena{0, 0, 0};
    escena += Color{255, 0, 0};
    escena += Color{0, 0, 255};
    const Color blanco = escena + Color{0, 255, 0};
    std::println("escena: {} {} {}", escena.rojo, escena.verde, escena.azul);
    std::println("blanco: {} {} {}", blanco.rojo, blanco.verde, blanco.azul);
}
