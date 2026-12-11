#include <compare>
#include <print>

struct Color {
    int rojo;
    int verde;
    int azul;

    bool operator==(const Color&) const = default;
    auto operator<=>(const Color&) const = default;
};

int main() {
    const Color rojo{255, 0, 0};
    const Color verde{0, 255, 0};
    const Color amarillo{255, 255, 0};
    std::println("¿amarillo == {{255, 255, 0}}? {}", amarillo == Color{255, 255, 0});
    std::println("¿amarillo != rojo? {}", amarillo != rojo);
    std::println("¿rojo < verde? {}", rojo < verde);
}
