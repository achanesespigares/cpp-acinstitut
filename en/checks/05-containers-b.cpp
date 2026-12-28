#include <print>
#include <vector>

int main() {
    const std::vector<int> tickets{120, 95, 140};
    std::println("The fourth night: {}", tickets[3]);
}
