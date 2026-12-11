#include <print>

template <typename T>
T mayor(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

int main() {
    const double precio = mayor(20, 17.5);
    std::println("{}", precio);
}
