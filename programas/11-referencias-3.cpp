#include <print>
#include <string>

class Cartel {
public:
    explicit Cartel(const std::string& nombre) : nombre_{nombre} {}

private:
    const std::string& nombre_;
};

Cartel hacer_cartel() {
    std::string nombre{"Ana Martínez Ruiz"};
    Cartel cartel{nombre};
    return cartel;
}

int main() {
    Cartel cartel = hacer_cartel();
    std::println("El cartel está colgado");
}
