#include <chrono>
#include <print>
#include <stop_token>
#include <thread>

int main() {
    int vueltas = 0;
    auto tarea = [&vueltas](std::stop_token st) {
        while (!st.stop_requested()) {
            ++vueltas;
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    };
    std::jthread trabajador{tarea};
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    trabajador.request_stop();
    trabajador.join();
    std::println("Terminado");
}
