#include <print>
#include <string>

class Sala {
public:
    explicit Sala(std::string nombre) : nombre_{nombre} {}

    ~Sala() {
        std::println("{}: apago las luces", nombre_);
    }

    void ensayar() const {
        std::println("{}: ensayo", nombre_);
    }

private:
    std::string nombre_;
};

int main() {
    Sala{"Prueba"}.ensayar();
    std::println("Siguiente línea");
}
