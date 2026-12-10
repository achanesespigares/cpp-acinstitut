#include <print>

class Atrezo {
public:
    explicit Atrezo(int n) : piezas_{new int[n]{}} {}

    ~Atrezo() {
        delete[] piezas_;
    }

private:
    int* piezas_;
};

int main() {
    Atrezo baul{4};
    std::println("El baúl tiene sitio para 4 piezas");
}
