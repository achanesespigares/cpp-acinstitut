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
    int red;
    int green;
    int blue;
    auto operator<=>(const Color&) const = default;
};

template <>
struct std::hash<Color> {
    std::size_t operator()(const Color& c) const {
        return std::hash<int>{}(c.red * 65536 + c.green * 256 + c.blue);
    }
};

int how_many(const std::map<std::string, int>& m, const std::string& name) {
    const auto where = m.find(name);
    return where == m.end() ? 0 : where->second;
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
            std::print(" → {} (when {} goes in)", c, i + 1);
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
    std::println("exercise 1: {}", f1);
    std::map<std::string, int> tickets;
    tickets["Ana"] = 2;
    if (tickets["Luis"] == 0) {
        std::println("Luis has none");
    }
    const int pepe = tickets["Pepe"];
    std::println("exercise 2: {} {}", tickets.size(), pepe);
    std::map<std::string, int> f;
    for (const std::string p : {"a", "b", "a", "c", "b", "a"}) {
        f[p]++;
    }
    std::println("exercise 3: {}", f);
    const std::vector<std::string> names{"Ana", "Luis", "Ana", "Marta", "Luis"};
    const std::set<std::string> distinct(names.begin(), names.end());
    std::println("exercise 4: {}", distinct.size());
    std::println("exercise 6: {} {}", how_many(tickets, "Ana"), how_many(tickets, "Nobody"));
    std::map<Color, int> mc;
    mc[Color{255, 0, 0}] = 1;
    std::unordered_map<Color, int> uc;
    uc[Color{0, 0, 255}] = 2;
    std::println("Color: {} {}", mc.size(), uc.size());
}
