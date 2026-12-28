---
title: Lambdas
subtitle: The note in the margin of the script
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

A script is full of penciled notes in the margin: “slower here”, “look at the window”, “wait for the spotlight to go off”. They are small instructions, for one particular moment, and that's why they're written **right there**. Nobody would copy them out neatly into a separate notebook, with a title and a page number, in order to use them just once.

In the last two chapters the opposite has happened. For `std::visit` to announce each ticket we had to write a whole class, `Announce`. To add one to a position in a `transform` we had to give a one-line function a name, `number`. A separate notebook for a note in the margin.

## The question

Can you write a small function **right where it's used**, without giving it a name? And can that function remember data from the place where it was written, such as the threshold being looked for or the counter that has to go up?

## The idea

A **lambda** is a function with no name, written in the middle of the code:

```cpp
[](int capacity) { return capacity >= 100; }
```

The square brackets `[ ]` open it and say what it takes with it from the place where it's born (what it **captures**); then come the parameters and the body, as in any function. You can pass it to another function, store it in a variable and call it like any function.

There's no magic inside: the compiler writes a nameless class with an `operator()`, like the `Dim` from chapter 13, and each capture is a field of that class. The lambda is an object of that class.

## Building it

### 1 · Sorting with a note in the margin

`std::ranges::sort` sorts a `vector`. By default, it sorts strings in alphabetical order. To sort them by length you have to tell it how to compare two of them, and that rule is written right there:

:::{tip} Predict
How many times do you think `sort` will have to call the lambda to sort three names?
:::

```cpp
#include <algorithm>
#include <print>
#include <string>
#include <vector>

int main() {
    std::vector<std::string> cast{"Marta", "Luis", "Ana"};
    std::ranges::sort(cast, [](const std::string& a, const std::string& b) {
        return a.size() < b.size();
    });
    for (const std::string& name : cast) {
        std::println("{}", name);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/16-lambdas-1.json","config":{"etiqueta":"lambda","idea":"sort, which belongs to the library, calls the lambda we've written on line 8 again and again.","titulo":"Sorting with a note in the margin"}}
```

The lambda on lines 8 to 10 receives two names and says whether the first one goes before the other. `sort` calls it as many times as it needs, with the pairs it is comparing, and uses it to decide the order. We never call it: we just write it and hand it over.

A function with a name, `bool shorter(const std::string& a, const std::string& b)`, would have done just as well. The lambda has two advantages: you read the rule right where it's used, and it doesn't take up a name in the whole program for something that is used only here.

### 2 · Capturing by copy

Now let's count the halls with at least 100 seats. The lambda needs the number 100, which lives in `main`. It **captures** it by writing it between the square brackets:

:::{tip} Predict
Inside the lambda, is `minimum` the same variable as the one in `main` or a copy?
:::

```cpp
#include <algorithm>
#include <print>
#include <vector>

int main() {
    const std::vector<int> capacities{120, 80, 300, 45};
    const int minimum = 100;
    const auto big = [minimum](int capacity) {
        return capacity >= minimum;
    };
    const auto how_many = std::ranges::count_if(capacities, big);
    std::println("{} big halls", how_many);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/16-lambdas-2.json","config":{"etiqueta":"[minimum]","idea":"Compare the addresses: the lambda's minimum isn't main's. It's the copy it took with it when it was born.","titulo":"Capturing by copy"}}
```

- `[minimum]` captures **by copy**: the lambda keeps its own `minimum`, with the value it had when the lambda was written. In memory, `big` is a 4-byte object, exactly one `int`: the copy.
- `const auto big = …` stores the lambda in a variable. The type is that class with no name that the compiler writes, so there is no way to write it: you use `auto` (chapter 2).
- `std::ranges::count_if` calls `big` with each capacity and counts the times it returns `true`: 120 and 300, two halls.

When it's called, the lambda has its frame like any function, with its parameter `capacity` and with what it captured. That `minimum` lives at another address: `count_if` receives the lambda by value and works with a copy of the object, with its own copy of `minimum`.

### 3 · Capturing by reference

If the lambda has to **change** a variable outside it, a copy isn't enough: it needs the variable itself. With `&` in front, it captures a reference, another name for it (chapter 4):

```cpp
#include <print>

int main() {
    int sold = 0;
    const auto sell = [&sold](int tickets) {
        sold += tickets;
    };
    sell(3);
    sell(2);
    std::println("Sold: {}", sold);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/16-lambdas-3.json","config":{"etiqueta":"[&sold]","idea":"Inside the lambda, sold is another name for the one in main: what changes there changes here.","titulo":"Capturing by reference"}}
```

