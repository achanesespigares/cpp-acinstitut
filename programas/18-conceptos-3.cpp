#include <compare>
#include <concepts>
#include <print>

template <typename T>
concept Ordenable = requires(const T& a, const T& b) {
    { a < b } -> std::convertible_to<bool>;
};

template <Ordenable T>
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

    auto operator<=>(const Color&) const = default;
};

int main() {
    const Color rojo{255, 0, 0};
    const Color azul{0, 0, 255};
    const Color c = mayor(rojo, azul);
    std::println("{} {} {}", c.rojo, c.verde, c.azul);
}
