#include <print>
#include <string>
#include <utility>
#include <vector>

#ifndef NOEX
#define NOEX noexcept
#endif
#ifndef RET
#define RET f
#endif

class Spotlight {
public:
    explicit Spotlight(int n) : n_{n} {}
    Spotlight(const Spotlight& original) : n_{original.n_} { std::println("  copy of spotlight {}", n_); }
    Spotlight(Spotlight&& original) NOEX : n_{original.n_} { std::println("  takes spotlight {}", n_); }
    int number() const { return n_; }
private:
    int n_;
};

void check(Spotlight f) { std::println("Checking spotlight {}", f.number()); }

Spotlight prepare() {
    Spotlight f{9};
    return RET;
}

struct Actor {
    std::string name;
    std::vector<int> shows;
};

int main() {
    const Spotlight first{1};
    check(first);
    std::vector<Spotlight> spotlights;
#ifdef RESERVE
    spotlights.reserve(3);
#endif
    spotlights.push_back(first);
    spotlights.push_back(Spotlight{2});
    spotlights.push_back(Spotlight{3});
    std::println("{} spotlights", spotlights.size());
    std::println("-- moving a const");
    Spotlight g{std::move(first)};
    std::println("-- returning");
    Spotlight h{prepare()};
    std::println("-- string and vector");
    std::string a{"Ana"};
    std::string b{std::move(a)};
    std::println("[{}] [{}]", a, b);
    std::vector<int> v{1, 2, 3};
    std::vector<int> w{std::move(v)};
    std::println("{} {}", v, w);
    std::println("-- Actor");
    Actor ana{"Ana Martínez Ruiz", {12, 13}};
    Actor tour{std::move(ana)};
    std::println("[{}] {} · [{}] {}", ana.name, ana.shows, tour.name, tour.shows);
}
