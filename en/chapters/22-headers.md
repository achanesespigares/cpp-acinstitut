---
title: Headers, modules and CMake
subtitle: Each department's copy of the script
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

In a real theater, nobody works with the whole script. The head of lighting has a lighting notebook, the head of sound has another, and the stage manager has the script with all the entrances. The notebooks are prepared separately, and each department rehearses at its own pace. The only thing they have to share is the **cues**: “when the actress says ‘it's late now’, blackout”. If a cue is in one notebook and nobody has written it in the other, it comes to light at the dress rehearsal, when everything is put together.

So far, every program in this book has fit in a single file. Real programs have hundreds or thousands of files, many people write them at the same time and they take minutes to compile in full. They can't be handled as one block.

## The question

How do you split a program into files? What is a header, what does the linker do and why does it complain? What do C++20's modules change? And who remembers what has to be compiled again when a file is touched?

## The idea

A C++ program is divided into **translation units**: each `.cpp`, with everything it includes, is compiled **separately** and gives an object file (`.o`). After that, the **linker** joins the objects into an executable.

For this to work you have to tell two things apart:

- a **declaration** says that something exists and how it's used: `int seats(int rows, int per_row);`;
- a **definition** says what it does: the function with its body.

The declarations that several files need are written once in a **header** (`.h`), and each `.cpp` includes it with `#include`. The header is the shared cue; each `.cpp` is one department's notebook.

The viewers in this chapter show the files one after another, each with its name above it. The compiler receives them separately: the command in the terminal names them (`g++ … hall.cpp main.cpp -o program`).

## Building it

### 1 · Three files

The capacity of a hall, divided among three files: the header with the declaration, a `.cpp` with the definition, and `main`.

:::{tip} Predict
`main.cpp` doesn't see the body of `seats`. How does the compiler know that the call is written correctly? Where will the arrow jump to?
:::

```cpp
// ── hall.h ──
#pragma once

int seats(int rows, int per_row);

// ── hall.cpp ──
#include "hall.h"

int seats(int rows, int per_row) {
    return rows * per_row;
}

// ── main.cpp ──
#include <print>

#include "hall.h"

int main() {
    const int capacity = seats(20, 12);
    std::println("Room for {}", capacity);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/22-cabeceras-1.json","config":{"etiqueta":"three files","idea":"The arrow jumps from main.cpp to hall.cpp and back: at runtime, the three files are already a single program.","titulo":"Three files"}}
```

When it compiles `main.cpp`, the compiler needs only the declaration: with it, it checks that `seats(20, 12)` takes two `int`s and returns an `int`. It doesn't need to know how it's calculated. At runtime there is no trace of the files: the arrow goes from line 6 of `main.cpp` to line 4 of `hall.cpp` and back.

There is nothing special about `#include`: it **copies and pastes** the whole file in its place before compiling. The **preprocessor** does it, and it works with text and knows nothing about C++. `g++ -E` shows what is left afterward. With `hall.h` it's one line, the declaration. With `<print>`, the five-line program that prints “hello” turns into **more than 65,000 lines**: everything the library needs for `std::println`. And that is repeated in every `.cpp` that includes `<print>`.

`#pragma once` asks the preprocessor not to copy the same header twice into the same `.cpp`, even if it arrives by two routes. In old code you'll see the classic form, an *include guard*:

```cpp
#ifndef HALL_H
#define HALL_H
int seats(int rows, int per_row);
#endif
```

Compiling separately by hand takes three commands:

```text
$ g++ -std=c++23 -c hall.cpp          → hall.o
$ g++ -std=c++23 -c main.cpp          → main.o
$ g++ hall.o main.o -o program        → link
```

`nm`, which lists the names in an object, shows what each one contains. `hall.o` **defines** `seats` (marked with `T`, for *text*, the code). `main.o` **needs** it (marked with `U`, *undefined*). The linker pairs each `U` with a `T`.

### 2 · The linker complains

Now the definition in `hall.cpp` doesn't match the header: the second parameter is `long`.

:::{tip} Predict
Each file, taken separately, is written correctly. Will it compile? Who will complain?
:::

```cpp
// ── hall.h ──
#pragma once

int seats(int rows, int per_row);

// ── hall.cpp ──
#include "hall.h"

int seats(int rows, long per_row) {
    return rows * per_row;
}

// ── main.cpp ──
#include <print>

#include "hall.h"

int main() {
    const int capacity = seats(20, 12);
    std::println("Room for {}", capacity);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/22-cabeceras-2.json","config":{"etiqueta":"undefined reference","idea":"The compiler accepts each file; the linker can't find any seats(int, int) to pair up.","titulo":"The linker complains"}}
```

