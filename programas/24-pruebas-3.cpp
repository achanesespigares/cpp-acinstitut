#include <print>
#include <source_location>
#include <string_view>

bool es_bisiesto(int anio) {
    if (anio % 400 == 0) {
        return true;
    }
    if (anio % 100 == 0) {
        return false;
    }
    return anio % 4 == 0;
}

class Pruebas {
public:
    void comprueba(bool bien, std::string_view que,
                   std::source_location donde = std::source_location::current()) {
        if (!bien) {
            std::println("FALLA en la línea {}: {}", donde.line(), que);
            fallos_++;
        }
    }

    int fallos() const {
        return fallos_;
    }

private:
    int fallos_ = 0;
};

int main() {
    Pruebas p;
    p.comprueba(es_bisiesto(2024), "2024 es bisiesto");
    p.comprueba(!es_bisiesto(2023), "2023 no lo es");
    p.comprueba(!es_bisiesto(1900), "1900 no lo es");
    p.comprueba(es_bisiesto(2000), "2000 sí lo es");
    std::println("Fallos: {}", p.fallos());
    return p.fallos() == 0 ? 0 : 1;
}
