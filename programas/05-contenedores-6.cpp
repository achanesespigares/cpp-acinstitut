#include <print>
#include <vector>

int main() {
    std::vector<int> precios{20, 15, 25};
    for (int p : precios) {
        p += 2;
    }
    std::println("{}", precios);
    for (int& p : precios) {
        p += 2;
    }
    std::println("{}", precios);
}