The compiler doesn't complain. In C++ there can be two functions with the same name and different parameters (the overloading of chapter 4). So `hall.cpp` calmly defines **another** function, `seats(int, long)`, and `main.cpp` still uses the `seats(int, int)` that the header promises. The one that complains is the linker: *undefined reference to 'seats(int, int)'*. The cue is in one notebook and nobody has written it in the other.

Unless you compile with `-g`, the linker's errors have no line number. The linker doesn't read code, but objects, and all it says is which file uses what is missing (`main.cpp`) and what is missing.

### 3 · One definition per program

The opposite mistake: writing the **definition** in the header and including it from two `.cpp` files.

:::{tip} Predict
`#pragma once` keeps the header from being copied twice. Will it save this program?
:::

```cpp
// ── hall.h ──
#pragma once

int seats(int rows, int per_row) {
    return rows * per_row;
}

// ── report.cpp ──
#include <print>

#include "hall.h"

void report() {
    std::println("Capacity: {}", seats(20, 12));
}

// ── main.cpp ──
#include "hall.h"

void report();

int main() {
    report();
    return seats(1, 1) - 1;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/22-cabeceras-3.json","config":{"etiqueta":"multiple definition","idea":"Each .cpp brings its own copy of the body of seats, and the linker finds two.","titulo":"One definition per program"}}
```

It doesn't save it. `#pragma once` works inside **one** `.cpp`, and here there are two: each one pastes the header once and compiles its own copy of `seats`. When they're joined, the linker finds two definitions: *multiple definition of 'seats(int, int)'*.

It's the **one definition rule** (ODR): in the whole program, each function and each global variable is defined just once. There are two fixes:

- leaving only the declaration in the header and taking the body to a `.cpp`, as in section 1;
- marking the function `inline`: `inline int seats(int rows, int per_row) { … }`. `inline` tells the linker that the copies are the same function and that it should keep one.

Functions defined **inside** a class and `constexpr` functions are `inline` without saying so, and templates have the same exception. That's why they can live in headers.

### 4 · A class in two files

The usual setup in a real program: the class is declared in the header, with its fields and the signatures of its methods, and the bodies go in the `.cpp`. Next to it, in the header, a template from chapter 17.

:::{tip} Predict
`larger` is in `hall.h`. Which file will the arrow be in when it runs?
:::

```cpp
// ── hall.h ──
#pragma once

#include <string>

class Hall {
public:
    Hall(std::string name, int rows, int per_row);
    int capacity() const;

private:
    std::string name_;
    int rows_;
    int per_row_;
};

template <typename T>
T larger(const T& a, const T& b) {
    return a < b ? b : a;
}

// ── hall.cpp ──
#include "hall.h"

#include <utility>

Hall::Hall(std::string name, int rows, int per_row)
    : name_{std::move(name)}, rows_{rows}, per_row_{per_row} {}

int Hall::capacity() const {
    return rows_ * per_row_;
}

// ── main.cpp ──
#include <print>

#include "hall.h"

int main() {
    const Hall big{"Big", 20, 12};
    const Hall cellar{"Cellar", 8, 10};
    const int most = larger(big.capacity(), cellar.capacity());
    std::println("The bigger one has {} seats", most);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/22-cabeceras-4.json","config":{"etiqueta":"class in several files","idea":"The methods run in hall.cpp; larger<int> runs in the header, because the compiler wrote it for main.cpp.","titulo":"A class in two files"}}
```

In the `.cpp`, each method has the name of its class in front: `Hall::capacity`. That way the compiler knows it's `Hall`'s `capacity` and not a separate function.

The arrow goes through all three files. The constructors and `capacity` run in `hall.cpp`. `larger<int>` runs in `hall.h`, because the whole template is there. It's the promise from chapter 17: to write `larger<int>`, the compiler needs the body of the template **in the file that uses it**, `main.cpp`. If the body were in a separate `.cpp`, when compiling `main.cpp` the compiler couldn't write the copy for `int`, and the linker would say *undefined reference to 'int larger<int>(int const&, int const&)'*. `nm -C main.o` confirms it: `larger<int>` is in `main.cpp`'s object, not in `hall.cpp`'s, marked with `W` (*weak*): a copy that the linker can throw away if it finds another one just like it.

### 5 · Modules: C++20

Headers have three underlying problems. They're copied text, so `<print>` is read again in every `.cpp`. Everything in a header is visible to any file that includes it, even what was meant only for internal use. And a macro, or an `#include` in a different order, can change what the code means.

