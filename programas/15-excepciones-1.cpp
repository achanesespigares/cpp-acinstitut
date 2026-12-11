#include <print>
#include <stdexcept>

int vender(int quedan, int pedidas) {
    if (pedidas > quedan) {
        throw std::runtime_error("no quedan tantas entradas");
    }
    return quedan - pedidas;
}

int main() {
    try {
        int quedan = vender(10, 4);
        std::println("Quedan {}", quedan);
        quedan = vender(quedan, 8);
        std::println("Quedan {}", quedan);
    } catch (const std::runtime_error& e) {
        std::println("No se puede: {}", e.what());
    }
    std::println("La taquilla sigue abierta");
}
