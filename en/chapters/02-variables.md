---
title: "Variables: auto and const"
subtitle: The cast of the play
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

At the entrance to the theater they give you a folded sheet, the program for the evening. Inside is the **cast list**: who is in the play and what they do. *The king: Luis. The maid: Ana.* It was printed before opening night, and it doesn't change all evening. Luis can put on a crown, take it off, win a war or lose it. What he can't do is come out in the second act playing the maid.

The last line of the cast list says *The statue*. That one doesn't even move: it is on stage from beginning to end, always the same.

## The question

In chapter 1, the programs didn't store anything. To store a piece of data you need a variable, and C++ wants to know, as early as rehearsal, what role it will play. But if you write a `7`, it's plain to see that it's an integer. Why do you have to say what can already be seen? And what do you gain by promising that something isn't going to move?

## The idea

A **variable** is a place in memory with three things:

- a **name**, which you choose;
- a **type**, which is its role: it says how many bytes it takes up and what they mean;
- a **value**, which is what it holds at each moment.

The name and the type are fixed at compile time, like the cast list. **What changes during the performance is the value.**

Those three ingredients answer both questions. If you can see the type in the value, you just write `auto`, and the compiler fills it in for you. And if the value doesn't have to change, you write `const`, and the compiler makes sure nobody touches it.

## Building it

### 1 · Four roles

To create a variable you write the type, the name and, between braces, the first value. These are the four basic types:

| Type | What it holds | Example |
|---|---|---|
| `int` | an integer | `17` |
| `double` | a number with decimals | `1.72` |
| `char` | a letter, in single quotes | `'A'` |
| `bool` | yes or no | `true`, `false` |

:::{tip} Predict
Will they all take up the same amount of memory?
:::

```cpp
#include <print>

int main() {
    int age{17};
    double height{1.72};
    char row{'A'};
    bool member{true};
    std::println("{} {} {} {}", age, height, row, member);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-1.json","config":{"etiqueta":"int, double, char, bool","idea":"Each variable appears on the stack when its line is reached, with the bytes its type asks for.","titulo":"Four variables"}}
```

An `int` takes up 4 bytes, a `double` takes up 8, and a `char` and a `bool` take up 1 each. The bytes are written in hexadecimal, and the first one is the least significant: 17 is `11 00 00 00`, because 17 is 1 · 16 + 1.

Look at the bytes of `row`: there is a `41`, which is the number 65. There are no letters in memory, only numbers; what makes that 65 an A is the role you've given it.

### 2 · Changing the value

To give it another value you use `=`. It doesn't mean “is equal to”, as in mathematics. It means **“becomes”**: first the right-hand side is worked out, and then it is stored in the left-hand side.

```cpp
#include <print>

int main() {
    int points{10};
    points = points + 2;
    points += 5;
    std::println("{}", points);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-2.json","config":{"etiqueta":"=","idea":"The place is always the same. What changes is its bytes.","titulo":"A value that changes"}}
```

As an equation, `points = points + 2` has no solution. Here it is an order: take what is there, add 2 to it and store it in the same place. `points += 5` is the short form of `points = points + 5`.

Look at the address: it never changes. It's the same actor, in a different hat.

### 3 · `auto`: let the compiler write it

If the value already says which type it is, you don't need to write it. You put `auto` and the compiler looks at what is on the right.

:::{tip} Predict
These four sevens look the same in the terminal. Will they be the same in memory?
:::

```cpp
#include <print>
#include <string>

int main() {
    auto whole = 7;
    auto decimal = 7.0;
    auto letter = '7';
    auto text = std::string{"7"};
    std::println("{} {} {} {}", whole, decimal, letter, text);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-3.json","config":{"etiqueta":"auto","idea":"The compiler chooses the type by looking at the value. In memory, the four sevens are nothing alike.","titulo":"Four sevens"}}
```

The `7` is an `int`, the `7.0` is a `double` and the `'7'` is a `char`: internally, it is the number 55 (`37` in hexadecimal). The last one is text, a `std::string`: it takes up 32 bytes, even though it holds just one letter. What it does with so much room is a matter for chapter 5.

### 4 · `auto` is not a wild card

You might think that an `auto` variable can be anything. It can't: the type is chosen **once**, in rehearsal, and it never changes after that.

```cpp
#include <print>

int main() {
    auto n = 7;
    n = "seven";
    std::println("{}", n);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-4.json","config":{"etiqueta":"does not compile","idea":"n has been given the role of an integer. Handing it a string won't do anymore.","titulo":"A change of role","traduce":{"invalid conversion from 'const char*' to 'int'":"a string can't be converted into an `int`"}}}
```

The message calls the text `"seven"` a `const char*`, a very old type that comes from C. What matters is the rest: `to 'int'`. The compiler knows that `n` is an `int`, and it has known since line 4.

In Python, the same variable can be a number now and a string later. There the value carries the role; here, the variable does.

### 5 · What gets lost along the way

And what if the new value is a number, but not of the same type?

:::{tip} Predict
`grade` is an `int`. What will happen when you give it 7.9? Will it not compile, will it be 8 or will it be 7?
:::

