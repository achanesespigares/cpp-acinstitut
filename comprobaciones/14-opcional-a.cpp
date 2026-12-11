// Capítulo 14 · comprobaciones de los apartados 5 a 7 y del solucionario
#include <expected>
#include <optional>
#include <print>
#include <string>
#include <variant>
#include <vector>

std::optional<std::size_t> buscar(const std::vector<std::string>& reparto, const std::string& nombre) {
    for (std::size_t i = 0; i < reparto.size(); ++i) {
        if (reparto[i] == nombre) {
            return i;
        }
    }
    return std::nullopt;
}

std::size_t numero(std::size_t puesto) {
    return puesto + 1;
}

std::expected<std::size_t, std::string> encontrar(const std::vector<std::string>& reparto, const std::string& nombre) {
    for (std::size_t i = 0; i < reparto.size(); ++i) {
        if (reparto[i] == nombre) {
            return i;
        }
    }
    return std::unexpected("no está en el reparto: " + nombre);
}

std::optional<int> dividir(int a, int b) {
    if (b == 0) {
        return std::nullopt;
    }
    return a / b;
}

int main() {
    const std::vector<std::string> reparto{"Ana", "Luis", "Marta"};
    std::println("6. transform: Luis {} · Pepe {}", buscar(reparto, "Luis").transform(numero).value_or(0),
                 buscar(reparto, "Pepe").transform(numero).value_or(0));
    auto r = encontrar(reparto, "Pepe");
    if (!r) {
        std::println("   expected: {}", r.error());
    }
    std::println("7. int {} · optional<int> {} · optional<size_t> {} · optional<string> {} · variant<int, string> {} · string {}",
                 sizeof(int), sizeof(std::optional<int>), sizeof(std::optional<std::size_t>),
                 sizeof(std::optional<std::string>), sizeof(std::variant<int, std::string>), sizeof(std::string));
    std::optional<int> a;
    std::optional<int> b = 0;
    std::println("ej1 {} {} {} {}", a.has_value(), b.has_value(), a.value_or(5), b.value_or(5));
    std::println("ej2 {} {}", dividir(7, 0).value_or(0), dividir(7, 2).value_or(0));
    std::size_t menos = -1;
    std::println("ej3 {}", menos);
    std::println("ej4 {} {} {}", sizeof(std::optional<char>), sizeof(std::optional<double>), sizeof(std::variant<char, int>));
    std::variant<int, double, std::string> w = 3;
    std::print("ej5 {}", w.index());
    w = 3.0;
    std::print(" {}", w.index());
    w = "tres";
    std::println(" {}", w.index());
    std::variant<bool, std::string> v = "hola";
    std::println("ej7 {}", v.index());
    std::optional<bool> ob = false;
    std::println("ej8 if (ob) {} · if (*ob) {} · optional<bool> {} bytes", static_cast<bool>(ob), *ob, sizeof(ob));
}
