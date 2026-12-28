#include <numeric>
#include <print>
#include <string>

struct Show {
    std::string play;
    int day;
    double price;
};

class Hall {
public:
    Hall(int capacity) : capacity_{capacity < 0 ? 0 : capacity}, sold_{0} {}
    bool sell(int n) {
        if (n < 0 || sold_ + n > capacity_) {
            return false;
        }
        sold_ += n;
        return true;
    }
    bool refund(int n) {
        if (n < 0 || n > sold_) {
            return false;
        }
        sold_ -= n;
        return true;
    }
    bool full() const { return sold_ == capacity_; }
    int available() const { return capacity_ - sold_; }
private:
    int capacity_;
    int sold_;
};

class Fraction {
public:
    Fraction(int p, int q) {
        const int d{std::gcd(p, q)};
        const int sign{q < 0 ? -1 : 1};
        p_ = sign * p / d;
        q_ = sign * q / d;
    }
    void print() const {
        std::println("{}/{}", p_, q_);
    }
private:
    int p_;
    int q_;
};

struct S1 { char a; double b; char c; };
struct S2 { double b; char a; char c; };

int main() {
    const Show f{"Fuenteovejuna", 14, 18.5};
    std::println("{}, day {}: {} euros", f.play, f.day, f.price);
    Hall s{10};
    const bool a{s.sell(10)};
    const bool b{s.full()};
    const bool c{s.refund(11)};
    const bool d{s.refund(4)};
    std::println("{} {} {} {}", a, b, c, d);
    std::println("{}", s.available());
    const Hall strange{-10};
    std::println("strange: {}", strange.available());
    std::println("{} {}", sizeof(S1), sizeof(S2));
    Fraction{6, -8}.print();
    Fraction{-6, -8}.print();
}
