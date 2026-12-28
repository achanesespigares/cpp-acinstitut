#include <cstddef>
#include <exception>
#include <print>
#include <string>
#include <string_view>
#include <vector>

#include "words.h"

int main() {
    try {
        std::string text = read_all("quijote.txt");
        lowercase(text);
        const std::vector<std::string_view> all = words(text);
        const std::vector<Count> list = count(all);
        std::println("{} words, {} different", all.size(), list.size());
        for (std::size_t j = 0; j < 10 && j < list.size(); j++) {
            std::println("{:7} {}", list[j].times, list[j].word);
        }
    } catch (const std::exception& e) {
        std::println("{}", e.what());
        return 1;
    }
}
