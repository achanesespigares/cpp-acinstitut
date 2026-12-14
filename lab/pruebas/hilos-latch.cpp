#include <latch>
#include <print>
#include <thread>
#include <vector>

int main() {
    std::latch listos{3};
    std::vector<int> partes(3);
    std::vector<std::jthread> hilos;
    for (int i = 0; i < 3; ++i) {
        hilos.emplace_back([&listos, &partes, i] {
            partes[i] = (i + 1) * 10;
            listos.count_down();
        });
    }
    listos.wait();
    std::println("{} {} {}", partes[0], partes[1], partes[2]);
}
