// Chapter 13 · checks for sections 2 to 7 and for the answers
#include <algorithm>
#include <compare>
#include <format>
#include <iostream>
#include <print>
#include <set>
#include <vector>

struct Color {
    int red;
    int green;
    int blue;

    bool operator==(const Color&) const = default;
    auto operator<=>(const Color&) const = default;

    Color& operator+=(const Color& other) {
        red = std::min(red + other.red, 255);
        green = std::min(green + other.green, 255);
        blue = std::min(blue + other.blue, 255);
        return *this;
    }

    explicit operator bool() const {
        return red != 0 || green != 0 || blue != 0;
    }
};

Color operator+(Color a, const Color& b) {
    a += b;
    return a;
}

Color operator-(const Color& a, const Color& b) {
    return Color{std::max(a.red - b.red, 0), std::max(a.green - b.green, 0), std::max(a.blue - b.blue, 0)};
}

template <>
struct std::formatter<Color> {
    constexpr auto parse(std::format_parse_context& ctx) { return ctx.begin(); }
    auto format(const Color& c, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "rgb({}, {}, {})", c.red, c.green, c.blue);
    }
};

std::ostream& operator<<(std::ostream& os, const Color& c) {
    return os << "rgb(" << c.red << ", " << c.green << ", " << c.blue << ")";
}

struct Dim {
    int percent;
    Color operator()(const Color& c) const {
        return Color{c.red * percent / 100, c.green * percent / 100, c.blue * percent / 100};
    }
};

int main() {
    const Color red{255, 0, 0}, green{0, 255, 0}, blue{0, 0, 255};
    std::println("1. red + green = {}; + blue = {}", red + green, red + green + blue);
    std::println("   saturation: {}", Color{200, 0, 0} + Color{100, 50, 0});
    std::println("2. == {} · != {} · red < green {} · green < red {}", (red + green) == Color{255, 255, 0},
                 (red + green) != red, red < green, green < red);
    std::set<Color> palette{red, green, blue, red};
    std::println("   set: {} colors", palette.size());
    std::cout << "3. cout: " << blue << '\n';
    Color scene{0, 0, 0};
    scene += red;
    scene += blue;
    std::println("4. scene {} · white {}", scene, scene + green);
    Color off{0, 0, 0};
    std::println("6. if (off): {} · if (red): {}", static_cast<bool>(off), static_cast<bool>(red));
    const Color yellow{255, 255, 0};
    std::println("7. by half: {}", Dim{50}(yellow));
    // exercises
    std::println("ex2 {} · {}", Color{200, 100, 0} + Color{100, 200, 0}, Color{0, 0, 0} + Color{0, 0, 0});
    bool comm = true, assoc = true;
    std::vector<int> v{0, 1, 50, 100, 127, 128, 200, 254, 255};
    for (int x : v) for (int y : v) for (int z : v) {
        Color a{x, y, z}, b{y, z, x}, c{z, x, y};
        comm = comm && (a + b == b + a);
        assoc = assoc && ((a + b) + c == a + (b + c));
    }
    std::println("ex3 commutative {} · associative {}", comm, assoc);
    std::vector<Color> list{{0, 255, 0}, {255, 0, 0}, {0, 0, 255}, {0, 255, 255}};
    std::ranges::sort(list);
    for (const Color& c : list) std::print("{} ", c);
    std::println("← ex4");
    std::println("ex5 {} · {}", Color{100, 50, 0} - Color{50, 100, 0}, Color{50, 100, 0} - Color{100, 50, 0});
    std::println("ex8 {}", Dim{50}(Dim{50}(Color{255, 255, 255})));
}