C++20's **modules** replace copying and pasting with **importing**. A module is compiled just once into an intermediate file, and any file that imports it receives only what the module **exports**:

```cpp
// hall.cppm
export module hall;

export int seats(int rows, int per_row) {
    return rows * per_row;
}

int secret() {
    return 7;
}
```

```cpp
// main.cpp
import std;
import hall;

int main() {
    std::println("Room for {}", seats(20, 12));
}
```

With GCC 15, you ask for modules with `-fmodules`. First the standard library is compiled as a module (once), then `hall` and finally `main`:

```text
$ g++ -std=c++23 -fmodules -fsearch-include-path -c bits/std.cc
$ g++ -std=c++23 -fmodules -x c++ -c hall.cppm -o hall.o
$ g++ -std=c++23 -fmodules -c main.cpp -o main.o
$ g++ main.o hall.o -o program
$ ./program
Room for 240
```

The compiled modules are left in `gcm.cache/` (`std.gcm`, `hall.gcm`). From `main`, `secret()` doesn't exist: *'secret' was not declared in this scope*. There's no way to see it unless `hall` exports it.

Modules work, but the **order** matters: `hall` has to be compiled before any file that imports it. With two files you do it by hand; with two hundred you need a tool that reads the `import` lines and decides the order. That's why, in 2026, a good deal of code still uses headers, and the two systems live side by side.

### 6 · CMake: who compiles what

Compiling three files by hand is easy. With three hundred you have to know which ones have changed, in what order they go and with what options. That is the job of a **build system**. In C++, the most widespread one is **CMake**: you describe the project to it in a `CMakeLists.txt` and it generates the commands for another tool, such as Ninja or Make, which is the one that compiles.

```cmake
cmake_minimum_required(VERSION 3.28)
project(theater LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

add_library(hall hall.cpp)
add_executable(theater main.cpp)
target_link_libraries(theater PRIVATE hall)
```

You read it from top to bottom: the project is called `theater` and uses C++23. `hall.cpp` forms a **library**, `libhall.a`, a package of objects ready to be linked. `main.cpp` is the executable, and the executable uses the library. To build it:

```text
$ cmake -S . -B build -G Ninja
$ cmake --build build
[6/8] Linking CXX static library libhall.a
[7/8] Building CXX object CMakeFiles/theater.dir/main.cpp.o
[8/8] Linking CXX executable theater
$ ./build/theater
Room for 240
```

The valuable part comes afterward. If only `main.cpp` is touched, the next build doesn't compile `hall.cpp` again: it just compiles `main.cpp` and links. With thousands of files, that's the difference between waiting seconds and waiting half an hour.

::::{div}
:class: afondo

### 7 · Mangled names

If in C++ there can be two `seats` with different parameters, how does the linker, which sees only names, tell them apart? Because the compiler doesn't use `seats` as the name: it **mangles** it (*name mangling*), adding the types of the parameters. `nm` without `-C` shows it:

| Function | Name in the object |
|---|---|
| `seats(int, int)` | `_Z5seatsii` |
| `seats(int, long)` | `_Z5seatsil` |

`_Z` marks a C++ name, `5` is the length of `seats`, and `ii` or `il` are the parameters (`i` for `int`, `l` for `long`). `c++filt` undoes the mangling. That's why the linker detects the error in section 2: it looks for `_Z5seatsii` and finds only `_Z5seatsil`. In an ordinary function, the return type is **not** part of the name, and that's why two functions that differ only in what they return can't live together.

C doesn't mangle names: its function is called `seats` in the object. For a C program to be able to call a C++ function, the function is declared `extern "C"`, and `nm` shows it as `seats`, unmangled (and it can't be overloaded).

### 8 · What doesn't leave the file

Sometimes a function or a global variable is useful only inside its `.cpp`. If two files each have a global variable `counter`, the linker complains: *multiple definition of 'counter'*. With `static` in front, each one is **internal** to its file and doesn't clash with the other:

```cpp
static int counter = 0;   // exists only inside this .cpp
```

In modern C++ people prefer an **unnamed namespace**, which does the same thing with anything at all, classes included:

```cpp
namespace {
int counter = 0;
}
```

It's the `.cpp` version of what modules do with whatever isn't exported: what is for internal use doesn't leave the hall.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Splitting the program | `.h` and `.c`, with `#include` | `.h` and `.cpp`, or modules with `export` and `import` | `mod hall;` and a file `hall.rs`, with no headers |
| What can be seen from outside | Everything that isn't `static` | Whatever isn't internal; in a module, only what is exported | Only what is marked `pub` |
| Using something that isn't visible | Linker error | *'secret' was not declared in this scope* | *error[E0603]: function `secret` is private* |
| Who builds | `make` and the like | CMake (and Ninja or Make underneath) | Cargo, included with the language |

