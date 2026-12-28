#include <print>

int main() {
    const int age{9};
    int price{20};
    if (age < 18) {
        price = 8;
    } else if (age < 12) {
        price = 5;
    }
    std::println("{}", price);
    for (int i{1}; i <= 10; ++i) {
        std::println("7 x {} = {}", i, 7 * i);
    }
    long long n{27};
    int steps{0};
    while (n != 1) {
        if (n % 2 == 0) {
            n = n / 2;
        } else {
            n = 3 * n + 1;
        }
        steps += 1;
    }
    std::println("{} steps", steps);
    for (int k{2}; k < 1000; ++k) {
        int sum{0};
        for (int d{1}; d < k; ++d) {
            if (k % d == 0) {
                sum += d;
            }
        }
        if (sum == k) {
            std::println("{}", k);
        }
    }
    int a{0}, b{0}, c{0};
    for (int i{0}; i < 5; ++i) { a += 1; }
    for (int i{0}; i <= 5; ++i) { b += 1; }
    for (int i{0}; i < 10; i += 3) { c += 1; }
    std::println("{} {} {}", a, b, c);
}
