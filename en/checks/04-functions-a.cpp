#include <print>

int triple(int n) { return 3 * n; }
void reset(int x) { x = 0; }
int larger(int a, int b) { if (a > b) { return a; } return b; }
bool is_even(int n) { return n % 2 == 0; }
int twice(int n) { return 2 * n; }
double twice(double x) { return 2 * x; }

int calls{0};
int of2{0};
int fib(int n) {
    calls += 1;
    if (n == 2) { of2 += 1; }
    if (n < 2) {
        return n;
    }
    return fib(n - 1) + fib(n - 2);
}

int main() {
    std::println("{}", triple(triple(2)));
    int mistakes{8};
    reset(mistakes);
    std::println("{}", mistakes);
    std::println("{}", larger(larger(7, 12), 9));
    for (int i{1}; i <= 10; ++i) { if (is_even(i)) { std::println("{}", i); } }
    std::println("{} {} {}", twice(2), twice(2.0), twice('a'));
    std::println("fib(10) = {}, {} calls, fib(2) {} times", fib(10), calls, of2);
}
