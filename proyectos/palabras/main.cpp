#include <cstddef>
#include <exception>
#include <print>
#include <string>
#include <string_view>
#include <vector>

#include "palabras.h"

int main() {
    try {
        std::string texto = lee_todo("quijote.txt");
        minusculas(texto);
        const std::vector<std::string_view> todas = palabras(texto);
        const std::vector<Cuenta> lista = cuenta(todas);
        std::println("{} palabras, {} distintas", todas.size(), lista.size());
        for (std::size_t j = 0; j < 10 && j < lista.size(); j++) {
            std::println("{:7} {}", lista[j].veces, lista[j].palabra);
        }
    } catch (const std::exception& e) {
        std::println("{}", e.what());
        return 1;
    }
}
