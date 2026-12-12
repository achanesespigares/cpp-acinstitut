#include <mutex>
#include <print>
#include <thread>

int main() {
    int vendidas = 0;
    std::mutex taquilla;
    const auto vender = [&vendidas, &taquilla] {
        const std::lock_guard turno{taquilla};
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
