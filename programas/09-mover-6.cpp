#include <print>
#include <utility>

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

Foco preparar() {
    Foco f{9};
    return std::move(f);
}

int main() {
    Foco h{preparar()};
    std::println("foco {}", h.numero());
}
