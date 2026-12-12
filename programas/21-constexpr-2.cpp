constexpr int butacas(int filas, int por_fila) {
    return filas * por_fila;
}

static_assert(butacas(20, 12) == 250, "el aforo no es 250");

int main() {
}
