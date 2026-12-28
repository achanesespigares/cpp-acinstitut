---
title: Algorithms and ranges
subtitle: The stage manager's cues and the prompter
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

During the performance, the stage manager doesn't explain to the crew how to do their job. She says “blackout”, “curtain”, “cue music”, and each order has a name that everyone understands. Nobody describes step by step how to bring down a curtain: you say the word, and the word brings the whole procedure with it.

Behind the scenery is the prompter. He doesn't hand the actor the full text of the play, photocopied: he whispers the next line just when it's needed, and if the scene is cut short, the lines that were left are never said.

In the previous chapters `std::ranges::sort`, `count_if`, `find` and `transform` have been turning up, each on its own. They're stage manager's orders: one name for each task that is repeated in every program.

## The question

Which orders does the library have, how do you tell them what they have to look at, and can they be chained (“the ones with more than two tickets, the first two”) without writing loops or copying the data at each step?

## The idea

An **algorithm** from the library is a template function with a name that goes through a range (a `vector`, an `array`, a `string`, a `map`…) and does a task: searching, counting, sorting, transforming, accumulating. They're in `<algorithm>` and `<numeric>`, and with GCC 15 there are 96 in `std::ranges`.

Almost all of them accept two helpers:

- a **comparator** or a condition: what “less than” means or what is being looked for;
- a **projection**: which part of each element to look at.

And they return **iterators**, positions inside the range, instead of copies.

A **view** is the prompter: a small object that doesn't store data, but a recipe for getting it out of another range, one by one and when it's asked for. Views are chained with `|`:

```cpp
tickets | std::views::filter(more_than_two) | std::views::take(2)
```

## Building it

### 1 · The projection: looking at one field

Three spectators in an `array`. Who has the most tickets? Where is Ana?

:::{tip} Predict
`max_element` doesn't return a number, but a position. Which element of `hall` will `best` point to?
:::

```cpp
#include <algorithm>
#include <array>
#include <print>
#include <string>

struct Spectator {
    std::string name;
    int tickets;
};

int main() {
    const std::array<Spectator, 3> hall{{{"Luis", 3}, {"Ana", 1}, {"Marta", 4}}};
    const auto best = std::ranges::max_element(hall, {}, &Spectator::tickets);
    std::println("{} has the most: {}", best->name, best->tickets);
    const auto ana = std::ranges::find(hall, "Ana", &Spectator::name);
    std::println("Ana has {}", ana->tickets);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/20-algoritmos-1.json","config":{"etiqueta":"projection","idea":"Algorithms return positions: best and ana point inside hall, they don't copy anyone.","titulo":"The projection: looking at one field"}}
```

You read the three arguments on line 13 like this:

- `hall`: where to look.
- `{}`: the default comparator, `std::ranges::less`, the usual `<`.
- `&Spectator::tickets`: the **projection**. It's a pointer to a field: it says that, of each `Spectator`, only `tickets` has to be looked at. Without it, `max_element` would try to compare whole spectators with `<`, and `Spectator` doesn't have one (chapter 18).

`best` isn't Marta: it **points** to Marta, `hall[2]`. In an `array` or a `vector`, a position is a pointer or something that behaves like one, and that's why you use it with `->`. Line 15 searches with another projection, `&Spectator::name`: it compares each one's name with `"Ana"`.

You can sort by a field with the same idea. In a `vector` of four spectators, `std::ranges::sort(hall, std::ranges::greater{}, &Spectator::tickets)` leaves them from most to fewest: Marta 4, Luis 3, Pepe 2 and Ana 1. To sort, `sort` has to move whole spectators from one place to another; to find the largest, it doesn't move anything.

### 2 · Searching in what is sorted

The previous chapter left binary search for later: searching in a **sorted** `vector` without looking one by one.

:::{tip} Predict
Row 21 doesn't exist. Which position will `lower_bound` return for it?
:::

```cpp
#include <algorithm>
#include <print>
#include <vector>

int main() {
    const std::vector<int> rows{10, 12, 15, 20, 23, 30};
    const auto where = std::ranges::lower_bound(rows, 20);
    std::println("{} is at position {}", *where, where - rows.begin());
    const auto another = std::ranges::lower_bound(rows, 21);
    std::println("21 would go at position {}", another - rows.begin());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/20-algoritmos-2.json","config":{"etiqueta":"lower_bound","idea":"An iterator is a position inside the vector; subtracting the beginning gives the number of the slot.","titulo":"Searching in what is sorted"}}
```

