---
title: "What may be missing: optional and variant"
subtitle: The role that may be left without an actor
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

In the cast list of a play there are roles that may be left empty. Tonight's understudy, for example: maybe there is one, maybe there isn't. The stage manager doesn't write “understudy: nobody” as if “nobody” were an actor. She leaves the box **blank**, and whoever reads it knows that they have to look before calling anyone.

So far, when something could be missing, we've used a special value: `nullptr` for the pointer that doesn't point to anything, `-1` for “not found”, black for “no color”. It works as long as everyone remembers the convention. But the compiler doesn't know it: a `-1` is added, printed and used as an index without a complaint.

## The question

How do you say in C++ “there may be nothing here” so that the compiler knows it, and so that you can't use the value without first looking to see whether it's there? And how do you say “there is one thing **or** the other here”?

## The idea

`std::optional<T>` is a box with room for **one** `T` and a mark that says whether it's full. When it's empty, there is no `T` inside: it isn't a `T` with a strange value, there just isn't one. To get the value you have to ask for it, and the natural thing is to look first.

`std::variant<A, B>` is the same idea with more than one possibility: a box with room for an `A` **or** for a `B`, never both, and a mark that says which one lives inside.

Both have been in the library since C++17. Neither one uses the heap: the box is an ordinary variable, the size of what it holds plus the mark.

## Building it

### 1 · Searching without `-1`

A function that looks for an actor in the cast and returns their position. If they aren't there, there is no position to return:

:::{tip} Predict
`find` returns `i` in one place and `std::nullopt` in another. What type does its return value have to be for both to work?
:::

```cpp
#include <optional>
#include <print>
#include <string>
#include <vector>

std::optional<std::size_t> find(const std::vector<std::string>& cast, const std::string& name) {
    for (std::size_t i = 0; i < cast.size(); ++i) {
        if (cast[i] == name) {
            return i;
        }
    }
    return std::nullopt;
}

int main() {
    const std::vector<std::string> cast{"Ana", "Luis", "Marta"};
    const std::optional<std::size_t> luis = find(cast, "Luis");
    const std::optional<std::size_t> pepe = find(cast, "Pepe");
    if (luis) {
        std::println("Luis is in position {}", *luis);
    }
    if (!pepe) {
        std::println("Pepe isn't in the cast");
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/14-opcional-1.json","config":{"etiqueta":"optional","idea":"Look at the stack at the end: luis holds a 1 and pepe is empty, with its mark set to 0.","titulo":"Searching without -1"}}
```

Three new things, all of them short:

- `return i;` puts the position in the box: the `std::size_t` is converted all by itself into a full `std::optional<std::size_t>`.
- `return std::nullopt;` returns the **empty** box. `std::nullopt` is the way to write “nothing” for any `optional`.
- `if (luis)` asks whether the box is full, and `*luis` gets what is inside, as if `luis` were a pointer. `luis.has_value()` is the same question spelled out.

In memory, `luis` and `pepe` take up 16 bytes each: 8 for the `std::size_t`, one for the mark and 7 of padding. In `pepe`, the first 8 don't belong to anyone: there is no number inside, not even a 0.

With `-1` it would have been worse than it looks: `std::size_t` has no negatives, and a `-1` stored there is 18446744073709551615. An enormous index that compiles and that, used in `cast[...]`, reads outside the storeroom.

### 2 · The understudy's box

An `optional` isn't only for returning. It can also be a variable that starts empty, is filled and is emptied:

```cpp
#include <optional>
#include <print>
#include <string>

int main() {
    std::optional<std::string> understudy;
    std::println("Understudy: {}", understudy.value_or("nobody"));
    understudy = "Marta";
    std::println("Understudy: {}", understudy.value_or("nobody"));
    understudy.reset();
    std::println("Is there an understudy? {}", understudy.has_value());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/14-opcional-2.json","config":{"etiqueta":"value_or","idea":"The box always takes up 40 bytes: 32 for the string, plus the mark. What changes is whether a string lives inside.","titulo":"The understudy's box"}}
```

- With no initial value, an `optional` is born **empty**.
- `value_or("nobody")` gives what is inside or, if it's empty, the fallback value. It's the shortest way to use an `optional` without taking risks.
- Assigning a `std::string` fills it; `reset()` empties it (`understudy = std::nullopt;` does the same). When it's emptied, the `string` inside **dies**: if it had a block on the heap, it would return it, like any `string` that dies.

### 3 · Seat or section

A theater ticket can have a seat number or the name of a section with no numbered seats, “balcony”. Never both:

:::{tip} Predict
`place` first holds an `int` and then a `std::string`. Does it take up more memory the second time?
:::

