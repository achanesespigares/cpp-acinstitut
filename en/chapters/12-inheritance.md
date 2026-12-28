---
title: Inheritance and virtual
subtitle: The role each actor plays in their own way
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

The director doesn't say “turn on the 30-degree overhead spotlight”. She says “lights”, and each light does its own thing: the spotlight opens a narrow beam, the projector throws an image, the footlight shines from the floor. The director knows what a light is; each light knows what kind of light it is.

So far, each class in the book has gone its own way. A `Spotlight` and a `Projector` would be two classes with nothing in common, and a function that wanted to turn on both would need two versions.

## The question

How do you write just once what all lights have in common? And how do you write a program that turns on “a light” without knowing which one it is, and have each one turn on in its own way?

## The idea

Two pieces that arrive together:

- **Inheritance**: `class Spotlight : public Light` says that a spotlight **is** a light. It contains everything `Light` has, and adds its own. Wherever a `Light&` is asked for, a `Spotlight` will do.
- **`virtual`**: a function marked `virtual` in `Light` is chosen **at runtime**, according to what the object really is, not according to the name it is called by. Without `virtual`, the poster decides; with `virtual`, the actor decides.

## Building it

### 1 · What they have in common

Every light has a name. The spotlight also opens to a number of degrees:

:::{tip} Predict
`overhead` is a `Spotlight`. How many constructors are called when it's created, and in what order? And how many destructors?
:::

```cpp
#include <print>
#include <string>
#include <utility>

class Light {
public:
    explicit Light(std::string name) : name_{std::move(name)} {
        std::println("  light {} is born", name_);
    }

    ~Light() {
        std::println("  light {} dies", name_);
    }

    const std::string& name() const {
        return name_;
    }

private:
    std::string name_;
};

class Spotlight : public Light {
public:
    Spotlight(std::string name, int degrees) : Light{std::move(name)}, degrees_{degrees} {
        std::println("  the spotlight is born, open to {} degrees", degrees_);
    }

    ~Spotlight() {
        std::println("  the spotlight dies");
    }

    int degrees() const {
        return degrees_;
    }

private:
    int degrees_;
};

int main() {
    Spotlight overhead{"overhead", 30};
    std::println("{}: {} degrees", overhead.name(), overhead.degrees());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/12-herencia-1.json","config":{"etiqueta":"inheritance","idea":"Look at overhead in memory: inside it has Light's name_ and, after it, Spotlight's degrees_.","titulo":"A spotlight is a light","sso":true}}
```

Two constructors and two destructors, mirroring each other:

- **The `Light` part** is born first: `Spotlight`'s member initializer list starts with `Light{std::move(name)}`, which calls its constructor. Then `Spotlight`'s fields are born and its body runs.
- They die in reverse: first the body of `Spotlight`'s destructor, then the `Light` part. It's the rule of the fields from chapter 7: the first thing to be born is the last thing to die.

In memory, `overhead` is a single object: the light's `name_` and, after it, the spotlight's `degrees_`. `overhead.name()` works even though `Spotlight` doesn't define it: it **inherits** it. But `name_` is `private` to `Light`, and not even `Spotlight` itself can touch it; it can use only the `public` part of `Light`. There is a middle ground, `protected`, which lets in the classes that inherit and nobody else.

`std::move(name)` in the initializer list is chapter 9: the parameter `name` is already a copy that nobody is going to use again, so it's handed over instead of being copied once more.

### 2 · Without `virtual`, the poster decides

Now the spotlight turns on in its own way, and a function `test` turns on any light:

:::{tip} Predict
`test` receives a `const Light&`, and it is passed a `Spotlight`. Which sentence does it print?
:::

```cpp
#include <print>

class Light {
public:
    void turn_on() const {
        std::println("Some light or other turns on");
    }
};

class Spotlight : public Light {
public:
    void turn_on() const {
        std::println("The spotlight turns on, with a narrow beam");
    }
};

void test(const Light& light) {
    light.turn_on();
}

int main() {
    Spotlight overhead;
    overhead.turn_on();
    test(overhead);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/12-herencia-2.json","config":{"etiqueta":"without virtual","idea":"The two calls are on the same object. Look at which function runs in each one.","titulo":"The poster decides"}}
```

