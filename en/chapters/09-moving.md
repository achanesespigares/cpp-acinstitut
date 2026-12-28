---
title: "Moving: std::move"
subtitle: Handing over the trunk
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

The tour ends and the trunk comes back to the theater. Nobody orders a new trunk, copies the pieces into it and then burns the old one: the trunk is **handed over** to the theater, with everything in it. The label with the owner's name changes, and nothing else does.

In chapter 8, the `vector` of spotlights did exactly the absurd thing. It copied the temporary spotlights, which died at the end of their line, and it copied the spotlights in the old block before throwing them away. Out of seven copies, five weren't needed.

## The question

If an object isn't going to be used again, how do you **take** what it has, instead of copying it? And how does C++ know that it isn't going to be used again?

## The idea

**Moving** is making a new object by taking what another one has: the block on the heap changes owner and not a single piece is copied. The original doesn't die at that moment. It is left **empty**, and its destructor, when its time comes, has nothing to return.

There are two cases in which moving is safe:

- The original is a **temporary**, with no name: nobody will be able to use it again.
- The original has a name, but whoever writes the program gives **permission** with `std::move`.

For that there is a new kind of reference, `Props&&`, “a reference to something that is leaving”, and two new functions: the **move constructor** and the **move assignment**.

## Building it

### 1 · The temporary that is leaving

This `Props` has a constructor that receives `Props&&`:

:::{tip} Predict
There are two blocks on the heap: the `vector`'s and the trunk's. When the temporary trunk goes into the `vector`, how many new blocks are asked for?
:::

```cpp
#include <print>
#include <vector>

class Props {
public:
    explicit Props(int n) : n_{n}, pieces_{new int[n]{}} {}

    Props(Props&& original) noexcept : n_{original.n_}, pieces_{original.pieces_} {
        original.n_ = 0;
        original.pieces_ = nullptr;
    }

    ~Props() {
        delete[] pieces_;
    }

    int size() const {
        return n_;
    }

private:
    int n_;
    int* pieces_;
};

int main() {
    std::vector<Props> trunks;
    trunks.reserve(2);
    trunks.push_back(Props{3});
    std::println("{} pieces", trunks[0].size());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-1.json","config":{"etiqueta":"move constructor","idea":"Follow block 2: first it belongs to the temporary trunk and then to the trunk in the vector. Nobody asks for a new block.","titulo":"Handing over the trunk","notas":{"11":"delete[] on nullptr does nothing: the temporary is empty and has nothing to return."}}}
```

None. `Props{3}` is a temporary: it is born on line 29 and dies at the semicolon. As it has no name, nobody can use it again, and C++ chooses for it the constructor that receives `Props&&`. That constructor:

1. `n_{original.n_}` and `pieces_{original.pieces_}`: it takes the number of pieces and **the address of the block**. It doesn't ask the heap for anything and doesn't copy a single piece.
2. `original.n_ = 0` and `original.pieces_ = nullptr`: it leaves the temporary **empty**. This is the part you can't forget: if the temporary still pointed to the block, it would return it when it died, and the trunk in the `vector` would be left with a block that had already been returned.

Then the temporary dies, and its destructor does `delete[] nullptr`, which does nothing. It's legal, and it's meant for this.

Copying a trunk of a million pieces asks for a block and copies the million. Moving it copies one number and one address, however many pieces it has.

### 2 · `std::move`: giving permission

An object with a name doesn't move by itself, even if it isn't going to be used anymore: C++ doesn't guess. You have to give it permission with `std::move`, from `<utility>`:

:::{tip} Predict
How many pieces does `trunk` say it has at the end?
:::

```cpp
#include <print>
#include <utility>

class Props {
public:
    explicit Props(int n) : n_{n}, pieces_{new int[n]{}} {}

    Props(Props&& original) noexcept : n_{original.n_}, pieces_{original.pieces_} {
        original.n_ = 0;
        original.pieces_ = nullptr;
    }

    ~Props() {
        delete[] pieces_;
    }

    int size() const {
        return n_;
    }

private:
    int n_;
    int* pieces_;
};

int main() {
    Props trunk{3};
    Props tour{std::move(trunk)};
    std::println("trunk: {} pieces", trunk.size());
    std::println("tour: {} pieces", tour.size());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-2.json","config":{"etiqueta":"std::move","idea":"After line 28, trunk is still on the stack, but it no longer points to any block.","titulo":"The empty trunk","notas":{"19":"trunk is empty: delete[] on nullptr does nothing."}}}
```

Zero. `tour` has taken the block, and `trunk` has stayed on stage, alive and empty.

The name is misleading: **`std::move` doesn't move anything**. It only turns `trunk` into something that can be treated as if it were leaving, and that way C++ chooses the move constructor. It's that constructor that does the moving. If the class didn't have it, the same line would make a copy.

