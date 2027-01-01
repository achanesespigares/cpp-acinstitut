---
title: Functions and references
subtitle: The routine that appears in three plays
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

The company has a comic routine that always works: an actor climbs a staircase that leads nowhere. The company uses it in three different plays, and to do so it has copied it into all three scripts.

One day the routine gets better: a new stumble on the third step. They change it in two scripts and forget the third. That night, in the third play, the actor does the old version, and nobody understands why.

Companies that know their trade don't copy routines. They write them once, at the end of the script, with a name, and where they're needed they put just one line: *the staircase routine goes here*.

## The question

How do you write a piece of a program just once and use it in many places? And if that piece has to change something, does it change the original or a copy?

## The idea

A **function** is a piece of a program with a name. You write it once and you **call** it as many times as you need.

- It can receive data: the **parameters**, in parentheses.
- It can give back a result, with `return`.
- Each time you call it, it has its own place in memory: its **frame**, on top of the frame of whoever calls it. When it ends, its frame disappears.

And how you pass it the data makes a big difference: by **value**, a photocopy, or by **reference**, `&`, the original.

## Building it

### 1 · Writing a routine and calling it

Before `int main()` you can write another function. This one works out how many people a hall has room for:

:::{tip} Predict
When `capacity` is called, what will appear in memory? And what will be left when it ends?
:::

```cpp
#include <print>

int capacity(int rows, int seats) {
    return rows * seats;
}

int main() {
    const int hall{capacity(20, 12)};
    std::println("There is room for {} people", hall);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-1.json","config":{"etiqueta":"function","idea":"Look at the stack: when capacity is called, a new frame appears on top of main's.","titulo":"The capacity of the hall"}}
```

You read it like this, from left to right:

1. `int`: what it **returns**, an integer.
2. `capacity`: its name.
3. `(int rows, int seats)`: what it **receives**. Each parameter, with its type.

When `capacity(20, 12)` is called, `rows` is born with the value 20 and `seats` with the value 12. They live in `capacity`'s frame, not in `main`'s. `return` works out the result, the frame disappears with everything it had, and what is left is the number: 240. `hall` is born with it.

### 2 · The photocopy

A function that increases the price of a ticket by two euros. It looks as if it should work.

:::{tip} Predict
What price does it print?
:::

```cpp
#include <print>

void increase(int price) {
    price = price + 2;
}

int main() {
    int price{20};
    increase(price);
    std::println("{} euros", price);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-2.json","config":{"etiqueta":"by value","idea":"There are two variables called price, each in its own frame. Watch which one changes.","titulo":"Increasing the price, without increasing it"}}
```

Twenty euros. `void` means that `increase` doesn't return anything.

In memory you can see why: there are **two** variables called `price`, each in its own frame and at its own address. When `increase(price)` is called, the value 20 is copied into the parameter. The function increases **its copy** to 22, ends, and the copy disappears with the frame. The one in `main` never found out.

Passing **by value** is giving the actor a photocopy of the script: they can cross out whatever they like, and the original stays intact.

### 3 · The original: `&`

A single character changes everything:

```cpp
#include <print>

void increase(int& price) {
    price = price + 2;
}

int main() {
    int price{20};
    increase(price);
    std::println("{} euros", price);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-3.json","config":{"etiqueta":"by reference","idea":"With &, the price in increase is not a copy: it is another name for the one in main.","titulo":"Increasing the price for real"}}
```

`int&` reads “reference to an `int`”. A **reference** is not a new variable with its own place: it is **another name** for a variable that already exists. In memory, the `price` in `increase` doesn't hold a number: it points to the one in `main`. Whatever is done to one is done to the other, because they are the same.

It's like a stage name. Leo and “the leading man” are the same person: if the leading man gets a haircut, Leo leaves the barbershop with short hair.

:::{important} Look at the call
`increase(price)` is written the same way in both programs. By looking only at the call, you can't tell whether the function can change your variable: you have to look at how it's declared. C++ trusts you to look.
:::

### 4 · A reference needs someone

If a reference is another name for a variable, what happens if you pass it a bare number?

