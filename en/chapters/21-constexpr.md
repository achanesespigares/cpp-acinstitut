---
title: "Calculating at compile time: constexpr"
subtitle: The marks on the stage floor
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

In rehearsal it's decided where each actor stands, and the stage manager marks the spot on the floor with tape. On opening night nobody measures anything: the actor looks for their tape and stands on it. The measuring was done once, beforehand, and each performance simply makes use of it.

A program also has calculations whose data is known when it's written. The capacity of a hall with 20 rows of 12 seats was 240 yesterday, still is today and will be every time the program runs. The first ten prime numbers never change. So far, the program has worked them out **every time it started**, as if the actor measured the stage at each performance.

## The question

Can the compiler do those calculations just once, at compile time, and leave the result written in the program? And what does the program gain from it, besides time?

## The idea

`constexpr` (from *constant expression*) asks for something to be calculable **at compile time**:

- A `constexpr` **variable** has to receive a value that the compiler knows how to calculate. If it can't, it doesn't compile.
- A `constexpr` **function** *can* run at compile time, if its arguments are known then. If not, it runs at runtime, like any other.
- A `consteval` function (C++20) can run **only** at compile time.

Whatever the compiler calculates is no longer work for the program: it is written down as a number inside the machine code. Besides, a value known at compile time can be used where the language requires one: the size of a `std::array`, a template argument, a `static_assert`.

## Building it

### 1 · The same function, two moments

The same `seats` is called twice: once with numbers written in the program and once with a variable.

:::{tip} Predict
How many times will the frame of `seats` appear on the stack?
:::

```cpp
#include <print>

constexpr int seats(int rows, int per_row) {
    return rows * per_row;
}

int main() {
    constexpr int capacity = seats(20, 12);
    int rows = 15;
    const int other = seats(rows, 12);
    std::println("{} {}", capacity, other);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/21-constexpr-1.json","config":{"etiqueta":"constexpr","idea":"capacity appears with the value 240 already in place and without anyone calling seats; other does need the call.","titulo":"The same function, two moments"}}
```

Line 8 doesn't call anyone: `capacity` appears directly with 240. The compiler ran `seats(20, 12)` while it was compiling and wrote the result into the program. The machine instructions of `main` (with `objdump -d`) confirm it: at line 8 there is a `mov DWORD PTR [rbp-0x2c], 0xf0`, which stores 240 (0xf0 in hexadecimal) in the variable, and no call.

Line 10 does call: `rows` is a variable, and its value could change before that line, so the calculation has to wait until runtime. That's where the frame of `seats` appears.

The viewer shows `capacity` as a `const int`. A `constexpr` variable is also `const`: once calculated, it can't change.

### 2 · Checking at compile time: `static_assert`

If a calculation is done at compile time, it can also be **checked** at compile time. `static_assert(condition, "message")` stops the compilation if the condition is false.

:::{tip} Predict
Will it compile? What will GCC say?
:::

```cpp
constexpr int seats(int rows, int per_row) {
    return rows * per_row;
}

static_assert(seats(20, 12) == 250, "the capacity isn't 250");

int main() {
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/21-constexpr-2.json","config":{"etiqueta":"static_assert","idea":"The check fails at compile time, and GCC shows both halves: 240 versus 250.","titulo":"Checking at compile time"}}
```

GCC 15 refuses to compile, with *static assertion failed: the capacity isn't 250*, and adds a note with the calculation already reduced: *the comparison reduces to '(240 == 250)'*. It's a test that you don't need to run: if the program exists, the condition is true.

A `constexpr` value can also be used to give a size to a `std::array`, which requires a number known at compile time. `std::array<int, seats(2, 3)> hall{};` is an `array` of 6 integers.

### 3 · `consteval`: only at compile time

Sometimes you want to **forbid** a function from running at runtime: a price table that has to be calculated before opening night, or a check that shouldn't cost anything later on. That's what `consteval` is for.

:::{tip} Predict
This `seats` is `consteval`. Which of the two calls will complain?
:::

```cpp
consteval int seats(int rows, int per_row) {
    return rows * per_row;
}

int main() {
    constexpr int capacity = seats(20, 12);
    int rows = 15;
    const int other = seats(rows, 12);
    return capacity + other;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/21-constexpr-3.json","config":{"etiqueta":"consteval","idea":"With consteval, the call with a variable no longer waits until runtime: it doesn't compile.","titulo":"consteval: only at compile time"}}
```

Line 6 compiles: its arguments are known. Line 8 doesn't: *call to consteval function 'seats(rows, 12)' is not a constant expression*, because *the value of 'rows' is not usable in a constant expression*. GCC adds the reason: *'int rows' is not const*.

There are three degrees, from most permissive to strictest:

