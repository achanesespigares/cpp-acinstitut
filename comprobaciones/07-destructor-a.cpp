#include <print>
#include <string>
#include <vector>

class Sala {
public:
    explicit Sala(std::string nombre) : nombre_{nombre} {
        std::println("{}: enciendo las luces", nombre_);
    }
    ~Sala() {
        std::println("{}: apago las luces", nombre_);
    }
private:
    std::string nombre_;
};

class Foco {
public:
    explicit Foco(int n) : n_{n} { std::println("enciende {}", n_); }
    ~Foco() { std::println("apaga {}", n_); }
private:
    int n_;
};

class Camerino {
public:
    explicit Camerino(int& llaves) : llaves_{llaves} { llaves_ -= 1; }
    ~Camerino() { llaves_ += 1; }
private:
    int& llaves_;
};

void funcion() {
    Sala s{"Función"};
}

int main() {
    {
        Sala a{"A"};
        Sala b{"B"};
        {
            Sala c{"C"};
        }
        Sala d{"D"};
    }
    std::println("--");
    funcion();
    funcion();
    std::println("--");
    for (int i{1}; i <= 3; ++i) {
        Foco f{i};
    }
    std::println("--");
    {
        std::vector<Sala> v;
        v.reserve(3);
        v.emplace_back("A");
        v.emplace_back("B");
        v.emplace_back("C");
    }
    std::println("--");
    int llaves{3};
    Camerino{llaves};
    std::println("Quedan {} llaves", llaves);
}
