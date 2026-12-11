#include <optional>
#include <print>
#include <string>
#include <vector>

std::optional<std::size_t> buscar(const std::vector<std::string>& reparto, const std::string& nombre) {
    for (std::size_t i = 0; i < reparto.size(); ++i) {
        if (reparto[i] == nombre) {
            return i;
        }
    }
    return std::nullopt;
}

int main() {
    const std::vector<std::string> reparto{"Ana", "Luis", "Marta"};
    const std::optional<std::size_t> luis = buscar(reparto, "Luis");
    const std::optional<std::size_t> pepe = buscar(reparto, "Pepe");
    if (luis) {
        std::println("Luis está en el puesto {}", *luis);
    }
    if (!pepe) {
        std::println("Pepe no está en el reparto");
    }
}
