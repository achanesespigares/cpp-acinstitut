// Chapter 16 · checks for sections 4 to 7 and for the answers
#include <algorithm>
#include <functional>
#include <optional>
#include <print>
#include <string>
#include <variant>
#include <vector>

int main() {
    const int minimum = 100;
    int sold = 0;
    const std::string name{"Ana"};
    const auto with_nothing = [](int x) { return x * 2; };
    const auto copy = [minimum](int x) { return x >= minimum; };
    const auto reference = [&sold](int n) { sold += n; };
    const auto text = [name]() { return name; };
    std::println("4. [] {} · [minimum] {} · [&sold] {} · [name] {}", sizeof(with_nothing), sizeof(copy), sizeof(reference), sizeof(text));
    int counter = 0;
    auto count = [counter]() mutable { return ++counter; };
    count();
    count();
    std::println("6. mutable: {} and outside {}", count(), counter);
    std::variant<int, std::string> ticket = "balcony";
    std::visit([](const auto& value) { std::println("6. visit: {}", value); }, ticket);
    ticket = 12;
    std::visit([](const auto& value) { std::println("6. visit: {}", value); }, ticket);
    const std::optional<std::size_t> position = 1;
    std::println("6. transform: {}", position.transform([](std::size_t p) { return p + 1; }).value_or(0));
    std::function<int(int)> effect = [](int x) { return x * 2; };
    std::print("7. function: {}", effect(21));
    effect = [minimum](int x) { return x + minimum; };
    std::println(" and then {} · {} bytes", effect(1), sizeof(effect));
    // exercises
    const auto triple = [](int x) { return x * 3; };
    std::println("ex1 {}", triple(triple(2)));
    std::vector<std::string> cast{"Marta", "Luis", "Ana"};
    std::ranges::sort(cast, [](const std::string& a, const std::string& b) { return a.size() > b.size(); });
    std::println("ex2 {}", cast);
    int price = 20;
    const auto increase = [price]() { return price + 5; };
    const auto increase_ref = [&price]() { return price + 5; };
    price = 30;
    std::println("ex3 {} {}", increase(), increase_ref());
    const std::size_t n = 3;
    const auto long_ones = std::ranges::count_if(cast, [n](const std::string& s) { return s.size() > n; });
    std::println("ex4 {}", long_ones);
    int a = 1;
    int b = 2;
    const auto x1 = [a, b]() { return a + b; };
    const auto x2 = [&a, &b]() { return a + b; };
    const auto x3 = [a, &b]() { return a + b; };
    std::println("ex5 {} {} {}", sizeof(x1), sizeof(x2), sizeof(x3));
    int turns = 0;
    auto step = [turns]() mutable { return ++turns; };
    std::print("ex7 {}", step());
    auto other = step;
    std::print(" {}", step());
    std::println(" {} · other {}", turns, other());
}