```cpp
#include <print>

void increase(int& price) {
    price = price + 2;
}

int main() {
    increase(20);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-4.json","config":{"etiqueta":"does not compile","idea":"Someone who doesn't exist is being given a stage name.","titulo":"A name for nobody"}}
```

It doesn't compile, and the message says so in its own jargon: an `int&` reference can't be bound to an *rvalue*, a bare value. A 20 is not a variable: it doesn't have a place that can be changed. What would it mean to increase the number 20 by two euros?

There is a variant that does accept it: `const int&`, a reference **that promises not to change anything**. With it, `increase(20)` would compile, but `increase` could no longer increase the price. It's for something else: passing something big without photocopying it, just to read it. For an `int`, which takes up 4 bytes, the photocopy is cheaper than the reference; its moment will come in the next chapter, with strings.

### 5 · Swapping dressing rooms

With two references you can do something that's impossible with values: a function that changes **two** variables of whoever calls it.

```cpp
#include <print>

void swap_rooms(int& a, int& b) {
    const int before{a};
    a = b;
    b = before;
}

int main() {
    int ana{3};
    int leo{5};
    swap_rooms(ana, leo);
    std::println("Ana, dressing room {}. Leo, dressing room {}", ana, leo);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-5.json","config":{"etiqueta":"two references","idea":"a is another name for ana, and b is another name for leo. You need a third variable so that nothing is lost.","titulo":"Swapping dressing rooms"}}
```

Why is `before` needed? If you wrote just `a = b; b = a;`, on the first line Ana's 3 would be lost forever, and both of them would end up in dressing room 5. It's the problem of swapping the contents of two glasses: you need a third one.

The library already comes with this function, for any type: `std::swap(ana, leo)`.

### 6 · The function that makes a promise and breaks it

`int twice(int n)` promises to return an integer. What if you forget the `return`?

```cpp
#include <print>

int twice(int n) {
    2 * n;
}

int main() {
    std::println("{}", twice(21));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-6.json","config":{"etiqueta":"it warns and stops","idea":"It compiles, with two warnings. Watch what happens as soon as the function twice starts: it has nothing to do before its end.","titulo":"A 42 that never arrives"}}
```

It compiles, with two warnings: line 4 works out `2 * n` and does nothing with the result, and `twice` reaches the end without a `return`. When you run it, the program prints nothing: it stops with the signal `SIGILL`, *illegal instruction*.

Reaching the end of a function that promises a value, without a `return`, is **undefined behavior**: the language doesn't say what happens. Here, GCC has set a trap at that spot, an instruction the processor refuses to run, so that the error blows up where it is. Another compiler, or this same one with other options, could do something else. The same program in C, with GCC, prints some number or other and ends without a care.

What doesn't change is the advice: **a `-Wall` warning is almost always an error**. Treat it as one.

### 7 · Introduce it before you call it

The compiler reads from top to bottom. What if the function is written after `main`?

```cpp
#include <print>

int main() {
    std::println("Room for {}", capacity(20, 12));
}

int capacity(int rows, int seats) {
    return rows * seats;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-7.json","config":{"etiqueta":"does not compile","idea":"capacity exists, but further down. On line 4, the compiler doesn't know it yet.","titulo":"We haven't been introduced"}}
```

When it gets to line 4, the compiler doesn't know what `capacity` is. It doesn't matter that it's written further down: it hasn't gotten there yet.

There are two solutions. One is to write it before `main`, as we've done so far. The other is to **declare** it at the top with a single line, with no body, and leave the body for the end:

```text
int capacity(int rows, int seats);   // the declaration: the poster

int main() {
    std::println("Room for {}", capacity(20, 12));
}

int capacity(int rows, int seats) {  // the definition: the whole routine
    return rows * seats;
}
```

The declaration is the poster that announces the routine: with its name, what it receives and what it returns, the compiler can already check that the call is made properly. In chapter 22, the declarations will move to a separate file, the **header**, and this will become something we do every day.

### 8 · The same name, two routines

In C++, two functions can have the same name if they receive different things. It's called **overloading**:

```cpp
#include <print>

int twice(int n) {
    return 2 * n;
}

double twice(double x) {
    return 2 * x;
}

int main() {
    std::println("{}", twice(21));
    std::println("{}", twice(1.5));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-8.json","config":{"etiqueta":"overloading","idea":"Two functions with one name: twice. Watch the stack to see which one is called each time: the type of the parameter tells you.","titulo":"One name, two functions"}}
```

`twice(21)` receives an `int`, and the compiler chooses the first one; `twice(1.5)` receives a `double`, and it chooses the second. The choice is made **in rehearsal**, by looking at the types: when the curtain goes up, each call already knows where it's going.

::::{div}
:class: afondo
### 9 · The routine that calls itself

In how many ways can four actors come out to take a bow, one after another? The first one can be any of the four. After that there are three left, who can come out in as many ways as three can. And so on until there is one left, who can come out in only one way.

That way of thinking about it can be written just as it is: a function that, to solve the problem, **calls itself** with a smaller problem. It's called **recursion**.

```cpp
#include <print>

int ways(int actors) {
    if (actors <= 1) {
        return 1;
    }
    return actors * ways(actors - 1);
}

int main() {
    std::println("{} ways to take a bow", ways(4));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-9.json","config":{"etiqueta":"recursion","idea":"Each call to ways has its own frame and its own actors. Watch how they pile up and how they come down.","titulo":"Four actors take a bow"}}
```

There are **four frames** of `ways` at once, one on top of another, and each one has its own `actors`: 4, 3, 2 and 1. They don't step on each other, because each call has its own place. The top one is the only one that can answer without asking anyone; the others wait, and when the answer reaches them, they multiply and return: 1, 2, 6, 24.

Every recursion needs two things:

- **A base case**, which is answered without calling again: here, one actor or none.
- **A step that gets closer to the base case**: here, `actors - 1`.

Without a base case, the frames pile up until the stack runs out. You have that in exercise 7.

### 10 · Two candidates and no winner

Overloading has a risk: more than one function may fit, and none of them may be better than the others. With the two `twice` functions from section 8, what happens with a `7L`, an integer of type `long`?

```cpp
#include <print>

int twice(int n) {
    return 2 * n;
}

double twice(double x) {
    return 2 * x;
}

int main() {
    std::println("{}", twice(7L));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-10.json","config":{"etiqueta":"does not compile","idea":"A long is neither an int nor a double. Converting it into either one costs the same.","titulo":"Two candidates"}}
```

To use either one you have to convert the `long`, and the two conversions count the same. The compiler doesn't toss a coin: it says that the call is *ambiguous*, shows you the candidates and lets you choose, for example with `twice(7)`.

