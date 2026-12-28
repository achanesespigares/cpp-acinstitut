---
title: Compiling and running
subtitle: What gets settled before the curtain goes up
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

A theater company rehearses a play for weeks. In rehearsal they find out that a chair is missing, that two actors come in through the same door at once, that someone doesn't know their lines. They stop, fix it and go on.

On opening night there is no stopping. The curtain goes up and the play runs from beginning to end, fast and without thinking, because **everything that could be decided beforehand has already been decided**. Whatever goes wrong now, the audience will see it.

## The question

Which parts of a program can be settled before it starts? And which ones can't be known until it is running?

## The idea

A computer's processor doesn't understand C++. It understands **machine code**: very simple instructions, written as numbers. Someone has to translate the whole program, and that someone is the **compiler**. In this book, GCC; its command for C++ is called `g++`.

That is why there are two moments, and it pays not to mix them up.

1. **Compiling**: the rehearsal. GCC reads all of `program.cpp`, checks that everything fits together and, if it does, creates a new file, `program`, with the machine code.
2. **Running**: the performance. You start `program`. The compiler is gone.

In a terminal, the two moments are two commands:

```text
g++ -std=c++23 -Wall -Wextra program.cpp -o program
./program
```

The first one compiles. `-std=c++23` chooses the version of the language: a new version of C++ comes out every three years, and this book uses the one from 2023. `-Wall -Wextra` ask the compiler to warn you about anything suspicious, and `-o program` is the name of the file it creates. The second one runs it: `./` means “the one in this folder”.

:::{important} A compile error is not a runtime error
If GCC finds an error, there is no program: not a single line has run, and the audience never knew. A runtime error happens with the curtain up.
:::

C++ takes this idea further than almost any other language: it tries to do **as much as possible** in rehearsal, so that there is almost nothing left to do during the performance. That's why its programs take a while to compile and fly when they run.

## Building it

### 1 · Hello, world

The smallest program that does something you can see. It has three parts.

- `#include <print>` brings in the part of the library that knows how to print to the terminal.
- `int main()` is the **main function**. Every C++ program starts at `main`, wherever it is in the file. What it does goes between braces.
- `std::println` prints a line. `std` is the name of the **standard library**, the toolbox that comes with the language, and `::` means “from”: the `println` from `std`.

Each statement ends with a semicolon.

:::{tip} Predict
How many lines are going to run? What is in memory in the meantime?
:::

```cpp
#include <print>

int main() {
    std::println("Hello, world");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/01-compilar-1.json","config":{"etiqueta":"std::println","idea":"The compiler translates the whole file before running anything. After that, the program starts at main.","titulo":"Hello, world"}}
```

Only one line does anything, the `println` one. There is a single frame on the stack, the one for `main`, and it is empty: this program has no variables. It will have some in chapter 2.

Look at the terminal. Before `./program` comes the command that compiles, and the compiler says nothing. Saying nothing is a good sign: the rehearsal went well.

### 2 · Printing numbers

`println` also prints numbers. You put `{}` in the text wherever a value goes, and the values come after it, separated by commas, in the same order.

:::{tip} Predict
What is the value of `7 / 2` in C++? And of `7 / 2.0`?
:::

```cpp
#include <print>

int main() {
    std::println("{} + {} = {}", 2, 3, 2 + 3);
    std::println("7 / 2 = {}", 7 / 2);
    std::println("7 / 2.0 = {}", 7 / 2.0);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/01-compilar-2.json","config":{"etiqueta":"{}","idea":"Each {} in the text is replaced by the next value. The calculation is done before printing.","titulo":"Numbers in println"}}
```

`7 / 2` gives **3**. `7` and `2` are integers, and a division with two integers gives an integer: the decimals are dropped, without rounding. In `7 / 2.0`, the 2.0 has decimals; C++ converts the 7 too, without a word, and the result is 3.5.

### 3 · One semicolon short

Now an error. The first `println` is missing its semicolon.

:::{tip} Predict
On which line will the compiler say the error is?
:::

```cpp
#include <print>

int main() {
    std::println("Hello, world")
    std::println("Goodbye, world");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/01-compilar-3.json","config":{"etiqueta":"does not compile","idea":"If something isn't written correctly, there is no program to run. Move forward to see what the compiler has seen.","titulo":"A compile error"}}
```

This is how you read the message:

