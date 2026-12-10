#include <print>
#include <string>

int main() {
    auto entero = 7;
    auto real = 7.0;
    auto letra = '7';
    auto texto = std::string{"7"};
    std::println("{} {} {} {}", entero, real, letra, texto);
}
