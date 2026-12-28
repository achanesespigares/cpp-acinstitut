// Chapter 17 · checks for sections 4 to 7 and for the answers
#include <array>
#include <compare>
#include <print>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

template <typename T>
T larger(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

template <typename T>
T smaller(const T& a, const T& b) {
    if (b < a) {
        return b;
    }
    return a;
}

template <typename T>
class Stack {
public:
    void put(T thing) {
        things_.push_back(std::move(thing));
    }
    T take() {
        T top = std::move(things_.back());
        things_.pop_back();
        return top;
    }
    bool empty() const {
        return things_.empty();
    }

private:
    std::vector<T> things_;
};

template <typename T, std::size_t N>
T add_up(const std::array<T, N>& data) {
    T total{};
    for (const T& x : data) {
        total += x;
    }
    return total;
}

auto larger2(const auto& a, const auto& b) {
    return a < b ? b : a;
}

template <typename T>
void describe(const T& x) {
    if constexpr (std::is_integral_v<T>) {
        std::println("  {} is an integer", x);
    } else {
        std::println("  {} isn't an integer", x);
    }
}

struct Color {
    int red;
    int green;
    int blue;
    auto operator<=>(const Color&) const = default;
    bool operator==(const Color&) const = default;
};

int main() {
    std::println("4. Stack<int> {} bytes · Stack<std::string> {} bytes", sizeof(Stack<int>), sizeof(Stack<std::string>));
    std::println("5. add_up {} {} · array<int, 3> {} bytes · array<int, 4> {} bytes", add_up(std::array<int, 3>{1, 2, 3}),
                 add_up(std::array<int, 4>{1, 2, 3, 4}), sizeof(std::array<int, 3>), sizeof(std::array<int, 4>));
    const auto r = larger2(3, 7.5);
    std::println("6. larger2(3, 7.5) = {} · double: {}", r, std::is_same_v<decltype(r), const double>);
    describe(7);
    describe(7.5);
    describe(std::string{"hello"});
    std::println("ex1 {} {} {}", larger(3, 9), larger('a', 'B'), larger(std::string{"Ana"}, std::string{"ana"}));
    std::println("ex2 {} {}", larger<double>(20, 17.5), larger(20.0, 17.5));
    std::println("ex3 {} {}", smaller(3, 9), smaller(std::string{"Luis"}, std::string{"Ana"}));
    Stack<int> numbers;
    numbers.put(1);
    numbers.put(2);
    numbers.put(3);
    std::print("ex5");
    while (!numbers.empty()) {
        std::print(" {}", numbers.take());
    }
    std::println("");
    const Color c = larger(Color{255, 0, 0}, Color{0, 0, 255});
    std::println("ex6 {} {} {}", c.red, c.green, c.blue);
    std::println("ex8 {}", add_up(std::array<std::string, 3>{"a", "b", "c"}));
}