- `program.cpp:4:33` is the place: the file, the line and the column.
- `error:` and what is wrong: `expected ';' before 'std'`. It was expecting a `;` before `std`.
- Below that it copies the lines, marks the spot with `^` and even writes in the missing `;`.

In this book you'll see the messages exactly as they appear on your computer. One piece of advice that will always be useful: when there are many, **read only the first one**. The others are usually a consequence of it.

### 4 · The last name

Another very common error: writing plain `println`.

```cpp
#include <print>

int main() {
    println("Hello, world");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/01-compilar-4.json","config":{"etiqueta":"does not compile","idea":"println exists, but its full name is std::println.","titulo":"Plain println"}}
```

The compiler doesn't know anyone called `println`, but it does know someone whose last name is `std`, and suggests that name: *did you mean 'std::println'?*

:::{important} What the last name is for
There can be two Anas in a company, and that's why the poster gives the last name. In a large program, you may write a function with the same name as one in the library. `std::` makes it clear which one you mean. You'll see programs that start with `using namespace std;`, which takes the last name off everything. It's convenient until the day two Anas turn up; this book doesn't use it.
:::

### 5 · A failure with the curtain up

And what if the mistake isn't in how it's written? This line is perfectly written. The problem is what it asks for.

:::{tip} Predict
Will the program be created? What will it print?
:::

```cpp
#include <print>

int main() {
    std::println("The curtain goes up");
    std::println("{}", 7 / 0);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/01-compilar-5.json","config":{"etiqueta":"warning","idea":"The compiler sees the problem coming and warns you. But it creates the program.","titulo":"Dividing by zero"}}
```

GCC saw it coming: `warning: division by zero`. But a **warning** is not an **error**. An error prevents the program from being created; a warning points out something suspicious and lets you go on. When you run it, line 4 prints, and at line 5 the system stops the program dead with the signal `SIGFPE`, the one for arithmetic errors.

:::{important} The compiler trusts you
That is the character of C++, and it gets it from C. It warns you, but it doesn't stand in your way: if you insist, it lets you. That's why you never ignore a warning: each one is a failure the audience hasn't seen yet.
:::

### 6 · The other way to print

`println` came to the language in 2023. For almost forty years before that, people printed another way, and you'll see it in almost every book and on half the internet:

```text
#include <iostream>

int main() {
    std::cout << "Hello, world" << '\n';
    std::cout << 7 / 2 << ' ' << 7 / 2.0 << '\n';
}
```

`std::cout` is the terminal, and `<<` is an arrow: “put this in there”. Each thing goes in separately, including the line break, `'\n'`. The program prints `Hello, world` and, below it, `3 3.5`.

Both ways are correct. This book uses `println`, which is easier to read.

::::{div}
:class: afondo
### 7 · What happens in rehearsal

Behind `g++` there are four stages, one after another.

1. **Preprocess.** Each `#include` is replaced by the entire text of the file it names. Hello, world has 5 lines; after this stage it has more than 65,000. You can see it with `g++ -std=c++23 -E program.cpp`.
2. **Compile.** All that text is translated into **assembly**, which is machine code written with letters.
3. **Assemble.** The assembly is turned into numbers.
4. **Link.** It is joined with the library, and you get the executable.

That's why a five-line greeting takes about a second to compile: GCC reads 65,000. During the performance, however, none of that counts.

And rehearsal goes further than it seems. Here there is one placeholder too many:

```cpp
#include <print>

int main() {
    std::println("{} and {}", 7);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/01-compilar-6.json","config":{"etiqueta":"does not compile","idea":"Two placeholders and only one value. The text itself is checked at compile time.","titulo":"One placeholder too many","traduce":{"call to consteval function 'std::basic_format_string<char, int>(\"{} and {}\")' is not a constant expression":"when this text was checked in rehearsal, the check failed"}}}
```

The message is ugly: in the terminal you can see the library's insides. But look at what has happened. The library contains a function that **runs during compilation**, the one that counts the placeholders and the values. In C, a `printf` with one placeholder too many compiles with a warning, and when you run it, it prints whatever it finds lying around. Here the mistake never makes it to opening night. Chapter 21 shows how to write functions like that.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Compile | `gcc program.c -o program` | `g++ program.cpp -o program` | `rustc program.rs` |
| Print a line | `printf("Hello, world\n");` | `std::println("Hello, world");` | `println!("Hello, world");` |
| `7 / 2.0` | 3.5 | 3.5 | Doesn't compile |
| One placeholder too many in the text | Warns | Doesn't compile | Doesn't compile |
| `7 / 0` | Warns | Warns | Doesn't compile |

