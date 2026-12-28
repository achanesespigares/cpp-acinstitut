---
title: Being born and dying
subtitle: The destructor
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

When the performance is over, every hall in the theater closes in the same way: the spotlights are turned off, the dressing room key is handed back, the props are put away in the storeroom. If someone forgets one day, in the morning the theater still has its lights on and a dressing room with no key.

In a good theater nobody has to remember. Closing is part of each hall's job, just like opening.

## The question

In chapter 6, the constructor guaranteed that an object is born right. Is there anything that guarantees that it **dies** right? And when exactly does an object die?

## The idea

The **destructor** is an object's last function. You write it like the constructor, with a tilde in front: `~Hall()`. It receives nothing, it returns nothing and **nobody calls it**: it runs by itself, at the exact moment when the object leaves the stage.

And that moment is written in the program, in plain sight:

- A variable dies when the `{ }` it was born in close.
- Several variables in the same braces die **in the reverse** of the order in which they were born: the last one in is the first one out.
- A temporary, with no name, dies at the end of the line.

That way, whatever is taken at birth is given back at death. Always.

## Building it

### 1 · Lights on and lights off

:::{tip} Predict
In what order are the six lines printed?
:::

```cpp
#include <print>
#include <string>

class Hall {
public:
    explicit Hall(std::string name) : name_{name} {
        std::println("{}: lights on", name_);
    }

    ~Hall() {
        std::println("{}: lights off", name_);
    }

private:
    std::string name_;
};

int main() {
    Hall big{"Big"};
    {
        Hall studio{"Studio"};
        std::println("Performance in the studio");
    }
    std::println("Performance in the big hall");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-1.json","config":{"etiqueta":"destructor","idea":"Look at line 23: when that brace closes, studio leaves the stage, and nobody has written any call.","titulo":"Two halls","sso":true}}
```

`main` doesn't call `~Hall` anywhere, and it runs twice. The first time, on reaching the brace on line 23, which closes the studio's scene. The second, when `main` ends, for the big hall.

The studio is born later and dies earlier. It's the stack: the last thing in is the first thing out. And it makes sense: something that is born later may depend on what came before, so it has to go first.

### 2 · A `vector` of halls

When a `vector` dies, all its elements die. In what order?

```cpp
#include <print>
#include <string>
#include <vector>

class Hall {
public:
    explicit Hall(std::string name) : name_{name} {}

    ~Hall() {
        std::println("{}: lights off", name_);
    }

private:
    std::string name_;
};

int main() {
    std::vector<Hall> halls;
    halls.reserve(3);
    halls.emplace_back("A");
    halls.emplace_back("B");
    halls.emplace_back("C");
    std::println("The theater closes");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-2.json","config":{"etiqueta":"vector","idea":"At the end of main, the vector takes the three halls on the heap down with it.","titulo":"Three halls in a vector"}}
```

`emplace_back("A")` builds the hall **directly inside** the `vector`, without making a separate hall and copying it. The `reserve` from chapter 5 avoids relocations, which here would move halls from one block to another.

When `halls` dies, its destructor calls the one of each `Hall` and then returns the block. Here they die in order: A, B and C. Careful: that is decided by the library, not by the language. The standard doesn't promise in what order the elements of a `vector` die, so don't write anything that depends on that order.

### 3 · A temporary

An object with no name, created to be used once:

```cpp
#include <print>
#include <string>

class Hall {
public:
    explicit Hall(std::string name) : name_{name} {}

    ~Hall() {
        std::println("{}: lights off", name_);
    }

    void rehearse() const {
        std::println("{}: rehearsal", name_);
    }

private:
    std::string name_;
};

int main() {
    Hall{"Test"}.rehearse();
    std::println("Next line");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-3.json","config":{"etiqueta":"temporary","idea":"The hall on line 21 has no name. Will it still be alive on line 22?","titulo":"A hall for a moment"}}
```

`Hall{"Test"}` creates a hall that isn't stored in any variable. It lives just long enough for `rehearse` to be called on it, and it dies **at the end of the line**, at the semicolon. When “Next line” arrives, it has already turned off its lights.

It's what happened in chapter 6 with `announce(200)`: the temporary hall died as soon as `announce` returned.

### 4 · A theater with halls inside

An object can have objects as fields. Which is born first, the theater or its halls? And which dies first?

:::{tip} Predict
On a piece of paper, write the six lines in the order you think they'll come.
:::

```cpp
#include <print>
#include <string>

class Hall {
public:
    explicit Hall(std::string name) : name_{name} {
        std::println("{}: lights on", name_);
    }

    ~Hall() {
        std::println("{}: lights off", name_);
    }

private:
    std::string name_;
};

class Theater {
public:
    Theater() : big_{"Big"}, studio_{"Studio"} {
        std::println("The theater opens");
    }

    ~Theater() {
        std::println("The theater closes");
    }

private:
    Hall big_;
    Hall studio_;
};

int main() {
    Theater liceu;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-4.json","config":{"etiqueta":"fields","idea":"Follow the constructors and the destructors: they mirror each other.","titulo":"The theater and its halls","sso":true}}
```

