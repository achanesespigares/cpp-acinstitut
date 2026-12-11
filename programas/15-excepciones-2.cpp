#include <print>
#include <stdexcept>
#include <string>
#include <utility>

class Luces {
public:
    explicit Luces(std::string zona) : zona_{std::move(zona)} {
        std::println("Se encienden las luces: {}", zona_);
    }
    ~Luces() {
        std::println("Se apagan las luces: {}", zona_);
    }

private:
    std::string zona_;
};

void escena(int numero) {
    if (numero == 2) {
        throw std::runtime_error("se ha caído un decorado");
    }
    std::println("Escena {}: bien", numero);
}

void funcion() {
    const Luces sala{"la sala"};
    const Luces escenario{"el escenario"};
    for (int numero = 1; numero <= 3; ++numero) {
        escena(numero);
    }
    std::println("Fin de la función");
}

int main() {
    try {
        funcion();
    } catch (const std::runtime_error& e) {
        std::println("Accidente: {}", e.what());
    }
    std::println("El teatro sigue abierto");
}