And it has a price: after `std::move(trunk)`, the program promises not to count on what was in `trunk`. It can assign something else to it or let it die. What its value is in the meantime depends on the class: ours says 0 because that's how we wrote it in the move constructor.

:::{note} The copy constructor has disappeared
When you write a move constructor, the compiler stops writing the copy one. With this class, `Props tour{trunk};` doesn't compile: *use of deleted function 'constexpr Props::Props(const Props&)'*, and it adds the reason: *'Props' declares a move constructor or move assignment operator*. If you want both, write both.
:::

### 3 · The move assignment

As in chapter 8, making a new object isn't the only case. `tour = std::move(trunk)` turns an object that **already exists** into the owner of another one's trunk:

```cpp
#include <print>
#include <utility>

class Props {
public:
    explicit Props(int n) : n_{n}, pieces_{new int[n]{}} {}

    Props& operator=(Props&& original) noexcept {
        if (this == &original) {
            return *this;
        }
        delete[] pieces_;
        n_ = original.n_;
        pieces_ = original.pieces_;
        original.n_ = 0;
        original.pieces_ = nullptr;
        return *this;
    }

    ~Props() {
        delete[] pieces_;
    }

    int size() const {
        return n_;
    }

private:
    int n_;
    int* pieces_;
};

int main() {
    Props trunk{3};
    Props tour{2};
    tour = std::move(trunk);
    std::println("trunk: {} pieces", trunk.size());
    std::println("tour: {} pieces", tour.size());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-3.json","config":{"etiqueta":"move operator=","idea":"tour had its own trunk. See what it does with it before taking trunk's.","titulo":"Changing trunks","notas":{"25":"trunk is empty: delete[] on nullptr does nothing."}}}
```

These are the steps of the copy assignment, with one difference in the middle:

- The question on line 9, in case someone writes `trunk = std::move(trunk)`.
- `delete[] pieces_`: `tour` returns **its** trunk, the one with 2 pieces. Otherwise it would be lost.
- It takes the number and the address of `trunk`'s block, **without asking for or copying anything**.
- It leaves `trunk` empty.

At the end, a single block is left on the heap, the one with 3 pieces, and it belongs to `tour`.

### 4 · The seven copies, again

The `Spotlight` from chapter 8 learns to move, and it lets you know when it does that too:

:::{tip} Predict
In chapter 8 there were seven copies. How many are left now, and how many moves are there?
:::

```cpp
#include <print>
#include <vector>

class Spotlight {
public:
    explicit Spotlight(int n) : n_{n} {}

    Spotlight(const Spotlight& original) : n_{original.n_} {
        std::println("  copy of spotlight {}", n_);
    }

    Spotlight(Spotlight&& original) noexcept : n_{original.n_} {
        std::println("  takes spotlight {}", n_);
    }

    int number() const {
        return n_;
    }

private:
    int n_;
};

void check(Spotlight f) {
    std::println("Checking spotlight {}", f.number());
}

int main() {
    const Spotlight first{1};
    check(first);
    std::vector<Spotlight> spotlights;
    spotlights.push_back(first);
    spotlights.push_back(Spotlight{2});
    spotlights.push_back(Spotlight{3});
    std::println("{} spotlights", spotlights.size());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-4.json","config":{"etiqueta":"copies and moves","idea":"In the terminal, count the “copy” lines and the “takes” lines.","titulo":"Two copies"}}
```

Two copies and five moves:

- `check(first)` and `push_back(first)` still copy. `first` has a name and nobody has given permission; besides, it is `const`, and you can't take anything from a `const`.
- The temporary spotlight in each `push_back` is **moved** into the `vector`: spotlights 2 and 3.
- In the two relocations, the `vector` **moves** the spotlights from the old block to the new one: 1, and then 1 and 2. Nobody is going to use them in the old block, so the `vector` takes them along.

Here moving and copying cost the same, because a `Spotlight` is an `int`. But if each spotlight had a `vector` of a million values, in five cases out of seven the million values would no longer be copied.

### 5 · The word `noexcept`

Both move constructors have `noexcept`. It's a promise: **this function won't throw any exceptions**, the way of reporting errors that you'll meet in chapter 15. It looks like a detail, but without it, the program in section 4 prints this:

```text
  copy of spotlight 1
Checking spotlight 1
  copy of spotlight 1
  takes spotlight 2
  copy of spotlight 1
  takes spotlight 3
  copy of spotlight 1
  copy of spotlight 2
3 spotlights
```

The temporaries are still moved, but **the relocations go back to copying**. The `vector` has a reason. If a copy fails halfway through a relocation, the old block is still intact and the `vector` can leave everything as it was. If a move fails, the spotlights already moved are empty in the old block, and there is no way back. So the `vector` moves only if you promise it that moving doesn't fail. Otherwise, if the object knows how to copy itself, it copies, just in case.

