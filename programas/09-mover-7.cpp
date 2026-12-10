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

int main() {
    const Foco primero{1};
    Foco otro{std::move(primero)};
    std::println("foco {}", otro.numero());
}
