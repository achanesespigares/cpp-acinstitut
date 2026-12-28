#include <print>

int main() {
    int a{1};
    int b{2};
    a = b;
    b = a;
    std::println("{} {}", a, b);
    int c{1};
    int d{2};
    int copy{c};
    c = d;
    d = copy;
    std::println("{} {}", c, d);
}
