#include <print>

void cambiar(int& a, int& b) {
    const int antes{a};
    a = b;
    b = antes;
}

int main() {
    int ana{3};
    int leo{5};
    cambiar(ana, leo);
    std::println("Ana, camerino {}. Leo, camerino {}", ana, leo);
}