`lower_bound` returns the first position whose value **isn't less** than the one being looked for. For 20 it's slot 3, where it is. For 21 it's slot 4, where 23 is: it's the place where you'd have to insert 21 for everything to stay in order. Subtracting `rows.begin()`, the position of the first one, turns the position into a slot number. If all you want to know is whether it's there, `std::ranges::binary_search(rows, 21)` gives `false`.

Internally, `lower_bound` looks at the slot in the middle and rules out the half where it certainly isn't. Then it repeats with the half that is left. With a million rows, 20 looks are enough. Measured with GCC 15 and `-O2` (outside the automatic checks, on one machine):

| A million `int`s | Time per search |
|---|---|
| `std::ranges::find` in a `vector` | ~160,000 ns |
| `find` in a `std::map` (chapter 19) | ~1,400 ns |
| `std::ranges::lower_bound` in a sorted `vector` | ~180 ns |

The sorted `vector` beats the `map` because its numbers are together in a single block. The condition is that it's **sorted**: with an unsorted `vector`, `lower_bound` compiles all the same and returns anything at all. The compiler checks that there is a `<` (chapter 18), not that the data is in order.

### 3 · Removing repeats: `unique` doesn't erase

A list of spectators with repeated names, to be left with one of each.

:::{tip} Predict
After line 9, how many elements does `names` have?
:::

```cpp
#include <algorithm>
#include <print>
#include <string>
#include <vector>

int main() {
    std::vector<std::string> names{"Luis", "Ana", "Luis", "Marta", "Ana"};
    std::ranges::sort(names);
    const auto rest = std::ranges::unique(names).begin();
    names.erase(rest, names.end());
    std::println("{}", names);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/20-algoritmos-3.json","config":{"etiqueta":"unique","idea":"unique gathers the distinct ones at the beginning but doesn't change the size: the one that erases is erase.","titulo":"Removing repeats: unique doesn't erase"}}
```

`unique` removes only repeats that are **next to each other**, and that's why it comes after `sort`. But it doesn't erase: an algorithm receives a range and can't change the size of the container, because it doesn't even know there is a container. What it does is shift the distinct ones toward the beginning and say where they end. After line 9, `names` still has 5 elements: `"Ana"`, `"Luis"`, `"Marta"` and, after them, two leftovers (one is `"Luis"` and the other was left empty when its text was moved). `rest` points to the first leftover, and `erase` really erases them.

To remove by a condition there has been a shortcut since C++20, which erases in one go: `std::erase_if(v, condition)`. With `{1, 2, 3, 4, 5, 6}` and “it's even”, it leaves `{1, 3, 5}`.

### 4 · A view: the prompter

Now, the first two spectators with more than two tickets, without copying anything.

:::{tip} Predict
The list has six numbers. How many of them will `more_than_two` get to ask about?
:::

```cpp
#include <print>
#include <ranges>
#include <vector>

int main() {
    const std::vector<int> tickets{1, 4, 2, 5, 3, 6};
    const auto more_than_two = [](int x) { return x > 2; };
    for (const int n : tickets | std::views::filter(more_than_two) | std::views::take(2)) {
        std::println("{}", n);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/20-algoritmos-4.json","config":{"etiqueta":"laziness","idea":"The view asks the lambda only when the loop asks for the next one: the 6 is never looked at.","titulo":"A view: the prompter"}}
```

The viewer shows the real order of things. The lambda isn't called six times at the start: it's called when the loop asks for an element. It asks about the 1 (no) and about the 4 (yes), and the loop prints 4. It asks about the 2 and about the 5, and the loop prints 5. To move forward, the view still asks about the 3; then `take(2)` sees that it has already given two and the loop ends. The 6 is never looked at, and no new block appears on the heap: nothing has been copied.

That is being **lazy**: not doing the work until someone asks for it, and not doing the work nobody asks for. Some useful views:

| View | What it gives |
|---|---|
| `std::views::filter(f)` | The elements that satisfy `f` |
| `std::views::transform(f)` | `f` of each element |
| `std::views::take(n)`, `drop(n)` | The first `n`, or all except those |
| `std::views::reverse` | From last to first |
| `std::views::iota(1, 6)` | 1, 2, 3, 4, 5, without storing them anywhere |
| `std::views::enumerate(v)` (C++23) | Pairs (position, element) |
| `std::views::zip(a, b)` (C++23) | Pairs with one element from each range |

### 5 · Storing the result and folding

When you do need to store what a view gives, `std::ranges::to` (C++23) copies it into a container. And `fold_left` (C++23) folds a range into a single value, for example by adding it up.

