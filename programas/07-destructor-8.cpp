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
    Atrezo otro{baul};
    std::println("Dos baúles");
}
