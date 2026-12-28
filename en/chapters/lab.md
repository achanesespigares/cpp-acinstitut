---
title: Lab
---

Here you write your own programs and run them with the same compiler as the book. There are three places to do it, from the most convenient to the most complete. Start with the first one.

## 1 · Right here

Choose an example from the book or write your own, and press **Run**. There is nothing to install.

```{anywidget} ../widgets/laboratorio.mjs
{}
```

Your program travels to [Compiler Explorer](https://godbolt.org), a website that compiles on its own servers. There it is compiled by **GCC 15.2**, the same compiler the book uses, with the same options: `-std=c++23 -Wall -Wextra`. If you run it just as it is, what you see is what GCC would do on your computer.

- **If it doesn't compile**, you see what GCC has seen, in the viewer from the chapters: each error marked on its line, with its explanation in plain words. Press **Step ▶** to go from one to the next. If the error comes up inside a template, you first see where it comes from: the line that asks for it (*required from here*) and the template that the compiler was writing (*In instantiation of*). The terminal shows the whole message, letter for letter, just as yours would.
- **If it compiles**, you see GCC's warnings, what the program prints and how it ends: with an exit code or with a signal from the system, such as a segmentation fault or an `assert` that fails.
- **If the program reads from the keyboard** (with `std::cin`, `std::getline` or `scanf`), the **Input** box appears. What you write in it is what someone using the program would type. In the step-by-step drawing, each typed line comes out in the terminal, in another color, when the program asks for it, as if you were typing it at that moment; below, in **What was typed**, whatever the program has already read is crossed out, and the narration says what each line has read (“`std::cin` reads `3` from what you've typed”).
- **With Run with watchmen**, GCC also compiles it with `-fsanitize=address,undefined`, the watchmen from the [chapter on testing](24-testing.md): AddressSanitizer and UBSan. If they see a block being used after it's been freed, something going outside a block or an array, a dangling reference, a double free, a memory leak or an `int` overflowing, they stop the program, and you go through their report like a GCC error: with **Step ▶**, mark by mark over the lines and in the order in which it happened (where the block was asked for, where it was freed, where it was used). In the terminal is the report, without the lines that belong to the library. If they see nothing, it only means that it hasn't happened in that run: they don't look at the paths that the program doesn't take.

What you write is saved in this browser. If you close the page, it will still be there when you come back.

### The step-by-step drawing

If you run an example from the book **without changing anything**, you see its viewer from the chapter. It was made by gdb, following the program compiled with GCC 15.2 line by line: the stack, the heap, each object that is born and dies.

If you change it, or if you write a new one, the drawing is made by the **trujamán**. *Trujamán* is an old Spanish word for whoever acted as an interpreter between two people who didn't speak the same language (English has a cousin of it, *dragoman*), and this one acts as an interpreter between your program and the viewer. There is no gdb in the browser, so your program goes back to Compiler Explorer with company: the trujamán is a small C++ program that is compiled together with yours. When it starts, it takes control and lets your program move forward step by step, like gdb. It stops where gdb would stop and writes down what there is at each moment: the functions waiting on the stack, their variables, the blocks on the heap and the objects that are born and die. All of that comes back compressed, and the page draws it with the same viewer as in the chapters.

Before drawing, the lab checks that your program has printed the same with the trujamán as without it. If it hasn't, or if it can't be followed, you see what GCC says and what the program prints, and a sentence that explains why there is no drawing. It happens in these cases:

- **Programs that leave a lot to tell.** What the trujamán has seen has to fit in what Compiler Explorer returns: about 32 KB, already compressed.
- **Programs that take too long.** Going step by step is much slower than running straight through, and Compiler Explorer cuts off programs that don't finish within a few seconds.

As in the book, the drawing stops after the first 1500 steps.

If your program creates **threads**, the trujamán does the same as gdb in [the chapter on threads](23-threads.md): it stops them all and gives them fixed turns, one line each, in the order in which they were born. A thread that is waiting, because another one has the lock it wants or because it's waiting for another one to finish, gives up its turn until what it's waiting for changes. That way the drawing comes out the same each time, even though the program, left to itself, might print in another order. That's why, with threads, the lab doesn't compare what it prints with what's in the terminal: it shows what it printed turn by turn. And if all the threads are left waiting for something that another one has, the trujamán sees the deadlock and stops the program.

### Checked with the programs in the book

Unlike the book, Compiler Explorer doesn't use Ubuntu, and it keeps the C++ library in another folder. That's why the lab asks it for what Ubuntu's GCC does without being asked: protecting the stack and the jumps, warning about dangerous formats and having the library functions that the program uses resolved before it starts. That way the machine code and the messages come out the same. It also asks for whatever `printf` prints to come out line by line, as in a terminal: if the program crashes, what it had already printed isn't lost.

To check it, each program in the original Spanish edition has been run by this same route and compared with what the book had stored: whether it compiles, each error and each warning with its line and its columns, GCC's whole message, what the program prints and how it ends. All 155 match. In the programs with threads, the output can change from one run to another, because the turns are dealt out differently each time. In those, only the compilation has been compared.

The trujamán has been checked in the same way. Each program in the original edition that compiles, 129 in total, has been drawn by this same route, and its trace has been compared with gdb's, step by step and value by value: the line of each step, each function on the stack with its variables, each block on the heap, each object that is born or dies and what the program prints. In the 5 that have threads, the comparison also covers whose turn it is each time, where each thread is and what it's waiting for. They match in 119. In the other 10, the only thing that differs is what the program finds in memory that it hasn't initialized. What was there depends on the machine, on its C library and even on how much space the list of environment variables takes up, and it changes from one computer to another. The drawing shows what your program really found when it ran on Compiler Explorer.

The book has few programs with threads, and in the lab you can write others. That's why the trujamán is also given 11 test programs that aren't in the book: a condition variable that waits with a predicate, `std::async`, `std::latch`, `std::barrier`, a semaphore, `atomic::wait`, a thread that is stopped with a `stop_token`, a promise, two locks at once with `scoped_lock`, four threads that share one lock and a recursive function inside a thread. In all 11 its trace matches gdb's.

The programs in this English edition have been checked by the same route, but with GCC 15.2 run locally in place of Compiler Explorer. In all 155, the lab says the same as the book. Of the 129 drawings, 124 match gdb's, and in the other 5 the only thing that differs is, once again, memory that hasn't been initialized.

## 2 · On Compiler Explorer

The **Open in Compiler Explorer** button takes your program to its page, with GCC 15.2 and the book's options. There you also see the machine code that comes out of each line, and you can try other compilers (Clang, MSVC, earlier versions of GCC) to compare. A program made of several files arrives as a project, with one file in each tab. There, the one that has `main` is called `example.cpp`, because that's the name Compiler Explorer always gives the main file.

## 3 · On your computer

To work as in the book, with gdb and the sanitizers, install GCC 15 on your computer.

- **Ubuntu 26.04**: `sudo apt install g++-15 gdb`.
- **Ubuntu 24.04**: GCC 15 is in the Ubuntu Toolchain PPA, the same one used to check the book. Type `sudo add-apt-repository ppa:ubuntu-toolchain-r/test`, then `sudo apt update` and finally `sudo apt install g++-15 gdb`.
- **macOS**: with [Homebrew](https://brew.sh), `brew install gcc@15`. The command is `g++-15`, because plain `g++`, on a Mac, is another compiler.
- **Windows**: install WSL, Linux inside Windows. Type `wsl --install` in PowerShell, opened as administrator, and then follow the steps for Ubuntu inside WSL.

Then compile and run as in the viewers:

```bash
g++-15 -std=c++23 -Wall -Wextra program.cpp -o program
./program
```
