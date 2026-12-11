#include <algorithm>
#include <print>
#include <string>
#include <vector>

int main() {
    std::vector<std::string> nombres{"Luis", "Ana", "Luis", "Marta", "Ana"};
    std::ranges::sort(nombres);
    const auto fin = std::ranges::unique(nombres).begin();
    nombres.erase(fin, nombres.end());
    std::println("{}", nombres);
}
