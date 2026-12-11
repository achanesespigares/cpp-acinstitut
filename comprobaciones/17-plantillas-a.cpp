// Capítulo 17 · comprobaciones de las secciones 4 a 7 y del solucionario
#include <array>
#include <compare>
#include <print>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

template <typename T>
T mayor(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

template <typename T>
T menor(const T& a, const T& b) {
    if (b < a) {
        return b;
    }
    return a;
}

template <typename T>
class Pila {
public:
    void poner(T cosa) {
        cosas_.push_back(std::move(cosa));
    }
    T quitar() {
        T arriba = std::move(cosas_.back());
        cosas_.pop_back();
        return arriba;
    }
    bool vacia() const {
        return cosas_.empty();
    }

private:
    std::vector<T> cosas_;
};

template <typename T, std::size_t N>
T sumar(const std::array<T, N>& datos) {
    T total{};
    for (const T& x : datos) {
        total += x;
    }
    return total;
}

auto mayor2(const auto& a, const auto& b) {
    return a < b ? b : a;
}

template <typename T>
void describir(const T& x) {
    if constexpr (std::is_integral_v<T>) {
        std::println("  {} es un entero", x);
    } else {
        std::println("  {} no es un entero", x);
    }
}

struct Color {
    int rojo;
    int verde;
    int azul;
    auto operator<=>(const Color&) const = default;
    bool operator==(const Color&) const = default;
};

int main() {
    std::println("4. Pila<int> {} bytes · Pila<std::string> {} bytes", sizeof(Pila<int>), sizeof(Pila<std::string>));
    std::println("5. sumar {} {} · array<int, 3> {} bytes · array<int, 4> {} bytes", sumar(std::array<int, 3>{1, 2, 3}),
                 sumar(std::array<int, 4>{1, 2, 3, 4}), sizeof(std::array<int, 3>), sizeof(std::array<int, 4>));
    const auto r = mayor2(3, 7.5);
    std::println("6. mayor2(3, 7.5) = {} · double: {}", r, std::is_same_v<decltype(r), const double>);
    describir(7);
    describir(7.5);
    describir(std::string{"hola"});
    std::println("ej1 {} {} {}", mayor(3, 9), mayor('a', 'B'), mayor(std::string{"Ana"}, std::string{"ana"}));
    std::println("ej2 {} {}", mayor<double>(20, 17.5), mayor(20.0, 17.5));
    std::println("ej3 {} {}", menor(3, 9), menor(std::string{"Luis"}, std::string{"Ana"}));
    Pila<int> numeros;
    numeros.poner(1);
    numeros.poner(2);
    numeros.poner(3);
    std::print("ej5");
    while (!numeros.vacia()) {
        std::print(" {}", numeros.quitar());
    }
    std::println("");
    const Color c = mayor(Color{255, 0, 0}, Color{0, 0, 255});
    std::println("ej6 {} {} {}", c.rojo, c.verde, c.azul);
    std::println("ej8 {}", sumar(std::array<std::string, 3>{"a", "b", "c"}));
}
