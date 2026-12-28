#include <algorithm>
#include <print>
#include <string>
#include <string_view>
#include <vector>

int* prepare() {
    int grade{7};
    return &grade;
}

const std::string& longer(const std::string& a, const std::string& b) {
    return a.size() > b.size() ? a : b;
}

std::string title() {
    return "Hamlet";
}

void greet(std::string_view name) {
    std::println("Hello, {}", name);
}

class Poster {
public:
    explicit Poster(const std::string& name) : name_{name} {}
private:
    const std::string& name_;
};

Poster make_poster() {
    std::string name{"Ana Martínez Ruiz"};
    Poster poster{name};
    return poster;
}

int main() {
    std::println("prepare() == nullptr: {}", prepare() == nullptr);
    std::vector<int> grades{7, 9};
    std::size_t i{0};
    grades.push_back(6);
    std::println("grades[i]: {}", grades[i]);
    const std::string& t = title();
    std::println("{}", t);
    const std::string& h = std::string{"Hamlet"}.substr(0, 3);
    std::println("{}", h);
    greet(std::string{"Ana"});
    const int& r = std::max(1, 2);
    const std::string& g = longer(title(), "King Lear");
    (void)r;
    (void)g;
    Poster c = make_poster();
    (void)c;
}
