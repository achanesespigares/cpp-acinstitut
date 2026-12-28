#include <array>
#include <print>
#include <vector>

constexpr int seats(int rows, int per_row) {
    return rows * per_row;
}

constexpr int with_tax(int cents) {
    return cents * 121 / 100;
}
static_assert(with_tax(100) == 121);
static_assert(with_tax(1000) == 1210);

constexpr long factorial(int n) {
    long r = 1;
    for (int i = 2; i <= n; i++) {
        r *= i;
    }
    return r;
}
static_assert(factorial(10) == 3628800);

constexpr int sum() {
    std::vector<int> v{1, 2, 3};
    int s = 0;
    for (const int x : v) {
        s += x;
    }
    return s;
}
static_assert(sum() == 6);

constexpr int warns(int x) {
    if (x < 0) {
        std::println("negative");
        return 0;
    }
    return x;
}
static_assert(warns(5) == 5);

int main() {
    const int f = 3;
    constexpr int d = seats(f, 4);
    std::array<int, seats(3, 4)> hall{};
    static_assert(hall.size() == 12);
    std::array<int, seats(2, 3)> another{};
    std::println("{} {} {} {}", d, hall.size(), another.size(), factorial(20));
}
