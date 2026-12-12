#include <mutex>
#include <print>
#include <thread>

int main() {
    std::mutex luces;
    std::mutex sonido;
    const auto ensaya_ana = [&luces, &sonido] {
        const std::lock_guard a{luces};
        std::println("Ana tiene las luces");
        const std::lock_guard b{sonido};
        std::println("Ana tiene también el sonido");
    };
    const auto ensaya_luis = [&luces, &sonido] {
        const std::lock_guard b{sonido};
        std::println("Luis tiene el sonido");
        const std::lock_guard a{luces};
        std::println("Luis tiene también las luces");
    };
    {
        std::jthread ana{ensaya_ana};
        std::jthread luis{ensaya_luis};
    }
    std::println("Fin del ensayo");
}