| Word | When it's calculated | If it can't be done at compile time |
|---|---|---|
| (nothing) | At runtime (the optimizer can do it early, but it isn't promised) | — |
| `constexpr` on a function | At compile time if the arguments are known; if not, at runtime | It runs at runtime |
| `consteval` | Always at compile time | Doesn't compile |

And on a variable, `constexpr` always requires that it can be calculated at compile time. `constexpr int other = seats(rows, 12);` doesn't compile either, with the same message about `rows`.

### 4 · A table made before opening night

A `constexpr` function can have variables, loops and `if`, like any other. This one looks for the first ten primes by trying divisors:

:::{tip} Predict
The function has two nested loops. How many steps will the viewer take inside them?
:::

```cpp
#include <array>
#include <print>

constexpr std::array<int, 10> first_primes() {
    std::array<int, 10> primes{};
    int n = 0;
    for (int c = 2; n < 10; c++) {
        bool is_prime = true;
        for (int d = 2; d * d <= c; d++) {
            if (c % d == 0) {
                is_prime = false;
            }
        }
        if (is_prime) {
            primes[n] = c;
            n++;
        }
    }
    return primes;
}

int main() {
    constexpr auto primes = first_primes();
    static_assert(primes[9] == 29);
    std::println("{}", primes);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/21-constexpr-4.json","config":{"etiqueta":"table","idea":"The loops ran inside the compiler: the program starts with the table already full.","titulo":"A table made before opening night"}}
```

None. The table appears full all at once on line 23, `{2, 3, 5, 7, 11, 13, 17, 19, 23, 29}`, and the program goes straight on to printing it. All the loops ran inside the compiler. Even the check on line 24, that the tenth prime is 29, was done before the program existed: at runtime that line doesn't even have a step.

The compiler runs these functions with an **interpreter** of its own, much slower than the processor, and with limits so that it doesn't hang. In GCC 15, a loop of more than 262,144 passes is cut short with *'constexpr' loop iteration count exceeds limit of 262144 (use '-fconstexpr-loop-limit=' to increase the limit)*. Large calculations are still a matter for runtime; `constexpr` is for small tables, constants and checks.

### 5 · What doesn't fit in a constant

Since C++20, you can use `std::vector` and `std::string` inside a `constexpr` function, with their memory on the heap:

```cpp
constexpr int sum() {
    std::vector<int> v{1, 2, 3};
    int s = 0;
    for (const int x : v) {
        s += x;
    }
    return s;
}
static_assert(sum() == 6);
```

It compiles: the `vector` is born and dies inside the calculation. What isn't allowed is for heap memory to **outlive** the compilation, because when the program starts that heap won't exist. `constexpr std::vector<int> v{1, 2, 3};` doesn't compile: *is not a constant expression because it refers to a result of 'operator new'*. What comes out of the compiler has to fit in the program just as it is, like a `std::array`.

::::{div}
:class: afondo

### 6 · The compiler as a detector

Calculating at compile time has a very valuable side effect. The compiler doesn't run `constexpr` functions blindly: it **refuses** to do anything with undefined behavior. A read outside an array, which at runtime goes by in silence, is an error at compile time:

```cpp
constexpr int row(int i) {
    const int rows[5]{10, 12, 15, 20, 23};
    return rows[i];
}

int main() {
    constexpr int sixth = row(5);
    return sixth;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/21-constexpr-5.json","config":{"etiqueta":"detector","idea":"At compile time, reading rows[5] is an error; at runtime, it would have returned garbage without a warning.","titulo":"The compiler as a detector"}}
```

GCC 15 says *array subscript value '5' is outside the bounds of array 'rows' of type 'const int [5]'* and points to line 3, inside the function, *in 'constexpr' expansion of 'row(5)'*. With `const int sixth = row(5);` instead of `constexpr`, the same program compiles without a single warning with `-Wall -Wextra` and gives whatever is in the memory next door. Only AddressSanitizer (*stack-buffer-overflow*) and `-fsanitize=undefined`, from chapter 24 (*index 5 out of bounds*), catch it. It's the same with an overflow: `constexpr int x = 2147483647 + 1;` gives *overflow in constant expression*.

This turns `static_assert` into a cheap way to test functions. A few checks at compile time on a `constexpr` function go over the result and, along the way, make sure there is nothing undefined on the path to it.

### 7 · What can't be `constexpr`

Not everything fits in the compiler's interpreter. When it runs at compile time, a `constexpr` function can't:

- read or write outside the program: the terminal, a file, the time;
- use heap memory that outlives the calculation (section 5);
- have undefined behavior (section 6);
- call a function that isn't `constexpr`.

Those rules are enforced only when it runs at compile time. That's why a `constexpr` function can contain a `std::println` in a branch that the compile-time calculation doesn't visit. If it does visit it, it's no longer a constant expression.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| A constant calculated at compile time | `#define CAPACITY (20 * 12)` or, since C23, `constexpr int capacity = 20 * 12;` | `constexpr int capacity = seats(20, 12);` | `const CAPACITY: i32 = seats(20, 12);` |
| Functions that run at compile time | No: in C23, `constexpr` can be used only for variables | `constexpr` and `consteval` | `const fn` |
| An index out of range at compile time | — | Error: *array subscript value '5' is outside the bounds* | Error: *index out of bounds: the length is 5 but the index is 5* |

Checked with GCC 15.2 (also in C23) and Rust 1.97.
:::

## Connections

- **Mathematics.** Logarithm tables are the great example of calculating once so that everyone can benefit. Henry Briggs published the base-ten logarithms of the numbers from 1 to 1000 in 1617, and in 1624, in his *Arithmetica logarithmica*, those from 1 to 20,000 and from 90,001 to 100,000, to fourteen decimal places, after seven years of calculation. For more than three centuries, multiplying two large numbers meant looking up two logarithms in a table, adding them and undoing the logarithm: the hard calculation had been done before opening night. And a `static_assert` is like checking one case of a problem: it doesn't prove that the function is right for every argument, but if a case fails, you know before you start.
- **History.** The discovery that the C++ compiler could calculate came almost by accident. At the committee meeting of March 1994 in San Diego, Erwin Unruh, of Siemens, showed a program with templates that didn't compile. The compiler's error messages, one after another, contained the prime numbers. They were templates used as a language for calculating, **metaprogramming**: extremely powerful, but with convoluted syntax and endless error messages. `constexpr` was born to do the same thing with ordinary functions. Gabriel Dos Reis and Bjarne Stroustrup proposed it (“generalized constant expressions”) and it entered C++11, heavily restricted: a `constexpr` function was little more than a `return`. C++14 allowed variables, `if` and loops, with Richard Smith's proposal approved in Bristol in 2013. C++20 brought `consteval`, and `vector` and `string` inside the calculation.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/chapters/optimizer","texto":"In C, the optimizer also does calculations early, at compile time, but without promising anything: it's an improvement, not a rule."},
{"libro":"c","ruta":"/chapters/undefined-behavior","texto":"The undefined behavior that goes by in silence in C is turned into a compile error by a `constexpr` function."},
{"libro":"rust","ruta":"/capitulos/variables","texto":"In Rust, `const` gives a name to values known at compile time, and `const fn` are the functions that can calculate them."}
]}
```

## What is still missing

This chapter closes Part IV. Every program in the book has fit in a single file, with everything inside: the classes, the templates, the functions and `main`. A real program has hundreds or thousands of files, several people write it at the same time and it takes minutes to compile. Chapter 17 already warned that templates go in the headers. How do you split a program into pieces, what is a header, what does the linker do, what are C++20's modules, and who takes care of compiling each piece in the right order?

## Exercises

1. **At compile time or at runtime?** For each line, is `seats` called at runtime?

   ```cpp
   constexpr int a = seats(3, 4);
   const int b = seats(3, 4);
   int f = 3;
   const int c = seats(f, 4);
   ```

2. **Does it compile?** With `seats` as `constexpr`, does `constexpr int d = seats(f, 4);` compile with `int f = 3;`? And with `const int f = 3;`?

3. **A useful `static_assert`.** Write a function `constexpr int with_tax(int cents)` that adds 21% (Spain's sales tax), rounding down, and two `static_assert` lines that check it with 100 and with 1000 cents.

4. **The size of an array.** Write `std::array<int, seats(3, 4)> hall{};` and check with a `static_assert` that `hall.size()` is 12.

5. **`consteval` or `constexpr`.** One function calculates a conversion table that is used only in constants. Another one calculates the price of a ticket with the number of seats the user types in. Which one would you mark `consteval` and which one `constexpr`?

6. **Factorial.** Write `constexpr long factorial(int n)` and check with `static_assert` that `factorial(10)` is 3,628,800.

::::{div}
:class: afondo
7. **The detector.** What does GCC say if, in exercise 6, you ask for `constexpr int f = factorial(20);` with `int` instead of `long` in `factorial`, both for what it returns and for `r`?

8. **The limit.** Why isn't it a good idea to calculate the first hundred thousand primes with `constexpr` using the method from section 4?
::::

## Answers

1. `a`: no (`constexpr` forces it to be calculated at compile time). `b`: it isn't promised, but `b` is a `const int` with a constant initializer, so the compiler calculates it at compile time (and GCC 15 does so even without optimizing). `c`: yes, `f` is a variable.
2. With `int f = 3;` it doesn't compile: *the value of 'f' is not usable in a constant expression*. With `const int f = 3;` it does: a `const int` initialized with a constant is a constant expression.
3. `constexpr int with_tax(int cents) { return cents * 121 / 100; }`, with `static_assert(with_tax(100) == 121);` and `static_assert(with_tax(1000) == 1210);`.
4. `std::array<int, seats(3, 4)> hall{}; static_assert(hall.size() == 12);`. The `size()` of a `std::array` is `constexpr`.
5. `consteval` for the table: that way nobody recalculates it at runtime by mistake. `constexpr`, or an ordinary function, for the price: its data arrives at runtime.
6. `constexpr long factorial(int n) { long r = 1; for (int i = 2; i <= n; i++) { r *= i; } return r; }` and `static_assert(factorial(10) == 3628800);`.

::::{div}
:class: afondo
7. 20! doesn't fit in an `int` and it overflows: *overflow in constant expression*. At runtime, the same overflow would be undefined behavior with no warning.
8. Because of the cost and because of the limits. The compiler's interpreter is much slower than the compiled program, and the loops would go past the limit of 262,144 passes. Besides, the table would be written inside the executable: 100,000 integers are 400 KB.
::::
