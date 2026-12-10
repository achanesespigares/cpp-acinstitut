#include <print>
#include <string>

void copia(std::string obra) {
    std::println("{}", obra);
}

void prestada(const std::string& obra) {
    std::println("{}", obra);
}

int main() {
    const std::string titulo{"La vida es sueño"};
    copia(titulo);
    prestada(titulo);
}
