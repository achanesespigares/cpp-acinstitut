---
title: Templates
subtitle: The blank role
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

There are plays that leave one role **blank**. The script says what the character does (“comes in, looks at the two of them and picks the larger one”), but not who plays the part. Each company puts in its own actor, and the role works for anyone who knows how to do what the script asks for.

With what we've seen, writing “the larger of two” forces you to write it many times: `larger` for two `int`s, another `larger` for two `double`s, another for two `std::string`s. All three are the same letter for letter; only the type changes. Meanwhile, `std::ranges::sort` sorts a `vector<std::string>` and a `vector<int>`, and `std::optional` holds an `int` or a `Color` that nobody in the library had ever heard of. Someone has written those pieces **just once**.

## The question

How do you write a function, or a class, that doesn't yet know what type it's going to work for? And what does the compiler do with it when it finally knows?

## The idea

A **template** is code with the type left blank:

```cpp
template <typename T>
T larger(const T& a, const T& b);
```

`template <typename T>` gives notice: what follows uses a type that doesn't have a name yet, `T`. It isn't a function yet: it's the script. When the program calls `larger(3, 7)`, the compiler sees that `T` has to be `int`, **writes** a function `larger` with `int` in each blank and compiles it like any other. If it's then called with two `std::string`s, it writes another one. Each of those copies is called an **instantiation** of the template.

All of this happens at compile time. At runtime there are no templates: there are ordinary functions, one for each type, as if we had written them by hand.

## Building it

### 1 · A role for anyone

:::{tip} Predict
`larger` is called twice, with different types. How many `larger` functions are there in the program that runs?
:::

```cpp
#include <print>
#include <string>

template <typename T>
T larger(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

int main() {
    const int tickets = larger(120, 95);
    const std::string ana{"Ana"};
    const std::string luis{"Luis"};
    const std::string first = larger(ana, luis);
    std::println("{} tickets · {}", tickets, first);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/17-plantillas-1.json","config":{"etiqueta":"template","idea":"Look at the names of the frames: larger<int> and larger<std::string>. They are two different functions.","titulo":"A role for anyone"}}
```

On the stack two frames appear with different names: `larger<int>` and `larger<std::string>`. They're two functions that the compiler has written from the same script:

- In the first one, `a` and `b` are `const int&` and `a < b` compares numbers.
- In the second they are `const std::string&` and `a < b` compares strings in alphabetical order, as in a dictionary: “Luis” comes after “Ana”, so it's the larger one.

Nobody has written `<int>` or `<std::string>`: the compiler **deduces** `T` by looking at the arguments. The same `a < b` does very different things in each copy, and that's why the template works: it uses only operations that both types know how to do.

### 2 · Two different actors for a single role

The template says that `a` and `b` are of the **same** type `T`. What happens if they aren't?

```cpp
#include <print>

template <typename T>
T larger(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

int main() {
    const double price = larger(20, 17.5);
    std::println("{}", price);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/17-plantillas-2.json","config":{"etiqueta":"deduction","idea":"20 says that T is int; 17.5, that it is double. The compiler doesn't choose: it refuses.","titulo":"Two actors for one role"}}
```

The compiler explains it in a note: *deduced conflicting types for parameter 'const T' ('int' and 'double')*. With an ordinary function, the `20` would simply have been converted into a `double`; with a template, you first have to know what `T` is, and each argument says something different. It doesn't guess.

You fix it by giving the type by hand, `larger<double>(20, 17.5)`, or by writing `20.0`. The `< >` after the name are the same ones as in `std::vector<int>`: they fill in the blank.

### 3 · What the role asks for

The template doesn't say which types it accepts, but it **uses** `a < b`. A type without `<` can't play the role:

```cpp
#include <print>

template <typename T>
T larger(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

struct Color {
    int red;
    int green;
    int blue;
};

int main() {
    const Color red{255, 0, 0};
    const Color blue{0, 0, 255};
    const Color c = larger(red, blue);
    std::println("{} {} {}", c.red, c.green, c.blue);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/17-plantillas-3.json","config":{"etiqueta":"instantiation","idea":"The error isn't on line 20, where the call is: it's inside the template, on line 5, which is where the < is used.","titulo":"What the role asks for"}}
```

GCC writes the message in three parts, and you read it like this:

1. *In instantiation of 'T larger(const T&, const T&) [with T = Color]'*: while writing the copy for `Color`…
2. *required from here*, on line 20: … which was needed because of this call…
3. *no match for 'operator<' (operand types are 'const Color' and 'const Color')*, on line 5: … the compiler has reached `a < b` and `Color` doesn't know how to compare itself.

The viewer goes through them in the order in which they happened: first the call on line 20, which asks for the template; then the header of `larger`, where the compiler starts writing the copy for `Color`; and last, line 5, where it breaks. If one template calls another, there are more *required from* lines, one for each step in the chain.

