#include <limits>
#include <print>
#include <string>

int main() {
    auto e = 10 / 4;
    auto f = 10 / 4.0;
    std::println("{} {}", e, f);
    double b{3};
    int c = 3.9;
    char letra{65};
    std::println("{} {} {}", b, c, letra);
    std::println("{} {} {} {} {}", sizeof(int), sizeof(double), sizeof(char), sizeof(bool), sizeof(std::string));
    std::println("{} {} {} {}", std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), sizeof(long long), std::numeric_limits<long long>::max());
    int grados{37};
    double bien{37};
    std::println("{} {}", grados * 9 / 5 + 32, bien * 9 / 5 + 32);
    std::println("{} {}", std::string{"7"} + "8", '7' + 1);
    static_assert('A' == 65 && '7' == 55);
}
