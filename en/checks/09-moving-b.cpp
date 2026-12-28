#include <algorithm>
#include <print>
#include <utility>

class Props {
public:
    explicit Props(int n) : n_{n}, pieces_{new int[n]{}} {}
    Props(Props&& original) noexcept : n_{original.n_}, pieces_{original.pieces_} {
        original.n_ = 0;
        original.pieces_ = nullptr;
    }
    Props& operator=(Props&& original) noexcept {
        std::swap(n_, original.n_);
        std::swap(pieces_, original.pieces_);
        return *this;
    }
    ~Props() { delete[] pieces_; }
    int size() const { return n_; }
private:
    int n_;
    int* pieces_;
};

int main() {
    Props trunk{3};
    Props tour{2};
    tour = std::move(trunk);
    std::println("with swap: trunk {} · tour {}", trunk.size(), tour.size());
    Props d{Props{4}};
    std::println("d {}", d.size());
}
