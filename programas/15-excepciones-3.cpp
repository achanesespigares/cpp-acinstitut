#include <print>
#include <stdexcept>
#include <string>

class Entrada {
public:
    explicit Entrada(int butaca) : butaca_{butaca} {
        if (butaca < 1 || butaca > 200) {
            throw std::out_of_range("no existe la butaca " + std::to_string(butaca));
        }
        std::println("Entrada para la butaca {}", butaca_);
    }
    ~Entrada() {
        std::println("Se anula la butaca {}", butaca_);
    }

private:
    int butaca_;
};

int main() {
    try {
        const Entrada buena{12};
        const Entrada mala{500};
        std::println("Esto no se escribe");
    } catch (const std::out_of_range& e) {
        std::println("Error: {}", e.what());
    }
}
