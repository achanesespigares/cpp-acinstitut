#include <print>
#include <vector>

int main() {
    std::vector<int> entradas;
    entradas.reserve(5);
    entradas.push_back(120);
    entradas.push_back(95);
    entradas.push_back(140);
    entradas.push_back(80);
    entradas.push_back(110);
    std::println("{} noches, sitio para {}", entradas.size(), entradas.capacity());
}
