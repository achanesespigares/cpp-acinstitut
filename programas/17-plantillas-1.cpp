#include <print>
#include <string>

template <typename T>
T mayor(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

int main() {
    const int entradas = mayor(120, 95);
    const std::string ana{"Ana"};
    const std::string luis{"Luis"};
    const std::string primero = mayor(ana, luis);
    std::println("{} entradas · {}", entradas, primero);
}
