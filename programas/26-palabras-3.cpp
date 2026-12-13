#include <print>
#include <string>
#include <string_view>
#include <vector>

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

std::vector<std::string_view> palabras(std::string_view t) {
    std::vector<std::string_view> todas;
    std::size_t i = 0;
    while (i < t.size()) {
        if (letra(t, i) == 0) {
            i++;
        } else {
            const std::size_t inicio = i;
            while (i < t.size() && letra(t, i) > 0) {
                i += letra(t, i);
            }
            todas.push_back(t.substr(inicio, i - inicio));
        }
    }
    return todas;
}

int main() {
    const std::string frase = "Niño, niño";
    const std::vector<std::string_view> todas = palabras(frase);
    for (const std::string_view p : todas) {
        std::println("{}", p);
    }
}
