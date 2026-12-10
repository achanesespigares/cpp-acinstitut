#include <print>
#include <string>

struct Actor {
    std::string nombre;

    Actor(std::string n) : nombre{n} {
        std::println("entra {}", nombre);
    }

    ~Actor() {
        std::println("sale {}", nombre);
    }
};

int main() {
    Actor ana{"Ana"};
    {
        Actor leo{"Leo"};
        std::println("escena con los dos");
    }
    std::println("escena con Ana");
}