“Some light or other”. `test` only knows that it has a `Light&`, and without `virtual` the compiler decides **at compile time**, by looking at the poster: if the name is of type `Light`, it calls `Light::turn_on`. It doesn't matter that the object is a spotlight. `Spotlight`'s function doesn't replace `Light`'s: it **hides** it, and you see it only when the object is called by its spotlight name.

### 3 · With `virtual`, the actor decides

One word changes the result. And a second kind of light arrives:

:::{tip} Predict
What do the two calls to `test` print?
:::

```cpp
#include <print>

class Light {
public:
    virtual void turn_on() const {
        std::println("Some light or other turns on");
    }

    virtual ~Light() = default;
};

class Spotlight : public Light {
public:
    void turn_on() const override {
        std::println("The spotlight turns on, with a narrow beam");
    }
};

class Projector : public Light {
public:
    void turn_on() const override {
        std::println("The projector turns on, and out comes the image");
    }
};

void test(const Light& light) {
    light.turn_on();
}

int main() {
    Spotlight overhead;
    Projector backdrop;
    test(overhead);
    test(backdrop);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/12-herencia-3.json","config":{"etiqueta":"virtual","idea":"Line 27 is the same in both calls. Watch which function it jumps to each time.","titulo":"The actor decides"}}
```

The same line 27, `light.turn_on()`, jumps once to `Spotlight::turn_on` and once to `Projector::turn_on`. With `virtual`, the choice is made **at runtime**, by looking at the object. `test` doesn't know which lights exist; if someone writes a `Footlight` tomorrow, `test` will turn it on in its own way without a single line changing. This ability of one and the same call to do different things depending on the object is called **polymorphism**.

Three new words:

- `virtual` in the base class: “each child class can change this function”.
- `override` in the child: “this function changes one from the base”. It's optional, but it's worth its weight in gold: if the signature doesn't match, the compiler tells you. With `void turn_on() override` (without the `const`), GCC says *'void Spotlight::turn_on()' marked 'override', but does not override*. Without `override`, it would be a different function, which hides `Light`'s instead of replacing it; `-Wall` does at least warn that `Light`'s *was hidden*.
- `virtual ~Light() = default;`: the destructor is virtual too. Section 5 shows why you need it.

How much does it cost? `sizeof(Light)` goes from 1 byte to 8: each object carries a hidden pointer to its class's **table of virtual functions**, which is how it knows, at runtime, which `turn_on` is its own.

### 4 · A company of lights

With pointers with an owner (chapter 10) you can have a list of lights of different classes:

```cpp
#include <memory>
#include <print>
#include <vector>

class Light {
public:
    virtual void turn_on() const {
        std::println("Some light or other turns on");
    }

    virtual ~Light() = default;
};

class Spotlight : public Light {
public:
    void turn_on() const override {
        std::println("The spotlight turns on, with a narrow beam");
    }
};

class Projector : public Light {
public:
    void turn_on() const override {
        std::println("The projector turns on, and out comes the image");
    }
};

int main() {
    std::vector<std::unique_ptr<Light>> lights;
    lights.push_back(std::make_unique<Spotlight>());
    lights.push_back(std::make_unique<Projector>());
    lights.push_back(std::make_unique<Spotlight>());
    for (const auto& light : lights) {
        light->turn_on();
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/12-herencia-4.json","config":{"etiqueta":"vector of lights","idea":"The vector holds only pointers to Light. Look at which function runs on each pass of the for.","titulo":"Let there be lights"}}
```

The `vector` can't hold lights of different sizes one after another: it holds **pointers** to `Light`, all of them 8 bytes long, and each light lives in its own block on the heap. The `for` turns each one on without knowing which one it is. At the end, the `vector` dies, each `unique_ptr` destroys its light, and since the destructor is virtual, the light is destroyed whole, whether it's a spotlight or a projector.

### 5 · The virtual destructor

And if `Light` didn't have a virtual destructor? With a `Spotlight` that lets you know when it dies:

```cpp
struct Light {
    ~Light() { std::println("a Light dies"); }
};

struct Spotlight : Light {
    ~Spotlight() { std::println("a Spotlight dies"); }
};

std::unique_ptr<Light> light = std::make_unique<Spotlight>();
```

When `light` dies, only “a Light dies” is printed. The `unique_ptr<Light>` destroys what it thinks it has, a `Light`, and the spotlight part is never destroyed: if it had a `string` or a `vector`, its block would be lost. As far as the standard is concerned it's undefined behavior, and GCC doesn't warn in this case. It warns only if the class already has some virtual function and you do a `delete` by hand: *deleting object of polymorphic class type 'N' which has non-virtual destructor might cause undefined behavior* [-Wdelete-non-virtual-dtor].

