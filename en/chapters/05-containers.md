---
title: vector and string
subtitle: A cast that grows
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

The play has thirty actors. With what we know so far, that would be thirty variables: `actor1`, `actor2`, `actor3`… To print them all, thirty `println`. And if an actress joins the cast tomorrow, you'd have to change the program.

In the theater nobody does it that way. There is **one list**, the cast list, which is read from top to bottom and to which a name is added when needed. And then there's the title of the play, which is a list too: a list of letters.

## The question

How do you store many things in a single variable if you don't know how many there will be? And where do they fit, if each variable takes up a fixed number of bytes on the stack?

## The idea

A variable on the stack has a fixed size, decided in rehearsal. So a list that grows **can't live on the stack**. It lives somewhere else in memory, the **heap**: the theater's storeroom, where you keep the things that might take up any amount of room.

- On the stack there is a **card** of a fixed size: where the block is in the storeroom, how many things there are and how many there is room for.
- On the heap is the block with the things, one after another.
- When the variable leaves the stage, it returns the block to the storeroom. **Without anyone asking.**

`std::vector` is that list for any type. `std::string` is the one for letters.

## Building it

### 1 · A `vector`

The tickets sold each night last week:

:::{tip} Predict
`tickets` holds three numbers. How many bytes will it take up on the stack? And on the heap?
:::

```cpp
#include <print>
#include <vector>

int main() {
    const std::vector<int> tickets{120, 95, 140};
    std::println("{} nights", tickets.size());
    std::println("The second night: {}", tickets[1]);
    int total{0};
    for (const int n : tickets) {
        total += n;
    }
    std::println("In total, {}", total);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-1.json","config":{"etiqueta":"vector","idea":"Look at the two parts of tickets: the card on the stack and the block on the heap.","titulo":"Three nights"}}
```

What you need to know about a `vector`:

- `std::vector<int>` is a vector **of** integers. The type of what it holds goes between `< >`.
- `tickets.size()` says how many there are.
- `tickets[1]` is the **second** one. You count from 0: `tickets[0]` is the first.
- `for (const int n : tickets)` is the **range** `for`: it makes one pass for each element, and on each pass `n` has the value of one of them. No indexes, no `size()`, no getting the last one wrong.

On the stack, `tickets` takes up **24 bytes**, whether it has three numbers or three million: they are the three pieces of data on the card. The three integers, 12 bytes, are on the heap.

### 2 · Adding to the cast

A `vector` can start empty and grow with `push_back`, which adds at the end:

:::{tip} Predict
After five `push_back` calls, how many numbers will there be room for?
:::

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> tickets;
    tickets.push_back(120);
    tickets.push_back(95);
    tickets.push_back(140);
    tickets.push_back(80);
    tickets.push_back(110);
    std::println("{} nights, room for {}", tickets.size(), tickets.capacity());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-2.json","config":{"etiqueta":"push_back","idea":"Look at the heap: the block doesn't grow. When it fills up, the vector asks for a bigger one and relocates.","titulo":"The relocation"}}
```

A block on the heap **can't grow**: what comes after it may be taken. So when the `vector` fills up, it goes through a **relocation**:

1. It asks the storeroom for a block **twice** as big.
2. It copies everything it had into it.
3. It returns the old block.

With five `push_back` calls the `vector` asks for four blocks, for 1, for 2, for 4 and for 8, and there are three relocations. `size()` is how many there are; `capacity()` is how many there is room for. Doubling the room each time is the key: a million `push_back` calls make about twenty relocations, not a million.

### 3 · Going through it with indexes

Sometimes you need to know which pass you're on. Then the classic `for` comes back, with an index:

```cpp
#include <print>
#include <vector>

