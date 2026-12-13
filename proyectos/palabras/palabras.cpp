#include "palabras.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <unordered_map>

std::string lee_todo(const std::string& nombre) {
    std::ifstream f{nombre, std::ios::binary};
    if (!f) {
        throw std::runtime_error{"No se puede leer " + nombre};
    }
    std::string texto(std::filesystem::file_size(nombre), '\0');
    f.read(texto.data(), texto.size());
    return texto;
}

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

void minusculas(std::string& t) {
    for (std::size_t i = 0; i < t.size(); i++) {
        const int k = letra(t, i);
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
