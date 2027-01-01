---
title: "Performance: abstracting without paying"
subtitle: The counterweight in the flies
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

Above the stage, in the flies, hangs the scenery. A backdrop can weigh two hundred kilos, and a single stagehand raises it by pulling on a rope with one hand. The trick is the **counterweight**: on the other side of the pulley hang two hundred kilos of iron. The stagehand doesn't lift the scenery, but only sets it in motion. You don't notice a counterweight that is properly rigged. One that is badly rigged, or missing, turns the same gesture into an enormous effort.

This book has been raising bigger and bigger pieces of scenery: `vector`, `string`, classes, templates, lambdas, ranges. Each one takes less writing and says more than the handwritten loop it replaces. The question is whether they have their counterweight on.

## The question

Do C++'s abstractions cost anything? How do you properly measure how long a program takes? What really makes it slow: the language, the copies, memory?

## The idea

Bjarne Stroustrup put C++'s design principle like this: what you don't use, you don't pay for, and what you do use, you couldn't hand code any better. It's **zero cost**: a lambda inside an algorithm should end up being the same loop you'd write with indexes.

The condition is that the compiler can do its job. Without optimizing (`-O0`), each abstraction is a real call, and you pay for it. With `-O2`, the compiler takes them apart and leaves only the work. What remains expensive is almost never the language. It's asking for memory many times, copying what didn't need copying, or jumping around in memory instead of going through it in order.

The times in this chapter are from the computer the book was written on (two cores, GCC 15.2, `-O2`). On another machine the numbers will change, but not the proportions.

## Building it

### 1 · Measuring properly

To measure, `std::chrono::steady_clock`: a clock that only moves forward, even if someone changes the system's time. Three rules:

- **Compile with `-O2`.** Measuring without optimizing is measuring a different program.
- **Repeat, and keep the median.** The first round is usually slower: the memory isn't in the cache yet, the processor hasn't raised its frequency yet…
- **Use the result.** The compiler removes whatever is of no use.

The third one is surprising. This program adds up a hundred million ones and prints how long it took:

```cpp
std::vector<int> v(100'000'000, 1);
const auto t = std::chrono::steady_clock::now();
long s = 0;
for (const int x : v) {
    s += x;
}
const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
std::println("{:.3f} ms", ms);
```

With `-O2` it prints `0.000 ms`. Nobody uses `s`, so the compiler has removed the entire loop. All you have to do is print the sum too (`std::println("{:.3f} ms, sum {}", ms, s);`) for the loop to come back and take as long as it has to: about 49 ms.

### 2 · Four ways to add

The same sum, written four times, each time with more abstraction:

```cpp
long with_indexes(const std::vector<int>& v) {
    long s = 0;
    for (std::size_t i = 0; i < v.size(); i++) {
        s += v[i];
    }
    return s;
}

long with_for(const std::vector<int>& v) {
    long s = 0;
    for (const int x : v) {
        s += x;
    }
    return s;
}

long with_fold(const std::vector<int>& v) {
    return std::ranges::fold_left(v, 0L, std::plus{});
}

long with_lambda(const std::vector<int>& v) {
    long s = 0;
    std::ranges::for_each(v, [&s](int x) { s += x; });
    return s;
}
```

Adding up a hundred million `int`s (median of five rounds):

| Form | `-O0` | `-O2` |
|---|---|---|
| indexes | ~366 ms | ~82 ms |
| range `for` | ~230 ms | ~71 ms |
| `ranges::fold_left` | ~516 ms | ~69 ms |
| `for_each` with a lambda | ~732 ms | ~68 ms |

Without optimizing, the version with the lambda is the slowest: for each element there is a call to the lambda, which goes through `std::invoke`, and several more to the iterator's operators. With `-O2`, all four take almost the same time, and the most abstract ones come out slightly **ahead**. (The `for` in section 1 took less time because there the compiler can see how many elements the `vector` has, and it adds several at once.)

The assembly explains it. In all four, the loop that is repeated a hundred million times has five instructions, and in the last three they are exactly these:

```text
movsxd rcx,DWORD PTR [rax]    ; reads the int and converts it to 64 bits
add    rax,0x4                ; moves on to the next one
add    rdx,rcx                ; adds it
cmp    rax,rsi                ; has it reached the end?
jne    …                      ; if not, another pass
```

Nothing is left of the lambda: no object, no call. The compiler has put its body inside the loop: it has **inlined** it. That's the counterweight at work: the abstraction is there when you write and disappears when it runs.

### 3 · Asking for memory just once

A `vector` that grows with `push_back` doesn't know how many elements are coming. When it runs out of room, it asks for a block **twice** as big, copies everything and returns the old one (chapter 5).

