#include <atomic>
#include <print>
#include <thread>

int main() {
    std::atomic<int> estado{0};
    auto tarea = [&estado] {
        estado.store(1);
        estado.notify_one();
    };
    std::jthread otro{tarea};
    estado.wait(0);
    std::println("estado = {}", estado.load());
}
