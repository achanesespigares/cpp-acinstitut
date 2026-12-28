#include <print>

constexpr int capacity{12 * 18};
static_assert(capacity == 216);

int main() {
    std::println("{}", capacity);
}
