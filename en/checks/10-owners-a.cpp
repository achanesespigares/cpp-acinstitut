#include <memory>
#include <print>
#include <utility>

class Spotlight {
public:
    explicit Spotlight(int n) : n_{n} {}
    ~Spotlight() { std::println("  spotlight {} goes off", n_); }
    int number() const { return n_; }
private:
    int n_;
};

void install(const Spotlight& f) { std::println("Installing spotlight {}", f.number()); }

class Props {
public:
    explicit Props(int n) : n_{n}, pieces_{std::make_unique<int[]>(n)} {}
    int size() const { return n_; }
    bool full() const { return pieces_ != nullptr; }
private:
    int n_;
    std::unique_ptr<int[]> pieces_;
};

struct Node {
    int n;
    std::weak_ptr<Node> other;
    ~Node() { std::println("node {} dies", n); }
};

int main() {
    std::println("sizeof: int* {} · unique_ptr<int> {} · shared_ptr<int> {}", sizeof(int*), sizeof(std::unique_ptr<int>), sizeof(std::shared_ptr<int>));
    auto zeros = std::make_unique<int[]>(3);
    std::println("make_unique<int[]>(3): {} {} {}", zeros[0], zeros[1], zeros[2]);
    std::println("-- exercise 4, with const Spotlight&");
    {
        auto spotlight = std::make_unique<Spotlight>(5);
        install(*spotlight);
        std::println("Any spotlight left? {}", spotlight != nullptr);
        std::println("End of the block");
    }
    std::println("-- exercise 5");
    auto a = std::make_shared<int>(1);
    auto b = a;
    auto c = b;
    b.reset();
    std::println("a.use_count() = {}", a.use_count());
    std::println("-- exercise 7");
    Props trunk{3};
    Props tour{std::move(trunk)};
    std::println("trunk: size {} full {} · tour: size {} full {}", trunk.size(), trunk.full(), tour.size(), tour.full());
    std::println("-- exercise 8");
    std::weak_ptr<Node> grade;
    {
        auto x = std::make_shared<Node>(1);
        auto y = std::make_shared<Node>(2);
        x->other = y;
        y->other = x;
        grade = y;
        std::println("End of the block");
    }
    std::println("empty lock(): {}", grade.lock() == nullptr);
}