`sell` takes up 8 bytes: what it holds is the address of `sold`. Each call adds to the variable in `main`, and at the end there are 5.

With `[sold]`, without `&`, it wouldn't compile: the copy inside a lambda is `const` by default, and GCC says so: *assignment of read-only variable 'sold'*. The captures you'll write most often:

| Capture | What it takes with it |
|---|---|
| `[]` | Nothing |
| `[x]` | A copy of `x` |
| `[&x]` | `x` itself, by reference |
| `[x, &y]` | A copy of `x`, and `y` itself |
| `[=]` | A copy of everything it uses |
| `[&]` | Everything it uses, by reference |
| `[this]` | The object, inside a method |

`[=]` and `[&]` are convenient, but they hide what the lambda takes with it. Writing the captures one by one leaves the deal in plain sight, like a signature (chapter 10).

### 4 · A lambda is an object

What the compiler writes for `big` is, more or less, this:

```cpp
class Nameless {
public:
    explicit Nameless(int minimum) : minimum_{minimum} {}
    bool operator()(int capacity) const {
        return capacity >= minimum_;
    }

private:
    int minimum_;
};
```

That's why its size is that of its captures: `[]` takes up 1 byte (an object can't take up 0), `[minimum]` 4, `[&sold]` 8 and `[name]`, with a `std::string`, 32. And that's why the `operator()` is `const`: calling a lambda doesn't change its copies.

Captures by copy are born when the lambda is born, on the line where it's written, not when it's called. If `minimum` weren't `const` and changed later in `main`, the lambda would go on with the earlier value (exercise 3).

### 5 · The note that dangles

A capture by reference has the same danger as any reference: what is captured has to live longer than the lambda.

```cpp
auto make_greeting() {
    const std::string name{"Ana"};
    return [&name]() {
        return "Hello, " + name;
    };
}

const auto greeting = make_greeting();
std::println("{}", greeting());   // name no longer exists
```

`make_greeting` returns a lambda that holds another name for `name`, and `name` dies when the function ends. It's the dangling reference from chapter 11, hidden inside a lambda. GCC 15 doesn't warn even with `-Wall -Wextra`. AddressSanitizer does: *stack-use-after-return*. The solution is to capture by copy, `[name]`, so that the lambda takes its own string with it.

The short rule: **by copy if the lambda may leave the place where it's born** (it's returned, stored, passed to another thread); by reference only if it's used right there and right away, as in `count_if`.

::::{div}
:class: afondo

### 6 · More ways to write them

A capture by copy that the lambda needs to change is marked with `mutable`. It changes its copy, not the variable outside:

```cpp
int counter = 0;
auto count = [counter]() mutable {
    return ++counter;
};
count();
count();
std::println("{} and outside {}", count(), counter);   // 3 and outside 0
```

A **generic** lambda uses `auto` in its parameters and works for any type. With one, the `std::visit` from chapter 14 no longer needs the class `Announce`:

```cpp
std::visit([](const auto& value) {
    std::println("{}", value);
}, ticket);
```

The compiler writes one `operator()` for each type it's called with: one for `int` and another for `std::string`. And the `transform` from chapter 14 fits on one line, without the function `number`:

```cpp
find(cast, "Luis").transform([](std::size_t position) { return position + 1; })
```

### 7 · Storing different lambdas: `std::function`

Each lambda has its own type, even if two are written the same way. To store different lambdas with the same shape in a single variable, or in a `vector`, there is `std::function`:

```cpp
#include <functional>

std::function<int(int)> effect = [](int x) { return x * 2; };
effect = [minimum](int x) { return x + minimum; };   // another lambda, same type of variable
```

