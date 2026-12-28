---
title: "Project: counting words, from C to C++"
subtitle: Master Pedro's puppet show
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

In chapters XXV and XXVI of the second part of *Don Quixote*, Master Pedro arrives at the inn with his puppet theater. He gets inside it and moves the figures. Outside stands a boy, the **trujamán**, the interpreter, “to act as showman and explain the mysteries of the exhibition”. He has a wand in his hand, and he uses it to point to the figures as they come out and to say what they do.

The boy gets carried away and starts to embellish the story. Don Quixote cuts him short: “go straight on with your story, and don't run into curves and slants”. Master Pedro, from inside, tells him the same thing in his own way: “keep to your plain song, and don't attempt harmonies, for they are apt to break down from being over fine”. And a little later, when the boy shows off again: “Simplicity, boy! None of your high flights; all affectation is bad.”

(The translation is John Ormsby's, from 1885. *Trujamán* comes from the Arabic word for an interpreter, the same one that gave English *dragoman*.)

This book has had its trujamán since the first chapter: the viewer, which points to each line with its arrow and tells you what is happening on stage. And in this project, Master Pedro's advice is for whoever is writing the program.

## The question

Near the end of the C book in this collection there is a project: a program that reads the whole of *Don Quixote*, in the original Spanish, and says which words Cervantes uses most. It has 173 lines, with its hash table made by hand, its `malloc` calls and its `free` calls.

What does that program look like in C++? After twenty-five chapters there are many pieces at hand: classes, templates, concepts, ranges, threads… Which ones are really needed, and which would be affectation? Does the C++ program ask for more memory or for less? Is it faster?

## The idea

The C program does five things, one after another. C++ has a piece for each one:

| What it does | In C | In C++ |
|---|---|---|
| **Read** the book | `fread` and `realloc` in a loop | `std::ifstream` and a `std::string` of just the right size |
| **Split** it into words | Copying each word into an array | A `std::string_view` that points to the word inside the text |
| **Count** | A hash table made by hand | `std::unordered_map` |
| **Sort** | `qsort` with its function `compare` | `std::ranges::sort` with a lambda |
| **Free** | A function `clear` and several `free` calls | Nothing: each object cleans up after itself when it dies |

The translation has to be **faithful**: with the same book and the same rules, it has to print exactly the same thing. The rules are the ones for the whole collection:

- A **word** is a run of letters. Anything else ends it: a space, a comma, a dash or a number.
- Everything is turned into **lowercase**, but the accents stay: `á` is not `a`.
- They are **sorted** from most to least frequent and, if two are tied, by their bytes, like `strcmp`.
- The program prints the total, how many are different, and the first ten.

And simplicity: this program doesn't need classes with inheritance, or templates of its own, or concepts. It uses `string`, `string_view`, `vector`, `unordered_map`, a lambda and an exception. The rest, if it's needed, will come when a measurement asks for it.

You don't have to know Spanish to follow the chapter: whenever a word matters, its meaning is next to it.

## Building it

### 1 · Reading the whole book

:::{tip} Predict
What has to happen if the file isn't there?
:::

```cpp
std::string read_all(const std::string& name) {
    std::ifstream f{name, std::ios::binary};
    if (!f) {
        throw std::runtime_error{"Can't read " + name};
    }
    std::string text(std::filesystem::file_size(name), '\0');
    f.read(text.data(), text.size());
    return text;
}
```

The C program didn't know beforehand how much space the file took up. It asked for 4096 bytes, read, and doubled the block with `realloc` each time it filled up. Here `std::filesystem::file_size` tells you before you start: 2,168,288 bytes. The `std::string` is created with that size, with a single request to the heap, and `read` fills it in one go.

`std::ios::binary` asks for the bytes just as they are. There is no need to close the file: `f` is an object, and its destructor closes it when the function ends, whatever happens (chapter 7).

If the file isn't there, `f` is left in a failed state, `!f` is true, and the function **throws** an exception (chapter 15). There is no special value to return and no `NULL` to check at each call: the error goes up to `main`, which catches it.

### 2 · What a letter is

*Don Quixote* is in UTF-8. The letters from `a` to `z` take up one byte, but `ñ`, `á` or `Ñ` take up two: always `0xC3` followed by another byte between `0x80` and `0xBF`. `Ñ` is `0xC3 0x91`, and `ñ` is `0xC3 0xB1`. Among those characters there are two that aren't letters, `×` (`0xC3 0x97`) and `÷` (`0xC3 0xB7`).

`letter` says how many bytes are taken up by the letter that starts at position `i`: 1, 2, or 0 if none starts there:

:::{tip} Predict
In `"SEÑOR"` (“SIR”), the `Ñ` takes up positions 2 and 3. What will `letter(s, 2)` return? And `letter(s, 3)`?
:::

```cpp
#include <print>
#include <string>
#include <string_view>

int letter(std::string_view t, std::size_t i) {
    const unsigned char c = t[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        return 1;
    }
    if (c == 0xC3 && i + 1 < t.size()) {
        const unsigned char d = t[i + 1];
        if (d >= 0x80 && d <= 0xBF && d != 0x97 && d != 0xB7) {
            return 2;
        }
    }
    return 0;
}

int main() {
    const std::string s = "SEÑOR";
    const int k = letter(s, 2);
    const int m = letter(s, 3);
    std::println("{} {}", k, m);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/26-palabras-1.json","config":{"etiqueta":"letter","idea":"At position 2 the Ñ starts, and it takes up two bytes. At position 3 is its second byte, which is nothing on its own.","titulo":"A letter, one or two bytes"}}
```

It's the same function as the one in C, almost character by character: UTF-8's bytes are the same in both languages. What changes is the type. In C it received a pointer and a size separately. Here it receives a `std::string_view`, which is the two together. It accepts a `std::string`, like `s`, and also a piece of another text, as you'll see in section 3.

`c` is stored as an `unsigned char` because, on this kind of processor (x86-64), a `char` in GCC is signed, and `0xC3` would be a negative number.

To turn letters into lowercase, the one-byte ones go up by 32 (from `0x41`, `A`, to `0x61`, `a`). Among the two-byte ones, the capitals go from `0x80` to `0x9E`, and their lowercase letter is `0x20` further up in the second byte: `Ñ`, `0xC3 0x91`, becomes `ñ`, `0xC3 0xB1`. Since no letter changes size, the text can be changed in place, without copying it:

:::{tip} Predict
How many passes will the `for` make with `"SEÑOR"`, which has six bytes?
:::

```cpp
#include <print>
#include <string>
#include <string_view>

int letter(std::string_view t, std::size_t i) {
    const unsigned char c = t[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        return 1;
    }
    if (c == 0xC3 && i + 1 < t.size()) {
        const unsigned char d = t[i + 1];
        if (d >= 0x80 && d <= 0xBF && d != 0x97 && d != 0xB7) {
            return 2;
        }
    }
    return 0;
}

void lowercase(std::string& t) {
    for (std::size_t i = 0; i < t.size(); i++) {
        const int k = letter(t, i);
        if (k == 1 && t[i] <= 'Z') {
            t[i] += 'a' - 'A';
        }
        if (k == 2) {
            i++;
            if (static_cast<unsigned char>(t[i]) <= 0x9E) {
                t[i] += 0x20;
            }
        }
    }
}

int main() {
    std::string s = "SEÑOR";
    lowercase(s);
    std::println("{}", s);
}
```

In this viewer, the arrow doesn't go into `letter`, which you've already seen: each call is a single step.

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/26-palabras-2.json","sin_entrar":["letter"],"config":{"etiqueta":"lowercase","idea":"Five passes for six bytes: at the Ñ, the inner i++ skips to its second byte, which goes from 0x91 to 0xB1.","titulo":"Lowercase in place"}}
```

Five passes. When `letter` says 2, the inner `i++` moves on to the second byte and changes it; the `i++` in the `for` moves on to the next character. `lowercase` receives `t` by reference (chapter 4): it changes the caller's own text.

### 3 · Splitting without copying

In C, each word was copied into an array, `word`, and then into the table with `strdup`. But the words are already written in the text. It's enough to write down where each one starts and how many bytes it takes up, and that is exactly a `std::string_view` (chapter 11): an address and a size, 16 bytes, with no copy of the text.

:::{tip} Predict
How many blocks will `words` ask the heap for, to store the two words in `"Niño, niño"`? Will any letter be copied?
:::

```cpp
#include <print>
#include <string>
#include <string_view>
#include <vector>

int letter(std::string_view t, std::size_t i) {
    const unsigned char c = t[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        return 1;
    }
    if (c == 0xC3 && i + 1 < t.size()) {
        const unsigned char d = t[i + 1];
        if (d >= 0x80 && d <= 0xBF && d != 0x97 && d != 0xB7) {
            return 2;
        }
    }
    return 0;
}

std::vector<std::string_view> words(std::string_view t) {
    std::vector<std::string_view> all;
    std::size_t i = 0;
    while (i < t.size()) {
        if (letter(t, i) == 0) {
            i++;
        } else {
            const std::size_t start = i;
            while (i < t.size() && letter(t, i) > 0) {
                i += letter(t, i);
            }
            all.push_back(t.substr(start, i - start));
        }
    }
    return all;
}

int main() {
    const std::string phrase = "Niño, niño";
    const std::vector<std::string_view> all = words(phrase);
    for (const std::string_view p : all) {
        std::println("{}", p);
    }
}
```

The phrase is from the puppet show: “Child, child” is what Don Quixote calls the trujamán when he wanders off the point. The arrow doesn't go into `letter` here either.

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/26-palabras-3.json","sin_entrar":["letter"],"config":{"etiqueta":"words","idea":"Each word is a view: where it starts inside phrase and how many bytes it takes up. The vector asks for memory for the views, but no letter is copied.","titulo":"Splitting without copying"}}
```

The outer `while` skips whatever isn't a letter. When it finds one, it stores in `start` where it begins, and the inner `while` moves forward letter by letter: one or two bytes each time, so it never stops in the middle of an `ñ`. `t.substr(start, i - start)` doesn't copy anything: it gives another view, a shorter one, of the same text.

`all` does ask for memory, to store the views, of 16 bytes each. The letters aren't copied: they are still in `phrase`, which owns the text.

That has a price, the one every reference has: the views are good as long as the text they point to is alive. If `phrase` died before `all`, each view would point to memory that no longer belongs to anyone (chapter 11). In this program the text lives in `main` until the end, so the deal holds.

### 4 · Counting and sorting

With the words in a list, counting is an `unordered_map` (chapter 19) that goes from each word to the number of times it appears. And sorting is `std::ranges::sort` (chapter 20) with a lambda (chapter 16) that says who goes first. To return the result, there is a small `struct` with the word and its number of times. The words are the three most frequent ones in *Don Quixote*: `que` (“that”), `de` (“of”) and `y` (“and”):

:::{tip} Predict
`de` and `y` appear twice each. Which one will come first?
:::

```cpp
#include <algorithm>
#include <print>
#include <string_view>
#include <unordered_map>
#include <vector>

struct Count {
    std::string_view word;
    long times;
};

std::vector<Count> count(const std::vector<std::string_view>& all) {
    std::unordered_map<std::string_view, long> times;
    for (const std::string_view p : all) {
        times[p]++;
    }
    std::vector<Count> list;
    list.reserve(times.size());
    for (const auto& [word, n] : times) {
        list.push_back({word, n});
    }
    std::ranges::sort(list, [](const Count& a, const Count& b) {
        if (a.times != b.times) {
            return a.times > b.times;
        }
        return a.word < b.word;
    });
    return list;
}

int main() {
    const std::vector<std::string_view> all = {"y", "de", "que", "de", "y", "que", "que"};
    const std::vector<Count> list = count(all);
    for (const Count& c : list) {
        std::println("{:7} {}", c.times, c.word);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/26-palabras-4.json","config":{"etiqueta":"count","idea":"times[p]++ creates the word with 0 the first time and adds 1 every time: three nodes for seven words. Then the lambda decides the order.","notas":{"48":"GCC arranges the end of count its own way: it destroys times, at the brace on line 29, before going through the return. list isn't copied: main receives it in the same block 6."},"titulo":"Counting and sorting"}}
```

`times[p]++` is the line that took twenty in C. If `p` isn't there yet, `[]` puts it in with 0, and the `++` leaves it at 1 (in chapter 19, having `[]` create the key was a trap; here it's just what you want). If it was already there, it adds 1. The keys are views: the table doesn't copy any word, it only stores where each one is.