```cpp
#include <print>

int main() {
    int grade{7};
    grade = 7.9;
    std::println("{}", grade);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-5.json","config":{"etiqueta":"=","idea":"A number with decimals in a place meant for integers. Look at the terminal: has the compiler said anything?","titulo":"A 7.9 in an integer","notas":{"4":"The 7.9 has lost its decimals, and what is left is the same 7 as before."}}}
```

It is **7**. It compiles, there is no warning, and the decimals have been lost, without rounding. It's the character of C++ that you saw in chapter 1: it trusts you.

This is where the braces come in. When you create a variable you can write `int grade = 7.9;`, with `=`, or `int grade{7.9};`, with braces. They look the same, but the braces are stricter:

```cpp
#include <print>

int main() {
    int grade{7.9};
    std::println("{}", grade);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-6.json","config":{"etiqueta":"does not compile","idea":"The same 7.9, between braces.","titulo":"The braces keep watch"}}
```

A *narrowing conversion* is what it sounds like: getting something big through a small door. Between braces it isn't allowed if something might be lost along the way. (The `7.9000000000000004` is not a typo: 7.9 can't be written exactly in binary, and the computer stores the closest number it can.)

:::{important} Braces at birth, `=` to change
It is the custom in this book: variables are born with braces, `int grade{7};`, and change with `=`, `grade = 8;`. With `auto`, where there is nothing to narrow, you write `auto grade = 7;`.
:::

### 6 · `const`: the statue

Some data doesn't have to change: the capacity of the hall, the number π, your date of birth. If you write `const` when you create it, the compiler makes sure nobody touches it.

```cpp
#include <print>

int main() {
    const int capacity{200};
    capacity += 1;
    std::println("{}", capacity);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-7.json","config":{"etiqueta":"does not compile","idea":"A statue that is asked to take a step.","titulo":"const"}}
```

`read-only` means just that. You can look at it as many times as you like, but you can't change it.

It may look as if you're tying your own hands, but it's exactly the opposite. In a program of a thousand lines, if you see `const`, you know that value is the same on line 1 and on line 1000, and you don't have to read the 998 in between to be sure. That's why people who write good C++ have this habit: **`const` whenever possible**, and without `const` only what really has to move.

### 7 · The role with no actor

And what if you don't give any value? With empty braces, the variable starts out at zero.

```cpp
#include <print>
#include <string>

int main() {
    int n{};
    double x{};
    bool any{};
    std::string text{};
    std::println("{} {} {} \"{}\"", n, x, any, text);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-8.json","config":{"etiqueta":"{}","idea":"Empty braces: each variable starts at the zero of its type.","titulo":"Starting from zero"}}
```

The zero of an `int` is 0, the zero of a `bool` is `false`, and the zero of a string is the empty string.

But if you leave out the braces too, `int n;`, things change. The variable is left with **whatever was in those bytes**, the leftovers of another function that passed through there earlier. You may get 0, you may get 32,767, and tomorrow something else. And the worst part is that the compiler doesn't always warn you: with the program `int n; std::println("{}", n);` it says nothing.

:::{important} No variable without braces
Even if they are empty. Two characters save you from one of the hardest bugs there are to find: the one that shows up some days and not others.
:::

::::{div}
:class: afondo
### 8 · How much fits

An `int` is 4 bytes, 32 bits. With them you can count from −2,147,483,648 to 2,147,483,647. And what if you go past the end? It's easier to see with a small type. `std::uint8_t`, from `<cstdint>`, is an unsigned 8-bit integer, a single byte: it goes up to 255.

```cpp
#include <cstdint>
#include <print>

int main() {
    std::uint8_t c{250};
    c += 10;
    std::println("{}", c);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-9.json","config":{"etiqueta":"uint8_t","idea":"250 + 10 is 260, and a byte can't hold more than 256 values, from 0 to 255.","titulo":"Going back to the start"}}
```

It rolls over, like an odometer: 260 − 256 = 4. In unsigned types that's guaranteed. In signed ones, like `int`, going past the end is **undefined behavior**: the language makes no promises about what happens next, not even that it will roll over.

When an `int` isn't enough, there is `long long`, 8 bytes long, which goes past nine quintillion. And to make big numbers easier to read you can split them with apostrophes: `2'147'483'647`.

### 9 · The statue that starts to walk

In *Don Juan Tenorio*, a Spanish classic, the statue of the Commander comes down from its pedestal and turns up for dinner. It doesn't end well. C++ has a way to bring a constant down from its pedestal, `const_cast`, and that doesn't end well either.

```cpp
#include <print>

