#include <print>
#include <string>

class Sala {
public:
    explicit Sala(std::string nombre) : nombre_{nombre} {
        std::println("{}: enciendo las luces", nombre_);
    }

    ~Sala() {
        std::println("{}: apago las luces", nombre_);
    }

private:
    std::string nombre_;
};

int main() {
    Sala grande{"Grande"};
    {
        Sala estudio{"Estudio"};
        std::println("Función en el estudio");
    }
    std::println("Función en la grande");
}
