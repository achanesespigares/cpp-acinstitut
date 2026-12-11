#include <memory>
#include <print>
#include <utility>

class Foco {
public:
    explicit Foco(int n) : n_{n} {}

    ~Foco() {
        std::println("  se apaga el foco {}", n_);
    }

    int numero() const {
        return n_;
    }

private:
    int n_;
};

void revisar(const Foco& f) {
    std::println("Reviso el foco {}", f.numero());
}

void instalar(std::unique_ptr<Foco> f) {
    std::println("Instalo el foco {}", f->numero());
}

int main() {
    auto foco = std::make_unique<Foco>(5);
    revisar(*foco);
    instalar(std::move(foco));
    std::println("¿Queda foco? {}", foco != nullptr);
    std::println("Fin de main");
}
