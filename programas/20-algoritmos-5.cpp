#include <algorithm>
#include <print>
#include <ranges>
#include <vector>

int main() {
    const std::vector<int> entradas{1, 4, 2, 5, 3, 6};
    const auto grandes = entradas | std::views::filter([](int x) { return x > 2; }) | std::ranges::to<std::vector>();
    const int total = std::ranges::fold_left(grandes, 0, std::plus{});
    std::println("{} suman {}", grandes, total);
}
