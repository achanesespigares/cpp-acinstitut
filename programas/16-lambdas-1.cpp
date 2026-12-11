#include <algorithm>
#include <print>
#include <string>
#include <vector>

int main() {
    std::vector<std::string> reparto{"Marta", "Luis", "Ana"};
    std::ranges::sort(reparto, [](const std::string& a, const std::string& b) {
        return a.size() < b.size();
    });
    for (const std::string& nombre : reparto) {
        std::println("{}", nombre);
    }
}
