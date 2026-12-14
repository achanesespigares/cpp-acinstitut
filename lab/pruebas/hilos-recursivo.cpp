#include <print>
#include <thread>

int fact(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * fact(n - 1);
}

int main() {
    int r = 0;
    std::thread t{[&r] { r = fact(4); }};
    int s = fact(3);
    t.join();
    std::println("{} {}", r, s);
}
