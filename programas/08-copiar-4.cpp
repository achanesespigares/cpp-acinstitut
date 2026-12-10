#include <algorithm>
#include <print>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{new int[n]{}} {}

    Atrezo(const Atrezo& original) : n_{original.n_}, piezas_{new int[original.n_]{}} {
        std::copy_n(original.piezas_, n_, piezas_);
    }

    Atrezo& operator=(const Atrezo& original) {
        if (this == &original) {
            return *this;
        }
        delete[] piezas_;
        n_ = original.n_;
        piezas_ = new int[n_]{};
        std::copy_n(original.piezas_, n_, piezas_);
        return *this;
    }

    ~Atrezo() {
        delete[] piezas_;
    }

    void poner(int i, int pieza) {
        piezas_[i] = pieza;
    }

    int ver(int i) const {
        return piezas_[i];
    }

private:
    int n_;
    int* piezas_;
};

int main() {
    Atrezo baul{3};
    baul.poner(0, 7);
    Atrezo gira{2};
    gira = baul;
    std::println("gira: {}", gira.ver(0));
}
