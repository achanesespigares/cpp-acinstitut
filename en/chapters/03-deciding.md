---
title: Deciding and repeating
subtitle: The play with two endings
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

There is a murder mystery that is performed with two endings. Before the last act, the audience votes on who the culprit is. The actors know both endings, they have rehearsed both, and the script says something like this: *if the butler wins, page 80; if not, page 94*.

In rehearsal, the director uses another kind of sentence: *this scene, again*. And again. *Until it works.*

With those two sentences, “if this happens” and “again”, you can tell any story.

## The question

A program goes from top to bottom, line by line. How do you tell it to skip a piece? And to go back?

## The idea

Everything revolves around a **condition**: a question that is answered with yes or no. In C++, with `true` or `false`.

- **Deciding** is asking the question once, and going into a piece of the program only if the answer is yes. You write it with `if`.
- **Repeating** is asking the same question **over and over**: as long as the answer is yes, what is inside is done again. You write it with `while` or with `for`.

This is how you write the questions:

| You write | You read |
|---|---|
| `a == b` | are they equal? |
| `a != b` | are they different? |
| `a < b`, `a > b` | is it less? is it greater? |
| `a <= b`, `a >= b` | is it less than or equal? is it greater than or equal? |

## Building it

### 1 · Two endings

`if` is followed by the condition in parentheses and, between braces, by what is done if it is true. `else` is “if not”.

:::{tip} Predict
130 of 200 people have voted. Which lines will the arrow go through?
:::

```cpp
#include <print>

int main() {
    const int capacity{200};
    const int votes{130};
    if (votes > capacity / 2) {
        std::println("Happy ending");
    } else {
        std::println("Sad ending");
    }
    std::println("The curtain falls");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-1.json","config":{"etiqueta":"if, else","idea":"Both endings are written in the program. Each performance uses only one.","titulo":"Two endings"}}
```

Line 9 never runs: it's written, it's compiled, but tonight it doesn't get its turn. After that, the two paths come together and the curtain falls just the same.

### 2 · More than two

When there are more than two possibilities, you chain them: `else if`. They are tried **in order**, from top to bottom, and as soon as one is true, the others aren't even looked at.

```cpp
#include <print>

int main() {
    const int age{15};
    int price{20};
    if (age < 12) {
        price = 5;
    } else if (age < 18) {
        price = 8;
    } else if (age >= 65) {
        price = 10;
    }
    std::println("{} euros", price);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-2.json","config":{"etiqueta":"else if","idea":"The price starts at 20. The conditions are tried in order, until one is true.","titulo":"The price of a ticket"}}
```

There is no `else` at the end here. It isn't needed: if none of them is true, `price` keeps the 20 it was born with.

### 3 · One `=` is not `==`

The most famous mistake in the C family takes up a single character.

:::{tip} Predict
`row` is 7. What will this program print?
:::

```cpp
#include <print>

int main() {
    int row{7};
    if (row = 1) {
        std::println("You are in the front row");
    }
    std::println("Row {}", row);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-3.json","config":{"etiqueta":"warning","idea":"An = is missing. Watch what happens to row when the question is asked.","titulo":"The question that changes the answer"}}
```

`row = 1` doesn't ask: it **gives an order**. It puts a 1 in `row`, and the result of the order is that 1. In C++, if there is a number where a condition should be, it counts as “yes” unless it's zero. So the `if` is always true, and along the way row 7 has turned into row 1.

The compiler warns you, with a convoluted sentence: *suggest parentheses around assignment used as truth value*. It means: “you've put an assignment where a question should go; if you did it on purpose, add another pair of parentheses”.

But there is a better defense, and you already know it. The row on a ticket doesn't change: it's a statue.

```cpp
#include <print>

int main() {
    const int row{7};
    if (row = 1) {
        std::println("You are in the front row");
    }
    std::println("Row {}", row);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-4.json","config":{"etiqueta":"does not compile","idea":"The same mistake, but with const in front.","titulo":"The statue defends itself"}}
```

One word on line 4, and the most famous mistake in the family no longer gets past rehearsal.

### 4 · Combining questions

You combine questions with three symbols:

- `&&` is **and**: both have to be true.
- `||` is **or**: one is enough.
- `!` is **not**: it turns the answer around.

To find out whether `x` is between 1 and 10 you write `1 < x && x < 10`. It's tempting to write it as in mathematics, `1 < x < 10`. And it compiles.

```cpp
#include <print>

int main() {
    const int x{50};
    if (1 < x < 10) {
        std::println("{} is between 1 and 10", x);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-5.json","config":{"etiqueta":"warning","idea":"A double inequality, written as on the blackboard.","titulo":"Is 50 between 1 and 10?"}}
```

C++ reads from left to right. First it does `1 < x`, which is `true`. Then it compares that `true` with 10; to be able to do so it converts it into a number, and `true` is 1. The question that is left is `1 < 10`. Yes, always.

The warning couldn't be clearer: these comparisons *do not have their mathematical meaning*.

### 5 · `while`: until it works

`while` means exactly what it says. The question is asked; if the answer is yes, what is inside runs **and the question is asked again**.

