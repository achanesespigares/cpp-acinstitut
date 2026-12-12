consteval int butacas(int filas, int por_fila) {
    return filas * por_fila;
}

int main() {
    constexpr int aforo = butacas(20, 12);
    int filas = 15;
    const int otro = butacas(filas, 12);
    return aforo + otro;
}
