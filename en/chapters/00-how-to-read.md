---
title: How to read this book
---

Every chapter follows the same path, that of the genetic-constructive method:

1. An everyday **starting point**.
2. The **question** that generalizes it.
3. The minimal **idea** that holds it up.
4. The **building**, with code.
5. The **connections** with other topics.
6. **What is still missing**: something the chapter leaves open, which leads to the next one.

## The two routes

What isn't essential goes in sections marked **In depth**, with a black label and a line down the left side. If you follow the core route, you can hide them with the switch at the start of each chapter. That way, what you read never skips a step.

```{anywidget} ../widgets/rutas.mjs
{}
```

:::{div}
:class: afondo
This is an “In depth” section. If you choose the core route, it disappears from the page.
:::

## The viewers

Below the key programs there is a viewer. This is how you use it:

- **Step ▶** moves forward one line; **◀** goes back; **Play** moves forward on its own.
- In the **program**, the arrow marks the line that is about to run. It hasn't run yet: what you see in memory is what is there just before.
- **Memory** has two parts. The **stack** has one **frame** for each function that is running, with its variables. The top one belongs to the function that is running right now; the ones below it are waiting. The **heap** has the blocks of memory the program has asked for, and each block says who its **owner** is.
- Each variable shows its **type**, its **value**, its **address** and its **bytes**. It appears when it is born and disappears when it dies. That is what sets C++ apart, and the whole of Part II is about it.
- The **terminal** shows what you'll see on your own computer: the command that compiles the program, what the compiler says and what the program prints.
- Below the memory panel, a sentence tells you what has changed at each step.

Here is one at work. You don't need to understand the program: it comes from chapter 7. Watch when each actor comes on and when each one goes off, and look in the program for whoever asked them to go.

```cpp
#include <print>
#include <string>

struct Actor {
    std::string name;

    Actor(std::string n) : name{n} {
        std::println("{} comes on", name);
    }

    ~Actor() {
        std::println("{} goes off", name);
    }
};

int main() {
    Actor ana{"Ana"};
    {
        Actor leo{"Leo"};
        std::println("scene with both of them");
    }
    std::println("scene with Ana");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/00-como-leer-1.json","config":{"etiqueta":"try it","idea":"Move forward with the Step button and watch memory. Each actor comes on at one line and goes off at another.","titulo":"Coming on stage and going off"}}
```

Nobody asked them to. Leo goes off when the brace of the scene he was in closes, and Ana goes off when `main` ends.

### When the program doesn't compile

The compiler rejects many programs, and reading its reasons is part of the job. That's why, when a program doesn't compile, the viewer changes: each step shows one of the things the compiler has seen, on the line where it saw it.

```cpp
#include <print>

int main() {
    const int seats = 200;
    seats = 201;
    std::println("{}", seats);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/00-como-leer-2.json","config":{"etiqueta":"does not compile","idea":"Someone wants to give a constant another value. The compiler won't let it through.","titulo":"What the compiler sees"}}
```

## Trying out your own code

There are three ways, and all three use the real compiler:

- **In the book's [lab](lab.md)**, with nothing to install. You write your program, or change one of the examples, and GCC 15.2 compiles it on [Compiler Explorer](https://godbolt.org), with the options this book uses. If it doesn't compile, you see each error on its line, as in the viewers.
- **On Compiler Explorer**, directly: choose C++ and the compiler “x86-64 gcc 15.2”, type `-std=c++23 -Wall -Wextra` in the options box and open an execution pane (*Execution Only*). The lab has a button that does it for you.
- **On your own computer**: you need GCC 15 or newer. The lab explains how to install it, and chapter 1 has the command that compiles.

## Checked with the compiler

All the code in the book has been compiled with **GCC 15.2** (`-std=c++23`) on Linux, on an x86-64 processor, and it has actually been run. Every time the original Spanish edition changes, GitHub does it all again. gdb, the GNU debugger, stops each program at every line and copies the stack, the heap and what the program has printed. The viewers don't work anything out: they only tell you what gdb and the compiler have seen. The addresses and the bytes are the ones from that run. On your computer they'll be different, but the story is the same.

:::{div}
:class: afondo
A technical detail. To find out which blocks the program asks the heap for, the viewers replace `operator new` and `operator delete`, the two functions C++ uses to ask for memory and give it back, with others that do the same thing and also report it. The language allows it. The blocks that the library asks for and gives back on the same line, for its own use, aren't shown.
:::

## The same idea in three languages

Some chapters have a box with the same problem solved in C, in C++ and in Rust. All three leave memory in plain sight, and each one gives a different answer to the same question: who cleans up? In C, you do. In C++, the object itself does, when it dies. In Rust, the object does too, and on top of that the compiler checks that nobody uses it afterward.

## The same thread in other books

This book is part of a collection, and many ideas travel from one language to another. At the end of each chapter, a few cards take you to the same thread in another book. The ones marked “(in Spanish)” haven't been translated yet.
