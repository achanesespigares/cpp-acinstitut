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

class Teatro {
public:
    Teatro() : grande_{"Grande"}, estudio_{"Estudio"} {
        std::println("Abre el teatro");
    }

    ~Teatro() {
        std::println("Cierra el teatro");
    }

private:
    Sala grande_;
    Sala estudio_;
};

int main() {
    Teatro liceo;
}
