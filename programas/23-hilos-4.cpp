#include <atomic>
#include <print>
#include <thread>

int main() {
    std::atomic<int> vendidas{0};
    const auto vender = [&vendidas] {
        vendidas.fetch_add(1);
    };
    {
        std::jthread ana{vender};
        std::jthread luis{vender};
    }
    std::println("Vendidas: {}", vendidas.load());
}
