#include <map>
#include <print>
#include <string>

int main() {
    std::map<std::string, int> entradas;
    entradas["Luis"] += 2;
    entradas["Ana"] += 1;
    entradas["Luis"] += 1;
    for (const auto& [nombre, n] : entradas) {
        std::println("{}: {}", nombre, n);
    }
}
