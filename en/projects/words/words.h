#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

struct Count {
    std::string_view word;
    long times;
};

std::string read_all(const std::string& name);
int letter(std::string_view t, std::size_t i);
void lowercase(std::string& t);
std::vector<std::string_view> words(std::string_view t);
std::vector<Count> count(const std::vector<std::string_view>& all);
