constexpr int fila(int i) {
    const int filas[5]{10, 12, 15, 20, 23};
    return filas[i];
}

int main() {
    constexpr int sexta = fila(5);
    return sexta;
}
