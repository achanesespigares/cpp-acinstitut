#include <print>
#include <string>
#include <utility>
#include <vector>

#ifndef NOEX
#define NOEX noexcept
#endif
#ifndef RET
#define RET f
#endif

class Foco {
public:
    explicit Foco(int n) : n_{n} {}
    Foco(const Foco& original) : n_{original.n_} { std::println("  copia del foco {}", n_); }
    Foco(Foco&& original) NOEX : n_{original.n_} { std::println("  se lleva el foco {}", n_); }
    int numero() const { return n_; }
private:
    int n_;
};

void revisar(Foco f) { std::println("Reviso el foco {}", f.numero()); }

Foco preparar() {
    Foco f{9};
    return RET;
}

struct Actor {
    std::string nombre;
    std::vector<int> funciones;
};

int main() {
    const Foco primero{1};
    revisar(primero);
    std::vector<Foco> focos;
#ifdef RESERVA
    focos.reserve(3);
#endif
    focos.push_back(primero);
    focos.push_back(Foco{2});
    focos.push_back(Foco{3});
    std::println("{} focos", focos.size());
    std::println("-- mover un const");
    Foco g{std::move(primero)};
    std::println("-- devolver");
    Foco h{preparar()};
    std::println("-- string y vector");
    std::string a{"Ana"};
    std::string b{std::move(a)};
    std::println("[{}] [{}]", a, b);
    std::vector<int> v{1, 2, 3};
    std::vector<int> w{std::move(v)};
    std::println("{} {}", v, w);
    std::println("-- Actor");
    Actor ana{"Ana Martínez Ruiz", {12, 13}};
    Actor gira{std::move(ana)};
    std::println("[{}] {} · [{}] {}", ana.nombre, ana.funciones, gira.nombre, gira.funciones);
}