:::{tip} Predict
`big_ones` is going to have four elements. How many times will the lambda be called?
:::

```cpp
#include <algorithm>
#include <print>
#include <ranges>
#include <vector>

int main() {
    const std::vector<int> tickets{1, 4, 2, 5, 3, 6};
    const auto big_ones = tickets | std::views::filter([](int x) { return x > 2; }) | std::ranges::to<std::vector>();
    const int total = std::ranges::fold_left(big_ones, 0, std::plus{});
    std::println("{} add up to {}", big_ones, total);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/20-algoritmos-5.json","config":{"etiqueta":"to","idea":"to goes through the view twice: once to count and ask for a block of just the right size, and once more to copy.","titulo":"Storing the result and folding"}}
```

The lambda is called **ten** times, not six. `to` builds the `vector` with C++23's `from_range` constructor, and that constructor goes through the view twice. The first time it only counts (six questions, four yeses) and asks the heap for a block for exactly four `int`s, 16 bytes, with no relocations. The second time it copies. It starts directly at the 4, because the `filter` view remembers where its first element was after searching for it once, and that's why only four more questions are needed.

`fold_left(big_ones, 0, std::plus{})` starts at 0 and keeps adding: 0 + 4 + 5 + 3 + 6 = 18. With `std::multiplies{}` and 1 it would multiply. `std::accumulate`, from `<numeric>`, has done the same thing since C++98.

### 6 · The catalog

You don't need to learn all 96. It's enough to know which families there are, so that you suspect the one you need exists before you write a loop:

| Family | Some algorithms |
|---|---|
| Searching | `find`, `find_if`, `contains` (C++23), `lower_bound`, `binary_search` |
| Counting and checking | `count`, `count_if`, `all_of`, `any_of`, `none_of` |
| Minimum and maximum | `min`, `max`, `min_element`, `max_element`, `minmax_element` |
| Sorting | `sort`, `stable_sort`, `partial_sort`, `nth_element` |
| Changing | `transform`, `replace`, `reverse`, `unique`, `remove`, `fill` |
| Folding | `fold_left` (C++23); `accumulate`, in `<numeric>` |

A loop written by hand says **how** something is done. An algorithm says **what** is done, and the name already explains it to whoever reads the program.

::::{div}
:class: afondo

### 7 · The algorithms from before: two iterators

Before C++20, algorithms received two iterators instead of a range: `std::sort(v.begin(), v.end())`. They still work, and you'll see them in a lot of code. But nothing requires the two iterators to belong to the same container. `std::find(a.begin(), b.end(), 9)`, with `a` and `b` two different vectors, compiles without a single warning with `-Wall -Wextra`, and goes through memory that doesn't belong to anyone.

The algorithms in `std::ranges` receive the whole range and prevent that mistake. They also watch out for another one: searching in a **temporary** container, which dies at the end of the line:

```cpp
std::vector<int> rows();   // returns a new vector each time

const auto where = std::ranges::find(rows(), 12);
return *where;
```

Here `find` doesn't return an iterator, but a `std::ranges::dangling`, an empty type that can't be used for anything. GCC 15 refuses to compile: *no match for 'operator\*' (operand type is 'const std::ranges::dangling')*. It's the dangling reference from chapter 11, stopped at compile time.

### 8 · A view isn't an owner

A view of a `vector` stores where the `vector` is, not its data. If the `vector` dies, the view dangles:

```cpp
auto big_ones() {
    const std::vector<int> v{1, 4, 2, 5};
    return v | std::views::filter([](int x) { return x > 2; });
}
```

