---
title: Exceptions
subtitle: An accident on stage
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

In the middle of the second scene, a piece of scenery falls down. The actor on stage doesn't know what to do: it isn't his job to decide whether the performance goes on. What he does is **raise the alarm**. The alarm goes up: the assistant stage manager, the stage manager, all the way to someone who can decide. In the meantime, each person leaves their post **in good order**: the lights that were on are turned off, whatever was open is closed. Nobody runs out leaving the gas on.

The previous chapter ended with two functions that do exactly that: `value()` on an empty `optional`, and `std::get` with the wrong type, **throw an exception**. And with a question: if a failure happens five calls further down, do you have to return an `optional` from each of the five so that the alarm gets to the top?

## The question

How does a function report that it can't do its job, so that the alarm jumps over all the functions that don't know what to do with it and reaches the one that does? And what happens to the variables of the functions that are left half done?

## The idea

`throw` throws an exception: an object that describes what has happened. From that moment on, the function is abandoned **halfway through**, and so is the one that called it, and the one above that, until there is a `try` with a `catch` that knows what to do with that type of object. It is caught there, and the program goes on from the `catch`.

Along the way, each function that is abandoned **closes its variables**, in reverse order, by calling their destructors. It's the idea from chapter 7, RAII, at work in an emergency: since each object knows how to clean up after itself, nobody leaves the gas on.

## Building it

### 1 · Throwing and catching

The box office sells tickets. If someone asks for more than there are left, `sell` can't do its job:

:::{tip} Predict
The second sale asks for 8 tickets and there are only 6 left. Is the second “left” line printed?
:::

```cpp
#include <print>
#include <stdexcept>

int sell(int left, int requested) {
    if (requested > left) {
        throw std::runtime_error("there aren't that many tickets left");
    }
    return left - requested;
}

int main() {
    try {
        int left = sell(10, 4);
        std::println("{} left", left);
        left = sell(left, 8);
        std::println("{} left", left);
    } catch (const std::runtime_error& e) {
        std::println("Can't be done: {}", e.what());
    }
    std::println("The box office is still open");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/15-excepciones-1.json","config":{"etiqueta":"throw · catch","idea":"Watch the arrow after the throw: it doesn't go back to line 15, it jumps to the catch.","titulo":"Throwing and catching"}}
```

The pieces:

- `throw std::runtime_error("…")` builds an object with a message and **throws** it. `sell` ends right there: it doesn't reach the `return`, and it returns nothing.
- `try { … }` marks a piece of the program that is being watched. If something is thrown inside it, the rest of the `try` **doesn't run**: the second “left” line never appears.
- `catch (const std::runtime_error& e)` says what it catches and under what name. You catch by `const &`, as with everything big that is only read (and for another reason, in exercise 4). `e.what()` gives the message.
- After the `catch`, the program goes on as normal: the box office is still open.

In the viewer, the message appears in a block on the heap. The exception can't live in `sell`'s frame, because that frame is going to disappear: it has to outlive the functions it leaves behind. When the `catch` ends, the exception dies and its block is freed.

### 2 · Everyone leaves in order

Now the alarm has to go up through two functions, and along the way there are lights that are on:

:::{tip} Predict
`show` turns on two lights and calls three scenes; the second one fails. In what order do the lights go off? Is “End of the performance” printed?
:::

```cpp
#include <print>
#include <stdexcept>
#include <string>
#include <utility>

class Lights {
public:
    explicit Lights(std::string section) : section_{std::move(section)} {
        std::println("Lights on: {}", section_);
    }
    ~Lights() {
        std::println("Lights off: {}", section_);
    }

private:
    std::string section_;
};

void scene(int number) {
    if (number == 2) {
        throw std::runtime_error("a piece of scenery has fallen");
    }
    std::println("Scene {}: fine", number);
}

void show() {
    const Lights hall{"the hall"};
    const Lights stage{"the stage"};
    for (int number = 1; number <= 3; ++number) {
        scene(number);
    }
    std::println("End of the performance");
}

int main() {
    try {
        show();
    } catch (const std::runtime_error& e) {
        std::println("Accident: {}", e.what());
    }
    std::println("The theater is still open");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/15-excepciones-2.json","config":{"etiqueta":"unwinding","idea":"After the throw, the stack is emptied from top to bottom, and each frame closes its variables as it goes.","titulo":"Everyone leaves in order"}}
```

