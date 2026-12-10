#include <print>

int formas(int actores) {
    return actores * formas(actores - 1);
}

int main() {
    std::println("{}", formas(4));
}