The rule is simple: **a move constructor has `noexcept`**. Taking a number and an address can't fail.

### 6 · The rule of zero, again

The `Actor` from chapter 8 had a `string` and a `vector`, and it was copied properly without writing anything. It is moved properly without writing anything too: the compiler writes a move constructor that moves each field.

```cpp
#include <print>
#include <string>
#include <utility>
#include <vector>

struct Actor {
    std::string name;
    std::vector<int> shows;
};

int main() {
    Actor ana{"Ana Martínez Ruiz", {12, 13}};
    Actor tour{std::move(ana)};
    std::println("ana: [{}] {}", ana.name, ana.shows);
    std::println("tour: [{}] {}", tour.name, tour.shows);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-5.json","config":{"etiqueta":"rule of zero","idea":"The name is long, so it lives on the heap. Look at who owns the two blocks before and after line 13.","titulo":"The tour takes it all","sso":true}}
```

There are two blocks on the heap, the one with the name and the one with the shows. After line 13 they're the same two blocks, and now they belong to `tour`. `ana` is left with an empty string and an empty `vector`.

In general, with the library's types, the standard promises only that the original is left **valid but unspecified**: you can use it, but you don't know its value. With GCC, a `string` or a `vector` that has been moved from is left empty, as here. Don't rely on that: after moving, assign or let it die.

With the two new functions, the rule of three from chapter 8 becomes the **rule of five**: destructor, copy constructor, copy assignment, move constructor and move assignment. If you write one, think about all five. But the **rule of zero** still wins: if the fields are `vector`, `string` and friends, don't write any. The `Actor` is copied, moved and destroyed properly without one more line.

::::{div}
:class: afondo

### 7 · `return std::move`, the move that gets in the way

It seems like a good idea to move when you return: “this object is about to die, so let someone take it”. But GCC warns you:

```cpp
#include <print>
#include <utility>

class Spotlight {
public:
    explicit Spotlight(int n) : n_{n} {}

    Spotlight(const Spotlight& original) : n_{original.n_} {
        std::println("  copy of spotlight {}", n_);
    }

    Spotlight(Spotlight&& original) noexcept : n_{original.n_} {
        std::println("  takes spotlight {}", n_);
    }

    int number() const {
        return n_;
    }

private:
    int n_;
};

Spotlight prepare() {
    Spotlight f{9};
    return std::move(f);
}

int main() {
    Spotlight h{prepare()};
    std::println("spotlight {}", h.number());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-6.json","config":{"etiqueta":"-Wpessimizing-move","idea":"Read the warning. Then see how many spotlights are born: f and h are two different objects.","titulo":"One move too many"}}
```

*Moving a local object in a return statement prevents copy elision*. In chapter 8 you saw that when an object is returned, GCC builds it directly where it is going to live: `f` and `h` would be **the same** object, with no copy and no move. With `std::move(f)`, the expression is no longer “the object `f`” but “permission to take `f`”, and GCC has to make two objects and move one into the other.

Without the `std::move`, the program doesn't print a single “takes” line. And even if the second object couldn't be avoided, C++ already treats a local variable that is being returned as a temporary: it would move it by itself. **Never use `std::move` on a local variable in a `return`.**

### 8 · Moving a `const`

And what if you give permission to move something that is `const`?

```cpp
#include <print>
#include <utility>

class Spotlight {
public:
    explicit Spotlight(int n) : n_{n} {}

    Spotlight(const Spotlight& original) : n_{original.n_} {
        std::println("  copy of spotlight {}", n_);
    }

    Spotlight(Spotlight&& original) noexcept : n_{original.n_} {
        std::println("  takes spotlight {}", n_);
    }

    int number() const {
        return n_;
    }

private:
    int n_;
};

int main() {
    const Spotlight first{1};
    Spotlight other{std::move(first)};
    std::println("spotlight {}", other.number());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-7.json","config":{"etiqueta":"const","idea":"There is a std::move, but look at which constructor is called.","titulo":"The statue won't be emptied"}}
```

The **copy** constructor is called, with no warning. Moving empties the original, and a `const` can't be changed: it's the statue from chapter 2. `std::move(first)` gives a `const Spotlight&&`, which doesn't match `Spotlight&&` but does match `const Spotlight&`, so C++ copies.