This is **unwinding the stack**:

1. `scene` throws and is abandoned: its frame disappears without reaching line 23.
2. `show` has no `try`: it can't catch anything, so it's abandoned too. But before its frame disappears, its variables die, **in the reverse** of the order in which they were born: first `stage`, then `hall`. The lights go off.
3. `main` does have a `try` with a `catch` for `std::runtime_error`: that's where the alarm arrives.

“End of the performance” is never printed, and scene 3 is never played. But no light is left on. If `Lights` held memory on the heap, an open file or a lock, they'd be given back just the same: that's why the RAII from chapter 7 is what makes exceptions safe. A `new` without its `delete` in a function that is abandoned this way would indeed be lost, and it's one more reason not to write them by hand.

### 3 · A constructor cut short

A constructor doesn't return anything, so it can't return an `optional` to say “I couldn't do it”. But it can throw:

```cpp
#include <print>
#include <stdexcept>
#include <string>

class Ticket {
public:
    explicit Ticket(int seat) : seat_{seat} {
        if (seat < 1 || seat > 200) {
            throw std::out_of_range("there is no seat " + std::to_string(seat));
        }
        std::println("Ticket for seat {}", seat_);
    }
    ~Ticket() {
        std::println("Seat {} is canceled", seat_);
    }

private:
    int seat_;
};

int main() {
    try {
        const Ticket good{12};
        const Ticket bad{500};
        std::println("This is not printed");
    } catch (const std::out_of_range& e) {
        std::println("Error: {}", e.what());
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/15-excepciones-3.json","config":{"etiqueta":"constructor","idea":"bad never comes into existence: its destructor isn't called. good did exist, and it dies along the way.","titulo":"A constructor cut short"}}
```

If the constructor throws, **the object never comes into existence**. There isn't a half-made `Ticket` with an impossible seat: there isn't one at all, and that's why its destructor isn't called. `good`, which did exist, dies on leaving the `try`, like any variable in a block that is abandoned.

That's how a constructor protects its **invariant** (chapter 6): if it can't satisfy it, the object isn't born. Whatever had already been built inside, the fields that had already been born, is destroyed in reverse order, just like the variables of a function.

### 4 · The family of exceptions

The library's exceptions are a hierarchy of classes, with the inheritance from chapter 12. At the very top is `std::exception`, with its virtual `what()`:

| Class | What it's for | Who throws it |
|---|---|---|
| `std::exception` | The base of them all | |
| `std::logic_error` | An error in the program: a piece of data that should never have arrived | |
| `std::out_of_range` | An index or a value out of range | `.at()`, `std::stoi` |
| `std::runtime_error` | Something that shows up only at runtime | |
| `std::bad_alloc` | There is no memory left | `new` |
| `std::bad_optional_access` | `value()` on an empty `optional` | |

Since a `catch` catches its class **and all its children**, a `catch (const std::exception& e)` catches any of them:

```cpp
#include <print>
#include <stdexcept>
#include <string>
#include <vector>

int main() {
    const std::vector<std::string> cast{"Ana", "Luis"};
    try {
        std::println("The fifth one is {}", cast.at(4));
    } catch (const std::exception& e) {
        std::println("Something has failed: {}", e.what());
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/15-excepciones-4.json","config":{"etiqueta":"std::exception","idea":"The library throws, inside at(); main catches, with a catch of the base class.","titulo":"The family of exceptions"}}
```

