#include <print>

constexpr int aforo{12 * 18};
static_assert(aforo == 216);

int main() {
    std::println("{}", aforo);
}
