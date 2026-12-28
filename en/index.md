---
title: Mirar y ver · C++
subtitle: how your code thinks
---

A book for learning C++ by watching how each program thinks: line by line, with its memory in view and **watching each object be born and die**. (*Mirar y ver* is Spanish for “to look and to see”.) It is part of a collection, with the books on [Python](https://python.antonychanes.com/en/), [R](https://r.antonychanes.com/en/), [Julia](https://julia.antonychanes.com/en/), SageMath, Lean 4, MATLAB, [SQL](https://sql.antonychanes.com/en/), [C](https://c.antonychanes.com/en/), Rust, Haskell and Go, and it is made with the same method. Each idea starts from an everyday situation, is built with code and is checked by watching it run.

In a play, each character comes on stage when it's their turn and goes off when their part is over. Nobody has to remember to send them off: the curtain falls and the stage is left clean. In C++ the same thing happens with data. An **object** is born on one line and dies on another, always the same one, and when it dies it **cleans up after itself**: it frees the memory, closes the file, lets go of whatever it was holding. It isn't done by a garbage collector that comes by from time to time, as in Python, and you don't have to do it by hand, as in C.

That idea, the **life of objects**, is the heart of C++, and it's the one that beginners find hardest, because you can't see it: the compiler writes the calls for you. In this book you can see it.

The whole book uses **C++23** with **GCC 15**. You don't need to know C: what C++ takes from it is explained here.

## One book, two routes

Like the IB programs, with their standard level and their higher level, this book has **two routes** that live side by side on the same pages.

- The **core route** is the one everyone follows: the idea with a worked example, the program shown line by line and the exercises. It works for class and for learning on your own.
- The **In depth** sections carry a black label. They tell you what the compiler does on the inside and how professionals work with C++. You can skip them without losing the thread.

Choose your route here. The whole book remembers your choice, and you can change it whenever you like from any chapter.

```{anywidget} ./widgets/rutas.mjs
{}
```

## What is in it

Twenty-seven chapters: five parts and two projects at the end, counting the words of *Don Quixote* and drawing a scene ray by ray. Start with [How to read this book](chapters/00-how-to-read.md), and try out your programs in the [lab](chapters/lab.md).

| Part | Chapters |
|---|---|
| I · First steps | [Compiling and running](chapters/01-compiling.md) · [Variables: `auto` and `const`](chapters/02-variables.md) · [Deciding and repeating](chapters/03-deciding.md) · [Functions and references `&`](chapters/04-functions.md) · [`vector` and `string`](chapters/05-containers.md) |
| II · The life of objects | [Classes: data with a guard](chapters/06-classes.md) · [Being born and dying: the destructor](chapters/07-destructor.md) · [Copying](chapters/08-copying.md) · [Moving: `std::move`](chapters/09-moving.md) · [Pointers with an owner](chapters/10-owners.md) · [References that outlive their owner](chapters/11-references.md) |
| III · Giving the program shape | [Inheritance and `virtual`](chapters/12-inheritance.md) · [Operators of your own](chapters/13-operators.md) · [What may be missing: `optional` and `variant`](chapters/14-optional.md) · [Exceptions](chapters/15-exceptions.md) · [Lambdas](chapters/16-lambdas.md) |
| IV · One code, many types | [Templates](chapters/17-templates.md) · [Concepts](chapters/18-concepts.md) · [Containers](chapters/19-associative.md) · [Algorithms and ranges](chapters/20-algorithms.md) · [Calculating at compile time: `constexpr`](chapters/21-constexpr.md) |
| V · Working like a professional | [Headers, modules and CMake](chapters/22-headers.md) · [Threads](chapters/23-threads.md) · [Testing and sanitizers](chapters/24-testing.md) · [Performance: abstracting without paying](chapters/25-performance.md) |
| Projects | [Counting words, from C to C++](chapters/26-words.md) · [A ray tracer](chapters/27-rays.md) |

:::{note} How to cite this book
Chanes Espigares, A. (2026). *Mirar y ver · C++ · cómo piensa tu código* (version 0.1.0). AC Institut. [https://doi.org/10.5281/zenodo.25641608](https://zenodo.org/records/25641608)

That reference is for the original Spanish edition; you're reading its English translation. The version cited is stored on Zenodo and doesn't change. To recommend the book, use [https://doi.org/10.5281/zenodo.25641607](https://zenodo.org/records/25641607), which always leads to the latest one.
:::

:::{note} License
Text, diagrams and design: [CC BY-NC-ND 4.0](https://creativecommons.org/licenses/by-nc-nd/4.0/deed.en) © Antonio Chanes Espigares. In addition, the example programs in the book may be freely copied, changed and shared for learning or teaching.
:::
