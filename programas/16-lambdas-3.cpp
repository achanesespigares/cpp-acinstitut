#include <print>

int main() {
    int vendidas = 0;
    const auto vender = [&vendidas](int entradas) {
        vendidas += entradas;
    };
    vender(3);
    vender(2);
    std::println("Vendidas: {}", vendidas);
}