The rule: **a class meant to be inherited from has a virtual destructor**. `virtual ~Light() = default;` is enough: the compiler writes it, and the only thing that changes is that it's chosen at runtime.

A curiosity: `std::shared_ptr<Light> light = std::make_shared<Spotlight>();` does destroy the whole spotlight, even without a virtual destructor, because the `shared_ptr` remembers from birth what it created. It's best not to rely on that.

### 6 · The light that doesn't exist

`Light::turn_on` prints “some light or other”, but in the theater there is no such thing. You can say that a function **has no** version in the base:

```cpp
class Light {
public:
    virtual void turn_on() const = 0;
    virtual ~Light() = default;
};
```

`= 0` makes it **pure virtual**, and `Light` becomes an **abstract** class: it describes what every light has to know how to do, but you can't create plain lights. `Light some_light;` doesn't compile: *cannot declare variable 'some_light' to be of abstract type 'Light'*, *because the following virtual functions are pure within 'Light'*. Each child class has to write its own `turn_on`, or it will be abstract too. It's a contract: “to be a light, you have to know how to turn on”.

::::{div}
:class: afondo

### 7 · The slice

And if `test` receives the light **by value**, without `&`?

```cpp
#include <print>

class Light {
public:
    virtual void turn_on() const {
        std::println("Some light or other turns on");
    }

    virtual ~Light() = default;
};

class Spotlight : public Light {
public:
    void turn_on() const override {
        std::println("The spotlight turns on, with a narrow beam");
    }
};

void test(Light light) {
    light.turn_on();
}

int main() {
    Spotlight overhead;
    test(overhead);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/12-herencia-5.json","config":{"etiqueta":"slicing","idea":"test receives a copy. Look at which class that copy belongs to.","titulo":"The photocopy of half an actor"}}
```

“Some light or other”, even though `turn_on` is virtual. The parameter `light` is a real `Light`, the size of a `Light`, and to make it, **only the `Light` part** of `overhead` is copied. The spotlight part is left out: it's sliced off, which is why this is called *slicing*. The copied object is no longer a spotlight, and `virtual` has nothing to choose from.

GCC doesn't warn. That's why the objects in a hierarchy are passed by reference or by pointer, never by value. Making the base abstract (section 6) prevents it altogether: a `Light` parameter by value no longer compiles.

### 8 · How `virtual` chooses

Each class with virtual functions has a **table** with the address of its version of each one: `Spotlight`'s points to `Spotlight::turn_on`; `Projector`'s points to `Projector::turn_on`. Each object carries, in its first 8 bytes, a hidden pointer to its class's table, which the constructor puts there. `light.turn_on()` is translated into: read that pointer, look up `turn_on`'s slot in the table and jump to that address.

