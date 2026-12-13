#include <print>
#include <vector>

// Cada vez que un vector sin reserve se queda sin sitio, pide un bloque el doble de grande.
int main() {
    std::vector<int> v;
    std::size_t antes = v.capacity();
    int pedidos = 0;
    for (int i = 0; i < 100; i++) {
        v.push_back(i);
        if (v.capacity() != antes) {
            antes = v.capacity();
            pedidos++;
            std::println("capacidad {} ({} bytes)", antes, antes * sizeof(int));
        }
    }
    std::println("{} bloques para 100 números", pedidos);
}
