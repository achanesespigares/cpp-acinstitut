#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

struct Cuenta {
    std::string_view palabra;
    long veces;
};

std::string lee_todo(const std::string& nombre);
int letra(std::string_view t, std::size_t i);
void minusculas(std::string& t);
std::vector<std::string_view> palabras(std::string_view t);
std::vector<Cuenta> cuenta(const std::vector<std::string_view>& todas);
