#include <print>
#include <set>

int main() {
    std::set<int> filas;
    for (int i = 1; i <= 5; i++) {
        filas.insert(i);
    }
    std::println("{}", filas);
}
