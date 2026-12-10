#include <print>

int main() {
    const int n{91};
    for (int d{2}; d < n; ++d) {
        if (n % d == 0) {
            std::println("{} se puede dividir entre {}", n, d);
            break;
        }
    }
}
