#include <concepts>
#include <print>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
void describe(std::integral auto x) { std::println("{} is an integer", x); }
void describe(std::floating_point auto x) { std::println("{} is a real number", x); }
void kind(std::integral auto) { std::println("integer"); }
void kind(std::signed_integral auto) { std::println("signed integer"); }
template <typename T> concept Addable = requires(const T& a, const T& b) { a + b; };
struct Color { int red; int green; int blue; };
int main() {
    describe(7L); describe(2.5f); describe(true);
    kind(7); kind(7u); kind('a');
    std::println("{} {} {} {} {}", std::totally_ordered<int>, std::totally_ordered<std::string>, std::totally_ordered<std::vector<int>>, std::totally_ordered<Color>, std::totally_ordered<bool>);
    std::println("{} {}", Addable<std::string>, Addable<Color>);
    std::vector<double> v{3.0, std::nan(""), 1.0, 2.0};
    std::ranges::sort(v);
    std::println("{}", v);
}
