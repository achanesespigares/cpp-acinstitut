#include <condition_variable>
#include <mutex>
#include <print>
#include <queue>
#include <thread>

int main() {
    std::queue<int> cola;
    std::mutex m;
    std::condition_variable hay;
    bool fin = false;
    auto tarea = [&cola, &m, &hay, &fin] {
        for (int i = 1; i <= 3; ++i) {
            std::lock_guard g{m};
            cola.push(i);
            hay.notify_one();
        }
        std::lock_guard g{m};
        fin = true;
        hay.notify_one();
    };
    std::jthread productor{tarea};
    int suma = 0;
    while (true) {
        std::unique_lock g{m};
        hay.wait(g, [&cola, &fin] { return !cola.empty() || fin; });
        if (cola.empty()) {
            break;
        }
        suma += cola.front();
        cola.pop();
    }
    std::println("Suma: {}", suma);
}
