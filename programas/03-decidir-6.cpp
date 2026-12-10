#include <print>

int main() {
    int fallos{8};
    int ensayos{0};
    while (fallos > 0) {
        fallos = fallos / 2;
        ensayos += 1;
    }
    std::println("{} ensayos", ensayos);
}
