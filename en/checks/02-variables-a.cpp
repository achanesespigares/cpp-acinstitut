#include <limits>
#include <print>
#include <string>

int main() {
    auto e = 10 / 4;
    auto f = 10 / 4.0;
    std::println("{} {}", e, f);
    double b{3};
    int c = 3.9;
    char letter{65};
    std::println("{} {} {}", b, c, letter);
    std::println("{} {} {} {} {}", sizeof(int), sizeof(double), sizeof(char), sizeof(bool), sizeof(std::string));
    std::println("{} {} {} {}", std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), sizeof(long long), std::numeric_limits<long long>::max());
    int degrees{37};
    double right{37};
    std::println("{} {}", degrees * 9 / 5 + 32, right * 9 / 5 + 32);
    std::println("{} {}", std::string{"7"} + "8", '7' + 1);
    static_assert('A' == 65 && '7' == 55);
}
