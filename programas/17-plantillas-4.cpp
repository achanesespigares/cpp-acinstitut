#include <print>
#include <string>
#include <utility>
#include <vector>

template <typename T>
class Pila {
public:
    void poner(T cosa) {
        cosas_.push_back(std::move(cosa));
    }
    T quitar() {
        T arriba = std::move(cosas_.back());
        cosas_.pop_back();
        return arriba;
    }
    bool vacia() const {
        return cosas_.empty();
    }

private:
    std::vector<T> cosas_;
};

int main() {
    Pila<std::string> decorados;
    decorados.poner("bosque");
    decorados.poner("palacio");
    while (!decorados.vacia()) {
        std::println("Sale {}", decorados.quitar());
    }
}
