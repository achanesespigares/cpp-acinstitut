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

class Proyector : public Luz {
public:
    void encender() const override {
        std::println("Se enciende el proyector, y sale la imagen");
    }
};

void probar(const Luz& luz) {
    luz.encender();
}

int main() {
    Foco cenital;
    Proyector fondo;
    probar(cenital);
    probar(fondo);
}
