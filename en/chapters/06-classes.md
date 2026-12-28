---
title: Classes
subtitle: Data with a guard
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

In the previous chapter, each actor in the cast had three pieces of data spread over three lists: `names`, `ages` and `roles`. Actor number 7 was position 7 in all three. Sort just one of them, and Leo ended up with Ana's age.

In the theater, each actor has **a card**, with their name, their age and their role. It always travels whole.

And there is something else. The box office has someone behind the glass. Nobody from the audience goes in to change the number of tickets sold: they ask the clerk, who knows how many seats the hall has and doesn't sell a single one more.

## The question

How do you put several pieces of data together into a single type? And, most important of all: how do you make sure that the data **can never be wrong**, however hard someone tries?

## The idea

A **class** is a type you make yourself. It puts together data (its **fields**) and the functions that work with it (its **methods**). Each variable of that type is called an **object**.

A class can be just a card, open to everyone. But the point of it is something else: it can have a **guard**. The data is hidden (`private`), and it can be touched only through the class's own methods. The methods watch over a rule that always has to hold: the **invariant**. The clerk never sells more tickets than there are seats.

## Building it

### 1 · The actor's card

`struct` defines a new type with its fields:

:::{tip} Predict
What about line 13? Will the compiler accept it?
:::

```cpp
#include <print>
#include <string>

struct Actor {
    std::string name;
    int age;
    std::string role;
};

int main() {
    Actor leo{"Leo", 34, "the leading man"};
    std::println("{} ({} years old) plays {}", leo.name, leo.age, leo.role);
    leo.age = -5;
    std::println("{} is {} years old", leo.name, leo.age);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-1.json","config":{"etiqueta":"struct","idea":"leo is a single object with three fields. Look at how they are stored together on the stack.","titulo":"Leo's card","sso":true}}
```

You read it like this:

- `struct Actor { … };` creates a new type, `Actor`. It has a semicolon at the end, which people often forget.
- `Actor leo{"Leo", 34, "the leading man"}` creates an object and fills in the fields **in order**.
- `leo.age` is the `age` field of `leo`. You can read the dot as an apostrophe and an s: Leo's age.

In memory, `leo` is **one** variable on the stack with its three fields together, one after another.

And line 13 compiles, runs, and Leo is −5 years old. Nothing prevents it. This card has nobody behind the glass.

At the end something happens that you haven't written: when `leo` leaves the stage, a **destructor** is called, `Actor::~Actor`. The compiler put it there, so that the two `string`s on the card can return what is theirs. It's the subject of chapter 7.

### 2 · The cast, all together

With an `Actor` type, the cast is **one** `vector`, and each actor carries their own data:

```cpp
#include <print>
#include <string>
#include <vector>

struct Actor {
    std::string name;
    int age;
    std::string role;
};

int main() {
    const std::vector<Actor> cast{{"Ana", 29, "the leading lady"}, {"Leo", 34, "the leading man"}};
    for (const Actor& a : cast) {
        std::println("{}, {} years old: {}", a.name, a.age, a.role);
    }
}
```

On the heap, the `vector`'s block holds the two cards, one after another. Sorting this `vector` moves each actor **whole**: there is no longer any way for an age to get separated from its name. And the `for` goes through it with `const Actor&`, the rule from chapter 5: an `Actor` has two strings inside, so you lend it, you don't photocopy it.

### 3 · The box office

Now, a theater hall with a guard. The rule that always has to hold: **the tickets sold never go past the capacity**.

:::{tip} Predict
150 tickets are sold and then someone tries to sell 80 more in a hall with 200 seats. What does it print?
:::

```cpp
#include <print>

class Hall {
public:
    Hall(int capacity) : capacity_{capacity}, sold_{0} {}

    bool sell(int n) {
        if (sold_ + n > capacity_) {
            return false;
        }
        sold_ += n;
        return true;
    }

    int available() const {
        return capacity_ - sold_;
    }

private:
    int capacity_;
    int sold_;
};

int main() {
    Hall main_hall{200};
    main_hall.sell(150);
    const bool ok{main_hall.sell(80)};
    std::println("80 more sold? {}. {} left", ok, main_hall.available());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-2.json","config":{"etiqueta":"class","idea":"When a method is called, look at this in its frame: it is the hall it works on.","titulo":"The clerk"}}
```

There is a lot in a few lines. Piece by piece:

