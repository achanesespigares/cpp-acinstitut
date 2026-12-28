---
title: Copying
subtitle: A real trunk
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

Every serious production has understudies. Ana's understudy knows the same role, but she has **her own script**: if she writes something in the margin, Ana's stays clean.

It's the same with props. If the company goes on tour and needs a trunk just like the one in the theater, **another trunk** is ordered and the same pieces are put inside it. What doesn't work is photocopying the label with the address of the storeroom: there would be two labels and a single trunk.

In chapter 7, copying a `Props` did exactly that: it copied the label.

## The question

What does it mean to **copy** an object? Who decides how it's done, and what happens if nobody decides?

## The idea

Copying is making a new object that is **equal** to another one and **independent** of it: whatever happens to one doesn't happen to the other.

If you say nothing, C++ copies field by field. That works when each field knows how to copy itself: an `int`, a `string`, a `vector`. It fails when a field is a pointer that owns something: the address is copied, not what is there.

For those cases you teach the class to copy itself with two functions:

- The **copy constructor**, `Props(const Props& original)`: it makes a **new** object from another one.
- The **copy assignment**, `operator=`: it turns an object that **already exists** into a copy of another one.

## Building it

### 1 · The understudy

If all the fields know how to copy themselves, the copy comes out right without writing anything:

:::{tip} Predict
After the understudy is changed, what does Ana's line print?
:::

```cpp
#include <print>
#include <string>
#include <vector>

struct Actor {
    std::string name;
    std::vector<int> shows;
};

int main() {
    Actor ana{"Ana", {12, 13}};
    Actor understudy{ana};
    understudy.name = "Ana, the understudy";
    understudy.shows.push_back(14);
    std::println("{}: {}", ana.name, ana.shows);
    std::println("{}: {}", understudy.name, understudy.shows);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-1.json","config":{"etiqueta":"copy","idea":"After line 12, look at the heap: how many blocks are there?","titulo":"The understudy","sso":true}}
```

`Actor understudy{ana}` makes a copy. The compiler has written, all by itself, a copy constructor that copies `name` and `shows`. And as each of them knows how to copy itself, the understudy has **her own** name and **her own** block on the heap. There are two blocks in memory, one for each `vector`.

Changing the understudy doesn't touch Ana. It's a real copy: equal at the start, independent afterward.

### 2 · The copy constructor

The `Props` from chapter 7 kept its pieces in a block on the heap, with a pointer. Now it knows how to copy itself:

```cpp
#include <algorithm>
#include <print>

class Props {
public:
    explicit Props(int n) : n_{n}, pieces_{new int[n]{}} {}

    Props(const Props& original) : n_{original.n_}, pieces_{new int[original.n_]{}} {
        std::copy_n(original.pieces_, n_, pieces_);
    }

    ~Props() {
        delete[] pieces_;
    }

    void put(int i, int piece) {
        pieces_[i] = piece;
    }

    int get(int i) const {
        return pieces_[i];
    }

private:
    int n_;
    int* pieces_;
};

int main() {
    Props trunk{3};
    trunk.put(0, 7);
    Props tour{trunk};
    tour.put(0, 9);
    std::println("trunk: {}", trunk.get(0));
    std::println("tour: {}", tour.get(0));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-2.json","config":{"etiqueta":"copy constructor","idea":"During the copy, tour asks for its own block and copies the pieces. After that, each one goes its own way.","titulo":"A real trunk"}}
```

What's new is line 8. You can recognize it because it receives an object of **its own class**, by `const &`:

1. `n_{original.n_}`: the same number of pieces.
2. `pieces_{new int[original.n_]{}}`: a **new** block, all its own.
3. `std::copy_n(original.pieces_, n_, pieces_)`: it copies `n_` pieces from the original's block to its own. It comes from `<algorithm>`.

Notice that a function of the class can read `original.pieces_`, even though it's private. `private` protects the class from whoever is outside, not one object from another of its own class.

