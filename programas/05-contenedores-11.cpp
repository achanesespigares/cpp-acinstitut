#include <print>
#include <vector>

int main() {
    std::vector<int> entradas{120, 95};
    int& primera{entradas[0]};
    entradas.push_back(140);
    primera = 200;
    std::println("{}", entradas);
}
