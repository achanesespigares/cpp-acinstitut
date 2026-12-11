#include <memory>
#include <print>

struct Nodo {
    int n;
    std::shared_ptr<Nodo> otro;

    ~Nodo() {
        std::println("muere el nodo {}", n);
    }
};

int main() {
    auto a = std::make_shared<Nodo>(1);
    auto b = std::make_shared<Nodo>(2);
    a->otro = b;
    b->otro = a;
    std::println("Fin de main");
}
