---
title: Operators of your own
subtitle: The language of the play
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

In the theater, light mixes. A spotlight with a red filter and another with a green filter, pointed at the same spot, give **yellow**. Add blue on top, and you get white. The lighting technician doesn't say “mix the first one with the second one”: they say “red **plus** green”.

`5 + 3`, `std::string{"Ana"} + " Ruiz"`, `a == b`: the types of the language and of the library speak in symbols. A class of your own, such as a `Color`, doesn't: so far you'd have to write `mix(red, green)` or `equal(a, b)`.

## The question

Can a class of your own speak the same language as the built-in types, with `+`, `==`, `<` or `println`? And what rules should it follow so as not to confuse whoever reads it?

## The idea

An operator is a function with a special name: `a + b` is another way of writing `operator+(a, b)`. If you write a function called `operator+` that receives two `Color`s, `red + green` calls it. The same goes for almost all the symbols: `operator==`, `operator<`, `operator+=`, `operator[]`…

The only real rule is common sense: **an operator should do what its symbol promises**. `+` adds or joins, `==` compares, `<` orders. If `+` deleted a file, the program would compile and nobody would understand it.

## Building it

### 1 · Red plus green

A color of light is a card with three intensities, from 0 to 255. Adding two lights means adding each intensity, without going past 255:

:::{tip} Predict
Without the function `operator+`, would `red + green` compile? And what is the value of `yellow` with it?
:::

```cpp
#include <algorithm>
#include <print>

struct Color {
    int red;
    int green;
    int blue;
};

Color operator+(const Color& a, const Color& b) {
    Color mix{};
    mix.red = std::min(a.red + b.red, 255);
    mix.green = std::min(a.green + b.green, 255);
    mix.blue = std::min(a.blue + b.blue, 255);
    return mix;
}

int main() {
    const Color red{255, 0, 0};
    const Color green{0, 255, 0};
    const Color yellow = red + green;
    std::println("yellow: {} {} {}", yellow.red, yellow.green, yellow.blue);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/13-operadores-1.json","config":{"etiqueta":"operator+","idea":"Line 21 looks like a sum, but look at the stack: a function is called.","titulo":"Red plus green"}}
```

`red + green` is a **function call**: the frame of `operator+` appears, with `a` and `b` as other names for `red` and `green`. Inside it, `mix` is built intensity by intensity, and the function returns it: it is the `yellow` in `main`. Without that function, GCC would say *no match for 'operator+' (operand types are 'Color' and 'Color')*: it doesn't know how to add colors until you teach it.

Two design decisions:

- The parameters are passed by `const Color&`, as usual when you read something that isn't small (chapter 5), and the function returns a new `Color`: `red` and `green` don't change, just as `5 + 3` doesn't change the 5.
- It's a **free function**, outside the class. That way it treats both operands alike, and it reads as what it is: an operation between two colors.

`std::min(…, 255)` is saturation: a spotlight can't give more than the maximum. With it, `Color{200, 0, 0} + Color{100, 50, 0}` gives `{255, 50, 0}`.

### 2 · Comparing without writing anything

`==` doesn't come built in either: comparing two `Color`s is an error, *no match for 'operator=='*. Since C++20, to compare field by field, all you have to do is ask:

:::{tip} Predict
`<=>` compares field by field, starting with the first one. Is `red < green`?
:::

```cpp
#include <compare>
#include <print>

struct Color {
    int red;
    int green;
    int blue;

    bool operator==(const Color&) const = default;
    auto operator<=>(const Color&) const = default;
};

int main() {
    const Color red{255, 0, 0};
    const Color green{0, 255, 0};
    const Color yellow{255, 255, 0};
    std::println("yellow == {{255, 255, 0}}? {}", yellow == Color{255, 255, 0});
    std::println("yellow != red? {}", yellow != red);
    std::println("red < green? {}", red < green);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/13-operadores-2.json","config":{"etiqueta":"== and <=>","idea":"The compiler writes the comparisons: no new frame appears.","titulo":"Comparing without writing anything"}}
```

`= default` asks the compiler to write the comparison field by field, the way we asked for the destructor in chapter 12. And those two lines give you **all six** operators:

- `==` compares `red` with `red`, `green` with `green` and `blue` with `blue`. You don't need to write `!=`: the compiler rewrites it as `!(a == b)`.
- `<=>`, the **three-way comparison** (because of its shape, the “spaceship” operator), says in one go whether a color is less than, equal to or greater than another. The compiler uses it to write `<`, `<=`, `>` and `>=`.

It's dictionary order: first it looks at `red`, and only if there is a tie does it look at `green`. That's why `red < green` is `false`: 255 is not less than 0. It's an arbitrary order for a color, but it's useful for something specific: storing colors in a `std::set` or sorting a palette.

`{{` in the text of `println` prints a brace: a single `{` would open a placeholder for a value.

### 3 · Teaching `println` to print it