The lambda is C's function `compare`, in three lines and with no `void*` to convert. First, more times; if they are tied, `a.word < b.word`. Comparing two `string_view`s compares their bytes, like `strcmp`. That's why `de` goes before `y`, and that's why the order doesn't depend on how the table is organized internally.

`list.reserve(times.size())` asks just once for the exact room for all the counts (chapter 25). And when `count` returns, `times` dies with all its nodes, but the counts are still good: their views don't point to the table, but to the words.

### 5 · The whole book

With the five functions above in front of it, `main` just puts the pieces together:

:::{tip} Predict
Which do you think is the most frequent word in *Don Quixote*? How many times will the program ask for memory?
:::

```cpp
int main() {
    try {
        std::string text = read_all("quijote.txt");
        lowercase(text);
        const std::vector<std::string_view> all = words(text);
        const std::vector<Count> list = count(all);
        std::println("{} words, {} different", all.size(), list.size());
        for (std::size_t j = 0; j < 10 && j < list.size(); j++) {
            std::println("{:7} {}", list[j].times, list[j].word);
        }
    } catch (const std::exception& e) {
        std::println("{}", e.what());
        return 1;
    }
}
```

```text
383633 words, 22943 different
  20769 que
  18410 de
  18272 y
  10492 la
   9876 a
   8285 en
   8265 el
   6346 no
   4769 los
   4752 se
```

