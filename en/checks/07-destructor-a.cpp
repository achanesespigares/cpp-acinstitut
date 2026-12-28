#include <print>
#include <string>
#include <vector>

class Hall {
public:
    explicit Hall(std::string name) : name_{name} {
        std::println("{}: lights on", name_);
    }
    ~Hall() {
        std::println("{}: lights off", name_);
    }
private:
    std::string name_;
};

class Spotlight {
public:
    explicit Spotlight(int n) : n_{n} { std::println("on {}", n_); }
    ~Spotlight() { std::println("off {}", n_); }
private:
    int n_;
};

class DressingRoom {
public:
    explicit DressingRoom(int& keys) : keys_{keys} { keys_ -= 1; }
    ~DressingRoom() { keys_ += 1; }
private:
    int& keys_;
};

void show() {
    Hall s{"Show"};
}

int main() {
    {
        Hall a{"A"};
        Hall b{"B"};
        {
            Hall c{"C"};
        }
        Hall d{"D"};
    }
    std::println("--");
    show();
    show();
    std::println("--");
    for (int i{1}; i <= 3; ++i) {
        Spotlight f{i};
    }
    std::println("--");
    {
        std::vector<Hall> v;
        v.reserve(3);
        v.emplace_back("A");
        v.emplace_back("B");
        v.emplace_back("C");
    }
    std::println("--");
    int keys{3};
    DressingRoom{keys};
    std::println("{} keys left", keys);
}
