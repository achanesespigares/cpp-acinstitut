#include <print>

void subir(int& precio) {
    precio = precio + 2;
}

int main() {
    int precio{20};
    subir(precio);
    std::println("{} euros", precio);
}