- **`private:`** hides `capacity_` and `sold_`. Outside the class nobody can read them or change them. The `_` at the end is a convention that lets you spot the fields at a glance.
- **`public:`** is what is offered to the public: the window.
- **The constructor**, `Hall(int capacity)`, has the same name as the class and doesn't return anything. It runs when the object is born. What comes after the colon, `: capacity_{capacity}, sold_{0}`, is the **member initializer list**: each field is born with its value already in place.
- **The methods**, `sell` and `available`, are functions of the class. You call them with a dot, `main_hall.sell(150)`, and they work on that object. In the viewer you'll see it in their frame: they have a variable you haven't written, **`this`**, which points to the hall.
- **`const`** after `available()` is a promise: this method only looks, it doesn't change anything.

`sell(80)` returns `false`: with 150 sold, 80 more would go past 200. The clerk says no, and the number sold stays at 150. `println` prints a `bool` as `false`. There are 50 left.

:::{important} The invariant
No method leaves the hall with more tickets sold than its capacity, and there is no other way to touch it from outside. So it can **never** happen. You don't need to check it all over the program: checking it in one place, inside the class, is enough. In this one there is still a small gap: you'll close it in exercise 3.
:::

### 4 · Skipping the window

What if someone tries to change the number of tickets sold without going through the box office?

```cpp
#include <print>

class Hall {
public:
    Hall(int capacity) : capacity_{capacity}, sold_{0} {}

    bool sell(int n) {
        if (sold_ + n > capacity_) {
            return false;
        }
        sold_ += n;
        return true;
    }

    int available() const {
        return capacity_ - sold_;
    }

private:
    int capacity_;
    int sold_;
};

int main() {
    Hall main_hall{200};
    main_hall.sold_ = 500;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-3.json","config":{"etiqueta":"does not compile","idea":"Line 26 tries to get in behind the glass.","titulo":"Behind the glass"}}
```

It doesn't compile: `sold_` is private in this context, and the compiler shows where it was declared private. Notice **when** the class defends itself: in rehearsal. A program that skips the window never comes into existence.

### 5 · Nobody is born without a capacity

A hall without a capacity makes no sense. With the constructor, it can't be created:

```cpp
#include <print>

class Hall {
public:
    Hall(int capacity) : capacity_{capacity}, sold_{0} {}

    bool sell(int n) {
        if (sold_ + n > capacity_) {
            return false;
        }
        sold_ += n;
        return true;
    }

    int available() const {
        return capacity_ - sold_;
    }

private:
    int capacity_;
    int sold_;
};

int main() {
    Hall main_hall;
    std::println("{} left", main_hall.available());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-4.json","config":{"etiqueta":"does not compile","idea":"A hall, without saying how many seats it has.","titulo":"A hall with no capacity"}}
```

No function matches `Hall()`, with nothing in the parentheses. The compiler shows the three ways it knows of creating a `Hall`, and all three ask for an argument. The first is your constructor. The compiler wrote the other two all by itself, without being asked: one makes a hall by **copying** another one, and the other by **taking** what another one has. They're the subject of chapters 8 and 9.

This is the other half of the guard. `private` prevents an object from being spoiled **later**; the constructor prevents it from being born spoiled. Between the two of them, the invariant holds for the object's whole life.

### 6 · A read-only hall

A `const` object is a statue, as in chapter 2. Which methods can you call on it?

```cpp
#include <print>

class Hall {
public:
    Hall(int capacity) : capacity_{capacity}, sold_{0} {}

    bool sell(int n) {
        if (sold_ + n > capacity_) {
            return false;
        }
        sold_ += n;
        return true;
    }

    int available() const {
        return capacity_ - sold_;
    }

private:
    int capacity_;
    int sold_;
};

int main() {
    const Hall studio{40};
    std::println("{} left", studio.available());
    studio.sell(10);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-5.json","config":{"etiqueta":"does not compile","idea":"Line 26 compiles and line 27 doesn't. How are available and sell different?","titulo":"The box office is closed"}}
```

`studio.available()` is allowed, because `available` promised with its `const` that it doesn't change anything. `studio.sell(10)` isn't: the object is `const` and `sell` hasn't made that promise. That's why you should put `const` on every method that only looks. Without it, `available()` couldn't be used either with a `const` hall, or with one received by `const &`.

`struct` and `class` are almost the same thing. The only difference: in a `struct`, whatever isn't marked is public; in a `class`, private. The convention is to use `struct` for cards with no rules, like `Actor`, and `class` when there is an invariant to keep.

::::{div}
:class: afondo
### 7 · Gaps in the card

How much does an object take up? In principle, the sum of its fields. In principle.

