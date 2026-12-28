#include <cstddef>
#include <functional>
#include <map>
#include <print>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct Color {
    int rojo;
    int verde;
    int azul;
    auto operator<=>(const Color&) const = default;
};

template <>
struct std::hash<Color> {
    std::size_t operator()(const Color& c) const {
        return std::hash<int>{}(c.rojo * 65536 + c.verde * 256 + c.azul);
    }
};

int cuantas(const std::map<std::string, int>& m, const std::string& nombre) {
    const auto donde = m.find(nombre);
    return donde == m.end() ? 0 : donde->second;
}

int main() {
    std::println("{} {} {}", sizeof(std::map<std::string, int>), sizeof(std::set<std::string>), sizeof(std::unordered_map<std::string, int>));
    std::unordered_map<int, int> u;
    std::size_t c = u.bucket_count();
    std::print("{}", c);
    for (int i = 0; i < 600; i++) {
        u[i] = i;
        if (u.bucket_count() != c) {
            c = u.bucket_count();
            std::print(" → {} (al meter el {})", c, i + 1);
        }
    }
    std::println("");
    std::map<std::string, int> m{{"Marta", 1}, {"Ana", 2}, {"Luis", 3}};
    std::println("{}", m);
    std::unordered_map<std::string, int> e;
    e["Luis"] = 2;
    e["Ana"] = 1;
    e["Marta"] = 4;
    std::println("{} {}", e, e.bucket_count());
    const std::unordered_map<std::string, int> f1{{"Marta", 1}, {"Ana", 2}, {"Luis", 3}};
    std::println("ejercicio 1: {}", f1);
    std::map<std::string, int> entradas;
    entradas["Ana"] = 2;
    if (entradas["Luis"] == 0) {
        std::println("Luis no tiene");
    }
    const int pepe = entradas["Pepe"];
    std::println("ejercicio 2: {} {}", entradas.size(), pepe);
    std::map<std::string, int> f;
    for (const std::string p : {"a", "b", "a", "c", "b", "a"}) {
        f[p]++;
    }
    std::println("ejercicio 3: {}", f);
    const std::vector<std::string> nombres{"Ana", "Luis", "Ana", "Marta", "Luis"};
    const std::set<std::string> distintos(nombres.begin(), nombres.end());
    std::println("ejercicio 4: {}", distintos.size());
    std::println("ejercicio 6: {} {}", cuantas(entradas, "Ana"), cuantas(entradas, "Nadie"));
    std::map<Color, int> mc;
    mc[Color{255, 0, 0}] = 1;
    std::unordered_map<Color, int> uc;
    uc[Color{0, 0, 255}] = 2;
    std::println("Color: {} {}", mc.size(), uc.size());
}
