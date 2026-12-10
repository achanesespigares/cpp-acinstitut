#include <print>
#include <utility>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{new int[n]{}} {}

    Atrezo& operator=(Atrezo&& original) noexcept {
        if (this == &original) {
            return *this;
        }
        delete[] piezas_;
        n_ = original.n_;
        piezas_ = original.piezas_;
        original.n_ = 0;
        original.piezas_ = nullptr;
        return *this;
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
    Atrezo gira{2};
    gira = std::move(baul);
    std::println("baul: {} piezas", baul.tamano());
    std::println("gira: {} piezas", gira.tamano());
}
