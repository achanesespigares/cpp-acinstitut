#include <iostream>
#include <print>

int main() {
    std::cout << "Hello, world" << '\n';
    std::cout << 7 / 2 << ' ' << 7 / 2.0 << '\n';
    std::cout << 7 << " divided by " << 2 << " is " << 7 / 2.0 << '\n';
    std::println("{} divided by {} is {}", 7, 2, 7 / 2.0);
}
