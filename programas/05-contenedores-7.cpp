#include <print>
#include <string>

int main() {
    std::string obra{"Hamlet"};
    std::println("{} letras, {} bytes", obra.size(), sizeof(obra));
    obra += ", príncipe de Dinamarca";
    std::println("{}", obra);
}
