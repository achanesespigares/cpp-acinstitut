#include <print>
#include <vector>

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
    std::vector<Atrezo> baules;
    baules.reserve(2);
    baules.push_back(Atrezo{3});
    std::println("{} piezas", baules[0].tamano());
}
