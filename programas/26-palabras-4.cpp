#include <algorithm>
#include <print>
#include <string_view>
#include <unordered_map>
#include <vector>

struct Cuenta {
    std::string_view palabra;
    long veces;
};

std::vector<Cuenta> cuenta(const std::vector<std::string_view>& todas) {
    std::unordered_map<std::string_view, long> veces;
    for (const std::string_view p : todas) {
        veces[p]++;
    }
    std::vector<Cuenta> lista;
    lista.reserve(veces.size());
    for (const auto& [palabra, n] : veces) {
        lista.push_back({palabra, n});
    }
    std::ranges::sort(lista, [](const Cuenta& a, const Cuenta& b) {
        if (a.veces != b.veces) {
            return a.veces > b.veces;
        }
        return a.palabra < b.palabra;
    });
    return lista;
}

int main() {
    const std::vector<std::string_view> todas = {"y", "de", "que", "de", "y", "que", "que"};
    const std::vector<Cuenta> lista = cuenta(todas);
    for (const Cuenta& c : lista) {
        std::println("{:7} {}", c.veces, c.palabra);
    }
}
