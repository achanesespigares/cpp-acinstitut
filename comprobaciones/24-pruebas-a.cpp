#include <chrono>
#include <print>

// La versión arreglada comparada con la de la biblioteca, año a año, de 1 a 9999.
bool es_bisiesto(int anio) {
    if (anio % 400 == 0) {
        return true;
    }
    if (anio % 100 == 0) {
        return false;
    }
    return anio % 4 == 0;
}

int main() {
    int distintos = 0;
    for (int anio = 1; anio <= 9999; anio++) {
        if (es_bisiesto(anio) != std::chrono::year{anio}.is_leap()) {
            distintos++;
        }
    }
    std::println("Años en los que no coinciden: {}", distintos);
}
