#include <print>
#include <thread>

int main() {
    int vendidas = 0;
    const auto vender = [&vendidas] {
        const int leidas = vendidas;
        const int nuevas = leidas + 1;
        vendidas = nuevas;
    };
    {
        std::jthread ana{vender};
        std::jthread luis{vender};
    }
    std::println("Vendidas: {}", vendidas);
}
