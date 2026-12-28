#include "words.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <unordered_map>

std::string read_all(const std::string& name) {
    std::ifstream f{name, std::ios::binary};
    if (!f) {
        throw std::runtime_error{"Can't read " + name};
    }
    std::string text(std::filesystem::file_size(name), '\0');
    f.read(text.data(), text.size());
    return text;
}

int letter(std::string_view t, std::size_t i) {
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

void lowercase(std::string& t) {
    for (std::size_t i = 0; i < t.size(); i++) {
        const int k = letter(t, i);
        if (k == 1 && t[i] <= 'Z') {
            t[i] += 'a' - 'A';
        }
        if (k == 2) {
            i++;
            if (static_cast<unsigned char>(t[i]) <= 0x9E) {
                t[i] += 0x20;
            }
        }
    }
}

std::vector<std::string_view> words(std::string_view t) {
    std::vector<std::string_view> all;
    std::size_t i = 0;
    while (i < t.size()) {
        if (letter(t, i) == 0) {
            i++;
        } else {
            const std::size_t start = i;
            while (i < t.size() && letter(t, i) > 0) {
                i += letter(t, i);
            }
            all.push_back(t.substr(start, i - start));
        }
    }
    return all;
}

std::vector<Count> count(const std::vector<std::string_view>& all) {
    std::unordered_map<std::string_view, long> times;
    for (const std::string_view p : all) {
        times[p]++;
    }
    std::vector<Count> list;
    list.reserve(times.size());
    for (const auto& [word, n] : times) {
        list.push_back({word, n});
    }
    std::ranges::sort(list, [](const Count& a, const Count& b) {
        if (a.times != b.times) {
            return a.times > b.times;
        }
        return a.word < b.word;
    });
    return list;
}
