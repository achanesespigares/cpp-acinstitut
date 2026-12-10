#include <print>

int main() {
    const int aforo{200};
    const_cast<int&>(aforo) = 201;
    int doble{aforo * 2};
    std::println("{} {}", aforo, doble);
}
