#include <print>
#include <string>
#include <vector>

struct Actor {
    std::string nombre;
    std::vector<int> funciones;
};

int main() {
    Actor ana{"Ana", {12, 13}};
    Actor suplente{ana};
    suplente.nombre = "Ana, la suplente";
    suplente.funciones.push_back(14);
    std::println("{}: {}", ana.nombre, ana.funciones);
    std::println("{}: {}", suplente.nombre, suplente.funciones);
}