The people who proposed moving were already asking for this in 2002: moving from a `const` had to be forbidden. If a `std::move` doesn't seem to have any effect, check whether the original is `const`.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Handing a block over to someone else | Copy the pointer and put `NULL` in the old one, by hand | Move constructor; `std::move` gives permission | Assign: `let tour = trunk;` |
| The original, afterward | Whatever you leave | Alive: empty, or “valid but unspecified” | It can't be used: doesn't compile (E0382) |
| If you forget to empty the original | Two owners, `double free` | Two owners, `double free` | It can't be forgotten: the language does it |
| If the type doesn't know how to move | — | It is copied, silently | Every type knows how to move |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Law.** Selling a house isn't building another one just like it for the buyer. The house stays where it is: the owner's name changes in the property records, and the seller still exists, but no longer has a house. That's the move constructor: a block that isn't touched and a label that changes hands.
- **History.** Moving came late to C++. Howard Hinnant, Peter Dimov and Dave Abrahams proposed it on September 10, 2002, in document N1377, which already invented the `&&` reference. It entered the language with C++11, in 2011, almost ten years later. Before that, C++ programs copied temporaries and there was nothing you could do about it.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/propiedad","texto":"In Rust, assigning **always** moves, and the compiler won't let you use the original again."},
{"libro":"c","ruta":"/chapters/malloc","texto":"A function returns the address of a block and whoever calls it becomes its owner: in C, handing over is passing the address and trusting."}
]}
```

## What is still missing

Moving by hand works, but every class that holds a block repeats the same thing: the destructor that returns it, the move constructor that takes the address and empties the original, the assignment that returns its own before taking someone else's. And all it takes is one forgotten `nullptr` to be back at the `double free`. Couldn't there be a piece that did just that, being **the owner** of a block, and that the class could use as a field so as to stay within the rule of zero?

## Exercises

1. **What is left.** What do these lines print with GCC? `std::string a{"Ana"}; std::string b{std::move(a)}; std::println("[{}] [{}]", a, b);`. Does the standard promise it?

2. **Copy, move or neither?** With a `Props` that has a copy constructor and a move constructor, which one is called on each line? (a) `Props b{a};` (b) `Props c{std::move(a)};` (c) `Props d{Props{4}};` (d) `v.push_back(Props{4});`

3. **With `reserve`.** In the program from section 4, add `spotlights.reserve(3);` before the `push_back` calls. How many copies and how many moves are left?

4. **The slip.** A move constructor takes the address, but doesn't set `original.pieces_ = nullptr`. After `Props tour{std::move(trunk)};`, what happens when the program ends? Does the compiler warn you?

5. **Without writing anything.** Can the `Actor` from section 6 be moved? Who writes the function that does it? What happens to an `Actor` with a 3-letter name?

6. **Where is it unnecessary?** On which of these lines is the `std::move` unnecessary, and why? (a) `spotlights.push_back(std::move(f));` and `f` isn't used again (b) `return std::move(f);` with `f` local (c) `Spotlight g{std::move(first)};` with `first` `const`.

::::{div}
:class: afondo
7. **A name that is leaving.** Inside the move constructor, `original` is a `Props&&`. If that constructor called another function with `original`, would it be passing something that is leaving, or something with a name? Why does C++ decide it that way?

8. **Move and swap.** The move assignment can also be written by swapping: `Props& operator=(Props&& original) noexcept { std::swap(n_, original.n_); std::swap(pieces_, original.pieces_); return *this; }`. After `tour = std::move(trunk);`, with a `trunk` of 3 pieces and a `tour` of 2, how many pieces does `trunk` say it has? Who returns `tour`'s old trunk, and when?
::::

## Answers

1. `[] [Ana]`. The standard doesn't promise it: a `string` that has been moved from is left valid, but with no fixed value. Leaving it empty is GCC's choice.
2. (a) copy. (b) move. (c) **neither**: the temporary is built directly in `d`, the elision from chapter 8. (d) move: the temporary has no name.
3. Two copies (`check` and `push_back(first)`) and two moves (temporaries 2 and 3). With no relocations, the other three aren't needed.
4. The two objects point to the same block. When they die, each one returns it: `free(): double free detected in tcache 2` and `SIGABRT`. The compiler doesn't warn you: as far as it's concerned, the constructor is correct.
5. Yes. The compiler writes it, and it moves the `string` and the `vector` field by field. A 3-letter name fits inside the `string` itself (chapter 5): there is no block to hand over, so those letters are copied, and the original is left empty all the same.
6. (b): it prevents elision, and GCC warns with `-Wpessimizing-move`. (c): it does no harm, but it has no effect, because you can't move from a `const`: the object is copied. (a) is the right use: it gives permission where there wasn't any.

::::{div}
:class: afondo
7. Something with a name. A `&&` that has a name is treated like an ordinary object, because it could be used on the next line. If it were moved by accident inside the constructor, the rest of the constructor would find `original` empty. To pass it as something that is leaving, you have to give permission again: `std::move(original)`.
8. `trunk` says 2: it has been left with `tour`'s old trunk. `trunk`'s destructor returns it, when `trunk` dies at the end of its scene, not in the assignment. It works and it's short, but the old block lives longer than necessary. With small trunks it doesn't matter; with a trunk that closes a file or a connection, it might matter.
::::
