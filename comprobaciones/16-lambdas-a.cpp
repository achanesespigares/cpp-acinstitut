// Capítulo 16 · comprobaciones de los apartados 4 a 7 y del solucionario
#include <algorithm>
#include <functional>
#include <optional>
#include <print>
#include <string>
#include <variant>
#include <vector>

int main() {
    const int minimo = 100;
    int vendidas = 0;
    const std::string nombre{"Ana"};
    const auto sin_nada = [](int x) { return x * 2; };
    const auto copia = [minimo](int x) { return x >= minimo; };
    const auto referencia = [&vendidas](int n) { vendidas += n; };
    const auto texto = [nombre]() { return nombre; };
    std::println("4. [] {} · [minimo] {} · [&vendidas] {} · [nombre] {}", sizeof(sin_nada), sizeof(copia), sizeof(referencia), sizeof(texto));
    int contador = 0;
    auto cuenta = [contador]() mutable { return ++contador; };
    cuenta();
    cuenta();
    std::println("6. mutable: {} y fuera {}", cuenta(), contador);
    std::variant<int, std::string> entrada = "anfiteatro";
    std::visit([](const auto& valor) { std::println("6. visit: {}", valor); }, entrada);
    entrada = 12;
    std::visit([](const auto& valor) { std::println("6. visit: {}", valor); }, entrada);
    const std::optional<std::size_t> puesto = 1;
    std::println("6. transform: {}", puesto.transform([](std::size_t p) { return p + 1; }).value_or(0));
    std::function<int(int)> efecto = [](int x) { return x * 2; };
    std::print("7. function: {}", efecto(21));
    efecto = [minimo](int x) { return x + minimo; };
    std::println(" y luego {} · {} bytes", efecto(1), sizeof(efecto));
    // ejercicios
    const auto triple = [](int x) { return x * 3; };
    std::println("ej1 {}", triple(triple(2)));
    std::vector<std::string> reparto{"Marta", "Luis", "Ana"};
    std::ranges::sort(reparto, [](const std::string& a, const std::string& b) { return a.size() > b.size(); });
    std::println("ej2 {}", reparto);
    int precio = 20;
    const auto subir = [precio]() { return precio + 5; };
    const auto subir_ref = [&precio]() { return precio + 5; };
    precio = 30;
    std::println("ej3 {} {}", subir(), subir_ref());
    const std::size_t n = 3;
    const auto largos = std::ranges::count_if(reparto, [n](const std::string& s) { return s.size() > n; });
    std::println("ej4 {}", largos);
    int a = 1;
    int b = 2;
    const auto x1 = [a, b]() { return a + b; };
    const auto x2 = [&a, &b]() { return a + b; };
    const auto x3 = [a, &b]() { return a + b; };
    std::println("ej5 {} {} {}", sizeof(x1), sizeof(x2), sizeof(x3));
    int vueltas = 0;
    auto paso = [vueltas]() mutable { return ++vueltas; };
    std::print("ej7 {}", paso());
    auto otro = paso;
    std::print(" {}", paso());
    std::println(" {} · otro {}", vueltas, otro());
}
