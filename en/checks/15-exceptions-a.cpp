// Chapter 15 · checks for sections 4 to 6 and for the answers
#include <optional>
#include <print>
#include <stdexcept>
#include <string>
#include <utility>

class Lights {
public:
    explicit Lights(std::string section) : section_{std::move(section)} {}
    ~Lights() {
        std::println("  Lights off: {}", section_);
    }

private:
    std::string section_;
};

class Piece {
public:
    explicit Piece(std::string name) : name_{std::move(name)} {
        std::println("  {} is born", name_);
    }
    ~Piece() {
        std::println("  {} dies", name_);
    }

private:
    std::string name_;
};

class Scenery {
public:
    Scenery() {
        std::println("  body of Scenery");
        throw std::runtime_error("it breaks");
    }
    ~Scenery() {
        std::println("  Scenery dies");
    }

private:
    Piece backdrop_{"backdrop"};
    Piece door_{"door"};
};

class SoldOut : public std::runtime_error {
public:
    explicit SoldOut(int left)
        : std::runtime_error{"tickets left: " + std::to_string(left)}, left_{left} {}
    int left() const {
        return left_;
    }

private:
    int left_;
};

void throws() {
    throw std::runtime_error("x");
}

void three() {
    const Lights a{"a"};
    const Lights b{"b"};
    const Lights c{"c"};
    throw std::runtime_error("it falls");
}

std::optional<int> sell(int left, int requested) {
    if (requested > left) {
        return std::nullopt;
    }
    return left - requested;
}

int main() {
    std::println("ex1:");
    try {
        std::println("  A");
        throws();
        std::println("  B");
    } catch (const std::runtime_error&) {
        std::println("  C");
    }
    std::println("  D");
    std::println("ex2:");
    try {
        three();
    } catch (const std::exception&) {
    }
    std::println("ex4:");
    try {
        throw std::out_of_range("outside");
    } catch (std::exception e) {
        std::println("  by value: {}", e.what());
    }
    std::println("ex5: {} {}", sell(10, 4).value_or(-1), sell(6, 8).has_value());
    std::println("ex6:");
    try {
        Scenery d;
    } catch (const std::exception& e) {
        std::println("  caught: {}", e.what());
    }
    std::println("ex7:");
    try {
        try {
            throw std::out_of_range("outside");
        } catch (const std::exception&) {
            throw;
        }
    } catch (const std::out_of_range& e) {
        std::println("  throw;  → out_of_range ({})", e.what());
    } catch (const std::exception& e) {
        std::println("  throw;  → exception ({})", e.what());
    }
    try {
        try {
            throw std::out_of_range("outside");
        } catch (const std::exception& e) {
            throw e;
        }
    } catch (const std::out_of_range& e) {
        std::println("  throw e → out_of_range ({})", e.what());
    } catch (const std::exception& e) {
        std::println("  throw e → exception ({})", e.what());
    }
    std::println("6:");
    try {
        throw SoldOut{3};
    } catch (const SoldOut& e) {
        std::println("  {} · left() = {}", e.what(), e.left());
    }
    try {
        try {
            throw SoldOut{0};
        } catch (...) {
            std::println("  catch (...) cleans up and rethrows");
            throw;
        }
    } catch (const std::runtime_error& e) {
        std::println("  above, as runtime_error: {}", e.what());
    }
}
