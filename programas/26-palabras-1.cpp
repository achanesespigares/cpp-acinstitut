#include <print>
#include <string>
#include <string_view>

int letra(std::string_view t, std::size_t i) {
    const unsigned char c = t[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        return 1;
    }
    if (c == 0xC3 && i + 1 < t.size()) {
        const unsigned char d = t[i + 1];
        if (d >= 0x80 && d <= 0xBF && d != 0x97 && d != 0xB7) {
            return 2;
        }
    }
    return 0;
}

int main() {
    const std::string s = "SEÑOR";
    const int k = letra(s, 2);
    const int m = letra(s, 3);
    std::println("{} {}", k, m);
}
