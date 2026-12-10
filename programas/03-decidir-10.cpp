#include <print>

int main() {
    const int acto{1};
    switch (acto) {
        case 1:
            std::println("Planteamiento");
        case 2:
            std::println("Nudo");
            break;
        case 3:
            std::println("Desenlace");
            break;
        default:
            std::println("Ese acto no existe");
    }
}
