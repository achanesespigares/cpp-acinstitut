#include <atomic>
#include <print>
#include <semaphore>
#include <thread>

int main() {
    std::binary_semaphore turno{0};
    std::atomic<int> listo{0};
    auto tarea = [&turno, &listo] {
        listo.store(1);
        turno.release();
    };
    std::jthread ayudante{tarea};
    turno.acquire();
    std::println("listo = {}", listo.load());
}
