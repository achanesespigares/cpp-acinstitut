#include <print>
#include <string>
#include <variant>

int main() {
    std::variant<int, std::string> sitio = 12;
    if (std::holds_alternative<int>(sitio)) {
        std::println("Butaca {}", std::get<int>(sitio));
    }
    sitio = "anfiteatro";
    if (std::holds_alternative<std::string>(sitio)) {
        std::println("Zona {}", std::get<std::string>(sitio));
    }
    std::println("Ocupa {} bytes", sizeof(sitio));
}
