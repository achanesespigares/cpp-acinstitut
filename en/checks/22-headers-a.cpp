#include <print>

// The definition in the “header”, marked inline: even if several .cpp files included it,
// the linker would keep a single copy.
inline int seats(int rows, int per_row) {
    return rows * per_row;
}

template <typename T>
T larger(const T& a, const T& b) {
    return a < b ? b : a;
}

int main() {
    std::println("{} {}", seats(20, 12), larger(seats(20, 12), seats(8, 10)));
}