`tour` is the trunk for the tour: there are two blocks on the heap. `tour.put(0, 9)` changes its own block, and `trunk` still has its 7. At the end, each one returns its block: there is no `double free` anymore.

### 3 · The forgotten assignment

The copy constructor isn't the only thing that makes copies. Look at line 32:

```cpp
#include <algorithm>
#include <print>

class Props {
public:
    explicit Props(int n) : n_{n}, pieces_{new int[n]{}} {}

    Props(const Props& original) : n_{original.n_}, pieces_{new int[original.n_]{}} {
        std::copy_n(original.pieces_, n_, pieces_);
    }

    ~Props() {
        delete[] pieces_;
    }

    void put(int i, int piece) {
        pieces_[i] = piece;
    }

    int get(int i) const {
        return pieces_[i];
    }

private:
    int n_;
    int* pieces_;
};

int main() {
    Props trunk{3};
    Props tour{2};
    tour = trunk;
    std::println("Assigned");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-3.json","config":{"etiqueta":"it warns and stops","idea":"The copy is done properly. But line 32 isn't a copy: it's an assignment.","titulo":"The forgotten assignment","notas":{"7":"tour already existed, so the copy constructor hasn't been called. The assignment that the compiler writes has copied the pointer: block 2 has been left without an owner and block 1 has two."}}}
```

`tour = trunk` doesn't create `tour`: `tour` already existed, with its block of 2 pieces. This is an **assignment**, and assigning doesn't use the copy constructor but `operator=`. As we haven't written it, the compiler has: it copies field by field, the pointer included. The two evils of chapter 7 are back: `tour`'s block is left without an owner, and `trunk`'s is returned twice.

This time GCC does warn you, thanks to `-Wextra`: *implicitly-declared 'constexpr Props& Props::operator=(const Props&)' is deprecated*, because the class has a copy constructor of its own. The compiler suspects that, if you wrote one, you're missing the other.

### 4 · Assigning properly

An assignment has to do three things: return what the object had, copy what the other one has and return itself.

```cpp
#include <algorithm>
#include <print>

class Props {
public:
    explicit Props(int n) : n_{n}, pieces_{new int[n]{}} {}

    Props(const Props& original) : n_{original.n_}, pieces_{new int[original.n_]{}} {
        std::copy_n(original.pieces_, n_, pieces_);
    }

    Props& operator=(const Props& original) {
        if (this == &original) {
            return *this;
        }
        delete[] pieces_;
        n_ = original.n_;
        pieces_ = new int[n_]{};
        std::copy_n(original.pieces_, n_, pieces_);
        return *this;
    }

    ~Props() {
        delete[] pieces_;
    }

    void put(int i, int piece) {
        pieces_[i] = piece;
    }

    int get(int i) const {
        return pieces_[i];
    }

private:
    int n_;
    int* pieces_;
};

int main() {
    Props trunk{3};
    trunk.put(0, 7);
    Props tour{2};
    tour = trunk;
    std::println("tour: {}", tour.get(0));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-4.json","config":{"etiqueta":"operator=","idea":"The assignment returns the old trunk before making the new one.","titulo":"Assigning properly"}}
```

Piece by piece:

- `if (this == &original)`: am I being assigned to myself? `&original` is the address of the original, and `this` is mine. If they're equal, there is nothing to do. You'll see it in section 9.
- `delete[] pieces_;`: I return my old trunk, the one with 2 pieces.
- `n_ = original.n_;`, `pieces_ = new int[n_]{};` and `copy_n`: I ask for a new one and copy, as in the copy constructor.
- `return *this;`: I return the object itself, by reference. That way it can be chained, as with numbers: `a = b = c`.

:::{important} The rule of three
If a class needs to write **one** of these three functions, it almost certainly needs all **three**: the destructor, the copy constructor and the copy assignment. All three exist for the same reason: the class owns something that doesn't know how to copy itself.
:::

### 5 · Copies you don't see

