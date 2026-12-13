#include <print>
#include <vector>

int main() {
    std::vector<int> filas;
    for (int i = 1; i <= 5; i++) {
        filas.push_back(i * 10);
    }
    std::println("{} filas, sitio para {}", filas.size(), filas.capacity());
}
