#include <print>
#include <vector>

class Foco {
public:
    explicit Foco(int n) : n_{n} {}

    Foco(const Foco& original) : n_{original.n_} {
        std::println("  copia del foco {}", n_);
    }

    Foco(Foco&& original) noexcept : n_{original.n_} {
        std::println("  se lleva el foco {}", n_);
    }

    int numero() const {
        return n_;
    }

private:
    int n_;
};

void revisar(Foco f) {
    std::println("Reviso el foco {}", f.numero());
}

int main() {
    const Foco primero{1};
    revisar(primero);
    std::vector<Foco> focos;
    focos.push_back(primero);
    focos.push_back(Foco{2});
    focos.push_back(Foco{3});
    std::println("{} focos", focos.size());
}