So far, each copy was written down. But many aren't. This `Spotlight` lets you know each time it's copied:

:::{tip} Predict
How many times is “copy” printed?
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
{"archivo":"datos/trazas/08-copiar-5.json","config":{"etiqueta":"hidden copies","idea":"Count the “copy” lines in the terminal. No line in main asks for anything to be copied.","titulo":"Seven copies"}}
```

Seven copies, and `main` hasn't written a single one:

- `check(first)`: the parameter is by **value**, a photocopy. One.
- `push_back(first)`: the `vector` keeps **its own copy** of the spotlight. One.
- `push_back(Spotlight{2})`: the temporary spotlight is copied into the `vector`. And on top of that the `vector` relocates, from room for 1 to room for 2, and **copies** spotlight 1 into the new block. Two.
- `push_back(Spotlight{3})`: the temporary, plus the relocation, which copies spotlights 1 and 2. Three.

With an `int`, copying costs nothing. With a trunk of a million pieces, each copy asks for a block and copies the million. That's why there are the `const &` and the `reserve` from chapter 5. And that's why there is a chapter 9: the copy of the temporary and the ones made by the relocations aren't needed. Nobody uses the temporary spotlight 2 again, or the spotlights in the old block. Why copy them, if you could just **take** what they have?

### 6 · The rule of zero

The best way to write the three functions is not to write any of them. If the trunk holds a `vector` instead of a pointer, everything works out by itself:

```cpp
#include <print>
#include <vector>

class Props {
public:
    explicit Props(int n) : pieces_(n) {}

    void put(int i, int piece) {
        pieces_[i] = piece;
    }

    int get(int i) const {
        return pieces_[i];
    }

private:
    std::vector<int> pieces_;
};