```cpp
#include <print>

struct Seat {
    char row;
    int number;
    char side;
};

struct Sorted {
    int number;
    char row;
    char side;
};

int main() {
    Seat b{'F', 12, 'L'};
    Sorted o{12, 'F', 'L'};
    std::println("{} bytes and {} bytes", sizeof(b), sizeof(o));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-6.json","config":{"etiqueta":"sizeof","idea":"The same three fields, in a different order.","titulo":"Seats"}}
```

The two types have the same fields: 1 + 4 + 1 = 6 bytes. And they take up 12 and 8.

In memory you can see where each field starts: in `b`, `row` at byte +0, `number` at +4 and `side` at +8; in `o`, `number` at +0, `row` at +4 and `side` at +5, and then 2 bytes of padding up to 8.

The processor reads an `int` faster if it starts at an address that is a **multiple of 4**, and the compiler places it that way, leaving **gaps** of padding. In `Seat`, after `row` there are 3 empty bytes so that `number` starts at 4, and after `side`, another 3, so that in a `vector` of seats the next one starts in the right place too. In `Sorted`, the two `char` fields make good use of the room. With thousands of objects, putting the fields from largest to smallest saves memory.

### 8 · A hall that makes itself

Here's a function that announces how many seats are left in a hall. And someone calls it with a number:

```cpp
#include <print>

class Hall {
public:
    Hall(int capacity) : capacity_{capacity}, sold_{0} {}

    bool sell(int n) {
        if (sold_ + n > capacity_) {
            return false;
        }
        sold_ += n;
        return true;
    }

    int available() const {
        return capacity_ - sold_;
    }

private:
    int capacity_;
    int sold_;
};

void announce(const Hall& s) {
    std::println("{} seats left", s.available());
}

int main() {
    announce(200);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-7.json","config":{"etiqueta":"surprise","idea":"announce asks for a Hall and receives a 200. Watch what is born before the call.","titulo":"A hall nobody asked for"}}
```

It compiles and prints `200 seats left`. `announce` asked for a `Hall`, it was given an `int`, and the compiler found a way to convert it: the constructor `Hall(int)`. So it **creates a temporary hall** with 200 seats, passes it, and the hall dies at the end of the line.

A constructor with a single parameter is also, without saying so, a way to convert. Sometimes that's what you want. Not here: a 200 is not a hall.

### 9 · `explicit`

One word in front of the constructor forbids it:

```cpp
#include <print>

class Hall {
public:
    explicit Hall(int capacity) : capacity_{capacity}, sold_{0} {}

    bool sell(int n) {
        if (sold_ + n > capacity_) {
            return false;
        }
        sold_ += n;
        return true;
    }

    int available() const {
        return capacity_ - sold_;
    }

private:
    int capacity_;
    int sold_;
};

void announce(const Hall& s) {
    std::println("{} seats left", s.available());
}

int main() {
    announce(200);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-8.json","config":{"etiqueta":"does not compile","idea":"The same call, with explicit on line 5.","titulo":"Only if you ask for it"}}
```

