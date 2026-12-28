---
title: Testing and sanitizers
subtitle: The technical check before each performance
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

Before each performance, the crew does the **technical check**. With a list in her hand, the stage manager gives each cue and checks that what should happen does happen. Light 12: the overhead spotlight turns on. Effect 3: the thunder sounds. Curtain: it comes down. She also checks what was working yesterday, because someone may have moved a cable. And during the performance, a technician in the wings keeps watch over what the audience doesn't see.

So far, the way to know whether a program was right has been to run it and look at the output. That checks one case, once, and you have to remember to look. And in the previous chapter there was an error that you couldn't see by looking: the data race.

## The question

How do you check automatically that a program does what it should, and repeat the check each time something changes? Which errors don't show up in any test, and who watches for them?

## The idea

A **test** is a piece of code that calls the program with known data and checks the result. The whole list of tests is run each time something is touched. If one fails, the change has broken something that worked.

Tests check only what someone thought of checking. For everything else there are the **sanitizers**: the compiler adds checks to the program that watch, while it runs, every memory access, every signed calculation or every piece of data shared between threads. They report the error the moment it happens, with the exact line.

The example for the whole chapter is the theater's calendar of performances: a year is a **leap year** if it's a multiple of 4, except for multiples of 100, which are leap years only if they are also multiples of 400. That's why 2024 is a leap year and 2023 isn't, and also why 1900 wasn't and 2000 was.

## Building it

### 1 · `assert`: check or stop

`assert(condition)` checks the condition when it runs. If it's true, it does nothing. If not, it prints where it failed and **stops** the program. This first version of `is_leap` forgets the century rule.

:::{tip} Predict
Which of the three `assert` lines will stop the program? Will “All tests pass” be printed?
:::

```cpp
#include <cassert>
#include <print>

bool is_leap(int year) {
    return year % 4 == 0;
}

int main() {
    assert(is_leap(2024));
    assert(!is_leap(2023));
    assert(!is_leap(1900));
    std::println("All tests pass");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/24-pruebas-1.json","config":{"etiqueta":"assert","idea":"The third assert fails: the program prints the condition and the line, and stops.","titulo":"assert: check or stop"}}
```

The first two checks pass without leaving a trace. The third one fails, and `assert` prints the program, the file, the line, the function and **the condition exactly as it's written**:

```text
program: program.cpp:11: int main(): Assertion `!is_leap(1900)' failed.
```

Then it calls `abort`, which stops the program with the signal `SIGABRT`.

`assert` is a macro, and it has a switch. If you compile with `-DNDEBUG`, every `assert` disappears from the program, and it prints “All tests pass” even though the error is still there. That's why `assert` is good for watching over what **should never happen**, like a class's invariant (chapter 6). You never put inside an `assert` something the program really needs to do, because with `-DNDEBUG` it wouldn't be done.

### 2 · A test bench of your own

Stopping at the first failure has a drawback: you don't know whether the tests that came after it would have passed. A small class can write down the failures and keep going. To know **on which line** each check was written, it uses `std::source_location` (C++20).

:::{tip} Predict
Which line will the message give: line 12, where `source_location::current()` is, or the line of the call in `main`?
:::

```cpp
#include <print>
#include <source_location>
#include <string_view>

bool is_leap(int year) {
    return year % 4 == 0;
}

class Tests {
public:
    void check(bool ok, std::string_view what,
               std::source_location where = std::source_location::current()) {
        if (!ok) {
            std::println("FAILS on line {}: {}", where.line(), what);
            failures_++;
        }
    }

    int failures() const {
        return failures_;
    }

private:
    int failures_ = 0;
};

