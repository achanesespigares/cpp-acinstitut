#include <print>
#include <thread>

void ensayar(int escena) {
    const int minutos = escena * 10;
    std::println("Escena {}: {} minutos", escena, minutos);
}

int main() {
    {
        std::jthread ana{ensayar, 1};
        std::jthread luis{ensayar, 2};
    }
    std::println("Fin del ensayo");
}