The error appears **inside** the template, on a line that the caller didn't write. With large templates, like those in the library, these messages can take up hundreds of lines, all to say that a type didn't know how to do something. You fix it by giving `Color` its `operator<`, or its `<=>`, as in chapter 13. And you'd avoid the long message if the template **said** from the start what it asks for: that's the next chapter.

### 4 · A class with the type left blank

Classes can be templates too. A **stack** is a pile of things where the last one in is the first one out, like the backdrops stacked up in the wings:

```cpp
#include <print>
#include <string>
#include <utility>
#include <vector>

template <typename T>
class Stack {
public:
    void put(T thing) {
        things_.push_back(std::move(thing));
    }
    T take() {
        T top = std::move(things_.back());
        things_.pop_back();
        return top;
    }
    bool empty() const {
        return things_.empty();
    }

private:
    std::vector<T> things_;
};

int main() {
    Stack<std::string> backdrops;
    backdrops.put("forest");
    backdrops.put("palace");
    while (!backdrops.empty()) {
        std::println("Out comes {}", backdrops.take());
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/17-plantillas-4.json","config":{"etiqueta":"Stack<T>","idea":"The palace goes in last and comes out first. Look at the names: Stack<std::string>::put.","titulo":"A class with the type left blank"}}
```

- `Stack<std::string>` is a class that the compiler writes with `std::string` in each `T`. `Stack<int>` would be a different class, with its `vector<int>` inside. Both take up 24 bytes, those of the `vector`.
- The functions of a template class are written only if they're used. If nobody calls `empty()` for a type, that copy doesn't exist.
- `put` receives by value and moves, like the `Light{std::move(name)}` in chapter 12; `take` moves the top one before removing it, so as not to copy a string that is going to disappear.

`take` on an empty stack would call `back()` on an empty `vector`: undefined behavior. With what we saw in chapter 14, a better `take` would return a `std::optional<T>`.

### 5 · Numbers as parameters

What goes between `< >` doesn't have to be a type. `std::array<int, 4>` is an array of a fixed size, and the 4 is part of the type: `std::array<int, 3>` and `std::array<int, 4>` are different types, of 12 and 16 bytes, with nothing on the heap. A template can receive that number:

```cpp
template <typename T, std::size_t N>
T add_up(const std::array<T, N>& data) {
    T total{};
    for (const T& x : data) {
        total += x;
    }
    return total;
}
```

`add_up` deduces `T` and `N` from what it receives: with a `std::array<int, 3>` it writes `add_up<int, 3>`, and with one of 4, `add_up<int, 4>`. The size is known at compile time, and the compiler can take advantage of it, for example, to unroll the loop.

::::{div}
:class: afondo

### 6 · `auto` in the parameters and `if constexpr`

The generic lambda in chapter 16 had `auto` in its parameters. Since C++20 an ordinary function can have it too:

```cpp
auto larger(const auto& a, const auto& b) {
    if (a < b) {
        return b;
    }
    return a;
}
```

It's a template written in short form, with one difference: each `auto` is a **different** blank type. `larger(3, 7.5)` can now be called, and the compiler writes `larger<int, double>`. But this version has a trap of its own: the two `return` statements return different types (`double` and `int`), and it doesn't compile until the two agree, for example by using the `? :` operator.

Inside a template, sometimes the work depends on the type. `if constexpr` decides **at compile time**, and the branch that doesn't apply isn't even written in that copy:

```cpp
template <typename T>
void describe(const T& x) {
    if constexpr (std::is_integral_v<T>) {
        std::println("{} is an integer", x);
    } else {
        std::println("{} isn't an integer", x);
    }
}
```

`std::is_integral_v<T>` (from `<type_traits>`) is a question about the type that is answered at compile time: `true` for `int`, `false` for `double` or `std::string`.

### 7 · Where a template's code lives

`nm -C`, which lists the functions in an executable, shows what the compiler has written for a program with `larger`, `Stack` and `add_up`:

```text
int larger<int>(int const&, int const&)
double larger<double>(double const&, double const&)
char larger<char>(char const&, char const&)
std::string larger<std::string>(std::string const&, std::string const&)
Stack<int>::put(int const&)
Stack<int>::take()
int add_up<int, 3ul>(std::array<int, 3ul> const&)
int add_up<int, 4ul>(std::array<int, 4ul> const&)
```

