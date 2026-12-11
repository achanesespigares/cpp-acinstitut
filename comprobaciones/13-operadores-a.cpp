// Capítulo 13 · comprobaciones de los apartados 2 a 7 y del solucionario
#include <algorithm>
#include <compare>
#include <format>
#include <iostream>
#include <print>
#include <set>
#include <vector>

struct Color {
    int rojo;
    int verde;
    int azul;

    bool operator==(const Color&) const = default;
    auto operator<=>(const Color&) const = default;

    Color& operator+=(const Color& otro) {
        rojo = std::min(rojo + otro.rojo, 255);
        verde = std::min(verde + otro.verde, 255);
        azul = std::min(azul + otro.azul, 255);
        return *this;
    }

    explicit operator bool() const {
        return rojo != 0 || verde != 0 || azul != 0;
    }
};

Color operator+(Color a, const Color& b) {
    a += b;
    return a;
}

Color operator-(const Color& a, const Color& b) {
    return Color{std::max(a.rojo - b.rojo, 0), std::max(a.verde - b.verde, 0), std::max(a.azul - b.azul, 0)};
}

template <>
struct std::formatter<Color> {
    constexpr auto parse(std::format_parse_context& ctx) { return ctx.begin(); }
    auto format(const Color& c, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "rgb({}, {}, {})", c.rojo, c.verde, c.azul);
    }
};

std::ostream& operator<<(std::ostream& os, const Color& c) {
    return os << "rgb(" << c.rojo << ", " << c.verde << ", " << c.azul << ")";
}

struct Atenuar {
    int por_ciento;
    Color operator()(const Color& c) const {
        return Color{c.rojo * por_ciento / 100, c.verde * por_ciento / 100, c.azul * por_ciento / 100};
    }
};

int main() {
    const Color rojo{255, 0, 0}, verde{0, 255, 0}, azul{0, 0, 255};
    std::println("1. rojo + verde = {}; + azul = {}", rojo + verde, rojo + verde + azul);
    std::println("   saturación: {}", Color{200, 0, 0} + Color{100, 50, 0});
    std::println("2. == {} · != {} · rojo < verde {} · verde < rojo {}", (rojo + verde) == Color{255, 255, 0},
                 (rojo + verde) != rojo, rojo < verde, verde < rojo);
    std::set<Color> paleta{rojo, verde, azul, rojo};
    std::println("   set: {} colores", paleta.size());
    std::cout << "3. cout: " << azul << '\n';
    Color escena{0, 0, 0};
    escena += rojo;
    escena += azul;
    std::println("4. escena {} · blanco {}", escena, escena + verde);
    Color apagado{0, 0, 0};
    std::println("6. if (apagado): {} · if (rojo): {}", static_cast<bool>(apagado), static_cast<bool>(rojo));
    const Color amarillo{255, 255, 0};
    std::println("7. a la mitad: {}", Atenuar{50}(amarillo));
    // ejercicios
    std::println("ej2 {} · {}", Color{200, 100, 0} + Color{100, 200, 0}, Color{0, 0, 0} + Color{0, 0, 0});
    bool conm = true, asoc = true;
    std::vector<int> v{0, 1, 50, 100, 127, 128, 200, 254, 255};
    for (int x : v) for (int y : v) for (int z : v) {
        Color a{x, y, z}, b{y, z, x}, c{z, x, y};
        conm = conm && (a + b == b + a);
        asoc = asoc && ((a + b) + c == a + (b + c));
    }
    std::println("ej3 conmutativa {} · asociativa {}", conm, asoc);
    std::vector<Color> lista{{0, 255, 0}, {255, 0, 0}, {0, 0, 255}, {0, 255, 255}};
    std::ranges::sort(lista);
    for (const Color& c : lista) std::print("{} ", c);
    std::println("← ej4");
    std::println("ej5 {} · {}", Color{100, 50, 0} - Color{50, 100, 0}, Color{50, 100, 0} - Color{100, 50, 0});
    std::println("ej8 {}", Atenuar{50}(Atenuar{50}(Color{255, 255, 255})));
}
