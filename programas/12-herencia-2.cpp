#include <print>

class Luz {
public:
    void encender() const {
        std::println("Se enciende una luz cualquiera");
    }
};

class Foco : public Luz {
public:
    void encender() const {
        std::println("Se enciende el foco, con haz estrecho");
    }
};

void probar(const Luz& luz) {
    luz.encender();
}

int main() {
    Foco cenital;
    cenital.encender();
    probar(cenital);
}
