#include <algorithm>
#include <print>
#include <vector>

int main() {
    const std::vector<int> filas{10, 12, 15, 20, 23, 30};
    const auto donde = std::ranges::lower_bound(filas, 20);
    std::println("{} está en la posición {}", *donde, donde - filas.begin());
    const auto otra = std::ranges::lower_bound(filas, 21);
    std::println("21 iría en la posición {}", otra - filas.begin());
}
