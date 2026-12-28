#include <print>
#include <string>
#include <vector>

int sum(const std::vector<int>& v) {
    int s{0};
    for (const int n : v) {
        s += n;
    }
    return s;
}

int main() {
    std::vector<int> v{4, 8, 15, 16, 23, 42};
    std::println("{} {} {}", v[0], v[5], v.size());
    const std::vector<int> tickets{120, 95, 140, 80, 110};
    int best{tickets[0]};
    for (const int n : tickets) {
        if (n > best) {
            best = n;
        }
    }
    std::println("{}", best);
    std::vector<int> w;
    int relocations{0};
    for (int i{0}; i < 20; ++i) {
        const auto before = w.capacity();
        w.push_back(i);
        if (w.capacity() != before) {
            relocations += 1;
        }
    }
    std::println("{} relocations, room for {}", relocations, w.capacity());
    std::println("{} {} {}", std::string{"Ana"}.size(), std::string{"Íñigo"}.size(), std::string{"Piñata"}.size());
    std::println("{}", sum(tickets));
    for (std::size_t i{0}; i < v.size(); ++i) {
        std::print("{} ", v[v.size() - 1 - i]);
    }
    std::println("");
    std::vector<int> x;
    long copied{0};
    for (int i{0}; i < 1024; ++i) {
        if (x.size() == x.capacity()) {
            copied += static_cast<long>(x.size());
        }
        x.push_back(i);
    }
    std::println("copied {}", copied);
}
