#include <print>

class Camerino {
public:
    explicit Camerino(int& llaves) : llaves_{llaves} {
        llaves_ -= 1;
    }

    ~Camerino() {
        llaves_ += 1;
    }

private:
    int& llaves_;
};

void actuar(int& llaves, bool cancelada) {
    Camerino mio{llaves};
    if (cancelada) {
        return;
    }
    std::println("Quedan {} llaves", llaves);
}

int main() {
    int llaves{3};
    actuar(llaves, false);
    actuar(llaves, true);
    std::println("Al final, {} llaves", llaves);
}
