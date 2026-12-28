#include <numeric>
#include <print>
#include <string>

struct Funcion {
    std::string obra;
    int dia;
    double precio;
};

class Sala {
public:
    Sala(int aforo) : aforo_{aforo < 0 ? 0 : aforo}, vendidas_{0} {}
    bool vender(int n) {
        if (n < 0 || vendidas_ + n > aforo_) {
            return false;
        }
        vendidas_ += n;
        return true;
    }
    bool devolver(int n) {
        if (n < 0 || n > vendidas_) {
            return false;
        }
        vendidas_ -= n;
        return true;
    }
    bool llena() const { return vendidas_ == aforo_; }
    int libres() const { return aforo_ - vendidas_; }
private:
    int aforo_;
    int vendidas_;
};

class Fraccion {
public:
    Fraccion(int p, int q) {
        const int d{std::gcd(p, q)};
        const int signo{q < 0 ? -1 : 1};
        p_ = signo * p / d;
        q_ = signo * q / d;
    }
    void escribir() const {
        std::println("{}/{}", p_, q_);
    }
private:
    int p_;
    int q_;
};

struct S1 { char a; double b; char c; };
struct S2 { double b; char a; char c; };

int main() {
    const Funcion f{"Fuenteovejuna", 14, 18.5};
    std::println("{}, día {}: {} euros", f.obra, f.dia, f.precio);
    Sala s{10};
    const bool a{s.vender(10)};
    const bool b{s.llena()};
    const bool c{s.devolver(11)};
    const bool d{s.devolver(4)};
    std::println("{} {} {} {}", a, b, c, d);
    std::println("{}", s.libres());
    const Sala rara{-10};
    std::println("rara: {}", rara.libres());
    std::println("{} {}", sizeof(S1), sizeof(S2));
    Fraccion{6, -8}.escribir();
    Fraccion{-6, -8}.escribir();
}