`std::println("{}", yellow)` doesn't compile without help either. The output is long, but the first error says it all: *std::formatter must be specialized for each type being formatted*. `println` looks for a `std::formatter<Color>`, a small class that knows how to print a `Color`, and you have to give it one:

```cpp
#include <format>
#include <print>

struct Color {
    int red;
    int green;
    int blue;
};

template <>
struct std::formatter<Color> {
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();
    }

    auto format(const Color& c, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "rgb({}, {}, {})", c.red, c.green, c.blue);
    }
};

int main() {
    const Color yellow{255, 255, 0};
    std::println("The light is {}", yellow);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/13-operadores-3.json","config":{"etiqueta":"std::formatter","idea":"println knows nothing about colors: it calls the format function we've written.","titulo":"Teaching println to print it"}}
```

The viewer shows it: `println` knows nothing about colors, but when it reaches the placeholder `{}` it first calls `parse` and then `format`, the two functions we've written. They're always the same two:

- `parse` reads what goes inside the braces, such as the `:.2f` of a number. Nothing is allowed here, so it returns the beginning without reading.
- `format` writes the color to `ctx.out()`, the output that `println` is preparing. `std::format_to` works like `println`, but it writes there.

`template <>` is the way of saying “for the specific case of `Color`”: `std::formatter` is a template, the script with a blank role from chapter 17. Before C++20 people used `operator<<` with `std::cout`: `std::cout << yellow`. It still works if you write that operator, and it's what you'll find in a lot of code.

### 4 · `+=` and `+`, as a pair

`a += b` changes `a`; `a + b` makes a new object. The usual approach is to write `+=` first, as a method because it changes the object, and to build `+` on top of it:

```cpp
#include <algorithm>
#include <print>

struct Color {
    int red;
    int green;
    int blue;

    Color& operator+=(const Color& other) {
        red = std::min(red + other.red, 255);
        green = std::min(green + other.green, 255);
        blue = std::min(blue + other.blue, 255);
        return *this;
    }
};

Color operator+(Color a, const Color& b) {
    a += b;
    return a;
}

int main() {
    Color scene{0, 0, 0};
    scene += Color{255, 0, 0};
    scene += Color{0, 0, 255};
    const Color white = scene + Color{0, 255, 0};
    std::println("scene: {} {} {}", scene.red, scene.green, scene.blue);
    std::println("white: {} {} {}", white.red, white.green, white.blue);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/13-operadores-4.json","config":{"etiqueta":"+= and +","idea":"operator+ receives a by value: a copy that it can change without touching scene.","titulo":"As a pair"}}
```

- `operator+=` returns `*this`, the object itself, by reference: that way `a += b += c` works as it does with `int`. `*this` is the object that `this` points to (chapter 6).
- `operator+` receives `a` **by value**: `a` is a copy (chapter 8), and the function changes it with `+=` and returns it. `scene` isn't touched, and the saturation is written only once.

### 5 · What's best avoided

Almost every operator can be overloaded, but not all of them should be:

- `&&` and `||` lose their **short circuit** when they're overloaded: the real one doesn't evaluate the second side if the first one already decides (in `x != 0 && 10 / x > 1`, the division is never done if `x` is 0); one of your own is an ordinary function and always evaluates both.
- The comma `,` and the address-of operator `&` can be overloaded, but you should almost never do it.
- You can't invent new symbols (there is no `**`) or change the precedence: `a + b * c` multiplies first, whether they're `int`s or `Color`s.

And one rule for the ones you do write: they should respect the symbol's properties. If `a + b` is a sum, people expect `b + a` to give the same thing, and `a + b + c` not to depend on where you put the parentheses. The sum of colors with saturation satisfies both.

::::{div}
:class: afondo

### 6 · `explicit operator bool`

Sometimes an object has a natural “yes or no”: a color is on if some intensity isn't zero. A conversion operator lets you write `if (color)`:

```cpp
struct Color {
    int red;
    int green;
    int blue;

    explicit operator bool() const {
        return red != 0 || green != 0 || blue != 0;
    }
};

Color off{0, 0, 0};
if (off) { … }     // compiles: inside an if it is converted
bool b = off;      // error: the conversion is explicit
int n = off + 1;   // error: without explicit, it would be 1
```

`explicit` does the same thing as in the constructors of chapter 6: it converts only when you ask for it or when the context is clearly a yes or no (`if`, `while`, `!`, `&&`). Without `explicit`, a `Color` would be converted into a `bool`, and a `bool` into an `int`, and `off + 1` would give 1 without a complaint.

### 7 · `operator()`: objects you can call

The call operator turns an object into something you use like a function:

```cpp
struct Dim {
    int percent;

    Color operator()(const Color& c) const {
        return Color{c.red * percent / 100, c.green * percent / 100, c.blue * percent / 100};
    }
};

const Dim by_half{50};
const Color faint = by_half(yellow);   // {127, 127, 0}
```