```cpp
#include <print>
#include <string>
#include <variant>

int main() {
    std::variant<int, std::string> place = 12;
    if (std::holds_alternative<int>(place)) {
        std::println("Seat {}", std::get<int>(place));
    }
    place = "balcony";
    if (std::holds_alternative<std::string>(place)) {
        std::println("Section {}", std::get<std::string>(place));
    }
    std::println("It takes up {} bytes", sizeof(place));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/14-opcional-3.json","config":{"etiqueta":"variant","idea":"On line 10 the int ceases to exist and its room goes to the string: the mark changes from 0 to 1.","titulo":"Seat or section"}}
```

- `std::holds_alternative<int>(place)` asks what is inside right now.
- `std::get<int>(place)` gets it. If you ask for the type that isn't there, there is nothing to get: the program **throws an exception** (the next chapter).
- `place.index()` gives the number of the alternative: 0 for `int`, 1 for `std::string`, in the order in which you wrote them.

The 40 bytes don't change: a `variant` sets aside the room for its **largest** alternative (here, the 32 of the `string`) plus the mark. The `int` and the `string` don't live at the same time: they take turns with the same bytes, and the mark says whose they are now.

### 4 · A function for each case

Looking at one alternative after another with `if` gets long. `std::visit` calls the function that matches the type inside, and that function can be an object with more than one `operator()`, like the `Dim` from the previous chapter:

```cpp
#include <print>
#include <string>
#include <variant>
#include <vector>

using Place = std::variant<int, std::string>;

struct Announce {
    void operator()(int seat) const {
        std::println("Seat {}", seat);
    }
    void operator()(const std::string& section) const {
        std::println("Section {}", section);
    }
};

int main() {
    const std::vector<Place> tickets{12, "balcony", 7};
    for (const Place& ticket : tickets) {
        std::visit(Announce{}, ticket);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/14-opcional-4.json","config":{"etiqueta":"std::visit","idea":"The same line 20 calls one operator() or the other depending on what each ticket holds.","titulo":"A function for each case"}}
```

- `using Place = …;` gives a long type a short name.
- `Announce` has one `operator()` for each alternative. `std::visit` looks at the mark and calls the right one: it's a choice made at runtime, like the one `virtual` makes in chapter 12, but without inheritance.
- If a new alternative is added to `Place` and `Announce` doesn't know how to handle it, the program **doesn't compile**. The compiler makes you cover every case.

### 5 · Opening the box without looking

`*` on an empty `optional` is a bug in the program, and the language promises nothing about what happens: undefined behavior, like reading outside a `vector` with `[ ]` in chapter 5. And the same thing happens here. GCC 15 compiles without complaining, and when you run it, it depends on how you compiled it:

- Without optimizing, GCC 15's library checks the mark and stops the program: *Assertion 'this->_M_is_engaged()' failed*.
- With `-O2` it checks nothing and prints a 0 that wasn't anywhere.

That's what `value()` is for: it does the same as `*`, but if the box is empty it **always** throws an exception, `std::bad_optional_access`. If nobody catches it, the program ends with *terminate called after throwing an instance of 'std::bad_optional_access'*. The short rule: **look first** (`if`), **give a fallback** (`value_or`) or, if a missing value is an error, **`value()`**.

::::{div}
:class: afondo

### 6 · Chaining without `if`: C++23

Since C++23, an `optional` knows how to apply a function to what it has inside without opening it: `transform` applies it if the box is full and, if it's empty, gives back another empty one:

```cpp
std::size_t number(std::size_t position) {
    return position + 1;
}

find(cast, "Luis").transform(number).value_or(0);   // 2: the second on the list
find(cast, "Pepe").transform(number).value_or(0);   // 0: there is no position
```

`and_then` does the same with functions that can also fail (they return another `optional`), and `or_else` computes a fallback. With the lambdas from chapter 16 you write them without giving the function a name.

And if “there isn't one” isn't enough and you have to say **why**, C++23 brings `std::expected<T, E>`: either a `T`, or an error of type `E`:

```cpp
std::expected<std::size_t, std::string> locate(const std::vector<std::string>& cast, const std::string& name) {
    // … the same for, with return i;
    return std::unexpected("not in the cast: " + name);
}

auto r = locate(cast, "Pepe");
if (!r) {
    std::println("{}", r.error());   // not in the cast: Pepe
}
```

It's a `variant` with names that say what each side means, and it's one of the two ways of reporting a failure. The other one is in the next chapter.

### 7 · How much a box takes up

| Type | Bytes | Why |
|---|---|---|
| `int` | 4 | |
| `std::optional<int>` | 8 | 4 + the mark + 3 of padding |
| `std::optional<std::size_t>` | 16 | 8 + the mark + 7 of padding |
| `std::optional<std::string>` | 40 | 32 + the mark + 7 of padding |
| `std::variant<int, std::string>` | 40 | the larger one, 32, + the mark + padding |

