#include <print>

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

void probar(Luz luz) {
    luz.encender();
}

int main() {
    Foco cenital;
    probar(cenital);
}