It's the `.at()` from chapter 5, which checks the index. There nobody caught it; here someone does. If a `try` has several `catch` blocks, they are tried in order and the first one that matches wins: the ones for the child classes have to go before the ones for the base. The other way around, GCC warns: *exception of type 'std::out_of_range' will be caught by earlier handler*.

### 5 · If nobody catches it

An exception that leaves `main` without anyone catching it stops the program. `std::terminate` is called, which prints what has happened and aborts:

```text
terminate called after throwing an instance of 'std::runtime_error'
  what():  nobody catches me
```

The same thing happens if an exception tries to leave a function marked `noexcept`, chapter 9's promise never to throw. And **destructors** are `noexcept` without anyone writing it: a destructor that throws stops the program, and GCC warns about it at compile time: *'throw' will always call 'terminate'*. It makes sense: while the stack is being unwound, destructors are being called, and you can't attend to a second accident in the middle of the first.

::::{div}
:class: afondo

### 6 · Exceptions of your own, and rethrowing

An exception of your own is a class that inherits from one in the library. It inherits `what()` too:

```cpp
class SoldOut : public std::runtime_error {
public:
    explicit SoldOut(int left)
        : std::runtime_error{"tickets left: " + std::to_string(left)}, left_{left} {}
    int left() const {
        return left_;
    }

private:
    int left_;
};
```

Whoever catches it can ask for the data as well as the message: `catch (const SoldOut& e)` and `e.left()`. And whoever doesn't know about it catches it all the same as a `std::runtime_error` or a `std::exception`.

Sometimes a `catch` can do something (make a note of the failure, for example) but not solve it. Then it throws it again with a plain `throw;`, and **the same** exception keeps going up. `throw e;` would be something else: it throws a copy of the type it was caught as. If it was caught as a `std::exception`, the copy is a sliced `std::exception` (the slicing from chapter 12), and the message is lost along the way.

`catch (...)` catches anything, without a name: it's good for cleaning up and rethrowing, not for dealing with the problem.

### 7 · Exception or `optional`?

Both are ways to say “I couldn't do it”. The usual guideline:

- **It's normal for it to be missing** (looking for someone who may not be there): `optional`, or `expected` if you have to say why. The caller looks at it right away.
- **It's a failure the caller can't solve** and that has to go up several floors (a file that won't open deep inside a load, a constructor that can't satisfy its invariant): exception.

