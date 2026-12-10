#include <print>

int main() {
    const int edad{15};
    int precio{20};
    if (edad < 12) {
        precio = 5;
    } else if (edad < 18) {
        precio = 8;
    } else if (edad >= 65) {
        precio = 10;
    }
    std::println("{} euros", precio);
}