int main() {
    Tests p;
    p.check(is_leap(2024), "2024 is a leap year");
    p.check(!is_leap(2023), "2023 isn't");
    p.check(!is_leap(1900), "1900 isn't");
    p.check(is_leap(2000), "2000 is");
    std::println("Failures: {}", p.failures());
    return p.failures() == 0 ? 0 : 1;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/24-pruebas-2.json","config":{"etiqueta":"source_location","idea":"where holds the line of the call, not that of the function: the message points to line 31 of main.","titulo":"A test bench of your own"}}
```

A default argument is worked out **at the place of the call**. That's why `where` holds line 31 of `main`, the one with the check that fails, and not 12, where `current()` is written. The test bench reports the failure, goes on with the test for 2000 and ends with **exit code 1**.

That exit code matters. Any tool that runs the tests, such as CMake or the server that compiles the project on each change, takes 0 to mean “all good” and any other number to mean “something fails”. It's what this book's own automatic checks do: if a program doesn't print what is expected, they stop.

Testing libraries, such as GoogleTest or Catch2, do the same thing as the `Tests` class, with more conveniences. Section 5 tries out Catch2.

### 3 · Fixing it with the test in front of you

The test for 1900 is written and failing, so now you fix the function. The tests stay the same.

:::{tip} Predict
Do you need to change any test? What exit code will the program end with?
:::

```cpp
#include <print>
#include <source_location>
#include <string_view>

bool is_leap(int year) {
    if (year % 400 == 0) {
        return true;
    }
    if (year % 100 == 0) {
        return false;
    }
    return year % 4 == 0;
}

class Tests {
public:
    void check(bool ok, std::string_view what,
               std::source_location where = std::source_location::current()) {
        if (!ok) {
            std::println("FAILS on line {}: {}", where.line(), what);
            failures_++;
        }
    }

    int failures() const {
        return failures_;
    }

private:
    int failures_ = 0;
};

int main() {
    Tests p;
    p.check(is_leap(2024), "2024 is a leap year");
    p.check(!is_leap(2023), "2023 isn't");
    p.check(!is_leap(1900), "1900 isn't");
    p.check(is_leap(2000), "2000 is");
    std::println("Failures: {}", p.failures());
    return p.failures() == 0 ? 0 : 1;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/24-pruebas-3.json","config":{"etiqueta":"all green","idea":"Each year goes down a different branch of is_leap: 2024 reaches the end, 1900 leaves at the second if and 2000 at the first.","titulo":"Fixing it with the test in front of you"}}
```

All four tests pass and the program ends with 0. Notice that each year takes a different path through `is_leap`: 2000 leaves through the first `if`, 1900 through the second, and 2024 and 2023 reach the end. Among the four of them, every line of the function runs at least once.

Writing the test that fails first and then the code that makes it pass is **test-driven development** (TDD): red, green, and on to the next one. The test for 1900 stays on the list forever. If someone “simplifies” the function a year from now, they'll find out right then.

### 4 · CMake runs the tests

The `CMakeLists.txt` from chapter 22 can say which programs are tests:

```cmake
cmake_minimum_required(VERSION 3.28)
project(theater LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

add_executable(tests tests.cpp)

enable_testing()
add_test(NAME leap_year COMMAND tests)
```

After building, `ctest` runs all the tests on the list and looks at how each one ends. With the version that stops at the `assert`:

```text
$ ctest
    Start 1: leap_year
1/1 Test #1: leap_year ........................Subprocess aborted***Exception

0% tests passed, 1 tests failed out of 1

The following tests FAILED:
	  1 - leap_year (Subprocess aborted)
Errors while running CTest
```

### 5 · A testing library: Catch2

Catch2 is one of the most widely used testing libraries in C++. It doesn't come with the compiler: CMake downloads it from GitHub and compiles it along with the project, using `FetchContent`:

```cmake
cmake_minimum_required(VERSION 3.28)
project(theater LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

include(FetchContent)
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1)
FetchContent_MakeAvailable(Catch2)

add_executable(tests tests.cpp)
target_link_libraries(tests PRIVATE Catch2::Catch2WithMain)

enable_testing()
add_test(NAME tests COMMAND tests)
```

`Catch2WithMain` provides the `main`: the test file has only the functions and the tests, grouped under a name in a `TEST_CASE`. With the version of `is_leap` that forgets the centuries:

```cpp
#include <catch2/catch_test_macros.hpp>

bool is_leap(int year) {
    return year % 4 == 0;
}

int days_in_february(int year) {
    return is_leap(year) ? 29 : 28;
}

TEST_CASE("ordinary years") {
    CHECK(days_in_february(2024) == 29);
    CHECK(days_in_february(2023) == 28);
}

TEST_CASE("the century rule") {
    CHECK(days_in_february(1900) == 28);
    CHECK(days_in_february(2000) == 29);
}
```

```text
tests.cpp:17: FAILED:
  CHECK( days_in_february(1900) == 28 )
with expansion:
  29 == 28

test cases: 2 | 1 passed | 1 failed
assertions: 4 | 3 passed | 1 failed
```

The most useful part is the line *with expansion*: Catch2 prints the check just as it is in the code and also **the two values** it has compared, 29 and 28. `CHECK`, like `check`, writes down the failure and keeps going; `REQUIRE` stops the `TEST_CASE` at the first failure, like `assert`. The program ends with a code other than 0 (here, 42), and `ctest` counts it as a failed test. The first time, downloading and compiling Catch2 takes less than a minute; after that, only the tests are recompiled.

### 6 · The watchmen

There are errors that no test written by hand finds, because the result can turn out right by chance: going outside a `vector`, overflowing an `int`, a data race. For those, the compiler adds surveillance. You ask for each watchman with an option when you compile:

| Option | It watches | Example of a message | Time (sorting 5 million `int`s, `-O2`) |
|---|---|---|---|
| none | nothing | — | ~360 ms |
| `-D_GLIBCXX_ASSERTIONS` | `[]` in `vector` and `string`, `*` in `optional`… | *Assertion '__n < this->size()' failed.* | ~415 ms |
| `-fsanitize=address` | memory: out of bounds, using what has been freed (chs. 7, 11, 16, 20) | *AddressSanitizer: heap-buffer-overflow* | ~515 ms |
| `-fsanitize=undefined` | undefined behavior: overflowing an `int`, shifting too far | *runtime error: signed integer overflow: 2147483647 + 1 cannot be represented in type 'int'* | ~900 ms |
| `-fsanitize=thread` | data races (ch. 23) | *ThreadSanitizer: data race* | ~1,200 ms |

The message from `-fsanitize=undefined` gives the line and the column: `ub.cpp:6:25`. For a shift that is too large it says *shift exponent 33 is too large for 32-bit type 'int'*.

Since GCC 15, `-D_GLIBCXX_ASSERTIONS` is on by default when you compile **without optimizing**: a `seats[5]` in a `vector` of 5 stops the program with that message. With `-O2` it disappears, and the same program prints a 0 that comes from nowhere.

The watchmen can be combined: `-fsanitize=address,undefined` is the usual choice for testing. `address` and `thread` can't: *'-fsanitize=thread' is incompatible with '-fsanitize=address'*. The three `-fsanitize` options aren't meant for the program you hand over, because they make it slower and bigger. They're used for testing: you compile the tests with watchmen and run them with watchmen.

There is one more watchman, which costs nothing at runtime: the compiler's **warnings**. With `-Werror`, each `-Wall -Wextra` warning becomes an error, and the program doesn't compile until it's dealt with:

```text
w.cpp:3:1: error: no return statement in function returning non-void [-Werror=return-type]
cc1plus: all warnings being treated as errors
```

::::{div}
:class: afondo

### 7 · Testing at random

Tests written by hand try only the cases that occur to whoever writes them. Another way: generating data at random and comparing with something you know to be right, even if it's slower or comes from somewhere else. Since C++20, the library already knows which years are leap years: `std::chrono::year{year}.is_leap()`.

```cpp
#include <chrono>
#include <print>
#include <random>

bool is_leap(int year) {
    return year % 4 == 0;
}

int main() {
    std::mt19937 rng{42};
    std::uniform_int_distribution<int> years{1, 9999};
    for (int round = 1; round <= 1000; round++) {
        const int year = years(rng);
        if (is_leap(year) != std::chrono::year{year}.is_leap()) {
            std::println("Round {}: fails with the year {}", round, year);
            return 1;
        }
    }
    std::println("1000 random years, no failures");
}
```

```text
Round 12: fails with the year 1000
```

In round 12 a year ending in 00 comes up, and the version without the century rule fails. The fixed **seed** (42) makes the “random” years always the same: if a test fails, you can repeat it. Taken to the extreme, with data built to break the program and the sanitizers watching, this is called *fuzzing*.

### 8 · What the tests don't touch

Which parts of the program haven't been run by any test? If you compile with `--coverage`, the program writes down how many times each line runs, and `gcov` shows it. With just two tests, 2024 and 2023, on the fixed version:

```text
        2:    4:    if (year % 400 == 0) {
    #####:    5:        return true;
        2:    7:    if (year % 100 == 0) {
    #####:    8:        return false;
        2:   10:    return year % 4 == 0;
```

The lines marked with `#####` have never run: without the tests for 1900 and 2000, the two century rules are untested. In total, *Lines executed: 77.78% of 9*. A line that has run isn't a line that has been checked, but a line that hasn't run certainly isn't.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Check and stop | `assert` (`<assert.h>`) | `assert` (`<cassert>`) | `assert!`, `assert_eq!` |
| Tests | by hand, or a library | by hand, a library (Catch2, GoogleTest) and `ctest` | included: `#[test]` and `cargo test` |
| When a test fails | whatever the test prints | whatever the test prints | *test result: FAILED. 1 passed; 1 failed* |
| Watchmen | the same `-fsanitize=` options | the same `-fsanitize=` options | borrowing already prevents many memory errors at compile time; overflowing an integer stops the program in debug mode |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** A test isn't a proof. Euler's polynomial $n^2 + n + 41$ gives a prime number for $n = 0, 1, 2, \ldots, 39$: forty tests in a row that pass. For $n = 40$ it gives $1681 = 41^2$. However many cases you check, the next one can fail. Edsger Dijkstra said it in his *Notes on Structured Programming* (1970): testing can show that there are bugs, but never that there are none. That's why sanitizers, random tests and compiler warnings are no substitute for thinking about why the program is correct: they go hand in hand with it.
- **History.** In 1989 Kent Beck described a small framework for testing Smalltalk programs, the one that would later be called SUnit. In 1997, Beck and Erich Gamma wrote their version for Java, JUnit, which spread the practice to almost every language. Sanitizers are more recent: AddressSanitizer, by Konstantin Serebryany and his team at Google, was presented in 2012. It made programs, on average, 73% slower, much less than earlier tools, and it had already found more than 300 previously unknown bugs in the Chromium browser.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/chapters/sanitizers","texto":"In C, the same watchmen with the same options, on top of a language that checks nothing on its own."},
{"libro":"rust","ruta":"/capitulos/pruebas","texto":"In Rust, tests come with the language: #[test] next to the code and cargo test to run them."},
{"libro":"python","ruta":"/chapters/testing-and-debugging","texto":"In Python, assert and tests with pytest, in a language where almost everything comes to light at runtime."}
]}
```

## What is still missing

The tests say that the program does what it should, and the watchmen say that it isn't making hidden mistakes. But is it **fast**? Over the course of the book we've met `vector`, `string`, classes, lambdas, templates and ranges, each with the same promise: that abstraction costs nothing. Is it true? How do you measure it, and what changes when you compile with `-O2`?

## Exercises

1. **The message.** What does viewer 1 print if you replace the third `assert` with `assert(!is_leap(2100));`?

2. **With `NDEBUG`.** Why is this a mistake?

   ```cpp
   assert(sold.erase("Pepe") == 1);
   ```

3. **The line.** In viewer 2, which line would the message give if `check` didn't have the argument `where` and called `std::source_location::current()` inside its body?

4. **One more test.** Add a check for the year 2100 to the test bench. Does it pass with the version in viewer 1? And with the one in viewer 3?

5. **The right watchman.** Which option would you use in each case? (a) An `int` that adds up tickets and sometimes turns out negative. (b) A pointer that is used after `delete`. (c) Two threads that sometimes give different results.

6. **The exit code.** Write a function `int tests()` that returns the number of failures and a `main` that ends with 0 if there are none and with 1 if there are any.

::::{div}
:class: afondo
7. **At random with another seed.** In section 7, why is it a good idea to include the seed in the failure message when you use a different one each time you run it?

8. **Full coverage.** Which tests do you have to add to those for 2024 and 2023 so that `gcov` doesn't mark any line of `is_leap` with `#####`?
::::

## Answers

1. ``program: program.cpp:11: int main(): Assertion `!is_leap(2100)' failed.``: 2100 is a multiple of 4 and the first version says it's a leap year, but it isn't.
2. With `-DNDEBUG`, the `assert` disappears **along with everything inside it**: Pepe wouldn't be erased. First you do the operation and then you check it: `const auto erased = sold.erase("Pepe"); assert(erased == 1);`.
3. The line inside `check` where `current()` was written, the same for all the tests. The default argument is the reason it's worked out at the call.
4. `p.check(!is_leap(2100), "2100 isn't");`. With the version in viewer 1 it fails; with the one in viewer 3 it passes (2100 leaves through the second `if`).
5. (a) `-fsanitize=undefined` (signed overflow). (b) `-fsanitize=address` (*heap-use-after-free*). (c) `-fsanitize=thread`.
6. For example: `int main() { return tests() == 0 ? 0 : 1; }`. It isn't a good idea to return the number of failures as it is: the exit code holds only one byte, and 256 failures would look like 0.

::::{div}
:class: afondo
7. Because with another seed the data would be different, and without knowing which one it was you couldn't repeat the failure in order to fix it.
8. A multiple of 400 (for example, 2000) for line 5 and a multiple of 100 that isn't a multiple of 400 (for example, 1900) for line 8.
::::
