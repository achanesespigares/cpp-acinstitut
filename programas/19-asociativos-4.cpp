#include <print>
#include <string>
#include <unordered_map>

int main() {
    std::unordered_map<std::string, int> entradas;
    entradas["Luis"] = 2;
    entradas["Ana"] = 1;
    entradas["Marta"] = 4;
    for (const auto& [nombre, n] : entradas) {
        std::println("{}: {}", nombre, n);
    }
}
