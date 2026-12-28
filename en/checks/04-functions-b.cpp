#include <print>

int ways(int actors) {
    return actors * ways(actors - 1);
}

int main() {
    std::println("{}", ways(4));
}
