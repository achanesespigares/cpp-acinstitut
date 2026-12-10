#include <print>

int formas(int actores) {
    if (actores <= 1) {
        return 1;
    }
    return actores * formas(actores - 1);
}

int main() {
    std::println("{} formas de salir a saludar", formas(4));
}
