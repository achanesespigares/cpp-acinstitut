#include <string>

class Sala {
public:
    explicit Sala(std::string n) : n_{n} {}
private:
    std::string n_;
};

class Teatro {
public:
    Teatro() : estudio_{"Estudio"}, grande_{"Grande"} {}
private:
    Sala grande_;
    Sala estudio_;
};

int main() {
    Teatro t;
}
