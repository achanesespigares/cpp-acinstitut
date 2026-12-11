#include <map>
#include <print>
#include <string>

int main() {
    std::map<std::string, int> entradas;
    entradas["Ana"] = 1;
    entradas["Luis"] = 3;
    if (entradas["Pepe"] > 0) {
        std::println("Pepe tiene entradas");
    }
    std::println("{} espectadores", entradas.size());
    if (entradas.contains("Marta")) {
        std::println("Marta tiene entradas");
    }
    std::println("{} espectadores", entradas.size());
}
