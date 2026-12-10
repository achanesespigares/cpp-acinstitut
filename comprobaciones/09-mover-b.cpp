#include <algorithm>
#include <print>
#include <utility>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{new int[n]{}} {}
    Atrezo(Atrezo&& original) noexcept : n_{original.n_}, piezas_{original.piezas_} {
        original.n_ = 0;
        original.piezas_ = nullptr;
    }
    Atrezo& operator=(Atrezo&& original) noexcept {
        std::swap(n_, original.n_);
        std::swap(piezas_, original.piezas_);
        return *this;
    }
    ~Atrezo() { delete[] piezas_; }
    int tamano() const { return n_; }
private:
    int n_;
    int* piezas_;
};

int main() {
    Atrezo baul{3};
    Atrezo gira{2};
    gira = std::move(baul);
    std::println("con swap: baul {} · gira {}", baul.tamano(), gira.tamano());
    Atrezo d{Atrezo{4}};
    std::println("d {}", d.tamano());
}