int main() {
    const int capacity{200};
    const_cast<int&>(capacity) = 201;
    int twice{capacity * 2};
    std::println("{} {}", capacity, twice);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-10.json","config":{"etiqueta":"don't do this","idea":"A constant is changed by force. Look at the value of capacity and at the value of twice.","titulo":"The Commander"}}
```

`capacity` is 201 and twice that is 400. How can that be? Because you promised it wouldn't change, and the compiler believed you: in rehearsal it did the calculation, 200 · 2, and left the 400 written down. Changing a constant by force is undefined behavior too. The program doesn't give an error: **it contradicts itself**.

That the compiler can do calculations in rehearsal is, when used well, one of the best weapons C++ has. It's called `constexpr`, and it is chapter 21.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Let the compiler choose | `auto n = 7;` | `auto n = 7;` | `let n = 7;` |
| It should **not** change | `const int n = 7;` | `const int n{7};` | `let n = 7;` |
| It **should** change | `int n = 7;` | `int n{7};` | `let mut n = 7;` |
| Storing 7.9 in an integer | 7, no warning | With `=`, 7 with no warning; with braces, doesn't compile | Doesn't compile |

Checked with GCC 15.2 and Rust 1.97. C's `auto` dates from 2023, and it was copied from C++. Rust turned the custom around: there everything is a statue, and what you have to ask for is permission to move.
:::

## Connections

- **Mathematics.** “Let $n \in \mathbb{N}$” does the same thing as `int n`: before using the letter you say which world it lives in, and the reader already knows what can be done with it and what can't.
- **Physics.** The speed of light is a real `const`: since 1983 it has been exactly 299,792,458 m/s, by definition. It isn't measured; what you measure with it is the meter.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/variables","texto":"The custom the other way around: everything is a plate screwed to the wall, and to be able to change it you ask for permission."},
{"libro":"c","ruta":"/chapters/variables","texto":"The same memory, seen as a wall of lockers."},
{"libro":"go","ruta":"/capitulos/variables","texto":"A variable with no value never has leftovers in it: the bowl is always clean."},
{"libro":"haskell","ruta":"/capitulos/nombres","texto":"A language where there is nothing but statues."}
]}
```

## What is still missing

Every program so far does the same thing every night: it starts at the top, goes down line by line and ends. But there are plays with two endings, and which one is performed depends on how the audience votes. Now that a program can **store** a piece of data, how does it do something different depending on its value?

## Exercises

1. **The cast list.** What type is each variable? `auto a = 3;` `auto b = 3.0;` `auto c = '3';` `auto d = true;` `auto e = 10 / 4;` `auto f = 10 / 4.0;`

2. **The swap.** Someone wants to swap the values of two variables and writes: `int a{1}; int b{2}; a = b; b = a;`. What are their values at the end? Why? Fix it with a third variable.

3. **Does it compile?** Decide which of these lines the compiler accepts: (a) `int a{3.0};` (b) `double b{3};` (c) `int c = 3.9;` (d) `const int d;` (e) `char f{65};`

4. **Fever.** This program converts 37 degrees Celsius to Fahrenheit: `int c{37}; std::println("{}", c * 9 / 5 + 32);`. It prints 98, and the correct answer is 98.6. Where did the six tenths get lost? Fix it by changing a single word.

5. **Statue or actor?** A program for a theater has these variables: the number of seats, the tickets sold, the sales tax, the name of the hall and the minutes left before the start. Which ones would you make `const`?

6. **Weighing the types.** `sizeof(int)` gives the bytes an `int` takes up. With one `println`, print how many bytes `int`, `double`, `char`, `bool` and `std::string` take up.

::::{div}
:class: afondo
7. **Seven plus eight.** What do you think each one gives? (a) `"7" + "8"` (b) `std::string{"7"} + "8"` (c) `'7' + 1`. Check it. One of them doesn't compile.

8. **Tests in rehearsal.** `static_assert(condition);` checks something **at compile time**: if it isn't true, there is no program. Declare `constexpr int capacity{12 * 18};` and use it to check that there are 216 seats. What does the compiler say if you write 217?
::::

## Answers

1. `a` is an `int`, `b` is a `double`, `c` is a `char` and `d` is a `bool`. `e` is an `int`, because a division with integers gives an integer (it is 2), and `f` is a `double` (it is 2.5).
2. Both are 2. With `a = b`, the 1 in `a` is lost: there is already a 2 in that place, and `b = a` copies that 2. You have to save the 1 first: `int copy{a}; a = b; b = copy;`.
3. It accepts (b), (c) and (e). Not (a), because going from `double` to `int` narrows, even if it's exactly 3. It accepts (c), but `c` is 3. Not (d): a statue with no value would never get one. (e) is the letter A.
4. In `c * 9 / 5`: 37 · 9 is 333, and 333 / 5, with integers, gives 66 instead of 66.6. Changing `int` to `double` is enough.
5. `const`: the seats, the sales tax and the name of the hall. The tickets sold and the minutes left change while the program is running. (The sales tax may change from one year to the next, but not during a performance.)
6. `std::println("{} {} {} {} {}", sizeof(int), sizeof(double), sizeof(char), sizeof(bool), sizeof(std::string));` prints `4 8 1 1 32`. You need `#include <string>`.

::::{div}
:class: afondo
7. (a) doesn't compile: text in quotes is of the old type, and that type can't be added. (b) gives the string `78`: it's enough for one of the two to be a `std::string`. (c) gives 56: the letter `'7'` is the number 55.
8. With 216 it says nothing, which is what you want. With 217: `error: static assertion failed`, and below it, `the comparison reduces to '(216 == 217)'`.
::::
