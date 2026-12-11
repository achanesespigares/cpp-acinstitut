#include <memory>
#include <print>
#include <vector>

class Luz {
public:
    virtual void encender() const {
        std::println("Se enciende una luz cualquiera");
    }

    virtual ~Luz() = default;
};

class Foco : public Luz {
public:
    void encender() const override {
        std::println("Se enciende el foco, con haz estrecho");
    }
};

class Proyector : public Luz {
public:
    void encender() const override {
        std::println("Se enciende el proyector, y sale la imagen");
    }
};

int main() {
    std::vector<std::unique_ptr<Luz>> luces;
    luces.push_back(std::make_unique<Foco>());
    luces.push_back(std::make_unique<Proyector>());
    luces.push_back(std::make_unique<Foco>());
    for (const auto& luz : luces) {
        luz->encender();
    }
}
