#include <algorithm>
#include <print>
#include <string>
#include <utility>
#include <vector>

struct Actor {
    std::string name;
    std::vector<int> shows;
};

class Spotlight {
public:
    explicit Spotlight(int n) : n_{n} {}
    Spotlight(const Spotlight& other) : n_{other.n_} { std::println("  copy {}", n_); }
private:
    int n_;
};

void check(Spotlight f) { (void)f; }
void look(const Spotlight& f) { (void)f; }

class Props {
public:
    explicit Props(int n) : n_{n}, pieces_{new int[n]{}} {}
    Props(const Props& other) : n_{other.n_}, pieces_{new int[other.n_]} {
        std::copy_n(other.pieces_, n_, pieces_);
    }
    Props& operator=(Props other) {
        std::swap(n_, other.n_);
        std::swap(pieces_, other.pieces_);
        return *this;
    }
    ~Props() { delete[] pieces_; }
    void put(int i, int p) { pieces_[i] = p; }
    int get(int i) const { return pieces_[i]; }
private:
    int n_;
    int* pieces_;
};

int main() {
    Actor a{"Ana", {1}};
    Actor b{a};
    b.shows[0] = 5;
    std::println("{} {}", a.shows[0], b.shows[0]);
    std::println("with reserve:");
    {
        const Spotlight first{1};
        check(first);
        std::vector<Spotlight> spotlights;
        spotlights.reserve(3);
        spotlights.push_back(first);
        spotlights.push_back(Spotlight{2});
        spotlights.push_back(Spotlight{3});
    }
    std::println("with reserve and const&:");
    {
        const Spotlight first{1};
        look(first);
        std::vector<Spotlight> spotlights;
        spotlights.reserve(3);
        spotlights.push_back(first);
        spotlights.push_back(Spotlight{2});
        spotlights.push_back(Spotlight{3});
    }
    const std::vector<int> v1(3), v2{3}, v3(3, 7), v4{3, 7};
    std::println("{} {} {} {}", v1, v2, v3, v4);
    Props x{3};
    x.put(0, 7);
    Props y{2};
    y = x;
    x = x;
    y.put(0, 9);
    std::println("x {} y {}", x.get(0), y.get(0));
}
