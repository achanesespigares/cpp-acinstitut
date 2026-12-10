#include <print>

int main() {
    const int aforo{200};
    const int votos{130};
    if (votos > aforo / 2) {
        std::println("Final feliz");
    } else {
        std::println("Final triste");
    }
    std::println("Cae el telón");
}
