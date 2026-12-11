#include <memory>
#include <print>
#include <utility>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{std::make_unique<int[]>(n)} {}

    void poner(int i, int pieza) {
        piezas_[i] = pieza;
    }

    int ver(int i) const {
        return piezas_[i];
    }

    bool lleno() const {
        return piezas_ != nullptr;
    }

private:
    int n_;
    std::unique_ptr<int[]> piezas_;
};

int main() {
    Atrezo baul{3};
    baul.poner(0, 7);
    Atrezo gira{std::move(baul)};
    std::println("¿baul tiene baúl? {}", baul.lleno());
    std::println("gira: {}", gira.ver(0));
}
