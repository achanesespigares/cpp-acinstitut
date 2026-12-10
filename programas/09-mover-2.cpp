#include <print>
#include <utility>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{new int[n]{}} {}

    Atrezo(Atrezo&& original) noexcept : n_{original.n_}, piezas_{original.piezas_} {
        original.n_ = 0;
        original.piezas_ = nullptr;
    }

    ~Atrezo() {
        delete[] piezas_;
    }

    int tamano() const {
        return n_;
    }

private:
    int n_;
    int* piezas_;
};

int main() {
    Atrezo baul{3};
    Atrezo gira{std::move(baul)};
    std::println("baul: {} piezas", baul.tamano());
    std::println("gira: {} piezas", gira.tamano());
}
