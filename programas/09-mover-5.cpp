#include <print>
#include <string>
#include <utility>
#include <vector>

struct Actor {
    std::string nombre;
    std::vector<int> funciones;
};

int main() {
    Actor ana{"Ana Martínez Ruiz", {12, 13}};
    Actor gira{std::move(ana)};
    std::println("ana: [{}] {}", ana.nombre, ana.funciones);
    std::println("gira: [{}] {}", gira.nombre, gira.funciones);
}