`by_half` is an object with one piece of data, the percentage, and at the same time you call it like a function. It's exactly what a **lambda** will do in chapter 16: the compiler will write this class for us.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Adding two `Color`s | A function: `mix(a, b)` | `operator+` | `impl Add for Color` |
| Comparing field by field | By hand, field by field | `= default` on `==` and `<=>` | `#[derive(PartialEq, PartialOrd)]` |
| Printing it with `println` | A `printf` of each field | `std::formatter<Color>` | `impl Display for Color` |
| Inventing new operators | No | No | No |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Physics.** The sum of colors in this chapter is the **additive mixing** of light: red, green and blue add up to white, and they're the colors of the pixels in any screen. James Clerk Maxwell used it in 1861 to project the first color photograph, a tartan ribbon photographed three times, with a red, a green and a blue filter. Paint is a different operator: with pigments, the mixing is **subtractive**, and yellow with blue gives green.
- **Mathematics.** The `+` of numbers, the `+` of vectors, the `+` of matrices and the `+` of functions are different operations with the same symbol, and we accept it because they all have the same properties: they're associative and commutative, and they have an identity element. It's the rule in section 5: reusing the symbol is a contract. The three-way comparison has its own history too: Herb Sutter proposed it in 2017, under the name “consistent comparison”, and it entered C++20.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/traits","texto":"In Rust, adding means implementing the `Add` trait, and printing with `println!` means implementing `Display`."},
{"libro":"python","ruta":"/chapters/classes-in-depth","texto":"In Python, `==` is `__eq__` and the way an object prints itself is `__repr__`: the methods with double underscores."}
]}
```

## What is still missing

So far, when something may be missing, we've used a special value: `nullptr` for the pointer that doesn't point to anything, `-1` for “not found”, a `Color{0, 0, 0}` for “no color”… But black is a real color, and a `-1` can slip into a sum without anyone noticing. Is there a way to say “there may be nothing here” that the compiler understands and that makes you look before you use it?

## Exercises

1. **What is called?** Translate each line into the function it calls: (a) `red + green` (b) `scene += blue` (c) `a == b` (d) `a != b` (e) `std::println("{}", a)`.

2. **Saturation.** What do `Color{200, 100, 0} + Color{100, 200, 0}` and `Color{0, 0, 0} + Color{0, 0, 0}` give? What is the identity element of the sum of colors?

3. **Commutative and associative.** Does `a + b` give the same as `b + a`? And `(a + b) + c` the same as `a + (b + c)`? Reason it out with the saturation.

4. **The order.** With the `<=>` from section 2, sort from smallest to largest: `{0, 255, 0}`, `{255, 0, 0}`, `{0, 0, 255}`, `{0, 255, 255}`.

5. **Subtracting light.** Write `operator-` for two colors, one that doesn't go below 0. Is it commutative? Should it exist?

6. **A surprise operator.** Someone defines `operator*` between two colors as “the brighter of the two”. What's the problem with it?

::::{div}
:class: afondo
7. **Without `explicit`.** If `operator bool` weren't `explicit`, what would `int n = Color{0, 0, 0} + 1;` give? And `Color{0, 0, 0} == 0`?

8. **One more dimmer.** With the `Dim` from section 7, what does `Dim{50}(Dim{50}(Color{255, 255, 255}))` give? Is it exactly a quarter of 255?
::::

## Answers

1. (a) `operator+(red, green)`. (b) `scene.operator+=(blue)`. (c) `a.operator==(b)`, written by the compiler. (d) `!(a == b)`: the compiler rewrites it. (e) `std::formatter<Color>::format`, called from `println`.
2. `{255, 255, 0}` and `{0, 0, 0}`. The identity is black, `{0, 0, 0}`: adding it changes nothing.
3. It's commutative: `std::min(x + y, 255)` is the same as `std::min(y + x, 255)`. It's associative too, because the intensities are never negative: both ways give `std::min(x + y + z, 255)` for each intensity.
4. `{0, 0, 255}`, `{0, 255, 0}`, `{0, 255, 255}`, `{255, 0, 0}`: red decides first; if red ties at 0, green decides; and if green ties too, blue decides.
5. `Color operator-(const Color& a, const Color& b)` with `std::max(a.red - b.red, 0)` in each intensity. It isn't commutative. Whether it should exist is debatable: “taking light away” makes sense with filters, but if its meaning isn't obvious, a function with a name, such as `filter`, is easier to understand.
6. `*` promises a multiplication, with its properties (for example, that multiplying by zero gives zero, or that it distributes over `+`). “The brighter one” has neither: a function `brighter(a, b)` says what it does.

::::{div}
:class: afondo
7. `Color{0, 0, 0}` would be converted into `false`, and `false` into 0: `n` would be 1, with no warning. `Color{0, 0, 0} == 0` would compare `false == 0` and give `true`. That's why `explicit` is there.
8. `{63, 63, 63}`, and it isn't exact. The first dimming gives `255 * 50 / 100 = 127` (C++'s integer division throws the decimals away: 127.5 → 127) and the second, `127 * 50 / 100 = 63` (63.5 → 63). With real numbers it would be 63.75: the two roundings down add up.
::::
