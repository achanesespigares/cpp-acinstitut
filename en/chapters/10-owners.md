---
title: Pointers with an owner
subtitle: The person in charge of the trunk
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

In a serious company, each trunk has **one person in charge**, with their name on the label. When that person leaves, they return the trunk. If the trunk goes to another production, the name on the label changes. Nobody else has to remember anything.

In chapters 7, 8 and 9, `Props` did that job by hand: a destructor that returned the block, a move constructor that took the address and emptied the original, an assignment that returned its own block before taking someone else's. Five functions that are repeated in every class that holds a block, and one forgotten `nullptr` is enough for the `double free`.

## The question

Can you write “being the owner of a block” **just once**, and use it as a field, so that the class goes back to the rule of zero?

## The idea

Yes: it is a **pointer with an owner** (a *smart pointer*), a small object that holds an address and that, when it dies, returns what it points to. The library comes with three, in `<memory>`:

- `std::unique_ptr`: **a single owner**. It isn't copied; it's moved. When it dies, it returns the block.
- `std::shared_ptr`: **several owners** and a counter. The last one to leave returns the block.
- `std::weak_ptr`: a note with the address of something that belongs to a `shared_ptr`. It **doesn't count** as an owner.

And a rule for asking for the block: `std::make_unique` and `std::make_shared`, instead of `new`.

## Building it

### 1 · The person in charge of the trunk

`Props` replaces its `int*` with a `std::unique_ptr<int[]>`, and loses its destructor:

:::{tip} Predict
The class has no destructor. Who returns the block at the end?
:::

```cpp
#include <memory>
#include <print>

class Props {
public:
    explicit Props(int n) : n_{n}, pieces_{std::make_unique<int[]>(n)} {}

    void put(int i, int piece) {
        pieces_[i] = piece;
    }

    int get(int i) const {
        return pieces_[i];
    }

private:
    int n_;
    std::unique_ptr<int[]> pieces_;
};

int main() {
    Props trunk{3};
    trunk.put(0, 7);
    for (int i = 0; i < 3; ++i) {
        std::println("piece {}: {}", i, trunk.get(i));
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/10-duenos-1.json","config":{"etiqueta":"unique_ptr","idea":"The class has no destructor, and even so the block is freed at the end. Look at the last step.","titulo":"The person in charge"}}
```

The one in charge is the field `pieces_`. When `trunk` dies, the compiler destroys its fields, and `unique_ptr`'s destructor does the `delete[]`. What we wrote by hand in chapter 7 is now done by a field.

Two details about the code:

- `std::make_unique<int[]>(n)` asks for room for `n` integers **set to zero**, like the `new int[n]{}` in chapter 8. It dates from C++14; in C++11 they forgot it.
- `pieces_[i]` is used just as with the pointer: a `unique_ptr<int[]>` knows how to index.

And it costs nothing: a `std::unique_ptr<int>` takes up 8 bytes, the same as an `int*`. It's the same pointer, with a destructor.

### 2 · It is moved, not copied

A `unique_ptr` can't be copied: two copies would be two owners, the `double free` from chapter 7. It can be **moved**, and the original is left empty. So `Props`, with no extra code, moves correctly and can't be copied:

```cpp
#include <memory>
#include <print>
#include <utility>

class Props {
public:
    explicit Props(int n) : n_{n}, pieces_{std::make_unique<int[]>(n)} {}

    void put(int i, int piece) {
        pieces_[i] = piece;
    }

    int get(int i) const {
        return pieces_[i];
    }

    bool full() const {
        return pieces_ != nullptr;
    }

private:
    int n_;
    std::unique_ptr<int[]> pieces_;
};

int main() {
    Props trunk{3};
    trunk.put(0, 7);
    Props tour{std::move(trunk)};
    std::println("does trunk have a trunk? {}", trunk.full());
    std::println("tour: {}", tour.get(0));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/10-duenos-2.json","config":{"etiqueta":"moving","idea":"The compiler writes the move constructor: it moves each field. See what happens to trunk.pieces_.","titulo":"The name on the label changes"}}
```

