#include <future>
#include <print>

int cuadrado(int x) {
    int r = x * x;
    return r;
}

int main() {
    auto a = std::async(std::launch::async, cuadrado, 3);
    auto b = std::async(std::launch::async, cuadrado, 4);
    const int suma = a.get() + b.get();
    std::println("{}", suma);
}