It compiles with no warnings. When `main` goes through `big_ones()`, the view looks for a `v` that has already disappeared, and AddressSanitizer detects it: *stack-use-after-return*. There are two fixes. One is to return the `vector` and filter it where it's used. The other is to give the view ownership: with `std::move(v) | std::views::filter(…)` (and `v` without `const`), the view keeps the `vector` inside it and destroys it when the view itself dies (chapter 9). It's the same rule as in chapter 11: what is borrowed has to live longer than whoever uses it.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Sorting and searching | `qsort` and `bsearch`, with `void*` pointers and a comparison function | `std::ranges::sort`, `lower_bound`, `binary_search` | `v.sort()`, `binary_search` (gives `Ok(3)` or `Err(4)`) |
| Removing adjacent repeats | By hand | `unique` and then `erase` | `v.dedup()`, which does erase |
| Lazy chains | — | Views with `\|`: `filter`, `take`… | Iterators: `.iter().filter(…).take(2)` |
| Storing the result | — | `std::ranges::to<std::vector>()` | `.collect()` |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** Chaining views is **composing functions**: `x | f | g` is g(f(x)), written in the order in which it happens, from left to right. And binary search is the **bisection method** used to find the roots of a continuous function: if it's negative at one end and positive at the other, by the intermediate value theorem there is a root in between; you look at the midpoint and rule out the half that doesn't have it. Each step divides the interval by two, and that's why a million slots are reduced to one in log₂ 1,000,000 ≈ 20 steps.
- **History.** Generic algorithms come from Stepanov's STL (chapter 17). Ranges come from range-v3, a library by Eric Niebler. They went through a proposal in 2014 (N4128) and a technical specification in 2015, and the final version, P0896R4 (“The One Ranges Proposal”), entered the C++20 draft in November 2018. It went in incomplete on purpose: C++20 brought more than a hundred algorithms but only 17 adaptors and views, and `ranges::to` was missing; it arrived in C++23 along with `enumerate`, `zip` and `fold_left`.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"haskell","ruta":"/capitulos/pereza","texto":"In Haskell, laziness isn't a view: the whole language has it, and a list can be infinite."},
{"libro":"python","ruta":"/chapters/comprehensions","texto":"In Python, a comprehension between parentheses is a generator: as lazy as a view."},
{"libro":"rust","ruta":"/capitulos/closures","texto":"In Rust, closures go into chains of lazy iterators: `.iter().filter(…).map(…).collect()`."}
]}
```

## What is still missing

Everything in this chapter happens **at runtime**: sorting, searching or adding up the tickets costs time each time the program starts. But there are calculations whose data is known when the program is written: the size of a table, the first prime numbers, the price of a seat with sales tax. Can the compiler do that math once, at compile time, and leave the result written down?

## Exercises

1. **The one with the fewest.** With the `array` `hall` from section 1, write the line that finds the spectator with the fewest tickets and prints their name.

2. **Which position?** With `rows{10, 12, 15, 20, 23, 30}`, what do `lower_bound(rows, 5) - rows.begin()` and `lower_bound(rows, 40) - rows.begin()` give? Can you read `*` in the second case?

3. **Without sorting.** With `std::vector<int> v{3, 1, 3, 2, 1}`, what does `unique` followed by `erase` leave, without sorting first?

4. **Counting without a loop.** Use an algorithm to find how many numbers in `{1, 4, 2, 5, 3, 6}` are even.

5. **The chain.** Write a `for` over a view that gives twice each of the first three numbers greater than 2 in `{1, 4, 2, 5, 3, 6}`. What does it print?

6. **How many questions?** In section 4, with `take(1)` instead of `take(2)`, how many times is `more_than_two` called?

::::{div}
:class: afondo
7. **Mixing iterators.** Why can't `std::ranges::find(a, 9)` make the mistake in `std::find(a.begin(), b.end(), 9)`?

8. **Does it dangle?** Does this view dangle? Why?

   ```cpp
   const std::vector<int> v{1, 4, 2, 5};
   const auto view = v | std::views::filter([](int x) { return x > 2; });
   for (const int n : view) {
       std::println("{}", n);
   }
   ```
::::

## Answers

1. `std::println("{}", std::ranges::min_element(hall, {}, &Spectator::tickets)->name);` prints `Ana`.
2. 0 (the 5 would go before everything) and 6: the position “after the last one”, `rows.end()`. You can't read it with `*`: there is no element there. Before reading, you compare it with `rows.end()`.
3. `{3, 1, 3, 2, 1}`: there are no adjacent repeats, so nothing changes. That's why you sort first.
4. `std::ranges::count_if(v, [](int x) { return x % 2 == 0; })` gives 3.
5. `for (const int n : v | std::views::filter([](int x) { return x > 2; }) | std::views::take(3) | std::views::transform([](int x) { return x * 2; }))` prints 8, 10 and 6.
6. Four: the 1 and the 4 to give the first one, and then the 2 and the 5. When it moves forward, `take` first moves the view underneath, which looks for the next one that satisfies the condition, and only then counts that it has already given one. It's the same reason why, with `take(2)`, it asks about the 3.

::::{div}
:class: afondo
7. Because it receives the whole range, `a`, and gets the two ends out of it. There are no longer two iterators that could come from different containers.
8. It doesn't dangle: `v` and `view` live in the same block and `v` was created first, so it dies later. The view dangles only if it leaves the place where the container lives, as in section 8.
::::
