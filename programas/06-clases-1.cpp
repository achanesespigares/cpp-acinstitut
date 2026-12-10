#include <print>
#include <string>

struct Actor {
    std::string nombre;
    int edad;
    std::string papel;
};

int main() {
    Actor leo{"Leo", 34, "el galán"};
    std::println("{} ({} años) hace de {}", leo.nombre, leo.edad, leo.papel);
    leo.edad = -5;
    std::println("{} tiene {} años", leo.nombre, leo.edad);
}
