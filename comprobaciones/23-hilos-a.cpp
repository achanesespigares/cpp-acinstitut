#include <mutex>
#include <print>
#include <thread>

// La sección 3 con un millón de ventas por hilo: con el cerrojo no se pierde ninguna.
int main() {
    int vendidas = 0;
    std::mutex taquilla;
    const auto vender = [&vendidas, &taquilla] {
        for (int i = 0; i < 1'000'000; i++) {
            const std::lock_guard turno{taquilla};
            vendidas++;
        }
    };
    {
        std::jthread ana{vender};
        std::jthread luis{vender};
    }
    std::println("Vendidas: {}", vendidas);
}