That's two more memory reads than an ordinary call, and, unless the compiler can work out which class the object belongs to, it can no longer put the body of the function inside whoever calls it. Almost always it makes no difference; in a loop with millions of passes, you may notice it (chapter 25). It's the same trick you'd do by hand in C with a `struct` of function pointers, but written and checked by the compiler.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| What they have in common | One `struct` inside another | Inheritance: `class Spotlight : public Light` | No inheritance: a `trait` that each type implements |
| Choosing at runtime | Function pointers, by hand | `virtual` | `dyn Trait` |
| Choosing at compile time | The function you write | Without `virtual` (or templates, ch. 17) | Generics |
| A list of different things | Pointers to `void` and discipline | `std::vector<std::unique_ptr<Light>>` | `Vec<Box<dyn Light>>` |
| Forgetting the virtual destructor | — | Half destroyed, no warning | Can't happen: `Box<dyn …>` knows how to destroy what it holds |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Biology.** Taxonomy is inheritance: a wolf is a canid, a canid is a mammal, and every mammal breathes and nurses its young, each in its own way. The comparison has a useful limit: in biology you classify what already exists; in a program, a hierarchy is designed, and it's almost always best to keep it short.
- **History.** Classes, subclasses and **virtual** functions were born in Norway, in Simula 67, the work of Ole-Johan Dahl and Kristen Nygaard at the Norwegian Computing Center in Oslo. Stroustrup had programmed in Simula at Cambridge, and “C with Classes” was his attempt to have Simula's classes at the speed of C. Even the word `virtual` comes from there.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/traits","texto":"Rust has no inheritance: each type implements a `trait`, and `dyn` chooses at runtime, like `virtual`."},
{"libro":"python","ruta":"/chapters/classes-in-depth","texto":"In Python everything is virtual: the function that runs is always the object's own. And `super()` follows the MRO."}
]}
```

## What is still missing

A `Spotlight` knows how to turn on, but it doesn't know how to be added or compared. Why does `a + b` work with two `int`s and with two `std::string`s, but not with the `Color`s of two lights? Can a class of your own speak the same language as the built-in types, with `+`, `==` or `<<`?

## Exercises

1. **The order.** In section 1, what does the whole program print? What changes if `overhead` is created inside a pair of `{ }` before the last line?

2. **Which one runs?** With the classes from section 3, what does each line print? (a) `Spotlight f; f.turn_on();` (b) `Light& l = f; l.turn_on();` (c) `Light* p = &f; p->turn_on();` (d) `Light copy = f; copy.turn_on();`

3. **Without `override`.** In section 3, remove the `const` from `Projector`'s `turn_on`, and the `override` too. Does it compile? What does `test(backdrop)` print?

4. **A footlight.** Add a `Footlight` to section 4 that prints “The footlight turns on, from the floor”. How many lines change in `main`? And in `Light`?

5. **Abstract.** With the abstract `Light` from section 6, do these compile? (a) `Spotlight f;` (b) `Light l;` (c) `std::unique_ptr<Light> p = std::make_unique<Spotlight>();` (d) `void test(Light light) { light.turn_on(); }`

6. **“Is a”?** Before inheriting, you ask “**is** a B an A?”. Does it make sense to inherit in these cases? (a) `Spotlight` from `Light`. (b) `Theater` from `Hall`. (c) `Square` from `Rectangle`, if a rectangle can change its width without changing its height.

::::{div}
:class: afondo
7. **The size.** What do `sizeof(Light)` and `sizeof(Spotlight)` give in section 2? And in section 3? Why does a `Spotlight` from section 1 take up more than its `Light`?

8. **Half destroyed.** In section 5, what would be printed if `Spotlight` had a field `std::vector<int> degrees_{30, 45};`? What would AddressSanitizer say at the end (chapter 11)?
::::

## Answers

1. `  light overhead is born`, `  the spotlight is born, open to 30 degrees`, `overhead: 30 degrees`, `  the spotlight dies`, `  light overhead dies`. Inside a pair of `{ }`, the two deaths would be printed when they close, before the line after them.
2. (a) the spotlight. (b) the spotlight: `virtual` looks at the object. (c) the spotlight: with a pointer it's the same. (d) “some light or other”: `copy` is a sliced `Light` (section 7).
3. It compiles, but `-Wall` warns: *'virtual void Light::turn_on() const' was hidden* [-Woverloaded-virtual=]. Without `const`, it's a different function that hides `Light`'s without replacing it, and `test(backdrop)` prints “Some light or other turns on”. With `override`, it would be an error, not a warning.
4. One new class and one line in `main`: `lights.push_back(std::make_unique<Footlight>());`. In `Light`, none; in the `for`, none.
5. (a) yes, because `Spotlight` writes `turn_on`. (b) no: abstract class. (c) yes: the object is a `Spotlight`, only the pointer is to a `Light`. (d) no: *cannot declare parameter 'light' to be of abstract type 'Light'*; a parameter by value would have to create a `Light`.
6. (a) yes. (b) no: a theater **has** halls, it **isn't** a hall; you use a field (chapter 7). (c) It's the classic trap: if a rectangle's width can be changed on its own, a square can't do that without ceasing to be a square, so it **isn't** that kind of rectangle. Better not to inherit.

::::{div}
:class: afondo
7. Section 2: 1 and 1 (a class with no fields takes up 1 byte, so that two objects don't have the same address). Section 3: 8 and 8, the pointer to the table. In section 1, a `Spotlight` is its `Light` (32 bytes for the `string`) plus its `int` and the padding: 40.
8. Only “a Light dies”: `Spotlight`'s destructor isn't called and its `vector` doesn't return its block. AddressSanitizer stops earlier, at the `delete` itself: *new-delete-type-mismatch*, because a block that was asked for with the size of a `Spotlight` is being returned with the size of a `Light`.
::::
