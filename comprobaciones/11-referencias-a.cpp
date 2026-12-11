#include <algorithm>
#include <print>
#include <string>
#include <string_view>
#include <vector>

int* preparar() {
    int nota{7};
    return &nota;
}

const std::string& mas_largo(const std::string& a, const std::string& b) {
    return a.size() > b.size() ? a : b;
}

std::string titulo() {
    return "Hamlet";
}

void saludar(std::string_view nombre) {
    std::println("Hola, {}", nombre);
}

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
    std::println("preparar() == nullptr: {}", preparar() == nullptr);
    std::vector<int> notas{7, 9};
    std::size_t i{0};
    notas.push_back(6);
    std::println("notas[i]: {}", notas[i]);
    const std::string& t = titulo();
    std::println("{}", t);
    const std::string& h = std::string{"Hamlet"}.substr(0, 3);
    std::println("{}", h);
    saludar(std::string{"Ana"});
    const int& r = std::max(1, 2);
    const std::string& g = mas_largo(titulo(), "Rey Lear");
    (void)r;
    (void)g;
    Cartel c = hacer_cartel();
    (void)c;
}
