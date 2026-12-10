#include <print>

int doble(int n) {
    return 2 * n;
}

double doble(double x) {
    return 2 * x;
}

int main() {
    std::println("{}", doble(7L));
}
