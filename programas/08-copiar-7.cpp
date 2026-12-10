#include <print>

class Atrezo {
public:
    explicit Atrezo(int n) : piezas_{new int[n]{}} {}
    Atrezo(const Atrezo&) = delete;
    Atrezo& operator=(const Atrezo&) = delete;

    ~Atrezo() {
        delete[] piezas_;
    }

private:
    int* piezas_;
};

int main() {
    Atrezo baul{4};
    Atrezo gira{baul};
}
