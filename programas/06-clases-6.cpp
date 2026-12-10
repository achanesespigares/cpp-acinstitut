#include <print>

struct Butaca {
    char fila;
    int numero;
    char lado;
};

struct Ordenada {
    int numero;
    char fila;
    char lado;
};

int main() {
    Butaca b{'F', 12, 'I'};
    Ordenada o{12, 'F', 'I'};
    std::println("{} bytes y {} bytes", sizeof(b), sizeof(o));
}