Checked with GCC 15.2, CMake 3.28 and Rust 1.97.
:::

## Connections

- **Engineering.** A header is an **interface**, like the standard for a screw thread or for an outlet: as long as the two pieces meet the standard, they can be made separately, in different factories, and they'll fit. Interchangeable parts changed manufacturing in the 19th century: a rifle could be repaired with parts from another without adjusting anything by hand. The linker is the assembly bench. If a piece doesn't meet the interface, you don't find out in the factory, but when you assemble it.
- **History.** The preprocessor came to C around 1973, at the urging of Alan Snyder, and because of how useful including files had turned out to be in BCPL and PL/I. At first it did only two things: include files with `#include` and replace text with `#define`. C++ inherited the whole system, and for decades headers were the main reason why compiling C++ was slow. Modules took years to arrive. Gabriel Dos Reis (Microsoft) and Richard Smith (Google) championed different designs and ended up merging them into a single proposal, which the committee approved for C++20 at the Kona meeting in February 2019.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/chapters/executable","texto":"In C, the same stages: preprocess, compile each file and link, with the objects and their symbol tables."},
{"libro":"rust","ruta":"/capitulos/modulos","texto":"In Rust there are no headers: `mod` and `pub` say what is divided among files and what can be seen from outside."},
{"libro":"haskell","ruta":"/capitulos/modulos","texto":"In Haskell, each module says at the top what it exports, and whoever uses it imports it by name."}
]}
```

## What is still missing

The program can now be divided among many files and many people. But when it runs it still does **only one thing at a time**: one line after another, like a single actor playing every role. The computer it runs on has several cores, able to work at the same time. How do you divide the work among them? And what happens when two parts of the program touch the same piece of data at the same time?

## Exercises

1. **Declaration or definition?** Classify each line:

   ```cpp
   int seats(int rows, int per_row);
   int seats(int rows, int per_row) { return rows * per_row; }
   class Hall;
   class Hall { int rows_; };
   ```

2. **Who complains?** `main.cpp` calls `report()`, which isn't declared anywhere. Does the compiler complain, or the linker? And if it's declared but nobody defines it?

3. **The fix.** Fix the program from section 3 in both ways: with `inline` and by moving the body to a `.cpp`.

4. **`nm`.** In section 1, what letter does `nm` give `seats` in `hall.o`? And in `main.o`? What would happen when linking if `hall.o` were missing from the command?

5. **The template.** Why can `larger` be in `hall.h`, included from two `.cpp` files, without the linker complaining as in section 3?

6. **A `CMakeLists.txt`.** Write the one for a project with `hall.cpp`, `box_office.cpp` and `main.cpp`, in which `hall` and `box_office` form a library called `theater`.

::::{div}
:class: afondo
7. **Deciphering.** Which function is `_Z5seatsid`? And `_Z8capacityi`?

8. **Two counters.** Two `.cpp` files have `static int counter = 0;` and `static int counter = 10;`, and each one has a function that returns `++counter`. What does a `main` that calls each function once print?
::::

## Answers

1. Declaration, definition, declaration (a class that is announced, with no body), definition.
2. If it isn't declared, the **compiler** complains: *'report' was not declared in this scope*. If it's declared but nobody defines it, the compiler accepts the call and the **linker** complains: *undefined reference to 'report()'*.
3. With `inline int seats(…) { … }` in `hall.h`. Or with `int seats(int rows, int per_row);` in `hall.h` and the body in a `hall.cpp`, which is compiled along with the others.
4. `T` in `hall.o` (it defines it) and `U` in `main.o` (it needs it). Without `hall.o`, the `U` would be left without a partner: *undefined reference to 'seats(int, int)'*.
5. Because templates have the same exception as `inline`. Each `.cpp` that uses `larger<int>` writes its own copy (`nm` marks it with `W`), and the linker keeps one.
6. `add_library(theater hall.cpp box_office.cpp)`, `add_executable(program main.cpp)` and `target_link_libraries(program PRIVATE theater)`, after `cmake_minimum_required`, `project` and `set(CMAKE_CXX_STANDARD 23)`.

::::{div}
:class: afondo
7. `seats(int, double)` (`d` for `double`) and `capacity(int)`. `c++filt` confirms it.
8. `1 11`: each `counter` belongs to its own file, and they don't clash.
::::
