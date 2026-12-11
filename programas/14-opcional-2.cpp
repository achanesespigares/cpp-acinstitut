#include <optional>
#include <print>
#include <string>

int main() {
    std::optional<std::string> suplente;
    std::println("Suplente: {}", suplente.value_or("nadie"));
    suplente = "Marta";
    std::println("Suplente: {}", suplente.value_or("nadie"));
    suplente.reset();
    std::println("¿Hay suplente? {}", suplente.has_value());
}
