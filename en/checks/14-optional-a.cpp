// Chapter 14 · checks for sections 5 to 7 and for the answers
#include <expected>
#include <optional>
#include <print>
#include <string>
#include <variant>
#include <vector>

std::optional<std::size_t> find(const std::vector<std::string>& cast, const std::string& name) {
    for (std::size_t i = 0; i < cast.size(); ++i) {
        if (cast[i] == name) {
            return i;
        }
    }
    return std::nullopt;
}

std::size_t number(std::size_t position) {
    return position + 1;
}

std::expected<std::size_t, std::string> locate(const std::vector<std::string>& cast, const std::string& name) {
    for (std::size_t i = 0; i < cast.size(); ++i) {
        if (cast[i] == name) {
            return i;
        }
    }
    return std::unexpected("not in the cast: " + name);
}

std::optional<int> divide(int a, int b) {
    if (b == 0) {
        return std::nullopt;
    }
    return a / b;
}

int main() {
    const std::vector<std::string> cast{"Ana", "Luis", "Marta"};
    std::println("6. transform: Luis {} · Pepe {}", find(cast, "Luis").transform(number).value_or(0),
                 find(cast, "Pepe").transform(number).value_or(0));
    auto r = locate(cast, "Pepe");
    if (!r) {
        std::println("   expected: {}", r.error());
    }
    std::println("7. int {} · optional<int> {} · optional<size_t> {} · optional<string> {} · variant<int, string> {} · string {}",
                 sizeof(int), sizeof(std::optional<int>), sizeof(std::optional<std::size_t>),
                 sizeof(std::optional<std::string>), sizeof(std::variant<int, std::string>), sizeof(std::string));
    std::optional<int> a;
    std::optional<int> b = 0;
    std::println("ex1 {} {} {} {}", a.has_value(), b.has_value(), a.value_or(5), b.value_or(5));
    std::println("ex2 {} {}", divide(7, 0).value_or(0), divide(7, 2).value_or(0));
    std::size_t minus = -1;
    std::println("ex3 {}", minus);
    std::println("ex4 {} {} {}", sizeof(std::optional<char>), sizeof(std::optional<double>), sizeof(std::variant<char, int>));
    std::variant<int, double, std::string> w = 3;
    std::print("ex5 {}", w.index());
    w = 3.0;
    std::print(" {}", w.index());
    w = "three";
    std::println(" {}", w.index());
    std::variant<bool, std::string> v = "hello";
    std::println("ex7 {}", v.index());
    std::optional<bool> ob = false;
    std::println("ex8 if (ob) {} · if (*ob) {} · optional<bool> {} bytes", static_cast<bool>(ob), *ob, sizeof(ob));
}