The compiler writes the move constructor, which moves field by field, and `unique_ptr` knows how to move: `tour.pieces_` takes the block and `trunk.pieces_` is left as `nullptr`. In the end, a single block and a single `delete[]`.

And copying? `Props other{tour};` doesn't compile, and GCC explains why in two lines: *use of deleted function 'Props::Props(const Props&)'*, which *is implicitly deleted because the default definition would be ill-formed*. In other words: the compiler can't write the copy of `Props` because it doesn't know how to copy its field `pieces_`. The error comes when you compile, not when you run.

If a trunk has to be able to be copied, the `std::vector` from chapter 8 is still a better field: it can be copied and moved. `unique_ptr` is for what must **not** be copied.

### 3 · Handing over and lending

A `unique_ptr` can also be the owner of **one object**. `Spotlight` lets you know when it goes off, so you can see who destroys it:

:::{tip} Predict
In what order are “Installing spotlight 5”, “spotlight 5 goes off” and “End of main” printed?
:::

```cpp
#include <memory>
#include <print>
#include <utility>

class Spotlight {
public:
    explicit Spotlight(int n) : n_{n} {}

    ~Spotlight() {
        std::println("  spotlight {} goes off", n_);
    }

    int number() const {
        return n_;
    }

private:
    int n_;
};

void check(const Spotlight& f) {
    std::println("Checking spotlight {}", f.number());
}

void install(std::unique_ptr<Spotlight> f) {
    std::println("Installing spotlight {}", f->number());
}

int main() {
    auto spotlight = std::make_unique<Spotlight>(5);
    check(*spotlight);
    install(std::move(spotlight));
    std::println("Any spotlight left? {}", spotlight != nullptr);
    std::println("End of main");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/10-duenos-3.json","config":{"etiqueta":"handing over and lending","idea":"check receives the spotlight on loan; install keeps it. Watch when it goes off.","titulo":"The spotlight that changes owner"}}
```

Two ways of passing something that has an owner:

- **Lending**: `check(const Spotlight& f)`. The function looks at the spotlight, but the owner is still `spotlight`. You pass it `*spotlight`, the object pointed to. Lending says nothing about who returns it.
- **Handing over**: `install(std::unique_ptr<Spotlight> f)`. The parameter is a `unique_ptr` by value: a new owner. To give it yours, you have to move it, with permission, as in chapter 9. From that moment on, `f` is in charge, and when `install` ends and `f` dies, **the spotlight goes off right there**, on that same line, before `main` goes on to the next one.

The function's signature states the deal: with `const Spotlight&` or `Spotlight*`, “you can borrow it”; with `std::unique_ptr<Spotlight>`, “it's yours”. Whoever reads `install(std::move(spotlight))` knows, without opening `install`, that `spotlight` is left empty.

`f->number()` is the same as `(*f).number()`: the arrow goes to the object pointed to and uses its function, as in C.

### 4 · The company's trunk

Sometimes an object has no natural owner. The main spotlight is used by two productions, and it has to stay on as long as one of them is left. That's what `std::shared_ptr` is for, with a **counter of owners**:

:::{tip} Predict
Which three numbers does `use_count` give? When does the spotlight go off?
:::

```cpp
#include <memory>
#include <print>

class Spotlight {
public:
    explicit Spotlight(int n) : n_{n} {}

    ~Spotlight() {
        std::println("  spotlight {} goes off", n_);
    }

private:
    int n_;
};

int main() {
    auto main_light = std::make_shared<Spotlight>(1);
    std::println("owners: {}", main_light.use_count());
    {
        auto tour = main_light;
        std::println("owners: {}", main_light.use_count());
    }
    std::println("owners: {}", main_light.use_count());
    std::println("End of main");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/10-duenos-4.json","config":{"etiqueta":"shared_ptr","idea":"Copying a shared_ptr doesn't copy the spotlight: it adds an owner. Look at the counter on the way into the { } and on the way out.","titulo":"Two owners, one spotlight"}}
```