At birth, first the fields, in the order in which they are **declared**, and then the body of the constructor. When the theater opens, its halls already exist.

At death, exactly the reverse: first the body of the destructor, with the halls still alive, and then the fields, from last to first. When the theater says it's closing, it can still use its halls.

The order of the initializer list doesn't count: the order of the declaration is the one that rules. If you write them in a different order, GCC warns you with `-Wall`: you'll see it in exercise 6.

### 5 · The dressing room key

This is the most important idea in the chapter. A dressing room that takes a key when it's born and gives it back when it dies:

```cpp
#include <print>

class DressingRoom {
public:
    explicit DressingRoom(int& keys) : keys_{keys} {
        keys_ -= 1;
    }

    ~DressingRoom() {
        keys_ += 1;
    }

private:
    int& keys_;
};

void perform(int& keys, bool canceled) {
    DressingRoom mine{keys};
    if (canceled) {
        return;
    }
    std::println("{} keys left", keys);
}

int main() {
    int keys{3};
    perform(keys, false);
    perform(keys, true);
    std::println("At the end, {} keys", keys);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-5.json","config":{"etiqueta":"RAII","idea":"The second performance leaves early because of the return. See whether the key comes back.","titulo":"Keys"}}
```

`keys_` is a reference: the dressing room doesn't hold a copy of the number of keys, but another name for the variable in `main`. When it's born, it takes one; when it dies, it gives it back.

What matters is in the second call. `perform` leaves halfway through, with the `return` on line 20, and **the key comes back all the same**. It makes no difference how you leave the braces: through the end, through a `return` or, in chapter 15, through an exception. The destructor always runs.

This way of working has a name: **RAII**, *resource acquisition is initialization*. The resource can be a key, a block on the heap, an open file or a connection: it's taken in the constructor and released in the destructor. It's what the `vector` and the `string` do with their block. It is, probably, the most important idea in C++.

::::{div}
:class: afondo
### 6 · A trunk that nobody returns

`new` asks the heap for a block by hand; `delete` returns it. `new int[n]{}` asks for room for `n` integers, set to zero. This class asks for a trunk for the props… and has no destructor:

```cpp
#include <print>

class Props {
public:
    explicit Props(int n) : pieces_{new int[n]{}} {}

private:
    int* pieces_;
};

int main() {
    Props trunk{4};
    std::println("The trunk has room for 4 pieces");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-6.json","config":{"etiqueta":"leak","idea":"It compiles with no warnings. Look at the heap when main ends.","titulo":"A forgotten trunk"}}
```

`pieces_` is a **pointer**: it holds the address of the block. When `trunk` dies, the pointer dies, but not what it points to. The block stays on the heap and nobody can return it, because nobody knows where it is anymore. It is a **memory leak**. Here nothing happens, because the program ends and the system cleans everything up; in a program that runs for days, a leak in a loop eats up memory little by little.

### 7 · The trunk, with its destructor

```cpp
#include <print>

class Props {
public:
    explicit Props(int n) : pieces_{new int[n]{}} {}

    ~Props() {
        delete[] pieces_;
    }

private:
    int* pieces_;
};

int main() {
    Props trunk{4};
    std::println("The trunk has room for 4 pieces");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-7.json","config":{"etiqueta":"new and delete","idea":"The same class, with a few more lines.","titulo":"A trunk that goes back to the storeroom"}}
```

With `delete[]` in the destructor, the block goes back to the storeroom when `trunk` leaves the stage. It's RAII again, done by hand. And you almost never need it: a `std::vector<int>` does exactly this, and does it better. In chapter 10 you'll see the modern way to have an object on the heap with an owner that returns it by itself.

### 8 · Two owners for one trunk

And now, a problem this chapter doesn't know how to solve. What happens when you copy a `Props`?

```cpp
#include <print>

class Props {
public:
    explicit Props(int n) : pieces_{new int[n]{}} {}

    ~Props() {
        delete[] pieces_;
    }

private:
    int* pieces_;
};

int main() {
    Props trunk{4};
    Props other{trunk};
    std::println("Two trunks");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-8.json","config":{"etiqueta":"it stops","idea":"How many blocks are on the heap after line 17? How many should there be?","titulo":"Two trunks, one block","notas":{"5":"Look: other doesn't have a trunk of its own. Its pieces_ points to the same block 1 as trunk's.","10":"trunk tries to return block 1, which other had already returned: it's a double free."}}}
```

It compiles with no warnings, and at the end it stops: `free(): double free detected`, the same block has been returned **twice**.

