#include <print>
#include <string>
#include <vector>

class Sala {
public:
    explicit Sala(std::string nombre) : nombre_{nombre} {}

    ~Sala() {
        std::println("{}: apago las luces", nombre_);
    }

private:
    std::string nombre_;
};

int main() {
    std::vector<Sala> salas;
    salas.reserve(3);
    salas.emplace_back("A");
    salas.emplace_back("B");
    salas.emplace_back("C");
    std::println("Cierra el teatro");
}