At each rehearsal, the company corrects half of its mistakes. It starts with 8.

:::{tip} Predict
How many rehearsals does it take until there are no mistakes left?
:::

```cpp
#include <print>

int main() {
    int mistakes{8};
    int rehearsals{0};
    while (mistakes > 0) {
        mistakes = mistakes / 2;
        rehearsals += 1;
    }
    std::println("{} rehearsals", rehearsals);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-6.json","config":{"etiqueta":"while","idea":"8, 4, 2, 1… The arrow goes back to the question after each rehearsal.","titulo":"Rehearsing until it works"}}
```

Four. The last one is the interesting one: with a single mistake, half of it is `1 / 2`, which with integers gives 0.

For a `while` to end, **something inside has to change the answer**. If you forget line 7, `mistakes` will always be 8, and the company will rehearse until the end of time. You stop a program like that from the terminal with Ctrl + C.

### 6 · `for`: when you know how many

If what you want is to count, there are three things that always go together: where you start, how long you go on and how you move forward. `for` puts them on the same line, separated by semicolons.

```cpp
#include <print>

int main() {
    for (int act{1}; act <= 3; ++act) {
        std::println("Act {}", act);
    }
    std::println("The curtain falls");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-7.json","config":{"etiqueta":"for","idea":"It starts at 1, goes on as long as it isn't past 3 and adds 1 on each pass.","titulo":"A play in three acts"}}
```

You read it like this:

1. `int act{1}`: `act` is born, and it is 1. Only once, at the start.
2. `act <= 3`: the question. It is asked before each pass, the first one included.
3. `++act`: add 1 to it. It is done at the end of each pass.

And look at what happens at the end: `act` **disappears**. It was born to count, it has counted and it has left the stage. If someone calls for it afterward, it's gone:

```cpp
#include <print>

int main() {
    for (int act{1}; act <= 3; ++act) {
        std::println("Act {}", act);
    }
    std::println("The play has {} acts", act);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-8.json","config":{"etiqueta":"does not compile","idea":"act lives inside the for. Outside it, nobody knows who that is.","titulo":"Already offstage"}}
```

The compiler can't find anyone called `act`. When it knows a similar name, it suggests that one too (*did you mean…?*), in case it was a typing mistake. It doesn't always guess right.

:::{important} Keep each variable in the smallest scene
A variable that is only needed inside a pair of braces is created inside those braces. The less time it spends on stage, the fewer places there are where someone can trip over it.
:::

### 7 · `break`: found it

Sometimes there's no need to go to the end. `break` leaves the loop on the spot. This program looks for a number that 91 can be divided by:

```cpp
#include <print>

int main() {
    const int n{91};
    for (int d{2}; d < n; ++d) {
        if (n % d == 0) {
            std::println("{} can be divided by {}", n, d);
            break;
        }
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-9.json","config":{"etiqueta":"break","idea":"It tries 2, 3, 4… until the remainder is zero.","titulo":"Is 91 prime?"}}
```

91 looks prime, and it isn't: 7 · 13. The loop could have gone all the way to 90, and it stopped at 7.

`break` has a sibling, `continue`, which doesn't leave the loop: it skips the rest of **this** pass and moves on to the next one.

::::{div}
:class: afondo
### 8 · `switch`: the list of scenes

When all the questions are “is it this? is it that?”, there is another way to write them: `switch`. It looks at the value and jumps straight to the right `case`. It has a fifty-year-old trap in it.

```cpp
#include <print>

int main() {
    const int act{1};
    switch (act) {
        case 1:
            std::println("Setup");
        case 2:
            std::println("Conflict");
            break;
        case 3:
            std::println("Resolution");
            break;
        default:
            std::println("There is no such act");
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-10.json","config":{"etiqueta":"warning","idea":"It is act 1. A break is missing.","titulo":"The scene that slips in"}}
```

At the end of a `case` you don't get out: **you fall into the next one**. To get out you need a `break`, and line 7 doesn't have one after it. The warning, *this statement may fall through*, comes from the option `-Wextra`. If falling is what you want, you say so by writing `[[fallthrough]];`.

### 9 · Two short forms

You can create a variable in the `if` itself, separated from the question by a semicolon. It lives as long as the `if` lasts:

```cpp
#include <print>

int main() {
    const int capacity{200};
    const int sold{196};
    if (const int available{capacity - sold}; available > 0) {
        std::println("{} left", available);
    }
    const int price{sold > 150 ? 20 : 15};
    std::println("{} euros", price);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-11.json","config":{"etiqueta":"if with a variable · ?:","idea":"available comes on stage and goes off with the if. The price is decided without any if.","titulo":"At the box office"}}
```

