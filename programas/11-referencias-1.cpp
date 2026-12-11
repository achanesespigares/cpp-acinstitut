#include <print>

int* preparar() {
    int nota{7};
    return &nota;
}

int main() {
    int* p = preparar();
    std::println("{}", *p);
}