Another thing you can do with parameters: give them a **default argument**. With `void applaud(int times = 3)`, the call `applaud()` applauds three times and `applaud(10)` applauds ten.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| A function that changes your variable | `void increase(int *p)`, called with `increase(&price)` | `void increase(int& p)`, called with `increase(price)` | `fn increase(p: &mut i32)`, called with `increase(&mut price)` |
| Can you see in the call that it may be changed? | Yes: `&` | **No** | Yes: `&mut` |
| Two functions with the same name | Doesn't compile | Overloading | Doesn't compile |
| The `return` is missing | Warns; returns garbage | Warns; here, `SIGILL` | Doesn't compile |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** $f(x) = 2x$ is a function, and so is `twice`. But they aren't the same thing: a mathematical function only calculates, always the same result for the same input. A C++ one can, besides that, print to the terminal or change your variables through a reference. The ones that only calculate, like `capacity` or `ways`, are called **pure**, and they're the easiest to understand and to test. And `ways` is the factorial, $n! = n \cdot (n-1)!$ with $1! = 1$: recursion is good old induction, written so that a machine can do it.
- **History.** The function, called a *subroutine* back then, has an inventor: David Wheeler, in Cambridge, programming the EDSAC around 1951. That machine had no stack. To know where to go back to, each call wrote the return address **inside the subroutine itself**, and the jump was called the *Wheeler jump*. That's why a subroutine couldn't call itself: the second call erased the way back for the first. The frames that pile up in this chapter are the solution to that problem.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/chapters/functions","texto":"No references: to change a variable that belongs to the caller, you have to pass its address."},
{"libro":"rust","ruta":"/chapters/borrowing","texto":"Borrowing, `&` and `&mut`: the compiler watches who can change what, and you can see it in the call."},
{"libro":"haskell","ruta":"/chapters/recursion","texto":"Everything is a pure function, and repeating is calling yourself."},
{"libro":"python","ruta":"/chapters/functions","texto":"The same functions, without types: does Python pass a copy or the original?"}
]}
```

## What is still missing

The play has a cast of thirty actors. With what we know, that would be thirty variables, `actor1`, `actor2`… and thirty `println` calls to print them all. If one more joins tomorrow, the program has to be changed. Can't you store **a list** of things in a single variable, one that grows when it needs to and that you go through with a `for`? And store a name, which is a list of letters?

## Exercises

1. **From the inside.** With `int triple(int n) { return 3 * n; }`, what does `std::println("{}", triple(triple(2)));` print? What is the largest number of `triple` frames on the stack at once?

2. **Copy or original?** What does this program print? Change it so that it prints 0.

   ```text
   void reset(int x) { x = 0; }

   int main() {
       int mistakes{8};
       reset(mistakes);
       std::println("{}", mistakes);
   }
   ```

3. **The largest of three.** Write `int larger(int a, int b)`, which returns the larger of the two. Use it, without writing another function, to get the largest of 7, 12 and 9.

4. **Swapping numbers.** Why doesn't `swap_rooms(3, 5)` compile, with the `swap_rooms` from section 5?

5. **Even numbers.** Write `bool is_even(int n)` and use it in a `for` that prints the even numbers from 1 to 10.

6. **Which one is called?** With the two `twice` functions from section 8, what does `twice(2)` print? And `twice(2.0)`? And `twice('a')`? Hint: a `char` is a small number, and going from `char` to `int` is more natural than going to `double`.

::::{div}
:class: afondo
7. **No base case.** Remove the `if` from `ways`. What does GCC warn about? What happens when you run it, and why?

8. **Fibonacci.** Write `int fib(int n)`, recursive: `fib(0)` is 0, `fib(1)` is 1, and each of the others is the sum of the two before it. What is `fib(10)`? With a global variable that goes up by one when `fib` is entered, count how many times the function is called to work it out. Why so many?
::::

## Answers

1. It prints 18: first `triple(2)`, which gives 6, and then `triple(6)`. There are never two `triple` frames at once: the inner one ends before the outer one starts.
2. It prints 8: `reset` sets its photocopy to zero. GCC even suspects it and warns: `parameter 'x' set but not used`, the parameter is given a value that nobody uses. To make it print 0, one character is enough: `void reset(int& x)`.
3. `int larger(int a, int b) { if (a > b) { return a; } return b; }`, and then `larger(larger(7, 12), 9)`, which gives 12. (The library already comes with it: `std::max`.)
4. Because `int&` has to be another name for a variable, and 3 and 5 are bare values: there is nothing to change. It's the error in section 4.
5. `bool is_even(int n) { return n % 2 == 0; }`, and then `for (int i{1}; i <= 10; ++i) { if (is_even(i)) { std::println("{}", i); } }`. It prints 2, 4, 6, 8 and 10.
6. 4, 4 and 194. `twice(2)` goes to the `int` one and `twice(2.0)` goes to the `double` one, which returns 4.0, and `println` prints it as `4`. The `'a'` is the number 97, which is converted into an `int` and gives 194.

::::{div}
:class: afondo
7. GCC warns: `infinite recursion detected [-Winfinite-recursion]`. When you run it, each call piles up a new frame, and none of them ends. The stack has a fixed size, about 8 MB on Linux: when it fills up, the program stops with `SIGSEGV`. It's the error that gives a famous website its name: *stack overflow*.
8. `fib(10)` is 55, and `fib` is called 177 times. Each call makes two, and almost everything is worked out many times: `fib(2)` is worked out 34 times. The number of calls grows almost like the result itself. With a `for` that keeps the last two, ten passes are enough.

   ```text
   int calls{0};

   int fib(int n) {
       calls += 1;
       if (n < 2) {
           return n;
       }
       return fib(n - 1) + fib(n - 2);
   }
   ```
::::
