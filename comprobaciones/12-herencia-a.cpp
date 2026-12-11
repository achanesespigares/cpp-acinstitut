#include <memory>
#include <print>
#include <string>
#include <vector>

class Luz1 {
public:
    explicit Luz1(std::string nombre) : nombre_{std::move(nombre)} {}
private:
    std::string nombre_;
};
class Foco1 : public Luz1 {
public:
    Foco1(std::string nombre, int grados) : Luz1{std::move(nombre)}, grados_{grados} {}
private:
    int grados_;
};

class Luz2 { public: void encender() const {} };
class Foco2 : public Luz2 { public: void encender() const {} };

class Luz {
public:
    virtual void encender() const { std::println("Se enciende una luz cualquiera"); }
    virtual ~Luz() = default;
};
class Foco : public Luz {
public:
    void encender() const override { std::println("Se enciende el foco, con haz estrecho"); }
};
class Proyector : public Luz {
public:
    void encender() { std::println("Se enciende el proyector, y sale la imagen"); }
};

struct LuzN { ~LuzN() { std::println("muere una Luz"); } };
struct FocoN : LuzN { ~FocoN() { std::println("muere un Foco"); } };

int main() {
    std::println("sizeof: Luz1 {} Foco1 {} · Luz2 {} Foco2 {} · Luz {} Foco {}", sizeof(Luz1), sizeof(Foco1), sizeof(Luz2), sizeof(Foco2), sizeof(Luz), sizeof(Foco));
    Foco f;
    f.encender();
    Luz& l = f;
    l.encender();
    Luz* p = &f;
    p->encender();
    Luz copia = f;
    copia.encender();
    std::println("-- ejercicio 3");
    Proyector fondo;
    const Luz& lf = fondo;
    lf.encender();
    std::println("-- unique_ptr sin destructor virtual");
    { std::unique_ptr<LuzN> u = std::make_unique<FocoN>(); }
    std::println("-- shared_ptr sin destructor virtual");
    { std::shared_ptr<LuzN> s = std::make_shared<FocoN>(); }
}
