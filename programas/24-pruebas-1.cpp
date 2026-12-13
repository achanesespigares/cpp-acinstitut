#include <cassert>
#include <print>

bool es_bisiesto(int anio) {
    return anio % 4 == 0;
}

int main() {
    assert(es_bisiesto(2024));
    assert(!es_bisiesto(2023));
    assert(!es_bisiesto(1900));
    std::println("Todas las pruebas pasan");
}
