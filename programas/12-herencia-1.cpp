#include <print>
#include <string>
#include <utility>

class Luz {
public:
    explicit Luz(std::string nombre) : nombre_{std::move(nombre)} {
        std::println("  nace la luz {}", nombre_);
    }

    ~Luz() {
        std::println("  muere la luz {}", nombre_);
    }

    const std::string& nombre() const {
        return nombre_;
    }

private:
    std::string nombre_;
};

class Foco : public Luz {
public:
    Foco(std::string nombre, int grados) : Luz{std::move(nombre)}, grados_{grados} {
        std::println("  nace el foco, abierto a {} grados", grados_);
    }

    ~Foco() {
        std::println("  muere el foco");
    }

    int grados() const {
        return grados_;
    }

private:
    int grados_;
};

int main() {
    Foco cenital{"cenital", 30};
    std::println("{}: {} grados", cenital.nombre(), cenital.grados());
}
