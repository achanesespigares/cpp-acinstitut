#include <format>
#include <print>

struct Color {
    int rojo;
    int verde;
    int azul;
};

template <>
struct std::formatter<Color> {
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();
    }

    auto format(const Color& c, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "rgb({}, {}, {})", c.rojo, c.verde, c.azul);
    }
};

int main() {
    const Color amarillo{255, 255, 0};
    std::println("La luz es {}", amarillo);
}