Copying an object, unless you say otherwise, copies its fields one by one. `pieces_` is an address, so `other` receives **the same address**: there is a single trunk and two objects that believe it's theirs. When `main` ends, `other` dies and returns the block; then `trunk` dies and returns it again. The library detects it and aborts. At other times it doesn't detect it, and the disaster comes later and somewhere else.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Cleaning up at the end | You, with `free`, at every way out | The destructor, by itself | `Drop`, by itself |
| When? | When you write it | When the `{ }` close, in reverse | When the `{ }` close, in reverse |
| Leaving early with `return` | You have to clean up before every `return` | It cleans up all the same | It cleans up all the same |
| Copying something with a block | You copy the address: two owners | You copy the address: two owners (ch. 8) | Doesn't compile without saying how to copy (`Clone`) |
| Freeing twice | `double free` | `double free` | It can't be written |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Physics.** A dressing room that takes a key and gives it back is a **conservation law**: the total number of keys, the ones the caretaker has plus the ones the dressing rooms have, never changes. The constructor and the destructor are the way in and the way out of a closed system. If both are done properly, the count balances, whichever way you leave, just like the energy of an isolated system. A memory leak is, literally, a leak: something that leaves the system and doesn't come back.
- **History.** The technique was born between 1984 and 1989, mainly in the hands of Bjarne Stroustrup and Andrew Koenig, while they were designing C++'s exceptions: resources had to be given back even if an error jumped out in the middle of a function. The name, RAII, is Stroustrup's. Today other languages use it too, such as Ada and Rust.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/chapters/malloc","texto":"Without destructors: each `malloc` asks for its `free`, at every way out. And the same `double free`."},
{"libro":"rust","ruta":"/capitulos/propiedad","texto":"Each value has an owner, and when the braces close it is released by itself. Copying isn't free of charge: you have to ask for it."},
{"libro":"c","ruta":"/chapters/sanitizers","texto":"How to hunt down the leaks and the `double free` errors you can't see at a glance."}
]}
```

## What is still missing

Copying a `Props` copies the address of the trunk, not the trunk. But copying a `std::vector` makes a new block with everything inside: you saw it in chapter 5, with the `string` that was passed by value. The `vector` knows how to really copy itself. How do you teach a class of ours what it means to **be copied**?

## Exercises

1. **The order.** What does this program print, with the `Hall` from section 1?

   ```text
   int main() {
       Hall a{"A"};
       Hall b{"B"};
       {
           Hall c{"C"};
       }
       Hall d{"D"};
   }
   ```

2. **A function.** Write a function `void show()` that creates a `Hall` called “Show”. Call it twice from `main`. How many times do the lights go on and off?

3. **Spotlights in a loop.** Write a class `Spotlight` that prints `on n` when it's born and `off n` when it dies. What does `for (int i{1}; i <= 3; ++i) { Spotlight f{i}; }` print?

4. **Stack or vector?** Three halls A, B and C, created in that order as variables in `main`, die in one order. The same three inside a `vector`, in another. Which ones?

5. **The forgotten key.** With the `DressingRoom` from section 5, someone writes `DressingRoom{keys};` instead of `DressingRoom mine{keys};`. How many keys are there right after that? Why is it such a treacherous mistake?

6. **Out of order.** In the `Theater` from section 4, write the initializer list the other way around: `: studio_{"Studio"}, big_{"Big"}`. Does the order in which they're born change? What does GCC say?

::::{div}
:class: afondo
7. **Assigning.** With the `Props` from section 7, what happens with `Props a{4}; Props b{2}; b = a;`? There are two problems, not one.

8. **No copying.** Add the line `Props(const Props&) = delete;` to `Props` and compile the program from section 8. What does GCC say? Why is it better than the `double free`?
::::

## Answers

1. `A`, `B` and `C` turn their lights on; `C` turns them off when its braces close; `D` turns them on; and when `main` ends, `D`, `B` and `A` turn them off, in the reverse of the order in which they were born.
2. Twice each, alternating: on, off, on, off. Each call creates its hall and destroys it on the way back.
3. `on 1`, `off 1`, `on 2`, `off 2`, `on 3`, `off 3`. The braces of the `for` close on each pass, so each spotlight dies before the next one is born.
4. As variables in `main`: C, B, A. In the `vector`, with GCC: A, B, C (and the language doesn't promise it).
5. There are 3 left. `DressingRoom{keys}` is a temporary: it takes the key and gives it back at the very same semicolon. It's treacherous because it compiles with no warnings and looks right: the dressing room that was supposed to last the whole function lasts one line. The same mistake with the locks used by threads (chapter 23) leaves a door open.
6. It doesn't change: `big_` is born and then `studio_`, in the order of the declaration. GCC warns: `'Theater::studio_' will be initialized after 'Hall Theater::big_'` [-Wreorder].

::::{div}
:class: afondo
7. `b = a` copies the pointer: `b` now points to `a`'s block. The block of 2 that `b` had is lost, a leak, and when `main` ends the block of 4 is freed twice: `double free` and `SIGABRT`.
8. `error: use of deleted function 'Props::Props(const Props&)'`. It's better because the error shows up **in rehearsal**, on the line with the copy, and not during the performance, at the end and far from where it was made. It's the same message you get when you copy a `unique_ptr`: you'll see it in chapter 10.
::::