int main() {
    Props trunk{3};
    trunk.put(0, 7);
    Props tour{trunk};
    tour.put(0, 9);
    std::println("trunk: {}", trunk.get(0));
    std::println("tour: {}", tour.get(0));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-6.json","config":{"etiqueta":"rule of zero","idea":"The same program as in section 2. The class has neither a copy constructor nor a destructor.","titulo":"A trunk with a vector"}}
```

There is no destructor, no copy constructor and no `operator=`. The compiler writes all three, field by field, and the field is a `vector`, which already knows how to return its block and copy itself. The class is shorter, and there is nothing that can be forgotten.

It's the **rule of zero**: your classes shouldn't have to write any of the three. Leave the resources to classes made for that, like `vector`, `string` or, in chapter 10, `unique_ptr`. The rule of three is left for those few small classes that really do own something by hand.

One detail: `pieces_(n)`, with **parentheses**. It's the exception to the custom of using braces. `std::vector<int> v(3)` is a `vector` of **three** zeros; `std::vector<int> v{3}` is a `vector` with **one** 3. In a `vector`, braces are the list of what goes inside.

### 7 · No copying

There are things that must never be copied: a connection, an open file, the key to a dressing room. You say so with `= delete`:

```cpp
#include <print>

class Props {
public:
    explicit Props(int n) : pieces_{new int[n]{}} {}
    Props(const Props&) = delete;
    Props& operator=(const Props&) = delete;

    ~Props() {
        delete[] pieces_;
    }

private:
    int* pieces_;
};

int main() {
    Props trunk{4};
    Props tour{trunk};
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-7.json","config":{"etiqueta":"does not compile","idea":"Copying is forbidden. Where does the error turn up now?","titulo":"No copying"}}
```

Now the error shows up in **rehearsal**, on the line that tries to copy, and not at the end of the performance with a `double free`. Forbidding the copy is an honest way to follow the rule of three: instead of writing two functions, you say that they don't exist.

::::{div}
:class: afondo
### 8 · Returning without copying

A function that makes a spotlight and returns it. Is it copied on the way out?

```cpp
#include <print>

class Spotlight {
public:
    explicit Spotlight(int n) : n_{n} {
        std::println("  spotlight {} is born", n_);
    }

    Spotlight(const Spotlight& original) : n_{original.n_} {
        std::println("  copy of spotlight {}", n_);
    }

private:
    int n_;
};

Spotlight turn_on(int n) {
    return Spotlight{n};
}

int main() {
    const Spotlight overhead{turn_on(5)};
    std::println("Ready");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-8.json","config":{"etiqueta":"no copies","idea":"turn_on creates a spotlight and returns it. How many spotlights are born? How many copies are there?","titulo":"Returning without copying"}}
```

A single spotlight is born and there are no copies. Since C++17, when a function returns an object that has just been created, `return Spotlight{n};`, that object is built **directly** at its destination, the variable `overhead`. It's called **copy elision**, and it's guaranteed.

If the function does `Spotlight f{n};` and then `return f;`, the language doesn't guarantee it, but compilers almost always do it. So returning objects by value is cheap, and it's the natural way to do it in C++. There's no need to return pointers or to fill in parameters by reference.

### 9 · Assigning to itself

Who writes `trunk = trunk`? Nobody, not like that. But `a[i] = a[j]` with `i` equal to `j`, or two references that turn out to be the same object, do happen.

```cpp
#include <algorithm>
#include <print>

class Props {
public:
    explicit Props(int n) : n_{n}, pieces_{new int[n]{}} {}

    Props(const Props& original) : n_{original.n_}, pieces_{new int[original.n_]{}} {
        std::copy_n(original.pieces_, n_, pieces_);
    }

    Props& operator=(const Props& original) {
        if (this == &original) {
            return *this;
        }
        delete[] pieces_;
        n_ = original.n_;
        pieces_ = new int[n_]{};
        std::copy_n(original.pieces_, n_, pieces_);
        return *this;
    }

    ~Props() {
        delete[] pieces_;
    }

    void put(int i, int piece) {
        pieces_[i] = piece;
    }

    int get(int i) const {
        return pieces_[i];
    }

private:
    int n_;
    int* pieces_;
};

int main() {
    Props trunk{3};
    trunk.put(0, 7);
    trunk = trunk;
    std::println("trunk: {}", trunk.get(0));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-9.json","config":{"etiqueta":"a = a","idea":"A trunk assigned to itself. Watch where operator= leaves.","titulo":"Assigning to itself"}}
```

The question on line 13 is true, and `operator=` leaves without touching anything. Without it, line 16 would return `trunk`'s block, with the 7 inside, and line 18 would ask for a new one, full of zeros. And since `original` **is** `trunk`, line 19 would copy that new block onto itself. The program would print `trunk: 0`: the pieces would be lost, with no error and no warning. The question `this == &original` costs one comparison and prevents it.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| `b = a` with a block inside | Copies the pointer: two owners | Whatever `operator=` says (without one, it copies the pointer) | **Moves**: `a` can no longer be used |
| Really copying | A function written by hand | Copy constructor | `a.clone()`, if the type is `Clone` |
| If you haven't said how | — | Copies field by field, silently | Doesn't compile (E0599, without `clone`) |
| Forbidding copies | You can't | `= delete` | It's the normal state of things: leave out `Clone` |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Biology.** Life solved the problem of copying a long time ago. When a cell divides, all of its DNA is copied and each daughter cell keeps its own: a deep copy, equal at the start and independent afterward. If the two shared a single molecule, any damage to one would be damage to the other: the problem of the trunk with two owners.
- **History.** The rule of three has an author and a date: Marshall Cline gave it its name in 1991. With C++11, in 2011, came two more functions, the ones in chapter 9, and it became the rule of five. The rule of zero became popular in 2012, with an article by R. Martinho Fernandes that argued for writing none of them.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/propiedad","texto":"Assigning moves, and you ask for a real copy with `clone()`: nothing is copied behind your back."},
{"libro":"c","ruta":"/chapters/struct","texto":"Copying a `struct` copies its bytes, pointers included. With no constructors to fix it."},
{"libro":"python","ruta":"/chapters/lists-in-depth","texto":"Two names for the same list, and `copy` versus `deepcopy`."}
]}
```

## What is still missing

In section 5 there were seven copies, and five of them were useless: the temporary spotlights, which die at the end of their line, and the spotlights in the old block, which are thrown away after the relocation. Copying a trunk of a million pieces only to throw away the original an instant later is absurd. If the original isn't going to be used again, couldn't you **take** the trunk from it, instead of copying it?

## Exercises

1. **Independent.** With the `Actor` from section 1, what do these lines print? `Actor a{"Ana", {1}}; Actor b{a}; b.shows[0] = 5; std::println("{} {}", a.shows[0], b.shows[0]);`

2. **Copy or assignment?** Which of these lines calls the copy constructor and which one calls `operator=`? (a) `Props b{a};` (b) `Props c = a;` (c) `c = b;` (d) `check(a);`, with `check` by value.

3. **Fewer copies.** In the program from section 5, add `spotlights.reserve(3);` before the `push_back` calls. How many copies are left? And if, besides that, `check` receives `const Spotlight&`?

4. **What is missing?** A class has a destructor and a copy constructor, but no `operator=`. What does GCC warn about with `-Wall -Wextra` as soon as something is assigned? What happens when you run it?

5. **Down to zero.** This class stores names by hand: `class Cast { std::string* names_; int n_; … };`. Rewrite it with the rule of zero. Which functions disappear?

6. **Parentheses or braces.** How many elements does each one have, and what are they? (a) `std::vector<int> a(3);` (b) `std::vector<int> b{3};` (c) `std::vector<int> c(3, 7);` (d) `std::vector<int> d{3, 7};`

::::{div}
:class: afondo
7. **Without the question.** Explain, step by step, what would happen in `trunk = trunk` if `operator=` didn't have the `if (this == &original)`. Why isn't trying it once enough to know whether it's right?

8. **Copy and swap.** There is another way to write the assignment, which doesn't need the question: receive the original **by value** (a copy, made by the copy constructor) and swap the fields with it: `Props& operator=(Props copy) { std::swap(n_, copy.n_); std::swap(pieces_, copy.pieces_); return *this; }`. Why does it work? Who returns the old trunk? Does it work with `trunk = trunk`?
::::

## Answers

1. `1 5`. `b` has its own `vector`, with its own block.
2. (a) and (b): the copy constructor; (b) as well, even though it has an `=`, because `c` is born on that line. (c): `operator=`, because `c` already exists. (d): the copy constructor, to make the parameter.
3. With `reserve(3)` there are no relocations: 4 are left (the parameter, `first`, and temporaries 2 and 3). With `const Spotlight&` in `check`, 3.
4. `implicitly-declared … operator=(const …&) is deprecated` [-Wdeprecated-copy], and when you run it, `double free` and `SIGABRT` (plus a leak): it's section 3.
5. `class Cast { std::vector<std::string> names_; };`. The destructor, the copy constructor and `operator=` disappear, and so does `n_`: the `vector` knows the size.
6. (a) three zeros; (b) one 3; (c) three sevens; (d) two elements, 3 and 7.

::::{div}
:class: afondo
7. `delete[] pieces_` returns `trunk`'s block, with its pieces; `new int[n_]{}` asks for another, full of zeros, and `pieces_` now points to it. And since `original` **is** `trunk`, `original.pieces_` points to it too: `copy_n` copies the zeros onto themselves. The pieces are lost, with no error and no warning. Trying it once isn't enough: if you try `tour = trunk`, it works, and a trunk full of zeros looks the same before and after.
8. The parameter `copy` is already a complete copy, with its own block. After the swap, the object has the new block and `copy` has the old one. When `operator=` ends, `copy` dies, and **its destructor returns the old trunk**. With `trunk = trunk` it works: the copy is another trunk, equal but separate. It costs one extra copy in that rare case, and in exchange there is nothing to forget.
::::
