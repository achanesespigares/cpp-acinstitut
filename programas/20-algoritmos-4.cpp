#include <print>
#include <ranges>
#include <vector>

int main() {
    const std::vector<int> entradas{1, 4, 2, 5, 3, 6};
    const auto mas_de_dos = [](int x) { return x > 2; };
    for (const int n : entradas | std::views::filter(mas_de_dos) | std::views::take(2)) {
        std::println("{}", n);
    }
}