At birth, `main_light` is the only owner: 1. `auto tour = main_light;` **does** copy, but it copies the pointer, not the spotlight, and the counter goes up to 2. When the `{ }` close, `tour` dies and the counter goes down to 1. The spotlight doesn't go off until the last owner dies, `main_light`, at the end of `main`: “End of main” is printed before “spotlight 1 goes off”.

That has a price:

- A `std::shared_ptr<int>` takes up **16 bytes**: the address of the object and that of the counter.
- The counter lives on the heap. `make_shared` asks for **a single block** for the counter and the object together; with `new` there would be two.
- Each copy and each death changes the counter, carefully, in case there are several threads (chapter 23).

That's why the order of preference is: an ordinary object, if possible; a `unique_ptr`, if you need the heap; a `shared_ptr`, only if there really are several owners.

::::{div}
:class: afondo

### 5 · Two trunks, each with the other's key inside

The counter has a blind spot. These two nodes point to each other with `shared_ptr`:

```cpp
#include <memory>
#include <print>

struct Node {
    int n;
    std::shared_ptr<Node> other;

    ~Node() {
        std::println("node {} dies", n);
    }
};

int main() {
    auto a = std::make_shared<Node>(1);
    auto b = std::make_shared<Node>(2);
    a->other = b;
    b->other = a;
    std::println("End of main");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/10-duenos-5.json","config":{"etiqueta":"cycle","idea":"At the end of main, a and b die. Does any counter reach zero?","titulo":"A cycle"}}
```

Neither node dies. When `main` ends, `a` and `b` disappear and each counter goes down from 2 to 1, but not to 0: each node still has an owner, **the other node**. They're two locked trunks, each with the other's key inside. Nobody can open them or return them. The last step confirms it: 2 blocks are left on the heap without being freed.

The way out is for one of the two not to be an owner. If `other` were a `std::weak_ptr<Node>`, the note with the address wouldn't count, the counters would reach 0 and both nodes would die. To use a `weak_ptr` you have to ask it for a real owner with `.lock()`, which gives an empty `shared_ptr` if the object has already died.

### 6 · `get()`: looking without being the owner

`p.get()` gives the address held by a pointer with an owner, as an ordinary `Spotlight*`. It's useful for lending to a function that asks for a C pointer. But it's only an address: if the owner dies, the address is still there and no longer points to anything alive.

```cpp
Spotlight* borrowed = nullptr;
{
    auto spotlight = std::make_unique<Spotlight>(5);
    borrowed = spotlight.get();
}
// here, borrowed points to a spotlight that has already gone off
```

