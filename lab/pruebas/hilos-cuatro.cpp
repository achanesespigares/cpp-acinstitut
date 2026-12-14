#include <mutex>
#include <print>
#include <thread>
#include <vector>

int main() {
    long total = 0;
    std::mutex m;
    std::vector<std::thread> hilos;
    for (int h = 0; h < 4; ++h) {
        hilos.emplace_back([&total, &m, h] {
            std::lock_guard g{m};
            total += h;
        });
    }
    for (auto& t : hilos) {
        t.join();
    }
    std::println("Total: {}", total);
}