:::{tip} Predict
To store five numbers, how many blocks will `rows` ask the heap for?
:::

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> rows;
    for (int i = 1; i <= 5; i++) {
        rows.push_back(i * 10);
    }
    std::println("{} rows, room for {}", rows.size(), rows.capacity());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/25-rendimiento-1.json","config":{"etiqueta":"without reserve","idea":"Four blocks for five numbers: of 4, 8, 16 and 32 bytes, and at each change everything from before is copied.","titulo":"Asking for memory four times"}}
```

Four requests to the heap, of 4, 8, 16 and 32 bytes, and from the second one on, a relocation each time: three. If you know beforehand how many elements are coming, `reserve` asks for the room all at once:

:::{tip} Predict
And now?
:::

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> rows;
    rows.reserve(5);
    for (int i = 1; i <= 5; i++) {
        rows.push_back(i * 10);
    }
    std::println("{} rows, room for {}", rows.size(), rows.capacity());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/25-rendimiento-2.json","config":{"etiqueta":"with reserve","idea":"A single block of 20 bytes, asked for before starting: no push_back has to relocate.","titulo":"Asking for memory once"}}
```

A single block, of 20 bytes. With ten million `push_back` calls, you can measure the difference: about **32 ms** without `reserve` and about **6 ms** with it.

### 4 · Unintended copies

Chapter 5 set it down as a rule: big things that are only read are passed by `const &`. Here you can see why.

:::{tip} Predict
Both functions return the same thing. Which one asks the heap for a block?
:::

```cpp
#include <print>
#include <vector>

int first_by_copy(std::vector<int> rows) {
    return rows[0];
}

int first_borrowed(const std::vector<int>& rows) {
    return rows[0];
}

int main() {
    const std::vector<int> rows{10, 20, 30, 40, 50};
    const int a = first_by_copy(rows);
    const int b = first_borrowed(rows);
    std::println("{} {}", a, b);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/25-rendimiento-3.json","config":{"etiqueta":"copy or loan","idea":"By value, the function receives an entire copy, with its own block, to look at a single number.","titulo":"Unintended copies"}}
```

`first_by_copy` receives its own `vector`, with its own block and the five numbers copied, to read just one and throw everything away when it ends. `first_borrowed` looks at the one in `main`. With a `vector` of ten million `int`s, the copy costs about **7 ms on each call**; the loan, nothing you can measure. No optimization fixes this: the program has asked for a copy, and the compiler gives it one.

### 5 · Memory is in charge

`std::vector` and `std::list` both store a sequence, and you go through them in the same way, in order, each element once. But the `vector` has its elements one after another in a single block, and the `list` has each one in a separate node on the heap (chapter 19).

| Going through 10 million `int`s | Time |
|---|---|
| `std::vector<int>` | ~4.6 ms |
| `std::list<int>` | ~40 ms |

Nine times slower, doing the same calculations. The processor doesn't read memory one number at a time, but one **cache line** at a time: 64 bytes in one go, which hold 16 `int`s. In a `vector`, each read brings the next 15 numbers for free. In a `list`, each node is somewhere else, and each jump may mean having to fetch it from main memory, which is much slower than the cache. And that's with nodes that, as here, were asked for one after another and have ended up close together. With nodes asked for in no particular order, the difference grows.

That's why, in C++, the default container is `vector` (chapter 19), even for things where theory would say otherwise.

### 6 · Choosing at compile time or at runtime

`virtual` (chapter 12) decides at runtime which function to call. A template (chapter 17) decides it at compile time. Adding up the brightness of ten million lights:

| How | Time |
|---|---|
| `vector<unique_ptr<Light>>` and a virtual `brightness()` | ~35 ms |
| `vector<SpotlightT>` and a template | ~7 ms |

The virtual version loses for two reasons. Each light is in its own block on the heap, so you jump around in memory, as with the `list`. And the call goes through the virtual table, so the compiler can't inline it. That doesn't make `virtual` something to avoid: when you really don't know which class of light will arrive until the program runs, it's the right tool. What you want is not to pay for it when you know at compile time.

The classic example is sorting. In C, `qsort` receives the comparison as a function pointer and calls it for each comparison. In C++, `std::sort` is a template, receives the comparison as a type and inlines it:

| Sorting 10 million `int`s | Time |
|---|---|
| C's `qsort` | ~1310 ms |
| C++'s `std::sort` | ~700 ms |

The highest-level abstraction is the **fastest**. It's zero cost at its best.

::::{div}
:class: afondo

### 7 · Looking at the assembly

To know what the compiler has done with a function, you have to read what it has written. Two ways:

```text
$ g++ -std=c++23 -O2 -c sums.cpp
$ objdump -d -M intel --no-show-raw-insn sums.o
```

or paste the code into **Compiler Explorer** (godbolt.org), which shows the assembly for each line in its own color and lets you change compiler and options on the spot. You don't need to know assembly to get something out of it. It's enough to count the instructions in the loop, to look for any `call` left inside it, or to compare two versions of the same function.

### 8 · Why debugging is slow

