---
title: Concepts
subtitle: The requirements of the casting call
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

A casting call says what you need **before** the audition: “wanted: an actress who can sing and ride a horse”. Anyone who can't sing doesn't get past the door. It would be absurd to find out in the middle of the second act, in front of the audience, when the character bursts into song.

That's what happened with the `Color` in the previous chapter. The blank role, `larger`, didn't say what it asked for. The compiler wrote the copy for `Color`, worked its way through it and ran into the problem on line 5, inside the template, in the middle of the performance: there was no `a < b`. With templates from the library, that late discovery fills whole screens.

## The question

Can you write at the top of a template what it asks of the type, so that the compiler can check it **at the door**, at the call, and says clearly what is missing?

## The idea

A **concept** is a named requirement on a type: “it can be compared with `<`”, “it's an integer”, “it can be copied”. You write it in place of `typename`:

```cpp
template <std::totally_ordered T>
T larger(const T& a, const T& b);
```

Now the role says what it asks for. Before writing any copy, the compiler checks whether the type satisfies it. If it doesn't, the error shows up at the call and says which requirement has failed. Concepts have been in the language since C++20, and the library comes with many ready-made ones in `<concepts>`.

A concept is a question that is answered at compile time: `std::totally_ordered<int>` is `true`, and `std::totally_ordered<Color>`, `false`.

## Building it

### 1 · The requirement at the top

The same `larger` as in the previous chapter, with a concept from the library in place of `typename`, and the same `Color` with no comparisons:

:::{tip} Predict
In chapter 17, the error showed up on line 5, inside the template. Where will it show up now?
:::

```cpp
#include <concepts>
#include <print>

template <std::totally_ordered T>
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
{"archivo":"datos/trazas/18-conceptos-1.json","config":{"etiqueta":"concept","idea":"The error shows up on line 21, at the call: Color doesn't get past the door.","titulo":"The requirement at the top"}}
```

The error is now at the **call**, line 21, and it says two things:

- *no matching function for call to 'larger(const Color&, const Color&)'*: there is no `larger` that accepts a `Color`.
- *constraints not satisfied*: the reason. `larger` asks for `totally_ordered`, and `Color` doesn't satisfy it.

The notes that follow point to line 5, but no longer to the `a < b` in the body: they point to the header of `larger`, the candidate that has been left out. After that, GCC adds a list of notes that go down to the bottom of the concept. There a surprise is waiting: the first expression that fails isn't `a < b`, but `a == b`. `std::totally_ordered` asks for more than `<`: it asks for all six comparison operators (`<`, `>`, `<=`, `>=`, `==` and `!=`), and they all have to agree on one total order. By reading the concept at the top you know exactly what you have to give `Color`.

### 2 · A concept of your own

If `larger` uses only `<`, asking for all six operators is asking too much. A concept of your own asks for just what is needed:

```cpp
#include <concepts>
#include <print>

template <typename T>
concept Orderable = requires(const T& a, const T& b) {
    { a < b } -> std::convertible_to<bool>;
};

template <Orderable T>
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
{"archivo":"datos/trazas/18-conceptos-2.json","config":{"etiqueta":"requires","idea":"The compiler points to line 6: the expression that the concept asks for and that Color doesn't know how to do.","titulo":"A concept of your own"}}
```

You read it like this:

- `concept Orderable = …` defines the concept: a name and a condition that is worked out at compile time.
- `requires(const T& a, const T& b) { … }` imagines two values of type `T`, `a` and `b`, without creating them, and lists what you have to be able to write with them.
- `{ a < b } -> std::convertible_to<bool>;` asks for `a < b` to compile and for what it gives to be usable as a `bool`.

Now the error's note points to our line 6: *the required expression '(a < b)' is invalid*. It's the message from chapter 17, but at the top of the role, not in the second act.

### 3 · Meeting the requirement

For `Color` to get past the door, all you have to do is give it what is being asked for. With the `<=>` from chapter 13, the compiler writes the `<`:

```cpp
#include <compare>
#include <concepts>
#include <print>

template <typename T>
concept Orderable = requires(const T& a, const T& b) {
    { a < b } -> std::convertible_to<bool>;
};

template <Orderable T>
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

    auto operator<=>(const Color&) const = default;
};

int main() {
    const Color red{255, 0, 0};
    const Color blue{0, 0, 255};
    const Color c = larger(red, blue);
    std::println("{} {} {}", c.red, c.green, c.blue);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/18-conceptos-3.json","config":{"etiqueta":"orderable Color","idea":"The concept leaves no trace at runtime: larger<Color> is an ordinary function.","titulo":"Meeting the requirement"}}
```

