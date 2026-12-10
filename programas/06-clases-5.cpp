#include <print>

class Sala {
public:
    Sala(int aforo) : aforo_{aforo}, vendidas_{0} {}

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

int main() {
    const Sala estudio{40};
    std::println("Quedan {}", estudio.libres());
    estudio.vender(10);
}
