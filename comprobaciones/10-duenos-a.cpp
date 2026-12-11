#include <memory>
#include <print>
#include <utility>

class Foco {
public:
    explicit Foco(int n) : n_{n} {}
    ~Foco() { std::println("  se apaga el foco {}", n_); }
    int numero() const { return n_; }
private:
    int n_;
};

void instalar(const Foco& f) { std::println("Instalo el foco {}", f.numero()); }

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{std::make_unique<int[]>(n)} {}
    int tamano() const { return n_; }
    bool lleno() const { return piezas_ != nullptr; }
private:
    int n_;
    std::unique_ptr<int[]> piezas_;
};

struct Nodo {
    int n;
    std::weak_ptr<Nodo> otro;
    ~Nodo() { std::println("muere el nodo {}", n); }
};

int main() {
    std::println("sizeof: int* {} · unique_ptr<int> {} · shared_ptr<int> {}", sizeof(int*), sizeof(std::unique_ptr<int>), sizeof(std::shared_ptr<int>));
    auto ceros = std::make_unique<int[]>(3);
    std::println("make_unique<int[]>(3): {} {} {}", ceros[0], ceros[1], ceros[2]);
    std::println("-- ejercicio 4, con const Foco&");
    {
        auto foco = std::make_unique<Foco>(5);
        instalar(*foco);
        std::println("¿Queda foco? {}", foco != nullptr);
        std::println("Fin del bloque");
    }
    std::println("-- ejercicio 5");
    auto a = std::make_shared<int>(1);
    auto b = a;
    auto c = b;
    b.reset();
    std::println("a.use_count() = {}", a.use_count());
    std::println("-- ejercicio 7");
    Atrezo baul{3};
    Atrezo gira{std::move(baul)};
    std::println("baul: tamano {} lleno {} · gira: tamano {} lleno {}", baul.tamano(), baul.lleno(), gira.tamano(), gira.lleno());
    std::println("-- ejercicio 8");
    std::weak_ptr<Nodo> nota;
    {
        auto x = std::make_shared<Nodo>(1);
        auto y = std::make_shared<Nodo>(2);
        x->otro = y;
        y->otro = x;
        nota = y;
        std::println("Fin del bloque");
    }
    std::println("lock() vacío: {}", nota.lock() == nullptr);
}