With the requirement met, the program runs like any other: `larger<Color>` appears, compares field by field and returns red, because the first field already decides (255 versus 0). The concept **costs nothing** at runtime: it's a check made by the compiler, and not a trace of it is left in the program that runs.

### 4 · Choosing by type

A concept is also useful for having two versions of a function and letting the compiler choose according to what arrives. The short form, `std::integral auto`, is a template with the requirement written in the parameter:

:::{tip} Predict
`'a'` is a `char`. Which of the two versions will it go to?
:::

```cpp
#include <concepts>
#include <print>

void describe(std::integral auto x) {
    std::println("{} is an integer", x);
}

void describe(std::floating_point auto x) {
    std::println("{} is a real number", x);
}

int main() {
    describe(7);
    describe(7.5);
    describe('a');
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/18-conceptos-4.json","config":{"etiqueta":"overloading","idea":"Three calls, three different functions: describe<int>, describe<double> and describe<char>.","titulo":"Choosing by type"}}
```

`std::integral` accepts all the integer types, and `char` is one of them: internally it's a small number. That's why `describe('a')` goes to the version for integers, and `println` prints it as a letter because it knows it's a `char`.

It's the same thing `if constexpr` did in chapter 17, but divided among different functions. If a type arrived that satisfies neither of the two concepts, such as a `std::string`, it wouldn't compile: *no matching function for call to 'describe(std::string)'*.

### 5 · The library's messages

Where you notice the difference most is in the library. Sorting a `vector<Color>` with no comparisons gives very different errors depending on the version of `sort`:

| Call | Lines | Where it points |
|---|---|---|
| `std::sort` | 131 | Three times inside the library |
| `std::ranges::sort` | 36 | At our call |

The first call is `std::sort(palette.begin(), palette.end())`; the second, `std::ranges::sort(palette)`. The lines are those of GCC 15's message.

`std::sort` dates from before concepts and doesn't say what it asks for: the error blows up in the library's insides, several times. `std::ranges::sort` asks for `std::sortable`, and the compiler checks it at the door. That's why this book has always used the `ranges` version.

::::{div}
:class: afondo

### 6 · More ways to write requirements

A `requires` can ask for several things at once:

```cpp
template <typename T>
concept Container = requires(const T& x) {
    typename T::value_type;                               // it has a type value_type inside
    { x.size() } -> std::convertible_to<std::size_t>;      // it has size()
};
```

`Container<std::vector<int>>` is `true`, and `Container<int>`, `false`. Concepts are combined with `&&` and `||`:

```cpp
template <typename T>
    requires std::integral<T> || std::floating_point<T>
T twice(T x) {
    return 2 * x;
}
```

And you can try them out without calling anything, with `static_assert(Orderable<Color>);`, which stops the compilation if the type doesn't satisfy the concept. It's a good way to check, while writing a class, that it does what it has to do.

When two versions match, **the more demanding one** wins. With a `kind(std::integral auto)` and a `kind(std::signed_integral auto)`, `kind(7)` goes to the second, because every signed integer is an integer, but not the other way around; `kind(7u)`, unsigned, matches only the first.

### 7 · What the compiler doesn't check

`std::totally_ordered<double>` is `true`: `double` has all six operators. But a `double` can be `NaN` (“not a number”), and with it `nan < 1.0`, `1.0 < nan` and even `nan == nan` give `false`. It isn't a total order: there is a value that doesn't compare with anything, not even with itself.