The other one is the `?:` operator, which is an `if` that **gives a value**. `sold > 150 ? 20 : 15` reads “have more than 150 been sold? Then 20; if not, 15”. Thanks to it, `price` can be `const`. With an ordinary `if`, in section 2, it had to be born without `const` so that it could change later.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Count from 1 to 3 | `for (int i = 1; i <= 3; ++i)` | `for (int i{1}; i <= 3; ++i)` | `for i in 1..=3` |
| `if (row = 1)` | Warns | Warns | Doesn't compile |
| `1 < x < 10` | Warns | Warns | Doesn't compile |
| The forgotten `break` | Warns, with `-Wextra` | Warns, with `-Wextra` | Doesn't exist: the cases of a `match` don't fall through |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** Take a number. If it's even, divide it by 2; if it's odd, multiply it by 3 and add 1. Repeat until you reach 1. It's a `while` with five lines inside, and **nobody has been able to prove that it always ends**: it is the Collatz conjecture, from 1937. You have it in exercise 5.
- **The braces.** With a single statement, C++ lets you write the `if` without braces. In 2014, Apple discovered that for months its phones and computers hadn't been checking properly whether a secure website was the real one. Someone had repeated a line, `goto fail;`, under an `if` with no braces: the first one belonged to the `if`; the second one, although it was indented just the same, always ran and skipped the check ([CVE-2014-1266](https://nvd.nist.gov/vuln/detail/CVE-2014-1266)). In this book, every `if` has braces.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/decidir","texto":"The same `if`, but it gives a value. And a condition has to be a real question."},
{"libro":"haskell","ruta":"/capitulos/recursion","texto":"Repeating without `while` or `for`: a function that calls itself."},
{"libro":"go","ruta":"/capitulos/decidir","texto":"A single loop, `for`, that does everything. And `switch` doesn't fall through."},
{"libro":"c","ruta":"/chapters/deciding-and-repeating","texto":"Where the `switch` that falls through and the `=` that slips in come from."}
]}
```

## What is still missing

The company has a comic routine that people love, and uses it in three different plays. To do so, it has copied the text into all three scripts. One day they improve a joke: they change it in two scripts and forget the third. If a piece of a program is needed in several places, couldn't you write it **just once**, give it a name and call it?

## Exercises

1. **Order matters.** In the program in section 2, someone swaps the first two questions, each with its price: first `age < 18` and then `age < 12`. How much does a 9-year-old child pay? Why doesn't the program give an error?

2. **In mathematics you write…** Write it in C++: (a) $0 \le x \le 10$; (b) $x < 0$ or $x > 10$; (c) $x$ is a multiple of 3 and isn't a multiple of 5. Hint for (c): `%` gives the remainder.

3. **The 7 times table.** Use a `for` to print the 7 times table, from 1 to 10, with lines like `7 x 1 = 7`.

4. **The semicolon.** How many times does this program print `Rehearsal`? `for (int i{1}; i <= 3; ++i); { std::println("Rehearsal"); }`. Hint: look carefully at what comes after the parenthesis.

5. **Collatz.** Write the Collatz program and count how many steps 27 takes to reach 1. Use `long long`, because the numbers grow.

6. **How many passes?** Say how many times the inside runs: (a) `for (int i{0}; i < 5; ++i)` (b) `for (int i{0}; i <= 5; ++i)` (c) `for (int i{0}; i < 10; i += 3)` (d) `while (false)`.

::::{div}
:class: afondo
7. **The countdown.** This loop wants to count 3, 2, 1, 0 and never ends: `for (unsigned i{3}; i >= 0; --i)`. `unsigned` is an integer with no negatives. What happens when you subtract 1 from a 0? What warning does the compiler give?

8. **Perfect numbers.** A number is perfect if it's the sum of its divisors, not counting itself: 6 = 1 + 2 + 3. With one `for` inside another, find all the perfect numbers less than 1000.
::::

## Answers

1. The child pays 8 euros. At 9 years old `age < 18` is true, and it now comes first, so the other question is never looked at. There is no error because the program is correctly written: it does exactly what it says. What is wrong is what it says.
2. (a) `0 <= x && x <= 10`; (b) `x < 0 || x > 10`; (c) `x % 3 == 0 && x % 5 != 0`.
3. `for (int i{1}; i <= 10; ++i) { std::println("7 x {} = {}", i, 7 * i); }`
4. Once. The `;` after the parenthesis is an empty statement: the loop makes three passes doing nothing, and then, outside the loop, comes a loose pair of braces that runs once. GCC does warn you: *this 'for' clause does not guard...*.
5. It takes 111 steps:

   ```text
   long long n{27};
   int steps{0};
   while (n != 1) {
       if (n % 2 == 0) {
           n = n / 2;
       } else {
           n = 3 * n + 1;
       }
       steps += 1;
   }
   std::println("{} steps", steps);
   ```

6. (a) 5; (b) 6, because it counts both the 0 and the 5; (c) 4: with 0, 3, 6 and 9; (d) none.

::::{div}
:class: afondo
7. It rolls over, as in the section “How much fits” in chapter 2: after 0 comes the largest number that fits, 4,294,967,295, which is also greater than or equal to 0. The question is always true. GCC warns with `-Wextra`: `comparison of unsigned expression in '>= 0' is always true`.
8. They are 6, 28 and 496:

   ```text
   for (int n{2}; n < 1000; ++n) {
       int sum{0};
       for (int d{1}; d < n; ++d) {
           if (n % d == 0) {
               sum += d;
           }
       }
       if (sum == n) {
           std::println("{}", n);
       }
   }
   ```
::::
