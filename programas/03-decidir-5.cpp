#include <print>

int main() {
    const int x{50};
    if (1 < x < 10) {
        std::println("{} está entre 1 y 10", x);
    }
}
