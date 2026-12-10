#include <print>

class Foco {
public:
    explicit Foco(int n) : n_{n} {
        std::println("  nace el foco {}", n_);
    }

    Foco(const Foco& original) : n_{original.n_} {
        std::println("  copia del foco {}", n_);
    }

private:
    int n_;
};

Foco encender(int n) {
    return Foco{n};
}

int main() {
    const Foco cenital{encender(5)};
    std::println("Listo");
}
