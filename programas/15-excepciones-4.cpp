#include <print>
#include <stdexcept>
#include <string>
#include <vector>

int main() {
    const std::vector<std::string> reparto{"Ana", "Luis"};
    try {
        std::println("El quinto es {}", reparto.at(4));
    } catch (const std::exception& e) {
        std::println("Algo ha fallado: {}", e.what());
    }
}
