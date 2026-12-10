#include <print>
#include <vector>

int main() {
    const std::vector<int> entradas{120, 95, 140};
    for (int i{0}; i < entradas.size(); ++i) {
        std::println("Noche {}: {}", i + 1, entradas[i]);
    }
}