There is also the question of cost. On the machine where this book was made, with `-O2`, throwing and catching an exception costs almost a microsecond, and returning an empty `optional`, about a nanosecond: roughly a thousand times less. A `try` that no exception goes through costs nothing you can measure. Exceptions are cheap as long as they are **exceptional**, which is just what their name says.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Reporting a failure | Returning a code (`-1`, `NULL`) and `errno` | `throw`, or `optional`/`expected` | `Result<T, E>` |
| Getting the alarm to the top | By hand, in each function | By itself, up to the `catch` | With `?`, in each function, written down |
| Cleaning up on the way out | By hand, often with `goto` | The destructors, by themselves | `Drop`, by itself |
| A failure that can't be fixed | `abort()` | `std::terminate` | `panic!` |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **History.** The idea dates from the seventies. In 1975 John Goodenough published the paper that set out how exception handling should work, and most later systems follow his approach. Barbara Liskov and Alan Snyder brought exceptions to their language CLU in 1979, and that is mostly where the C++ model came from. Andrew Koenig and Bjarne Stroustrup proposed the C++ ones in 1989 and presented them to the standards committee in 1990. They started from one principle: exceptions are rare compared with function calls, and they shouldn't replace ordinary control structures.
- **Engineering.** The electrical panel in a house works the same way. A fault in a kitchen outlet isn't solved by the outlet or by the lamp: the breaker trips, in a place designed for that, and the house is left in a safe state. The breaker doesn't fix the fault: it stops it at a point where someone can decide what to do.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"python","ruta":"/chapters/exceptions","texto":"In Python, `raise` and `try`/`except`: exceptions are the normal way to report something, much more than in C++."},
{"libro":"rust","ruta":"/capitulos/option","texto":"Rust has no exceptions: a failure is a `Result`, and the `?` operator sends it up, written in each call."},
{"libro":"go","ruta":"/capitulos/errores","texto":"In Go, the error is returned and looked at after each call; `panic` is left for what can't be fixed."}
]}
```

## What is still missing

`Announce` had one `operator()` per case, and we had to write a whole class to use it once. The same thing happened with `number` in the previous chapter's `transform`: a function with a name of its own for a single line. Can you write a small function right where it's used, with no name, and have it also remember some piece of data from the place where it was born?

## Exercises

1. **What does it print?** Inside a `try`: `std::println("A");`, a call that throws a `std::runtime_error`, and `std::println("B");`. In the `catch`: `std::println("C");`. After the `catch`: `std::println("D");`.

2. **Three objects.** A function creates `Lights a{"a"}`, `Lights b{"b"}` and `Lights c{"c"}`, and then throws. In what order are the “Lights off” lines printed?

3. **The order of the `catch` blocks.** A `try` has first `catch (const std::exception&)` and then `catch (const std::out_of_range&)`, and a `std::out_of_range` is thrown inside it. Which one catches it? What does GCC say?

4. **By value.** `catch (std::exception e)`, without `&`, catches a `std::out_of_range("outside")`. What does `e.what()` return? Why?

5. **A box office without exceptions.** Rewrite `sell` so that it returns a `std::optional<int>`. What changes in `main`? Which of the two versions do you think is better here, and why?

6. **Half-built scenery.** A class `Scenery` has two `Piece` fields, `backdrop_` and `door_`, which print something when they're born and when they die. The body of `Scenery`'s constructor throws. What is printed? Is `Scenery`'s destructor called?

::::{div}
:class: afondo
7. **`throw;` versus `throw e;`.** A `catch (const std::exception& e)` catches a `std::out_of_range` and throws it again. Outside there is a `catch (const std::out_of_range&)` and then a `catch (const std::exception&)`. Which one catches it with `throw;`? And with `throw e;`?

8. **A destructor that throws.** What happens when you compile and when you run `struct Bad { ~Bad() { throw std::runtime_error("x"); } };` if a `Bad` is created inside a `try` with a `catch (...)`?
::::

## Answers

1. `A`, `C` and `D`. `B` isn't printed: after the `throw`, the rest of the `try` is skipped.
2. `c`, `b` and `a`: in the reverse of the order in which they were born, as when leaving any block.
3. The first one, the one for `std::exception`, because it matches (an `out_of_range` **is an** `exception`) and it comes first. GCC warns: *exception of type 'std::out_of_range' will be caught by earlier handler* [-Wexceptions]. The second `catch` will never be used.
4. `std::exception`, not “outside”. By value, only the `std::exception` part is copied: the slicing from chapter 12. GCC warns: *catching polymorphic type 'class std::exception' by value* [-Wcatch-value=]. That's why you always catch by reference.
5. `if (requested > left) { return std::nullopt; } return left - requested;`, and in `main`, an `if` after each sale, or `value_or`. Here `optional` fits better: running out of tickets is normal at a box office, and whoever is selling looks at it right away.
6. “backdrop is born”, “door is born”, whatever the body prints, and then “door dies” and “backdrop dies”. `Scenery`'s destructor is **not** called: the object never came into existence. Its fields, which did exist, die in reverse order.

::::{div}
:class: afondo
7. With `throw;` the same `std::out_of_range` keeps going up, and the `catch` for `std::out_of_range` catches it. With `throw e;` a copy of type `std::exception` is thrown, the second `catch` catches it, and its `what()` says `std::exception`: the message has been lost.
8. It compiles with a warning: *'throw' will always call 'terminate'* [-Wterminate]. When you run it, the `catch (...)` never gets to catch anything: the destructor is `noexcept`, so `std::terminate` is called and the program aborts with *terminate called after throwing an instance of 'std::runtime_error'*.
::::