The debugger needs a program that hasn't been optimized, in which each variable is in its place and each line runs in order. That's why the programs in this book are traced with `-g -O0`. But a program compiled that way runs, in the table in section 2, between three and eleven times slower, and it is precisely the abstractions that lose the most. That's why you always measure with `-O2`, and why a program in modern C++ can be very slow when compiled for debugging and very fast when compiled to be handed over. `-Og` is a middle ground: it optimizes whatever doesn't get in the debugger's way.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Sorting | `qsort`, with the comparison through a function pointer: it isn't inlined | `std::sort`, a template: the comparison is inlined | `sort_unstable`, generic: the closure is inlined |
| Sorting 10 million `int`s | ~1310 ms | ~700 ms | ~210 ms (another algorithm, more modern, and other data) |
| Abstracting without paying | by hand, with macros | templates, lambdas, ranges, with `-O2` | iterators and generics, with `-O` |
| Expensive copies | you can see every `memcpy` | a copy can hide in passing by value | moving is the normal thing; copying is `.clone()` and you can see it |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** The $O$ notation, which is used to compare algorithms, comes from number theory. Paul Bachmann introduced it in 1894, and Edmund Landau made it common in 1909. $O(n)$ says how the cost grows with $n$, but it keeps quiet about the constants. Going through a `vector` and going through a `list` are both $O(n)$, and one is nine times faster than the other. The notation is good for choosing the algorithm. To choose between two programs with the same algorithm, you have to measure.
- **History.** Stroustrup wrote down the zero-cost principle in *The Design and Evolution of C++* (1994), when C programmers had to be convinced that classes didn't make their programs slower. Twenty years earlier, Donald Knuth had left the opposite warning, in his 1974 article on `go to`: don't worry about small efficiencies 97% of the time, because premature optimization is the root of all evil. But don't let the 3% that does matter slip by either. The two sentences should be read together: write clearly, measure, and optimize only where the measurement asks for it.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/chapters/performance","texto":"In C, the same work without abstractions: you can see in the code what each thing costs, and the cache is in charge all the same."},
{"libro":"rust","ruta":"/chapters/measuring","texto":"In Rust, measuring with criterion and with cargo's tools: iterators, too, compile down to the same old loop."},
{"libro":"julia","ruta":"/chapters/performance","texto":"In Julia, a high-level language that compiles each function for the types it receives, like a template at runtime."}
]}
```

## What is still missing

The book now has all the pieces: compiling, objects that are born and die, owners of memory, templates, containers and algorithms, files, threads, tests and measurements. But each chapter has used them one at a time, in programs a few lines long. How do they come together in a real program? And how much does a program written in C change when it's rewritten with everything C++ has to offer?

## Exercises

1. **The empty measurement.** Why did the program in section 1 print `0.000 ms`? Give two ways to prevent it.

2. **How many blocks.** Without `reserve`, how many blocks will a `vector<int>` ask for to store 100 numbers? Of what sizes?

3. **`shrink_to_fit`.** After viewer 1, `rows.capacity()` is 8. What do you think `rows.shrink_to_fit()` does? Does it ask for memory?

4. **The signature.** Change the signature of `first_by_copy` so that it doesn't copy. What else do you have to change in `main`?

5. **Container.** A program stores 10,000 names, goes through them many times and almost never deletes one. `vector` or `list`?

6. **The order of memory.** Which way of going through a matrix stored by rows in a `vector` of 1000 × 1000 do you think will be faster: row by row or column by column? Why?

::::{div}
:class: afondo
7. **Counting calls.** In the assembly of `with_lambda` with `-O2`, how many `call` instructions are there inside the loop?

8. **Knuth and Stroustrup.** Do the two sentences in the connections contradict each other?
::::

## Answers

1. Because nobody used `s`, and the compiler removed the loop. You prevent it by printing the result, or by storing it in a `volatile` variable, which the compiler is obliged to write.
2. Eight: with capacity 1, 2, 4, 8, 16, 32, 64 and 128, that is, of 4, 8, 16, 32, 64, 128, 256 and 512 bytes.
3. It asks for a block of just the right size for the 5 numbers (20 bytes), copies them and returns the 32-byte one. It's another relocation: it's worth it only if the `vector` is going to live a long time and won't grow anymore.
4. `int first_by_copy(const std::vector<int>& rows)`. In `main` there is nothing to change: the call is written the same way. That's why unintended copies go unnoticed.
5. `vector`: you go through it a lot, and going through it in order is where the `list` loses the most.
6. Row by row. The numbers in a row are next to each other in memory, and each cache line brings 16. Column by column, each number is 4000 bytes further on than the one before, and each read goes to another line.

::::{div}
:class: afondo
7. None: the lambda and `for_each` have been inlined. What is left is the same five-instruction loop as in `with_for`.
8. No. Knuth says not to blindly optimize what doesn't matter. Stroustrup says that abstractions shouldn't cost anything, so that writing clearly doesn't force you to write slow programs. Together: write clearly, measure and optimize where the measurement asks for it.
::::
