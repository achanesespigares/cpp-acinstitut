#include <print>

class Sala {
public:
    explicit Sala(int aforo) : aforo_{aforo}, vendidas_{0} {}

    bool vender(int n) {
        if (vendidas_ + n > aforo_) {
            return false;
        }
        vendidas_ += n;
        return true;
    }

    int libres() const {
        return aforo_ - vendidas_;
    }

private:
    int aforo_;
    int vendidas_;
};

void anunciar(const Sala& s) {
    std::println("Quedan {} butacas", s.libres());
}

int main() {
    anunciar(200);
}
