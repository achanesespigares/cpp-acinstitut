// Capítulo 15 · comprobaciones de los apartados 4 a 6 y del solucionario
#include <optional>
#include <print>
#include <stdexcept>
#include <string>
#include <utility>

class Luces {
public:
    explicit Luces(std::string zona) : zona_{std::move(zona)} {}
    ~Luces() {
        std::println("  Se apagan las luces: {}", zona_);
    }

private:
    std::string zona_;
};

class Pieza {
public:
    explicit Pieza(std::string nombre) : nombre_{std::move(nombre)} {
        std::println("  nace {}", nombre_);
    }
    ~Pieza() {
        std::println("  muere {}", nombre_);
    }

private:
    std::string nombre_;
};

class Decorado {
public:
    Decorado() {
        std::println("  cuerpo de Decorado");
        throw std::runtime_error("se rompe");
    }
    ~Decorado() {
        std::println("  muere Decorado");
    }

private:
    Pieza fondo_{"fondo"};
    Pieza puerta_{"puerta"};
};

class SinEntradas : public std::runtime_error {
public:
    explicit SinEntradas(int quedan)
        : std::runtime_error{"solo quedan " + std::to_string(quedan)}, quedan_{quedan} {}
    int quedan() const {
        return quedan_;
    }

private:
    int quedan_;
};

void lanza() {
    throw std::runtime_error("x");
}

void tres() {
    const Luces a{"a"};
    const Luces b{"b"};
    const Luces c{"c"};
    throw std::runtime_error("cae");
}

std::optional<int> vender(int quedan, int pedidas) {
    if (pedidas > quedan) {
        return std::nullopt;
    }
    return quedan - pedidas;
}

int main() {
    std::println("ej1:");
    try {
        std::println("  A");
        lanza();
        std::println("  B");
    } catch (const std::runtime_error&) {
        std::println("  C");
    }
    std::println("  D");
    std::println("ej2:");
    try {
        tres();
    } catch (const std::exception&) {
    }
    std::println("ej4:");
    try {
        throw std::out_of_range("fuera");
    } catch (std::exception e) {
        std::println("  por valor: {}", e.what());
    }
    std::println("ej5: {} {}", vender(10, 4).value_or(-1), vender(6, 8).has_value());
    std::println("ej6:");
    try {
        Decorado d;
    } catch (const std::exception& e) {
        std::println("  recogida: {}", e.what());
    }
    std::println("ej7:");
    try {
        try {
            throw std::out_of_range("fuera");
        } catch (const std::exception&) {
            throw;
        }
    } catch (const std::out_of_range& e) {
        std::println("  throw;  → out_of_range ({})", e.what());
    } catch (const std::exception& e) {
        std::println("  throw;  → exception ({})", e.what());
    }
    try {
        try {
            throw std::out_of_range("fuera");
        } catch (const std::exception& e) {
            throw e;
        }
    } catch (const std::out_of_range& e) {
        std::println("  throw e → out_of_range ({})", e.what());
    } catch (const std::exception& e) {
        std::println("  throw e → exception ({})", e.what());
    }
    std::println("6:");
    try {
        throw SinEntradas{3};
    } catch (const SinEntradas& e) {
        std::println("  {} · quedan() = {}", e.what(), e.quedan());
    }
    try {
        try {
            throw SinEntradas{0};
        } catch (...) {
            std::println("  catch (...) limpia y relanza");
            throw;
        }
    } catch (const std::runtime_error& e) {
        std::println("  arriba, como runtime_error: {}", e.what());
    }
}
