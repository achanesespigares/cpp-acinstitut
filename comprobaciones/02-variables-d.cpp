#include <print>

constexpr int aforo{12 * 18};
static_assert(aforo == 217);

int main() {
    std::println("{}", aforo);
}