With `explicit`, the constructor is used only when you write it: `announce(Hall{200})` compiles, `announce(200)` doesn't. The usual recommendation is to mark every one-parameter constructor `explicit`, unless the conversion is exactly what you want.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Putting data together | `struct` | `struct` or `class` | `struct` |
| Hiding it | You can't: everything is visible | `private`, and the compiler checks it | Private by default outside the module; `pub` opens it |
| Functions of the type | Separate functions that receive a pointer | Methods, with `this` | Methods in an `impl`, with `self` |
| Always being born right | Nothing requires it | The constructor | A `new` function, by convention |
| Gaps of padding | Yes | Yes | The compiler can reorder the fields |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** An invariant is a mathematician's idea. A `Hall` isn't just any pair of numbers (capacity, sold): it's a pair with 0 ≤ sold ≤ capacity. A fraction isn't just any pair (p, q): q ≠ 0, and if you want a single way of writing each number, p and q with no common divisors. A class with a guard is how you make sure a program can build only the elements of that **subset**. You'll do it in exercise 8.
- **History.** C++ started out this way. In 1979, Bjarne Stroustrup, who had just arrived at Bell Labs, set about adding to C the classes of the language Simula, and called it *C with Classes*. The name C++, which reads “C, plus one”, was suggested by a colleague of his, Rick Mascitti, and was used for the first time in December 1983.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/chapters/struct","texto":"`struct` with no guard: every field in full view and separate functions that receive a pointer."},
{"libro":"rust","ruta":"/capitulos/struct","texto":"`struct` with methods in an `impl`, and private fields outside its module."},
{"libro":"python","ruta":"/chapters/classes","texto":"Classes without `private`: a `_` in front is only a request, not a closed door."},
{"libro":"haskell","ruta":"/capitulos/tipos","texto":"Types of your own that, on top of that, can never be changed."}
]}
```

## What is still missing

When the hall closes, it has to turn off the lights and hand back the keys. If each time a `Hall` dies someone has to remember to call `close()`, sooner or later someone will forget. The `vector` and the `string` return their block to the heap without anyone asking. How do they do it? Can a class of ours have one last function that runs **by itself**, just when the object dies?

## Exercises

1. **The card.** Define a `struct Show` with the title of the play, the day (an `int` from 1 to 31) and the price. Create one and print its data.

2. **Where is the error?** With the `Hall` from section 3, which of these lines don't compile, and why? (a) `Hall s{100};` (b) `s.available();` (c) `s.capacity_;` (d) `Hall t;` (e) `const Hall u{50}; u.sell(1);`

3. **Refunding tickets.** Add to `Hall` a method `bool refund(int n)` that takes tickets back without breaking the invariant. What does it have to check? And what has `sell` forgotten to check?

4. **Full?** Add a method `bool full() const`. Why does it have `const`?

5. **An impossible capacity.** What happens with `Hall strange{-10}`? Does the invariant hold? Fix it in the constructor, so that a hall never has a negative capacity. (With what you know, just use 0 instead; in chapter 15 you'll learn to refuse to build it.)

6. **Tidying the card.** How much does `struct S { char a; double b; char c; };` take up? And if you put the `double` first? Hint: a `double` wants to start at a multiple of 8.

::::{div}
:class: afondo
7. **Conversions.** With the `Hall` without `explicit`, does `Hall s = 300;` compile? And with `explicit`? And `Hall s{300};` in both cases?

8. **Fractions with a guard.** Write a class `Fraction` with a constructor `Fraction(int p, int q)` that stores the fraction simplified and with a positive denominator, so that 6/−8 becomes −3/4. Use `std::gcd`, from `<numeric>`. Add a method `void print() const`.
::::

## Answers

1. One way:

   ```text
   struct Show {
       std::string play;
       int day;
       double price;
   };

   const Show f{"Fuenteovejuna", 14, 18.5};
   std::println("{}, day {}: {} euros", f.play, f.day, f.price);
   ```

2. (a) and (b) compile. (c) doesn't: `capacity_` is private. (d) doesn't: there is no constructor without arguments. (e) doesn't: `u` is `const` and `sell` isn't.
3. It has to check that no more tickets are refunded than were sold, so that `sold_` doesn't go below 0, and that `n` isn't negative. That last check is the one `sell` has forgotten: with `sell(-5)`, there would be more seats available than the capacity. You fix it the same way, with `n < 0 ||`:

   ```text
   bool refund(int n) {
       if (n < 0 || n > sold_) {
           return false;
       }
       sold_ -= n;
       return true;
   }
   ```

4. `bool full() const { return sold_ == capacity_; }`. It has `const` because it only looks; that way it can be used with `const` halls and with those received by `const &`.
5. It compiles and a hall is born with a capacity of −10: `available()` returns −10 and `sell(1)` now always fails. The invariant 0 ≤ sold ≤ capacity doesn't hold, because 0 ≤ −10 is false. The fix: `Hall(int capacity) : capacity_{capacity < 0 ? 0 : capacity}, sold_{0} {}`.
6. 24 bytes in that order: 1 + a gap of 7 + 8 + 1 + a gap of 7. With the `double` first, 16: 8 + 1 + 1 + a gap of 6 at the end.

::::{div}
:class: afondo
7. Without `explicit`, `Hall s = 300;` compiles: it converts the 300 with the constructor. With `explicit`, it doesn't compile: *conversion from 'int' to non-scalar type 'Hall' requested*. `Hall s{300};` compiles in both cases, because there the constructor is called in plain sight.
8. One way:

   ```text
   class Fraction {
   public:
       Fraction(int p, int q) {
           const int d{std::gcd(p, q)};
           const int sign{q < 0 ? -1 : 1};
           p_ = sign * p / d;
           q_ = sign * q / d;
       }
       void print() const {
           std::println("{}/{}", p_, q_);
       }
   private:
       int p_;
       int q_;
   };
   ```

   `Fraction{6, -8}.print()` prints `-3/4`. (One more guard is missing: what happens if `q` is 0?)
::::
