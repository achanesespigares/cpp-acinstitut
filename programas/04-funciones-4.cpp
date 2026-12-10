#include <print>

void subir(int& precio) {
    precio = precio + 2;
}

int main() {
    subir(20);
}
