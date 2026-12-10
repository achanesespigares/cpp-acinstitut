#include <print>
#include <string>
#include <vector>

int suma(const std::vector<int>& v) {
    int s{0};
    for (const int n : v) {
        s += n;
    }
    return s;
}

int main() {
    std::vector<int> v{4, 8, 15, 16, 23, 42};
    std::println("{} {} {}", v[0], v[5], v.size());
    const std::vector<int> entradas{120, 95, 140, 80, 110};
    int mejor{entradas[0]};
    for (const int n : entradas) {
        if (n > mejor) {
            mejor = n;
        }
    }
    std::println("{}", mejor);
    std::vector<int> w;
    int mudanzas{0};
    for (int i{0}; i < 20; ++i) {
        const auto antes = w.capacity();
        w.push_back(i);
        if (w.capacity() != antes) {
            mudanzas += 1;
        }
    }
    std::println("{} mudanzas, sitio para {}", mudanzas, w.capacity());
    std::println("{} {} {}", std::string{"Ana"}.size(), std::string{"Íñigo"}.size(), std::string{"Mañana"}.size());
    std::println("{}", suma(entradas));
    for (std::size_t i{0}; i < v.size(); ++i) {
        std::print("{} ", v[v.size() - 1 - i]);
    }
    std::println("");
    std::vector<int> x;
    long copiados{0};
    for (int i{0}; i < 1024; ++i) {
        if (x.size() == x.capacity()) {
            copiados += static_cast<long>(x.size());
        }
        x.push_back(i);
    }
    std::println("copiados {}", copiados);
}
