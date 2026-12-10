#include <print>
#include <vector>

class Atrezo {
public:
    explicit Atrezo(int n) : piezas_(n) {}

    void poner(int i, int pieza) {
        piezas_[i] = pieza;
    }

    int ver(int i) const {
        return piezas_[i];
    }

private:
    std::vector<int> piezas_;
};

int main() {
    Atrezo baul{3};
    baul.poner(0, 7);
    Atrezo gira{baul};
    gira.poner(0, 9);
    std::println("baul: {}", baul.ver(0));
    std::println("gira: {}", gira.ver(0));
}