Exactly the same as the C program, line by line. They are the words that join the others: “that”, “of”, “and”, “the”, “to”, “in”, “the”, “not”, “the”, “himself”. With the `#include` lines, the whole program has 106 lines, compared with the 173 in C. Without the file, it prints `Can't read quijote.txt` and ends with exit code 1.

Valgrind lets you see how much memory the two ask for:

| | Allocations | Memory asked for, in total |
|---|---|---|
| C | 45,918 | 10.0 MB |
| C++ | 22,982 | 21.2 MB |

C++ asks for memory half as many times, because it doesn't copy any word. C asked for two blocks for each different word: the entry in the table and the copy made with `strdup`. Here, 22,943 of the 22,982 allocations are the table's nodes, one for each different word. The others: 12 for the buckets, one each time the table grows, 20 for the list of views, one each time it grows, one for the list of counts, two for reading the file and a few from the library.

But it asks for twice as many bytes: the list of 383,633 views takes up 6 MB, and as it grows it relocates 19 times (chapter 25). Valgrind counts 22,982 frees, as many as allocations, and AddressSanitizer finds nothing. Nobody has written a single `free`.

### 6 · Copying or pointing?

A more literal translation of C would copy each word into a `std::string`. All you have to do is change the types:

```cpp
std::vector<std::string> words(std::string_view t);          // before, string_view
all.push_back(std::string{t.substr(start, i - start)});      // a copy of each word
std::unordered_map<std::string, long> times;                 // keys that are copies
```