Checked with GCC 15.2 and Rust 1.97. From left to right, more and more things are found in rehearsal.
:::

## Connections

- Translating beforehand or translating on the fly is the difference between a compiler and an **interpreter**, like the one in [Python](https://python.antonychanes.com/en/).
- [Compiler Explorer](https://godbolt.org) shows the machine code that each line of your program turns into. Matt Godbolt started it in 2012, to see what the different ways of writing the same thing in C++ became. It's the best way to check how much was already taken care of in rehearsal.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/chapters/compiling","texto":"Where C++ comes from. The same path, with the recipe translated into Japanese."},
{"libro":"rust","ruta":"/capitulos/compilar","texto":"A compiler that trusts you less: what is a warning here is an error there."},
{"libro":"haskell","ruta":"/capitulos/ghci","texto":"Another compiler, and a program that doesn't say what to do, but what each thing is."},
{"libro":"go","ruta":"/capitulos/compilar","texto":"The opposite bet: a small language that compiles in a flash."}
]}
```

## What is still missing

The programs in this chapter don't store anything: there is nobody on stage. To store a number you need a **variable**, and C++ wants to know, as early as rehearsal, what **type** it is: an integer, a number with decimals, some text. But if you write `7`, it's plain to see that it's an integer. Why do you have to tell the compiler something it can already see?

## Exercises

1. **Your greeting.** Change Hello, world so that it prints two lines: `Hello, I'm`, and your name on the second one. Do it with two `println` calls. Can you do it with just one? Hint: inside the text, `\n` is a line break.

2. **No line break.** There is another function, `std::print`, without the `ln`. Replace `println` with `print` in Hello, world and run it in a terminal. Where does the next thing the terminal prints appear?

3. **Divisions.** What does `std::println("{} {} {}", 10 / 4, 10 % 4, 10.0 / 4);` print? The `%` operator gives the remainder of the integer division. Predict it before checking.

4. **Without the toolbox.** Remove the line `#include <print>` from Hello, world and compile. Read the message to the end: what does it suggest?

5. **Translate.** With a single `println`, print the same thing as this line: `std::cout << 7 << " divided by " << 2 << " is " << 7 / 2.0 << '\n';`

6. **In rehearsal or in performance?** Without running anything, say which of these mistakes prevent the program from being created and which show up only when it runs: (a) a brace is missing; (b) the file the program wants to read doesn't exist; (c) `std::printn("Hello");`, with a letter missing; (d) the user types a 0 and the program divides by that number.

::::{div}
:class: afondo
7. **The number left behind.** Every program, when it ends, leaves a number for whoever started it: it's the **exit code**. 0 means everything went well. Add `return 3;` at the end of `main` in Hello, world, run it and then type `echo $?` in the terminal. What do you get? And without the `return`?

8. **Zero tolerance.** The option `-Werror` turns warnings into errors. Compile the program from section 5 with it. What changes? Why do many teams always use it?
::::

## Answers

1. With two: `std::println("Hello, I'm");` and `std::println("Tony");`. With just one: `std::println("Hello, I'm\nTony");`. They print the same thing.
2. The program prints `Hello, world` without ending the line, and the next thing the terminal prints (the prompt, such as `$`) appears right after it, on the same line.
3. `2 2 2.5`. `10 / 4` is a division with integers and gives 2; the remainder, `10 % 4`, is also 2; `10.0 / 4` has decimals and gives 2.5.
4. It doesn't compile: `'println' is not a member of 'std'`. And below it suggests the fix: *this is probably fixable by adding '#include \<print>'*.
5. `std::println("{} divided by {} is {}", 7, 2, 7 / 2.0);`. It prints `7 divided by 2 is 3.5`.
6. (a) and (c) prevent the program from being created: they're found in rehearsal. The other two show up only in performance: (b) because it depends on which files are on that computer that day, and (d) because it depends on what someone types.

::::{div}
:class: afondo
7. You get 3. Without the `return` you get 0: if `main` reaches the end without saying anything, C++ takes it that everything went well. That happens only with `main`.
8. The program is no longer created: `error: division by zero [-Werror=div-by-zero]`. A warning that lets you go on ends up being ignored, and among a hundred old warnings you don't see the new one. With `-Werror`, a program with warnings never makes it to opening night.
::::