(The name of the `std::string` one is much longer in reality: that's what `std::string` is called internally.) There are two practical consequences:

- **One copy per type**: the executable grows with each different type. In exchange, each copy is as fast as if it had been written by hand for that type: the compiler knows exactly what `T` is.
- **The whole template has to be in view** of whoever uses it, because the compiler needs the complete script to write each copy. That's why templates are written whole in the header files, and not just their declaration: chapter 22.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Code for any type | Macros, or `void*` and sizes by hand | `template <typename T>` | `fn larger<T: PartialOrd>(…)` |
| When what it asks for is checked | Never: you find out at runtime | When each copy is written (or with concepts, ch. 18) | Always, in the signature: `T: PartialOrd` |
| One copy per type | — | Yes | Yes |
| A number as a parameter | — | `std::array<int, 4>` | `[i32; 4]`, `const N: usize` |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** A theorem in group theory is proved once, “for every group G”, using only what every group has: an associative operation, an identity, inverses. After that it holds for the integers with addition, for the rotations of a square or for permutations, without proving it again. A template is the same thing: code written “for every `T`” that uses only what it asks of `T`. And as in mathematics, if an object doesn't satisfy the hypotheses (a `Color` without `<`), the result doesn't apply to it.
- **History.** The C++ committee accepted templates in 1990, but for years nobody knew how to get the most out of them. Alexander Stepanov had been thinking about generic algorithms since the seventies: with David Musser he published a library in Ada in 1987, and at HP, with Meng Lee, he rewrote it in C++. They presented it to the committee in November 1993, to a very favorable response, and the proposal received final approval in July 1994: it was the STL, where `vector`, `sort` and almost everything this book uses come from. Stroustrup summed it up like this: templates were the key, but until Stepanov came along nobody had built a general, elegant and efficient solution with them.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/traits","texto":"In Rust, generics say in the signature what they ask for (`T: PartialOrd`), and the error shows up at the call, not inside."},
{"libro":"go","ruta":"/capitulos/genericos","texto":"Go added generics in 2022, with constraints written as interfaces."},
{"libro":"haskell","ruta":"/capitulos/clases","texto":"In Haskell, `larger :: Ord a => a -> a -> a`: the blank type and what it asks for, on the same line."}
]}
```

## What is still missing

The error about the `Color` without `<` came up **inside** the template, on line 5, and with templates from the library it takes up whole screens. The blank role didn't say what it asked of the actor: you had to read the entire script to find out. Can you write at the head of the role what it takes to play it, so that the compiler checks it at the door?

## Exercises

1. **What does it return?** `larger(3, 9)`, `larger('a', 'B')` and `larger(std::string{"Ana"}, std::string{"ana"})`.

2. **Fixing the call.** Write two ways to make `larger(20, 17.5)` compile and return 20.

3. **Smaller.** Write the template `smaller` using only `<`.

4. **How many copies?** A program calls `larger(1, 2)`, `larger(3, 4)`, `larger(1.5, 2.5)` and `larger<double>(1, 2)`. How many `larger` functions does the compiler write?

5. **`Stack<int>`.** Use the `Stack` from section 4 with numbers: put in 1, 2 and 3, and take them out. In what order do they come out? How much does a `Stack<int>` take up?

6. **Fixing the `Color`.** Make `larger(red, blue)` compile with the `Color` from section 3. Which one do you get, and why?

::::{div}
:class: afondo
7. **Two `auto`s.** Does `auto larger(const auto& a, const auto& b) { return a < b ? b : a; }` compile with `larger(3, 7.5)`? What type does it return? And the version in section 6 with two `return` statements?

8. **`add_up` for `std::string`.** What does `add_up` return with a `std::array<std::string, 3>{"a", "b", "c"}`? What does `T total{}` do in that case?
::::

## Answers

1. `9`; `'a'`, because in the character table lowercase letters come after uppercase ones (97 versus 66); and `"ana"`, for the same reason: `'a'` comes after `'A'`.
2. `larger<double>(20, 17.5)` or `larger(20.0, 17.5)`. In both cases `T` is `double` and the result, 20.
3. `template <typename T> T smaller(const T& a, const T& b) { if (b < a) { return b; } return a; }`. A single operator, `<`, is enough: that way the template asks for the minimum.
4. Two: `larger<int>` (for the first two calls) and `larger<double>` (for the last two). One copy per type, not per call.
5. 3, 2 and 1. A `Stack<int>` takes up 24 bytes, like any `vector`: what is inside is on the heap.
6. With `auto operator<=>(const Color&) const = default;` inside `Color` (and `bool operator==(const Color&) const = default;`, if you want `==`). You get red, `{255, 0, 0}`: the comparison goes field by field, and the first one, `red`, already decides.

::::{div}
:class: afondo
7. Yes, and it returns a `double`: the `? :` operator brings its two sides to a common type. The version with two `return` statements doesn't compile: *inconsistent deduction for auto return type: 'double' and then 'int'*.
8. `"abc"`. `T total{}` is an empty `std::string`, and `+=` attaches the strings one after another. The same template adds numbers and joins strings.
::::
