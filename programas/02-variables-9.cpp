#include <cstdint>
#include <print>

int main() {
    std::uint8_t c{250};
    c += 10;
    std::println("{}", c);
}
