#include <memory>
#include <print>

class Foco {
public:
    explicit Foco(int n) : n_{n} {}

    ~Foco() {
        std::println("  se apaga el foco {}", n_);
    }

private:
    int n_;
};

int main() {
    auto principal = std::make_shared<Foco>(1);
    std::println("dueños: {}", principal.use_count());
    {
        auto gira = principal;
        std::println("dueños: {}", principal.use_count());
    }
    std::println("dueños: {}", principal.use_count());
    std::println("Fin de main");
}
