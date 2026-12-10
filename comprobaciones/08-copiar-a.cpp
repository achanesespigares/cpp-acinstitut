#include <algorithm>
#include <print>
#include <string>
#include <utility>
#include <vector>

struct Actor {
    std::string nombre;
    std::vector<int> funciones;
};

class Foco {
public:
    explicit Foco(int n) : n_{n} {}
    Foco(const Foco& otro) : n_{otro.n_} { std::println("  copia {}", n_); }
private:
    int n_;
};

void revisar(Foco f) { (void)f; }
void mirar(const Foco& f) { (void)f; }

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{new int[n]{}} {}
    Atrezo(const Atrezo& otro) : n_{otro.n_}, piezas_{new int[otro.n_]} {
        std::copy_n(otro.piezas_, n_, piezas_);
    }
    Atrezo& operator=(Atrezo otro) {
        std::swap(n_, otro.n_);
        std::swap(piezas_, otro.piezas_);
        return *this;
    }
    ~Atrezo() { delete[] piezas_; }
    void poner(int i, int p) { piezas_[i] = p; }
    int ver(int i) const { return piezas_[i]; }
private:
    int n_;
    int* piezas_;
};

int main() {
    Actor a{"Ana", {1}};
    Actor b{a};
    b.funciones[0] = 5;
    std::println("{} {}", a.funciones[0], b.funciones[0]);
    std::println("con reserve:");
    {
        const Foco primero{1};
        revisar(primero);
        std::vector<Foco> focos;
        focos.reserve(3);
        focos.push_back(primero);
        focos.push_back(Foco{2});
        focos.push_back(Foco{3});
    }
    std::println("con reserve y const&:");
    {
        const Foco primero{1};
        mirar(primero);
        std::vector<Foco> focos;
        focos.reserve(3);
        focos.push_back(primero);
        focos.push_back(Foco{2});
        focos.push_back(Foco{3});
    }
    const std::vector<int> v1(3), v2{3}, v3(3, 7), v4{3, 7};
    std::println("{} {} {} {}", v1, v2, v3, v4);
    Atrezo x{3};
    x.poner(0, 7);
    Atrezo y{2};
    y = x;
    x = x;
    y.poner(0, 9);
    std::println("x {} y {}", x.ver(0), y.ver(0));
}
