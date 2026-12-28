#include <algorithm>
#include <array>
#include <numeric>
#include <print>
#include <ranges>
#include <string>
#include <vector>

struct Spectator {
    std::string name;
    int tickets;
};

int main() {
    const std::array<Spectator, 3> hall{{{"Luis", 3}, {"Ana", 1}, {"Marta", 4}}};
    std::println("exercise 1: {}", std::ranges::min_element(hall, {}, &Spectator::tickets)->name);
    std::vector<Spectator> four{{"Luis", 3}, {"Ana", 1}, {"Marta", 4}, {"Pepe", 2}};
    std::ranges::sort(four, std::ranges::greater{}, &Spectator::tickets);
    for (const auto& e : four) {
        std::print("{} {}, ", e.name, e.tickets);
    }
    std::println("");
    const std::vector<int> rows{10, 12, 15, 20, 23, 30};
    std::println("exercise 2: {} {} {}", std::ranges::lower_bound(rows, 5) - rows.begin(), std::ranges::lower_bound(rows, 40) - rows.begin(), std::ranges::binary_search(rows, 21));
    std::vector<int> v3{3, 1, 3, 2, 1};
    v3.erase(std::ranges::unique(v3).begin(), v3.end());
    std::println("exercise 3: {}", v3);
    const std::vector<int> e{1, 4, 2, 5, 3, 6};
    std::println("exercise 4: {}", std::ranges::count_if(e, [](int x) { return x % 2 == 0; }));
    std::print("exercise 5:");
    for (const int n : e | std::views::filter([](int x) { return x > 2; }) | std::views::take(3) | std::views::transform([](int x) { return x * 2; })) {
        std::print(" {}", n);
    }
    std::println("");
    for (int t = 1; t <= 2; t++) {
        int calls = 0;
        const auto more_than_two = [&calls](int x) { calls++; return x > 2; };
        for (const int n : e | std::views::filter(more_than_two) | std::views::take(t)) {
            std::print("{} ", n);
        }
        std::println("take({}): {} calls", t, calls);
    }
    int calls = 0;
    const auto g = e | std::views::filter([&calls](int x) { calls++; return x > 2; }) | std::ranges::to<std::vector>();
    std::println("to: {} calls, {} elements, capacity {}", calls, g.size(), g.capacity());
    std::println("{} {}", std::ranges::fold_left(g, 0, std::plus{}), std::accumulate(g.begin(), g.end(), 0));
    std::vector<int> w{1, 2, 3, 4, 5, 6};
    std::erase_if(w, [](int x) { return x % 2 == 0; });
    std::println("{} {}", w, std::views::iota(1, 6));
    std::vector<std::string> names{"Luis", "Ana", "Luis", "Marta", "Ana"};
    std::ranges::sort(names);
    const auto rest = std::ranges::unique(names).begin();
    std::println("{} {}", names.size(), rest - names.begin());
}