int main() {
    const std::vector<int> tickets{120, 95, 140};
    for (int i{0}; i < tickets.size(); ++i) {
        std::println("Night {}: {}", i + 1, tickets[i]);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-3.json","config":{"etiqueta":"warning","idea":"It works, but read what the compiler says about line 6.","titulo":"Night by night"}}
```

It works, and even so the compiler warns: *comparison of integer expressions of different signedness*, you're comparing signed and unsigned integers. `size()` doesn't return an `int`: it returns a `std::size_t`, an **unsigned** integer, because a size is never negative. You can compare an `int` with it, but in chapter 3 you already saw that mixing signed and unsigned brings surprises.

Two fixes: declare the index as `std::size_t i{0}`, or, better, don't use indexes if you don't need them. You almost never need them.

### 4 · A night that doesn't exist

There are three nights: `tickets[0]`, `[1]` and `[2]`. What happens if you ask for the fourth?

```cpp
#include <print>
#include <vector>

int main() {
    const std::vector<int> tickets{120, 95, 140};
    std::println("The fourth night: {}", tickets[3]);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-4.json","config":{"etiqueta":"it stops","idea":"It compiles with no warnings. When it runs, look at the terminal.","titulo":"The fourth night"}}
```

It compiles without a single warning, and when you run it, it stops with `SIGABRT`. The terminal says that a check has failed: `__n < this->size()`, which says that the number asked for must be less than the size.

This check is **new and isn't always there**. Reading outside a `vector` with `[ ]` is undefined behavior: the language promises nothing. Since GCC 15, the library checks the index when you compile **without optimizing**, which is how you work while you're writing. If you compile this same program with `-O2`, the way you compile a finished program, the check disappears, and the program prints `The fourth night: 0` and ends without a care, with a number nobody has stored there.

### 5 · Asking with `.at()`

If you want the index to be checked **always**, you ask in another way:

```cpp
#include <print>
#include <vector>

int main() {
    const std::vector<int> tickets{120, 95, 140};
    std::println("The fourth night: {}", tickets.at(3));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-5.json","config":{"etiqueta":"exception","idea":"The same mistake, asked for with .at(3). Read the message in the terminal.","titulo":"Asking carefully"}}
```

`.at(3)` looks at the index before reading and, if it's outside, **throws an exception**: `std::out_of_range`. As nobody catches it, the program ends, and the message says exactly what has happened: you asked for 3 and the size is 3. With `-O2`, it does the same. In chapter 15 you'll learn to catch exceptions and keep going.

Why doesn't `[ ]` always check? Because checking costs something, a little but not nothing, and C++ lets you choose: `[ ]` if you already know the index is right, as in a range `for`; `.at()` if the index comes from outside and you don't trust it.

### 6 · Going through it to change it

The range `for` gives `p` one element on each pass. But does it give the element itself or a photocopy?

:::{tip} Predict
What do the two `println` lines print?
:::

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> prices{20, 15, 25};
    for (int p : prices) {
        p += 2;
    }
    std::println("{}", prices);
    for (int& p : prices) {
        p += 2;
    }
    std::println("{}", prices);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-6.json","config":{"etiqueta":"copy or &","idea":"Two loops that are almost the same. In the first one, p changes; in the second, the vector does.","titulo":"Increasing the prices"}}
```

It's the lesson of chapter 4, again. `int p` is a **photocopy** of each price: it is increased and thrown away. `int& p` is **another name** for each element, and increasing it is increasing the price for real. The first loop is useless; the second one leaves `[22, 17, 27]`.

`println` knows how to print a whole `vector`, square brackets included. It has been able to since C++23.

### 7 · A `string`

A `std::string` is text that can grow. It has `size()`, `[ ]`, `.at()` and range `for`, like a `vector`, and you can also append text to it with `+=`.

:::{tip} Predict
How many bytes does `play` take up on the stack? Where is the text?
:::

```cpp
#include <print>
#include <string>

int main() {
    std::string play{"Hamlet"};
    std::println("{} letters, {} bytes", play.size(), sizeof(play));
    play += ", Prince of Denmark";
    std::println("{}", play);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-7.json","config":{"etiqueta":"string","idea":"At first, the heap is empty. Watch what happens when the title gets longer.","titulo":"A title that grows","sso":true}}
```

`sizeof` says how many bytes something takes up on the stack: a `std::string` takes up **32**, the number promised in chapter 2. They are the card (where the text is, how long it is and how much there is room for) and **16 spare bytes**.

That spare room is a trick. Most strings are short, and asking the storeroom for a block for each one would be slow. So, if the text fits in those 16 bytes (15 letters and the end mark), it is stored **on the card itself**, without touching the heap. “Hamlet” fits. “Hamlet, Prince of Denmark” doesn't: as soon as it gets longer, the `string` asks for a block and relocates. The trick is called SSO, *small string optimization*.

### 8 · An ñ that counts as two

```cpp
#include <print>
#include <string>

int main() {
    const std::string actress{"Muñoz"};
    std::println("{} has {} letters", actress, actress.size());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-8.json","config":{"etiqueta":"bytes","idea":"Count the letters in Muñoz. Then look at how many bytes the text has in memory.","titulo":"Muñoz","sso":true,"notas":{"3":"Memory says so: length 6. The ñ is stored in two bytes, c3 and b1."}}}
```

Five letters, and `size()` says **6**. `size()` doesn't count letters: it counts **bytes**. The text is stored in UTF-8, where the letters of English take up one byte and the `ñ`, the `é` or the `ü` take up two. That's why “Les Misérables”, 14 characters with the space, takes up 15 bytes.

For a list of tickets it doesn't matter. For cutting a name in half, it does: if you cut between the two bytes of an `ñ`, you break the letter. Counting real letters in C++ calls for a separate library.

### 9 · Lending a string

Chapter 4 left open what `const &` is for. Here it is:

:::{tip} Predict
The two functions print the same thing. How does the difference show in memory?
:::

```cpp
#include <print>
#include <string>

void copied(std::string play) {
    std::println("{}", play);
}

void borrowed(const std::string& play) {
    std::println("{}", play);
}

int main() {
    const std::string title{"Waiting for Godot"};
    copied(title);
    borrowed(title);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-9.json","config":{"etiqueta":"const &","idea":"Look at the heap when each function is entered.","titulo":"Copying or lending"}}
```

“Waiting for Godot” is 17 bytes (18 in the block, with the zero that marks the end): it doesn't fit in the spare room, so it lives on the heap. When `copied` is called, the parameter is a **new** `string`: it asks for its own block, copies the 17 bytes, prints and, when it ends, returns it. When `borrowed` is called, nothing is asked for: `play` is another name for `title`, and `const` promises not to touch it.

With a 17-byte string you don't notice. With the full text of the play, you do. The rule that almost always holds:

- Small things (`int`, `double`, `char`, `bool`): **by value**.
- Things that may be big (`string`, `vector`) and are only going to be read: **by `const &`**.
- Things the function has to change: **by `&`**.

::::{div}
:class: afondo
### 10 · Reserving room

If you know how many elements there are going to be, you can save the relocations by asking for all the room at once:

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> tickets;
    tickets.reserve(5);
    tickets.push_back(120);
    tickets.push_back(95);
    tickets.push_back(140);
    tickets.push_back(80);
    tickets.push_back(110);
    std::println("{} nights, room for {}", tickets.size(), tickets.capacity());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-10.json","config":{"etiqueta":"reserve","idea":"The same program as in section 2, with one more line. Count the blocks on the heap.","titulo":"No relocations"}}
```

A single block, for five, and no relocations. `reserve` doesn't change what is there (`size()` is still 0 after it): only the room.

### 11 · Talking to someone who has moved away

Relocations have a dangerous consequence. A reference to an element points to **an address in the block**. If the `vector` relocates, what does it point to?

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> tickets{120, 95};
    int& first{tickets[0]};
    tickets.push_back(140);
    first = 200;
    std::println("{}", tickets);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-11.json","config":{"etiqueta":"no warning","idea":"Follow the arrow from first before and after the push_back.","titulo":"A reference left behind","notas":{"6":"But something has happened: first has written 200 in block 1, which had already been returned to the heap. The vector doesn't know."}}}
```

`first` still points to the old block, which has already been returned to the storeroom. Writing 200 there doesn't change the `vector`: it writes to memory that no longer belongs to anyone. The program prints `[120, 95, 140]`, with no errors and no warnings.

It is a **dangling reference**: talking to an actor who has already left. It's undefined behavior, and here it went well by chance: that block could already be in the hands of another variable. The whole of chapter 11 is about this.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| A list that grows | `malloc` and `realloc`, by hand | `std::vector` | `Vec` |
| Who returns the block? | You, with `free` | The `vector`, when it dies | The `Vec`, when it dies |
| Reading outside | Nothing checks it | `[ ]`: undefined (GCC 15 without optimizing checks it); `.at()`: exception | Always checked: the program stops |
| A reference and then growing | Dangling pointer, no warning | Dangling reference, no warning | Doesn't compile (E0499) |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** In mathematics, a vector has a fixed number of components, and you can add two of them or multiply one by a number. A `std::vector` does none of that, and on top of that it grows. Its creator, Alexander Stepanov, who designed C++'s library of containers, regretted the name: he took it from Scheme and Lisp, and it doesn't match the mathematical meaning. It should have been called *array*. In chapter 13 you'll make a real vector, one you can add, for the ray tracer.
- **The ñ.** UTF-8, the way of storing text that makes the `ñ` take up two bytes, was sketched out by Ken Thompson on a paper placemat in a New Jersey diner, with Rob Pike looking on, in September 1992. Within a week it was working in their operating system. Today almost the whole web uses it. Years later, the two of them created the Go language, together with Robert Griesemer.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/chapters/malloc","texto":"The relocation done by hand: `malloc`, `realloc` and `free`, and everything that can go wrong."},
{"libro":"c","ruta":"/chapters/strings","texto":"Text without `string`: an array of `char` that ends in a zero."},
{"libro":"rust","ruta":"/capitulos/colecciones","texto":"`Vec` and `String`, and a compiler that won't let you keep a reference while they grow."},
{"libro":"haskell","ruta":"/capitulos/listas","texto":"Lists that never change: you make new ones."},
{"libro":"python","ruta":"/chapters/lists-in-depth","texto":"Python's list, which also relocates, and which holds anything."}
]}
```

## What is still missing

For each actor, the cast list has a name, an age and a role. With what we know, those are three `vector`s: `names`, `ages` and `roles`, and actor number 7 is position 7 in all three. Sort one, forget the others, and Leo ends up with Ana's age and someone else's role. Can't an actor's data be put together into **a single thing** that always travels whole?

## Exercises

1. **Counting from zero.** With `std::vector<int> v{4, 8, 15, 16, 23, 42};`, what are `v[0]`, `v[5]` and `v.size()`? What is the index of the last one, in general?

2. **The best night.** Write a program that uses a range `for` to find the night with the most tickets in `{120, 95, 140, 80, 110}`.

3. **Relocations.** With 20 `push_back` calls on an empty `vector`, how many relocations are there and how many elements is there room for at the end? Check it with `capacity()`.

4. **The letters.** What does `size()` return for “Ana”, “Íñigo” and “Piñata”? Check it.

5. **Copy or loan?** Write `int sum(const std::vector<int>& v)`, which returns the sum. Why `const &` and not by value? And why not plain `&`?

6. **Backward.** Write a program that prints a `vector` from last to first, with indexes. Be careful with the type of the index: remember exercise 7 in chapter 3.

::::{div}
:class: afondo
7. **The fourth night, optimized.** Compile the program from section 4 with `g++ -std=c++23 -Wall -Wextra -O2`. What does it print? And with `-D_GLIBCXX_NO_ASSERTIONS` and without `-O2`?

8. **The price of relocating.** Count how many numbers are copied in total, adding up all the relocations, to reach 1,024 elements with `push_back` starting from an empty `vector`. How many are copied, on average, per element?
::::

## Answers

1. `v[0]` is 4, `v[5]` is 42 and `v.size()` is 6. The last one is at `v.size() - 1`: you start counting at 0.
2. It prints 140:

   ```text
   const std::vector<int> tickets{120, 95, 140, 80, 110};
   int best{tickets[0]};
   for (const int n : tickets) {
       if (n > best) {
           best = n;
       }
   }
   std::println("{}", best);
   ```

   (The library already comes with it: `std::ranges::max(tickets)`, in chapter 20.)
3. Five relocations. The `vector` asks for six blocks, for 1, 2, 4, 8, 16 and 32, and the first one has nothing to relocate. At the end, 20 elements and room for 32.
4. 3, 7 and 7: the `Í` and the `ñ` take up two bytes each, and so does the `ñ` in “Piñata”.
5. `int sum(const std::vector<int>& v) { int s{0}; for (const int n : v) { s += n; } return s; }`. By value, each call would copy the whole `vector`, with its block. `const &` lends it without copying it; so does plain `&`, but it wouldn't accept a constant `vector` or a bare value, and it wouldn't promise not to touch it.
6. A `std::size_t i` that goes down to 0 can't ask `i >= 0`: it's always true, and subtracting 1 from 0 makes it roll over. A safe way is to count up and read from the end:

   ```text
   for (std::size_t i{0}; i < v.size(); ++i) {
       std::println("{}", v[v.size() - 1 - i]);
   }
   ```

   (Another one: `for (const int n : std::views::reverse(v))`, in chapter 20.)

::::{div}
:class: afondo
7. In both cases it prints `The fourth night: 0` and ends with exit code 0. The 0 doesn't belong to anyone: it is what was in that memory. Another day, with another program, it could be anything.
8. 1 + 2 + 4 + … + 512 = 1,023 numbers are copied: less than one per element. That's why `push_back` is fast **on average**, even if now and then there is a big relocation to do.
::::
