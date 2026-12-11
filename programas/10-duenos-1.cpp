#include <memory>
#include <print>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{std::make_unique<int[]>(n)} {}

    void poner(int i, int pieza) {
        piezas_[i] = pieza;
    }

    int ver(int i) const {
        return piezas_[i];
    }

private:
    int n_;
    std::unique_ptr<int[]> piezas_;
};

int main() {
    Atrezo baul{3};
    baul.poner(0, 7);
    for (int i = 0; i < 3; ++i) {
        std::println("pieza {}: {}", i, baul.ver(i));
    }
}