The padding is the gaps from chapter 6: an `int` starts at an address that is a multiple of 4, and a `std::size_t` at a multiple of 8. So that in a `vector` of boxes each one starts in the right place, the size is rounded up to the next multiple.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| There may be no value | A special value: `NULL`, `-1` | `std::optional<T>` | `Option<T>` |
| One of several types | A `union` and a field that says which, by hand | `std::variant<A, B>` | An `enum` with data |
| Using it without looking | Nothing prevents it | `*` compiles; if it's empty, undefined behavior | Doesn't compile: you have to open it with `match`, or with `unwrap()`, which stops the program if it's empty |
| One case per type | `switch` on the field | `std::visit` | `match`, which demands every case |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** Not every function is defined on its whole domain: dividing by 0, the square root of a negative number in the reals, the logarithm of 0. They are **partial functions**, and an `optional` is the way to write one without lying: “for this input, there is no result”. Counting values says so too: a `struct` with two fields has as many values as the **product** of those of each field (that's why these types are called product types); a `variant<A, B>` has the **sum** (sum types); and an `optional<T>` has those of `T` **plus one**, the empty one. An `optional<bool>` has exactly three values.
- **History.** The null value was invented in 1965: Tony Hoare put it into the references of the language ALGOL W because it was so easy to implement. In 2009, at the QCon conference in London, he called it his billion-dollar mistake, because of the failures it has caused since. The curious thing is that ALGOL W already had the other way out: records with variants, the idea in this chapter. In C++, `optional` comes from Fernando Cacciola's library Boost.Optional (2003), and it entered the standard along with `variant` in C++17.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/option","texto":"In Rust there is no null: what may be missing is an `Option<T>`, and you can't use it without opening it."},
{"libro":"haskell","ruta":"/capitulos/maybe-either","texto":"In Haskell, `Maybe` is `optional` and `Either` is `expected`: the same idea, which functional languages had forty years earlier."},
{"libro":"go","ruta":"/capitulos/errores","texto":"In Go, a function that can fail returns two things, the value and the error, and you look at the error after each call."}
]}
```

## What is still missing

`value()`, and `std::get` with the wrong type, **throw an exception**. What does throwing mean? Where does the exception go, who catches it, and what happens to the variables of the functions that are left half done? And if a failure happens five calls further down, do you have to return an `optional` from each of the five so that it gets to the top?

## Exercises

1. **What does it print?** `std::optional<int> a; std::optional<int> b = 0;` and then `a.has_value()`, `b.has_value()`, `a.value_or(5)`, `b.value_or(5)`.

2. **Dividing.** Write `std::optional<int> divide(int a, int b)`, which returns nothing if `b` is 0. Use it with `value_or`.

3. **The `-1`.** A function returns `std::size_t`, and `-1` when it doesn't find anything. What value actually arrives? What happens if whoever calls it does `cast[position]` without looking?

4. **Predict the size** of `std::optional<char>`, `std::optional<double>` and `std::variant<char, int>`.

5. **Which alternative?** With `std::variant<int, double, std::string> w`, what index does `w` have after `w = 3;`? And after `w = 3.0;` and `w = "three";`?

6. **A loge.** A third alternative is added to `Place`, `struct Loge { int number; };`, and `Announce` is left as it is. What happens? Fix it.

::::{div}
:class: afondo
7. **The `bool` trap.** What index does `std::variant<bool, std::string> v = "hello";` have? Hint: `"hello"` is a `const char*`, and a pointer can be converted into a `bool`.

8. **An `optional<bool>`.** With `std::optional<bool> ob = false;`, what does `if (ob)` do? And `if (*ob)`? Why is it easy to get wrong?
::::

## Answers

1. `false`, `true`, `5` and `0`. `b` isn't empty: it holds a 0, and a 0 is a value.
2. `if (b == 0) { return std::nullopt; } return a / b;`. And, for example, `divide(7, 0).value_or(0)` gives 0, and `divide(7, 2).value_or(0)` gives 3.
3. 18446744073709551615, the largest `std::size_t`: it has no negatives, and `-1` rolls over. `cast[position]` reads outside the storeroom, right before its first element: undefined behavior. Without optimizing, GCC 15's library stops the program (*Assertion '__n < this->size()' failed*); with `-O2`, it reads whatever happens to be there.
4. 2, 16 and 8: the contents plus the mark, rounded up to the alignment of the contents (1, 8 and 4).
5. 0 (`int`), 1 (`double`) and 2 (`std::string`): each value goes to the alternative of its exact type.
6. It doesn't compile: `std::visit` can't find anything to call with a `Loge` (*no type named 'type' in 'struct std::invoke_result<Announce, const Loge&>'*). You fix it with a third `void operator()(const Loge& loge) const`.

::::{div}
:class: afondo
7. 1, the `std::string`, with GCC 15. With C++17's original rules the `bool` was chosen, because converting a pointer into a `bool` is more direct than building a `string`. A C++20 fix forbids that conversion when choosing an alternative, and GCC applies it with `-std=c++17` too.
8. `if (ob)` asks whether there is a value, and there is: the body of the `if` runs. `if (*ob)` asks for the value, `false`: it doesn't run. Both lines compile and seem to say the same thing; with an `optional<bool>`, it's better to use `ob.has_value()` and `ob.value()`, which can't be confused.
::::