:::{tip} Predict
There are 383,633 words. How many more allocations do you think this version will make?
:::

Just 169 more: 23,151. A `std::string` in GCC stores texts of up to 15 bytes inside itself, without asking for memory (it's the short `string` from chapter 5). In *Don Quixote*, a longer word appears only 73 times, and 48 of those are different. They are the only ones that ask for a block: 73 in the list, 48 in the table's keys and 48 in the counts.

But each word now takes up 32 bytes, instead of 16, and it has to be copied: 38.7 MB in total, and the program takes almost 40% longer (section 8).

And there is a trap here. If `Count` still stores a `string_view`, its views now point to the table's keys, which are copies. On returning from `count`, the table dies and frees its nodes: all the views in `list` dangle (chapter 11).

GCC compiles it without a single warning. And on this computer the program prints the right output, because the freed memory hasn't been reused yet. Only AddressSanitizer sees it:

```text
ERROR: AddressSanitizer: heap-use-after-free
```

There are two ways to fix it: having `Count` store a `std::string`, or going back to the views of the text, which lives in `main` until the end. The version in sections 3 and 4 doesn't have this problem because all its views point to the same place, to `text`.

### 7 · Testing the pieces

Don Quixote, at the puppet show, warns that “to establish a fact clearly there is need of a great deal of proof and confirmation”. Having the whole program print the same as the one in C is a good test, but a coarse one. To test each piece on its own, you have to move it out of the file that has `main`, as in chapter 22:

```text
projects/words/
    words.h          the declarations and Count
    words.cpp        read_all, letter, lowercase, words and count
    main.cpp         the main from section 5
    tests.cpp        the tests, with Catch2
    CMakeLists.txt
```

The whole project is in the [book's repository](https://github.com/achanesespigares/cpp-acinstitut/tree/main/en/projects/words), and the text, in [`textos/quijote.txt`](https://github.com/achanesespigares/cpp-acinstitut/blob/main/textos/quijote.txt). The header says which pieces there are:

```cpp
#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

struct Count {
    std::string_view word;
    long times;
};

std::string read_all(const std::string& name);
int letter(std::string_view t, std::size_t i);
void lowercase(std::string& t);
std::vector<std::string_view> words(std::string_view t);
std::vector<Count> count(const std::vector<std::string_view>& all);
```

And `CMakeLists.txt` makes a library with the pieces, and two executables that use it: the program and the tests, with Catch2 (chapter 24):

```cmake
cmake_minimum_required(VERSION 3.28)
project(words LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

include(FetchContent)
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1)
FetchContent_MakeAvailable(Catch2)

add_library(pieces words.cpp)

add_executable(words main.cpp)
target_link_libraries(words PRIVATE pieces)

add_executable(tests tests.cpp)
target_link_libraries(tests PRIVATE pieces Catch2::Catch2WithMain)

enable_testing()
add_test(NAME tests COMMAND tests)
```

The tests look for the difficult cases: the `Ñ` and its second byte, the `¿` (the mark that opens a question in Spanish), which takes up two bytes and isn't a letter, the `×`, the long dash of the dialogues, the numbers and a tie:

```cpp
#include <catch2/catch_test_macros.hpp>

#include <string>
#include <string_view>
#include <vector>

#include "words.h"

TEST_CASE("letter looks at the bytes of UTF-8") {
    const std::string s = "SEÑOR, ¿×?";
    CHECK(letter(s, 0) == 1);   // S
    CHECK(letter(s, 2) == 2);   // Ñ, two bytes: 0xC3 0x91
    CHECK(letter(s, 3) == 0);   // the second byte of the Ñ, on its own, isn't a letter
    CHECK(letter(s, 6) == 0);   // the comma
    CHECK(letter(s, 8) == 0);   // ¿, two bytes that aren't a letter
    CHECK(letter(s, 10) == 0);  // ×, the multiplication sign
}

TEST_CASE("lowercase keeps the accents") {
    std::string s = "ÁNIMO, SEÑOR";
    lowercase(s);
    CHECK(s == "ánimo, señor");
}

TEST_CASE("words cuts at everything that isn't a letter") {
    const std::string s = "don Quijote—el de la Mancha—, 1605";
    const std::vector<std::string_view> expected = {"don", "Quijote", "el", "de", "la", "Mancha"};
    CHECK(words(s) == expected);
}

TEST_CASE("count sorts by times and, if tied, by bytes") {
    const std::vector<std::string_view> all = {"y", "de", "que", "de", "y", "que", "que"};
    const std::vector<Count> list = count(all);
    REQUIRE(list.size() == 3);
    CHECK(list[0].word == "que");
    CHECK(list[1].word == "de");
    CHECK(list[2].word == "y");
    CHECK(list[2].times == 2);
}
```

To compile with `-O2` (`Release`) and test:

```text
$ cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
$ cmake --build build
$ ./build/tests
All tests passed (13 assertions in 4 test cases)
```

:::{tip} Predict
Imagine that `letter` forgets to leave out `×` and `÷`. Will the output for the whole book change? And the tests?
:::

The output for the whole book doesn't change: *Don Quixote* doesn't have a single `×`. Only the test sees it:

```text
tests.cpp:16: FAILED:
  CHECK( letter(s, 10) == 0 )
with expansion:
  2 == 0

test cases:  4 |  3 passed | 1 failed
assertions: 13 | 12 passed | 1 failed
```

That's why you need both kinds of test. The one for each piece, with cases thought up on purpose. And the one for the whole thing: comparing the output with that of another program, written in another way. Here, the Python one that is used as a reference for the whole collection, which gives exactly the same:

```python
from collections import Counter
text = open("quijote.txt", encoding="utf-8").read()
words = "".join(c.lower() if c.isalpha() else " " for c in text).split()
count = Counter(words)
print(len(words), "words,", len(count), "different")
for p, n in count.most_common(10):
    print(f"{n:7d} {p}")
```

### 8 · Faster than C?

Before starting the show, Master Pedro says, in Latin, “operibus credite et non verbis”: believe the works, and not the words. With performance it's the same (chapter 25). On the computer the book was written on, the whole program, from beginning to end, compiled with `-O2`, median of 101 runs:

| Program | Time |
|---|---|
| C | 28.3 ms |
| C++, the one in section 5 | 38.5 ms |
| C++, copying the words (section 6) | 52.7 ms |
| Python, the reference | ~360 ms |

:::{tip} Predict
The C++ program is shorter and asks for memory half as many times. Why do you think it takes longer?
:::

C++ is about ten times faster than Python, but slower than C. Not because of the language, but because of how it's written. Measured part by part:

| Part | Time |
|---|---|
| Turning into lowercase | ~7 ms |
| Splitting into words | ~8 ms |
| Counting | ~13 ms |
| Sorting the 22,943 | ~3 ms |

The C program did everything in a single pass: as it read each word, it turned it into lowercase, copied it and counted it. The C++ one makes three passes over the text and stores a list of 383,633 views only to go through it once.

The simple fix is to count while splitting, without the list:

```cpp
std::vector<Count> count(std::string_view t, long& total) {
    std::unordered_map<std::string_view, long> times;
    times.reserve(32768);
    std::size_t i = 0;
    while (i < t.size()) {
        if (letter(t, i) == 0) {
            i++;
        } else {
            const std::size_t start = i;
            while (i < t.size() && letter(t, i) > 0) {
                i += letter(t, i);
            }
            times[t.substr(start, i - start)]++;
            total++;
        }
    }
    // and as before: move them to the list of counts and sort it
}
```

Without the list, the program asks for 4.4 MB instead of 21.2, and takes 33.4 ms. With `times.reserve(32768)`, which asks from the start for the buckets for the 22,943 words and saves the table from growing twelve times, 30.5 ms. Almost the same as C.

What's left is the lowercase pass. If you do it inside the same loop, letter by letter, the program goes down to 24.0 ms, below C. But then `count` would both change the text and count, and the code would no longer read straight through. That is Master Pedro's decision: a simple loop that almost matches C, or a more tangled one to gain 20%. In a program that takes three hundredths of a second, simplicity wins.

::::{div}
:class: afondo

### 9 · Two threads

With two cores, the text can be split into two halves, and each one counted in its own thread (chapter 23). You have to cut where nothing gets broken: neither a word nor a two-byte letter. From the middle, you move forward for as long as you are on a letter or on a continuation byte (the ones that start with `10` in binary):

```cpp
std::size_t cut_point(std::string_view t) {
    std::size_t m = t.size() / 2;
    while (m < t.size() && (letter(t, m) > 0 || (static_cast<unsigned char>(t[m]) & 0xC0) == 0x80)) {
        m++;
    }
    return m;
}
```

In *Don Quixote*, the exact middle is byte 1,084,144, which falls in the middle of “puede caber en” (“can fit in”): cutting there, `caber` would be two words, `c` and `aber`, and you'd get 383,634 words and 22,944 different ones. `cut_point` moves forward to the space, at byte 1,084,148, the same cut as in the Rust and Go books.

Each thread counts its half in its own table, so they don't share anything that gets written, and at the end the two are joined:

```cpp
long total1 = 0;
long total2 = 0;
std::unordered_map<std::string_view, long> times1;
std::unordered_map<std::string_view, long> times2;
{
    const std::string_view t = text;
    const std::size_t m = cut_point(t);
    std::jthread a{[&times1, &total1, t, m] { times1 = times_in(t.substr(0, m), total1); }};
    std::jthread b{[&times2, &total2, t, m] { times2 = times_in(t.substr(m), total2); }};
}
for (const auto& [word, n] : times2) {
    times1[word] += n;
}
```

`times_in` is the loop from section 8, without the `reserve`, and it returns the table unsorted. When the brace closes, each of the two `jthread`s waits for its thread to finish. The output is the same, and ThreadSanitizer doesn't find any race.

How much do you gain? Starting the clock once the text has been read, as in the Rust and Go books: just splitting, without counting, goes down from about 6.5 ms to about 3.3, exactly half. Counting with the table goes down from about 18 to about 10. But the whole program only goes from about 26 ms to about 22. Turning into lowercase, joining the two tables and sorting still happen in a single thread, and that's Amdahl's law from chapter 23: whatever isn't divided up sets the limit.

### 10 · Without a table

There is another way to count, without a hash table: sorting the list of words, so that the ones that are equal end up together, and counting how many there are in each stretch:

```cpp
std::vector<Count> count(std::vector<std::string_view> all) {
    std::ranges::sort(all);
    std::vector<Count> list;
    for (std::size_t i = 0; i < all.size();) {
        std::size_t j = i;
        while (j < all.size() && all[j] == all[i]) {
            j++;
        }
        list.push_back({all[i], static_cast<long>(j - i)});
        i = j;
    }
    // and sort list as before
}
```

It gives the same output and asks for memory only 43 times: not one node. But it takes 77.1 ms, twice as long. Sorting 383,633 views costs $O(n \log n)$ comparisons of texts. The table makes $O(n)$ lookups, and most of them land in a bucket with a single word. Asking for less memory doesn't always mean going faster.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Reading the book | `fread` and `realloc` in a loop | `ifstream` and `file_size`: a single allocation | `fs::read_to_string`, which also checks that it's UTF-8 |
| A word | A copy in `word`, and another with `strdup` if it's new | A `string_view` that points into the text | A `&str` borrowed from the text |
| Counting | `count(&t, word)`, the table made by hand | `times[p]++` | `*times.entry(p).or_insert(0) += 1` |
| Allocations, counting the book | 45,918 | 22,982: one node for each different word | 28: its `HashMap` stores everything in a single array |
| A view that outlives its text | A dangling pointer | It compiles without warnings; ASan sees it when it runs | It doesn't compile: `error[E0515]: cannot return value referencing local variable` |
| Freeing | `clear` and several `free` calls | Nothing: the destructors | Nothing: the owners |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** The more pages you read, the more slowly new words appear. In *Don Quixote*, by the 10,000th word 2,567 different ones have already come up; by the 100,000th, 10,597; at the end, 22,943. Ten times as much text gives about four times as much vocabulary. It's **Herdan's law**, which is usually called Heaps' law: the number of different words grows more or less like $K n^{\beta}$, with $\beta$ between 0 and 1. Gustav Herdan described it in 1960, and Harold Heaps found it again in 1978. For *Don Quixote*, $\beta \approx 0.6$. That's why the table grows much more slowly than the text: with a book four times as long, it would have only about twice as many words.
- **History.** In 1986, Jon Bentley was writing a column in *Communications of the ACM*, “Programming Pearls”. He asked Donald Knuth for a program that would show off his literate programming, and gave him the problem: given a text and a number $k$, print the $k$ most frequent words, from most to least. It's this project. Knuth wrote several pages, with a data structure made to measure. Doug McIlroy, from Bell Labs, reviewed it: he praised the program, and then solved the problem with six Unix commands chained together (here, with $k = 10$):

  ```text
  tr -cs A-Za-z '\n' | tr A-Z a-z | sort | uniq -c | sort -rn | sed 10q
  ```

  His conclusion was that Knuth had shown how to program intelligibly, but not wisely. With *Don Quixote*, the pipeline takes a tenth of a second… and gets it wrong: `tr` works with bytes, and it splits `más` (“more”) into `m` and `s`. You get 410,289 words, `a` goes up from 9,876 to 15,642 times, and `n`, `s` and `m` make it into the first twenty. Simplicity has to be faithful too.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/chapters/words","texto":"The original of this translation: reading by hand, a hash table that grows, Valgrind and Cachegrind."},
{"libro":"rust","ruta":"/capitulos/palabras","texto":"In Rust, the same project: without copies, with two threads, and with the compiler making sure that no view outlives its text."},
{"libro":"go","ruta":"/capitulos/palabras","texto":"In Go, the same book counted with goroutines, like the journeymen in the Barcelona print shop that Don Quixote visits."}
]}
```

## What is still missing

This project has been about reading and counting: bytes, letters, integers. Memory did the real work: where each word is and how many times a block is asked for.

The last project in the book is the other way around. It reads almost nothing and calculates a great deal: a drawing made ray by ray, with vectors in three dimensions that are added and multiplied, spheres and lights, and millions of real numbers. How do you organize a program like that in C++, and which pieces of the book do you need this time?

## Exercises

1. **The characters.** How many times do `quijote`, `sancho`, `dulcinea` and `rocinante` (Don Quixote's horse) appear, and where do they rank in the list?

2. **Without lowercase.** Predict: if you remove the line `lowercase(text);`, how many different words will you get, more or less? Will the order of the first ten change?

3. **The longest one.** Which is the longest word in *Don Quixote*? Write the line that looks for it in `list`.

4. **Only the first ten.** To print ten words, the program sorts all 22,943. Change `std::ranges::sort` to `std::ranges::partial_sort`. Does the output change?

5. **The ones that appear once.** How many words appear only once? Count them with an algorithm from the library.

6. **Why `string_view`?** If `letter` received a `const std::string&`, what would happen in `words`, which has a `std::string_view`?

::::{div}
:class: afondo
7. **Three threads.** Generalize `cut_point` to split the text into three pieces. Where do the cuts fall?

8. **C's hash.** Use in the table the djb2 hash from the C book, with a `struct Djb2` that has an `operator()`. Does the output change? At the end, the table has 42,043 buckets: how many are left empty with each hash?
::::

## Answers

1. `quijote` appears 2241 times and is 21st; `sancho`, 2174, 22nd; `dulcinea`, 286, 145th; and `rocinante`, 207, 196th. With `std::ranges::find(list, "sancho", &Count::word)`, the place is the distance from `list.begin()` plus one.
2. You get 24,484 different ones: `Que` and `que` count separately, just like `Sancho` and `sancho`. The first ten are the same words, with fewer times (`que`, 20,668), but `el` (8014) overtakes `en` (7951), and `se` (4752) overtakes `los` (4702).
3. `bienintencionadamente` (“with good intentions”), with 21 letters and 21 bytes. `std::ranges::max(list, {}, [](const Count& c) { return c.word.size(); })` finds it.
4. No. `std::ranges::partial_sort(list, list.begin() + 10, …)` leaves the first ten sorted and the rest unsorted, and the rest isn't printed.
5. 11,151, almost half of the different ones: `std::ranges::count_if(list, [](const Count& c) { return c.times == 1; })`. One of them is `trujamán`.
6. It doesn't compile: *invalid initialization of reference of type 'const std::string&' … from expression of type 'std::string_view'*. A `string_view` doesn't turn into a `string` on its own, because that would be copying the text. With a `std::string_view` as the parameter, `letter` is good for both without copying anything.

::::{div}
:class: afondo
7. From one third and from two thirds of the text, moving forward just like `cut_point`: the cuts fall at bytes 722,766 and 1,445,530, and the output is the same.
8. The output doesn't change: the order is decided by the lambda, not by the hash. With `std::hash`, 24,376 buckets are left empty, and with djb2, 24,325. If the words landed in buckets at random, with 0.546 words per bucket, about $42\,043 \cdot e^{-0.546} \approx 24\,360$ would be left empty: both hashes spread the words out as chance would.
::::