Using `borrowed` after the `}` is undefined behavior: talking to an actor who has already left. It's the entire subject of chapter 11.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| A single owner of the block | A pointer and discipline | `std::unique_ptr` | `Box` |
| Copying the only owner | Copies the pointer: two owners | Doesn't compile (*use of deleted function*) | It is moved (if you use the original, E0382) |
| Several owners, with a counter | By hand | `std::shared_ptr` | `Rc` (and `Arc` across threads) |
| A note that doesn't count | — | `std::weak_ptr` | `Weak` |
| A cycle of owners | — | Leak | Leak |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Economics.** A cooperative with several members isn't dissolved just because one leaves: it's dissolved when the last one does. That's `shared_ptr`'s counter. And if two companies own each other, with nobody else outside, neither ever closes down by itself: the cycle of the nodes.
- **History.** C++'s first pointer with an owner, `auto_ptr`, dates from 1998, when moving didn't exist yet. To “hand over”, **copying** an `auto_ptr` emptied the original, on the sly, and that made it useless inside a `vector`. C++11 marked it as deprecated and brought in `unique_ptr`, which really moves; C++17 removed it. `make_unique` arrived in 2014, to make up for an oversight: `make_shared` already existed and its partner didn't.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/box","texto":"`Box` is the single owner of something on the heap, and `Rc` is the one for several owners, with a counter at the door."},
{"libro":"c","ruta":"/chapters/malloc","texto":"No pointers with an owner: each `malloc` waits for its `free`, and nobody watches over it."}
]}
```

## What is still missing

Section 6 left a loose end: a borrowed address that outlives its owner. With `get()`, with a `Spotlight*`, with a `Spotlight&` reference kept in a field, with a reference to a local variable returned by a function… The compiler accepts them all, and all of them can end up pointing to an actor who has already left. How do you recognize those references that outlive their owner? And what does the compiler do to warn you, when it can?

## Exercises

1. **Who returns it?** In section 1, at which step and by which function is the block freed? What would you have to write if `pieces_` were an `int*`?

2. **Zeros.** What does the program in section 1 print? And if you replaced `std::make_unique<int[]>(n)` with `std::unique_ptr<int[]>{new int[n]}`?

3. **Does it compile?** Which of these lines compile? (a) `auto p = std::make_unique<int>(7); auto q = p;` (b) `auto q = std::move(p);` (c) `auto s = std::make_shared<int>(7); auto t = s;` (d) `std::unique_ptr<int> u = s;`

4. **The order.** Write out the complete output of section 3. Does anything change if `install` receives `const Spotlight&` and you pass it `*spotlight`?

5. **Counting owners.** `auto a = std::make_shared<int>(1); auto b = a; auto c = b; b.reset();` What is `a.use_count()`? (`reset()` lets go of the object: the pointer is left empty.)

6. **Which one?** Choose `std::unique_ptr`, `std::shared_ptr` or no pointer at all: (a) the pieces of a trunk that isn't copied; (b) a list of exam grades; (c) a texture shared by ten characters in a game, which has to be deleted when none of them is left.

::::{div}
:class: afondo
7. **The trunk that says 3.** In section 2, add `int size() const { return n_; }` and print `trunk.size()` after moving it. GCC prints 3, even though `trunk` no longer has any pieces. Why? How would you fix it without giving up the rule of zero?

8. **Breaking the cycle.** In section 5, change `std::shared_ptr<Node> other` to `std::weak_ptr<Node> other`. What does it print now? And what would `a->other.lock()` give after `b` dies?
::::

## Answers

1. At the end of `main`, `trunk` dies; the compiler calls `Props`'s destructor, which it writes itself, and this calls the destructor of `pieces_`, which does the `delete[]`. With an `int*` you'd need the five functions of the rule of five, or at least the destructor and to forbid the copy.
2. `piece 0: 7`, `piece 1: 0` and `piece 2: 0`. With `new int[n]` without braces, pieces 1 and 2 aren't set to zero: reading them is undefined behavior. `make_unique` prevents that slip too.
3. Not (a): *use of deleted function 'std::unique_ptr<…>::unique_ptr(const std::unique_ptr<…>&)'*. (b) does, and `p` is left empty. (c) does: two owners, counter 2. Not (d): *conversion from 'std::shared_ptr<int>' to non-scalar type 'std::unique_ptr<int>' requested*. A `shared_ptr` can't become a single owner: there could be more owners.
4. `Checking spotlight 5`, `Installing spotlight 5`, `  spotlight 5 goes off`, `Any spotlight left? false`, `End of main`. With `const Spotlight&`, `install` would only borrow it: you wouldn't need `std::move`, the spotlight wouldn't go off when `install` ends and there would be a spotlight left: it would go off at the end of `main`, after “End of main”.
5. 2: `a` and `c`.
6. (a) `std::unique_ptr` (or, if it ever has to be copied, `std::vector`). (b) None: a `std::vector<double>`. (c) `std::shared_ptr`: several owners, and nobody knows which one will be the last.

::::{div}
:class: afondo
7. The move that the compiler writes moves each field, and **moving an `int` is copying it**: `n_` is still 3. The object that was moved from is valid, but not consistent. Fixes without writing special functions: remove `n_` and keep the pieces in a `std::vector<int>`, which knows its size and is emptied when it's moved; or work out the size in some other way. The other way out is to write the move constructor and leave `n_` at 0, as in chapter 9, and then it's no longer the rule of zero.
8. `End of main`, and then `node 2 dies` and `node 1 dies`: the counters reach 0 in the order in which `b` and `a` die. `lock()` on a `weak_ptr` whose object has died gives an empty `shared_ptr`.
::::