The concept checks only the **syntax**: that the expressions can be written. What they must **satisfy** (that the order is transitive, that every pair can be compared) is a promise made by the programmer, written in the concept's documentation. Sorting a `vector<double>` with a `NaN` inside is undefined behavior, and the compiler can't see it.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Saying what is asked of the type | — | `template <Orderable T>` | `fn larger<T: PartialOrd>` |
| Is it required? | — | No: `typename` asks for nothing | Yes: without the bound, you can't use `<` |
| Requirements of your own | — | `concept`, with `requires` | A `trait` of your own |
| Does the type declare it? | — | No: it's enough for the expressions to work | Yes: `impl PartialOrd for Color` |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** A concept is the list of **hypotheses** of a theorem. “Let (G, ·) be a group” asks for four things: an operation that is closed, that is associative, that has an identity and that has inverses. Whoever wants to use the theorem has to check them first, not halfway through the proof. The difference is that the compiler checks only that the operations exist, not that they satisfy the axioms: it can see that there is a `<`, but not that it's transitive. That's why `NaN` gets past the door and spoils the order from within.
- **History.** The word comes from Stepanov: in the nineties the STL's documentation already described the “concepts” that each algorithm asked of its types, but in prose, without the compiler reading them. The committee voted to put concepts into the language in September 2008, and in July 2009, at the Frankfurt meeting, it took them out again: the design was too complex to finish in time. Stroustrup, one of its authors, told the story without beating around the bush. A much simpler version, “Concepts Lite”, started over from scratch and finally arrived in C++20, more than eleven years after the first vote.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/traits","texto":"In Rust, the bounds `T: PartialOrd` are required: without them, the body of the function can't use `<`."},
{"libro":"haskell","ruta":"/capitulos/clases","texto":"In Haskell, `Ord a =>` is the requirement, and a type satisfies it by declaring it with an instance."},
{"libro":"go","ruta":"/capitulos/genericos","texto":"In Go, constraints are interfaces: `cmp.Ordered` is almost C++'s `totally_ordered`."}
]}
```

## What is still missing

So far everything has been stored in a `vector`. But a `vector` is a bad idea for some questions: is “Luis” in a cast of ten thousand names? How many tickets has each member of the audience bought? For the first one you have to look at them one by one; for the second, a list of pairs that you have to go through from end to end each time. What other ways of storing things does the library have, and which one is best for each question?

## Exercises

1. **Does it get past the door?** Do these types satisfy `std::totally_ordered`: `int`, `std::string`, `std::vector<int>`, `Color` (with no comparisons), `bool`?

2. **Which version?** With the two `describe` functions from section 4, which one do `describe(7L)`, `describe(2.5f)` and `describe(true)` go to?

3. **An `Addable` concept.** Write a concept that asks for `a + b` to compile. Use it in a template `add_two(a, b)`. Does `std::string` satisfy it? And `Color`?

4. **Smaller, with a concept.** Rewrite `smaller` from chapter 17 with `Orderable`.

5. **Just enough.** Why is `Orderable` a better requirement for `larger` than `std::totally_ordered`? Think of a type that has `<` and not `==`.

6. **`static_assert`.** Write a line that stops the compilation if `Color` ever stops being `Orderable`.

::::{div}
:class: afondo
7. **The more demanding one.** With `kind(std::integral auto)` and `kind(std::signed_integral auto)`, what do `kind(7)`, `kind(7u)` and `kind('a')` print? Hint: in GCC for x86-64, `char` is signed.

8. **Sorting with NaN.** `std::ranges::sort` of `{3.0, NaN, 1.0, 2.0}` compiles. Why doesn't the compiler prevent it? What can you expect from the result?
::::

## Answers

1. `int`, `std::string`, `std::vector<int>` and `bool`, yes (a `vector` is compared element by element, like a dictionary). `Color` with no comparisons, no.
2. `7L` is a `long`: integer. `2.5f` is a `float`: real number. `true` is a `bool`, and `bool` counts as an integer for `std::integral`: it prints “true is an integer”.
3. `template <typename T> concept Addable = requires(const T& a, const T& b) { a + b; };`. `std::string` satisfies it (`+` joins strings); `Color` does only if it has an `operator+`, like the one in chapter 13.
4. `template <Orderable T> T smaller(const T& a, const T& b) { if (b < a) { return b; } return a; }`.
5. Because it asks only for what the template uses. With `std::totally_ordered`, a type with `<` but without `==` would be left out even though `larger` would work perfectly with it. A requirement should be the minimum that is needed.
6. `static_assert(Orderable<Color>);`, right after the class.

::::{div}
:class: afondo
7. “signed integer”, “integer” and “signed integer”: `7` is an `int`, signed; `7u` is `unsigned`, and matches only the first; `'a'` is a `char`, which in GCC for x86-64 is signed.
8. Because `double` satisfies `std::sortable` as far as the syntax goes: it has `<`. What fails is the semantics, which the compiler doesn't check: with a `NaN`, `<` is no longer an order. It's undefined behavior. With GCC 15 the result is badly sorted: `[1, 3, nan, 2]`. And with other data, the algorithm could even read outside the `vector`.
::::
