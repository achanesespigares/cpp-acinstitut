#include <print>

int triple(int n) { return 3 * n; }
void reiniciar(int x) { x = 0; }
int mayor(int a, int b) { if (a > b) { return a; } return b; }
bool es_par(int n) { return n % 2 == 0; }
int doble(int n) { return 2 * n; }
double doble(double x) { return 2 * x; }

int llamadas{0};
int de2{0};
int fib(int n) {
    llamadas += 1;
    if (n == 2) { de2 += 1; }
    if (n < 2) {
        return n;
    }
    return fib(n - 1) + fib(n - 2);
}

int main() {
    std::println("{}", triple(triple(2)));
    int fallos{8};
    reiniciar(fallos);
    std::println("{}", fallos);
    std::println("{}", mayor(mayor(7, 12), 9));
    for (int i{1}; i <= 10; ++i) { if (es_par(i)) { std::println("{}", i); } }
    std::println("{} {} {}", doble(2), doble(2.0), doble('a'));
    std::println("fib(10) = {}, {} llamadas, fib(2) {} veces", fib(10), llamadas, de2);
}
