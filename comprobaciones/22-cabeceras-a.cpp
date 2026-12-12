#include <print>

// La definición en la «cabecera», marcada inline: aunque varios .cpp la incluyeran,
// el enlazador se quedaría con una sola copia.
inline int butacas(int filas, int por_fila) {
    return filas * por_fila;
}

template <typename T>
T mayor(const T& a, const T& b) {
    return a < b ? b : a;
}

int main() {
    std::println("{} {}", butacas(20, 12), mayor(butacas(20, 12), butacas(8, 10)));
}