`std::function<int(int)>` accepts anything that can be called with an `int` and returns an `int`: a lambda, a function or an object with an `operator()`. The price is an indirection on each call and a fixed size of 32 bytes (with GCC 15), with a block on the heap if what it holds doesn't fit inside. If the lambda is only passed to a library function, as in `sort` or `count_if`, you don't need it: you pass it as it is, and the compiler can copy its body right where the call is.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| A function with no name | There isn't one: a function with a name and a pointer to it | `[](int x) { return x * 2; }` | `\|x\| x * 2` |
| Taking data from outside along | By hand: a `void*` with the data, alongside it | Captures, `[x]` or `[&x]` | The compiler chooses them; `move` to take them along |
| A capture that dangles | — | Compiles; ASan sees it | Doesn't compile: the borrow checker prevents it |
| Storing any of them | A function pointer | `std::function` | `Box<dyn Fn(i32) -> i32>` |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** The name comes from Alonzo Church's **lambda calculus**, which appeared in his 1936 paper on problems that no procedure can solve. In that calculus there is nothing but functions with no name: λx. x + 1 is “the function that takes x to x + 1”, without calling it f. As the story goes, the letter came from a circumflex accent over the variable, which at the printer's drifted to the front until it became a λ. With so little you can calculate anything a computer can calculate: it's one of the faces of the Church–Turing thesis.
- **History.** John McCarthy took Church's notation for his language LISP, which he began in 1958 and described in a 1960 paper: functions with no name have carried the word `lambda` ever since. C++ adopted them in 2011, more than fifty years later.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/closures","texto":"In Rust they're called closures, and the checker decides what they take with them and doesn't let one dangle."},
{"libro":"go","ruta":"/capitulos/closures","texto":"In Go, a function with no name captures by reference everything it uses, and the garbage collector keeps it from dangling."},
{"libro":"haskell","ruta":"/capitulos/map-filter","texto":"In Haskell, `\\x -> x * 2` is Church's notation almost as it stands, and `map` and `filter` use it at every step."}
]}
```

## What is still missing

`std::ranges::sort` sorts a `vector<std::string>` and a `vector<int>`, and `std::optional` works for an `int`, a `std::string` or a `Color`. They're the same function and the same class written **just once** for types they didn't even know. And a generic lambda with `auto` does the same with its parameters. How do you write code like that, which doesn't yet know what type it's going to work with?

## Exercises

1. **What does it return?** `const auto triple = [](int x) { return x * 3; };` and `std::println("{}", triple(triple(2)));`.

2. **The other way around.** Change the lambda in section 1 so that it sorts from the longest name to the shortest.

3. **Captures.** `int price = 20;` and then `const auto increase = [price]() { return price + 5; };`. After that, `price = 30;`. What does `increase()` return? And with `[&price]`?

4. **Counting letters.** With `std::ranges::count_if` and a lambda, count how many names in the cast have more than `n` letters, with `n` captured.

5. **How much does it take up?** Predict the size of `[a, b]` with two `int`s, of `[&a, &b]` and of `[a, &b]`.

6. **Copy or reference?** A class `BoxOffice` keeps, in a `vector<std::function<void()>>`, tasks to be done later. Should those lambdas capture the local variables of whoever creates them by copy or by reference? Why?

::::{div}
:class: afondo
7. **`mutable`.** With `int turns = 0;` and `auto step = [turns]() mutable { return ++turns; };`, what do `step()`, `step()`, `turns` give? And if the lambda is copied, `auto other = step;`, after the first call, and you call `other()`?

8. **Two identical lambdas.** `auto a = [](int x) { return x; };` and `auto b = [](int x) { return x; };`. Can you do `a = b;`? Why?
::::

## Answers

1. 18: `triple(2)` is 6 and `triple(6)` is 18.
2. `return a.size() > b.size();`: Marta, Luis, Ana.
3. With `[price]`, 25: the copy was made when the lambda was written, when it was 20. With `[&price]`, 35: the lambda looks at the variable, which is already 30.
4. `const auto long_ones = std::ranges::count_if(cast, [n](const std::string& name) { return name.size() > n; });`. With `n = 3` and Marta, Luis, Ana, there are 2. (If `n` is an `int` that isn't `const` and `size()` gives a `std::size_t`, `-Wall` warns about comparing signed with unsigned: `std::size_t n` is better.)
5. 8, 16 and 16: two `int`s are 8 bytes; two references, two addresses of 8; and an `int` with an address also gives 16, because the address has to start at a multiple of 8 and 4 bytes are left as padding.
6. By copy. The tasks run later, when the local variables of whoever created them have already died: capturing them by reference would leave them dangling.

::::{div}
:class: afondo
7. `1`, `2` and `0`: `mutable` changes the lambda's copy, not the variable outside. `other` is a copy of the lambda object with its `turns` equal to 1, so `other()` returns 2 and doesn't touch `step`.
8. No: even if they're written the same way, each lambda is a different class, and an object of one class can't be assigned to another. GCC says *no match for 'operator='*. With `std::function<int(int)>` you could.
::::
