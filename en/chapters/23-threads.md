---
title: Threads
subtitle: Several actors on stage at once
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

So far, every program in the book has been a play with a single actor. They play every role, one after another: when they say a line, nobody else speaks. It's easy to follow, but slow. The computer it runs on has several cores, several actors who could work at the same time, and a program with a single thread leaves all but one of them sitting in the dressing room.

With several actors on stage you have to rehearse in a different way. Each one has their own role and their own script, but they share the stage and the props. If two of them pick up the same cup at once, the scene is ruined. And nobody can say beforehand who will get there first.

## The question

How do you put another actor to work? What is their own and what belongs to everyone? What happens when two threads touch the same piece of data at once, and how do you prevent it? Is it worth dividing up the work?

## The idea

A **thread** is another line of execution inside the same program. Each thread has **its own stack**: its functions, its frames, its local variables. Everything else **belongs to everyone**: the heap and any variable that one thread lends to another by reference.

`std::jthread` (C++20) starts a thread with the function you give it. When it dies, as its `{ }` close, it waits for its thread to finish. In the meantime, the operating system divides the cores among the threads in its own way, and that changes from one run to the next.

Two threads that read and write the same piece of data without coming to an agreement cause a **data race**. There are two ways of coming to an agreement: a **lock** (`std::mutex`), which only one thread can hold at a time, or an **atomic** variable (`std::atomic`), which is changed in one go and without interruptions.

:::{important} How the viewer hands out turns
So that you see the same thing every time, the viewer hands out fixed turns: **one line per thread**, in the order in which they were born. `main`'s thread is 1; the ones it starts are 2, 3… A real program doesn't hand out turns this way, and that's why its output can change from one run to the next. The viewer shows **one** of the possible ways of handing out the turns.
:::

## Building it

### 1 · Two actors at once

`main` starts two threads with the same function, each with its own scene.

:::{tip} Predict
How many stacks will there be in memory? Who prints first in the terminal?
:::

```cpp
#include <print>
#include <thread>

void rehearse(int scene) {
    const int minutes = scene * 10;
    std::println("Scene {}: {} minutes", scene, minutes);
}

int main() {
    {
        std::jthread ana{rehearse, 1};
        std::jthread luis{rehearse, 2};
    }
    std::println("End of the rehearsal");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/23-hilos-1.json","config":{"etiqueta":"two threads","idea":"Each thread has its own stack: there are two calls to rehearse at once, each with its own scene and its own minutes.","titulo":"Two actors at once"}}
```

`std::jthread ana{rehearse, 1};` creates thread 2 and gives it its task: to call `rehearse(1)`. From that moment on there are **two stacks**. Thread 1's has the frame of `main`, and thread 2's has the frame of `rehearse`. With `luis` comes a third one, with another call to `rehearse` and another `scene`. The two `minutes` don't clash: each one lives on its own thread's stack.

When the `{ }` close, `luis` and `ana` die, and their destructors **wait** for their threads to finish. That's why “End of the rehearsal” is always printed last.

The old form, `std::thread` (C++11), doesn't wait by itself. You have to call `.join()` before it dies. If you forget, the program doesn't just keep going:

```text
terminate called without an active exception
```

and it aborts. `std::jthread` does the `join` in its destructor: it's RAII, like the `unique_ptr` from chapter 10.

### 2 · Two threads, one variable

The box office has two clerks. Each one looks at how many tickets have been sold, adds one and writes down the result. Both work on the **same** `sold`, the one in `main`, which the lambda captures by reference.

:::{tip} Predict
Each thread sells one ticket. Will the program print “Sold: 2”?
:::

```cpp
#include <print>
#include <thread>

int main() {
    int sold = 0;
    const auto sell = [&sold] {
        const int seen = sold;
        const int updated = seen + 1;
        sold = updated;
    };
    {
        std::jthread ana{sell};
        std::jthread luis{sell};
    }
    std::println("Sold: {}", sold);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/23-hilos-2.json","config":{"etiqueta":"data race","idea":"Both threads read 0 before the other one writes: a sale is lost.","titulo":"Two threads, one variable"}}
```

With these turns, thread 3 reads `sold` when thread 2 has already read it but hasn't written yet. Both read 0, both work out 1 and both write 1: **a sale is lost**.

Writing `sold++` on a single line doesn't fix it. For the processor, `++` is also reading, adding and writing, and another thread can slip in between. With two threads that each do a million `sold++`, compiled without optimizing, five runs in a row gave 1,000,000, 1,067,728, 1,083,897, 1,042,335 and 1,110,420. Never the 2,000,000 there should have been. With `-O2` you get 2,000,000, but by chance: the compiler turns the loop into a single addition.

In C++, when two threads touch the same piece of data at once without coming to an agreement, and at least one of them writes, that's a **data race**. It isn't a strange result: it's **undefined behavior**, like going outside a `vector`. The program can do anything.

### 3 · The lock

A `std::mutex` is a lock: one thread takes it, and any other that wants to take it **waits** until it's released. You take it with a `std::lock_guard`, which releases it when it dies.

:::{tip} Predict
What will thread 3 do when it reaches the `lock_guard` line and thread 2 already has the box office?
:::

```cpp
#include <mutex>
#include <print>
#include <thread>

int main() {
    int sold = 0;
    std::mutex box_office;
    const auto sell = [&sold, &box_office] {
        const std::lock_guard turn{box_office};
        const int seen = sold;
        const int updated = seen + 1;
        sold = updated;
    };
    {
        std::jthread ana{sell};
        std::jthread luis{sell};
    }
    std::println("Sold: {}", sold);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/23-hilos-3.json","config":{"etiqueta":"std::mutex","idea":"Thread 3 is left waiting on the line with the lock until thread 2 releases it: both sales count.","titulo":"The lock"}}
```

Thread 3 reaches the lock and finds it taken: it is **stopped** on that line. When thread 2 finishes, `turn` dies and releases `box_office`. Then thread 3 takes it, reads 1 and writes 2.

The lines between taking and releasing the lock are a **critical section**: only one thread can be inside. The `lock_guard` is RAII once again. If something throws an exception halfway through, the lock is released all the same. It's never left taken forever because of a `return` where someone forgot to release it.

### 4 · Atomics

For something as small as adding one to a counter, there is a more direct tool: `std::atomic<int>`. Its operations are done **in one go**, and no other thread can slip in halfway through.

:::{tip} Predict
Without a lock, can a sale be lost now?
:::

```cpp
#include <atomic>
#include <print>
#include <thread>

int main() {
    std::atomic<int> sold{0};
    const auto sell = [&sold] {
        sold.fetch_add(1);
    };
    {
        std::jthread ana{sell};
        std::jthread luis{sell};
    }
    std::println("Sold: {}", sold.load());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/23-hilos-4.json","config":{"etiqueta":"std::atomic","idea":"fetch_add reads, adds and writes in a single indivisible step: no thread can slip in halfway through.","titulo":"Atomics"}}
```

`fetch_add(1)` reads, adds and writes in **a single indivisible operation**. On an x86 processor it's a single instruction with the `lock` prefix (with `-O2`, `lock add`), which doesn't let any other core touch that piece of data while it lasts. No order of turns can lose a sale. `sold++` on a `std::atomic` does the same thing.

Coming to an agreement has a cost. With two threads that each add 10 million times, measured on this computer with `-O2`:

| How | Time | Result |
|---|---|---|
| One thread, sharing nothing | ~5 ms | 20,000,000 |
| Two threads with `std::atomic` | ~500 ms | 20,000,000 |
| Two threads with `std::mutex` | ~900 ms | 20,000,000 |

The two threads that share are **a hundred times slower** than a single one: they spend their time taking turns with the counter. The practical rule: let each thread work with **its own data**, and put the results together at the end.

### 5 · Dividing up the work

Adding 200 million numbers, each thread its own half, sharing nothing while it works:

```cpp
std::vector<long> v(200'000'000, 1);
long a = 0;
long b = 0;
{
    const auto half = v.begin() + v.size() / 2;
    std::jthread first{[&v, &a, half] { a = std::accumulate(v.begin(), half, 0L); }};
    std::jthread second{[&v, &b, half] { b = std::accumulate(half, v.end(), 0L); }};
}
std::println("{}", a + b);
```

Each thread writes to its own variable, `a` or `b`, and nobody reads either of them until both have finished: there is no race. Measured on this computer, which has two cores: one thread, about 170 ms; two threads, about 80 ms. Almost half. `std::thread::hardware_concurrency()` says how many threads the machine can run at once (here, 2): more threads than cores don't make it go any faster.

::::{div}
:class: afondo

### 6 · The deadly embrace

Two locks, `lights` and `sound`. Ana takes the lights first and then the sound. Luis takes them the other way around.

:::{tip} Predict
What happens if Ana has the lights and Luis has the sound, and each one wants what the other has?
:::

```cpp
#include <mutex>
#include <print>
#include <thread>

int main() {
    std::mutex lights;
    std::mutex sound;
    const auto rehearse_ana = [&lights, &sound] {
        const std::lock_guard a{lights};
        std::println("Ana has the lights");
        const std::lock_guard b{sound};
        std::println("Ana has the sound too");
    };
    const auto rehearse_luis = [&lights, &sound] {
        const std::lock_guard b{sound};
        std::println("Luis has the sound");
        const std::lock_guard a{lights};
        std::println("Luis has the lights too");
    };
    {
        std::jthread ana{rehearse_ana};
        std::jthread luis{rehearse_luis};
    }
    std::println("End of the rehearsal");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/23-hilos-5.json","config":{"etiqueta":"deadlock","idea":"Each thread has one lock and is waiting for the other: nobody can move forward, and the program hangs.","titulo":"The deadly embrace"}}
```

Ana is waiting for the sound, which Luis has. Luis is waiting for the lights, which Ana has. And `main` is waiting for both of them to finish. Nobody can move forward: it's a **deadlock**. There is no error and no message: the program stops there forever. When it's run for real, sometimes it finishes and sometimes it doesn't. Repeated 20,000 times in a loop, it hung in less than ten seconds.

The fix: taking both locks **at the same time**, with `std::scoped_lock`:

```cpp
const std::scoped_lock both{lights, sound};
```

`scoped_lock` takes all the locks you give it in a way that can't deadlock, even if another thread asks for them in a different order. With it, the same 20,000 passes always finish.

### 7 · ThreadSanitizer

You don't always notice a data race: with `-O2`, the version from section 2 with a million `sold++` per thread gives the right number. To find them there is **ThreadSanitizer**, a cousin of the AddressSanitizer from chapter 11. You compile with `-fsanitize=thread` and it watches every memory access. Here, `race.cpp` is that version, with its `sold++` on line 8:

```text
$ g++ -std=c++23 -g -fsanitize=thread race.cpp -o race
$ ./race
==================
WARNING: ThreadSanitizer: data race
  Read of size 4 at 0x7ffd5bc91484 by thread T2:
    #0 operator() race.cpp:8
  Previous write of size 4 at 0x7ffd5bc91484 by thread T1:
    #0 operator() race.cpp:8
```

It points out the line and the two threads: T2 reads what T1 has just written without having come to an agreement. The program runs a good deal more slowly, so you use it for testing, not in the program you hand over.
(coroutines)=
### 8 · Coroutines: stopping without another thread

A thread is another actor on stage. There is another way to have two things half done without a second actor: the **exit**. The actor leaves the stage in the middle of the play and, on coming back, goes on with the next line, with everything they were carrying. A **coroutine** is a function that does that: it stops halfway, gives control back to whoever called it and, later on, picks up where it left off. All in the same thread.

What turns a function into a coroutine is having `co_yield`, `co_await` or `co_return` inside it. Nothing else: the declaration doesn't say so. The compiler rewrites it, and its variables no longer live in its frame on the stack, which disappears each time it stops, but in a block that it asks the heap for (in the two programs below, of 112 and 32 bytes).

The simplest case has its type ready-made in the library: `std::generator` (C++23), a function that hands over values one by one with `co_yield`.

```cpp
#include <generator>
#include <print>

std::generator<int> even_seats(int from, int to) {
    for (int b = from; b <= to; b++) {
        if (b % 2 == 0) {
            co_yield b;
        }
    }
}

int main() {
    for (const int b : even_seats(1, 9)) {
        std::println("Free: {}", b);
    }
}
```

```text
Free: 2
Free: 4
Free: 6
Free: 8
```

Each pass of the `for` in `main` wakes up `even_seats`, which goes on with its own loop until the next `co_yield`, hands over the seat and stops again. The two loops take turns without a second thread. It's the laziness of the views in chapter 20: the next number isn't worked out until someone asks for it.

With `co_await`, things change. `co_await` says “stop here until this is ready”: a reply from the network, a timer. That leaves two questions unanswered: what the function returns while it's stopped, and who wakes it up later. The first one is answered by the **task type** that the coroutine returns. The second is answered by an **executor**: it keeps track of the coroutines that are stopped and wakes each one up when what it's waiting for is ready. The language provides neither of them, and without a task type it doesn't even compile:

```cpp
int show() {
    co_return 240;
}
```

```text
error: unable to find the promise type for this coroutine
```

You can write the task type by hand: a class with a `promise_type` inside it, which tells the compiler how the coroutine starts, how it ends and what it does with what it returns. This `Task` stops as soon as it starts, and the stage manager is `main`, which wakes it up with `resume()`:

```cpp
#include <coroutine>
#include <print>

struct Task {
    struct promise_type {
        Task get_return_object() { return Task{std::coroutine_handle<promise_type>::from_promise(*this)}; }
        std::suspend_always initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { throw; }
    };
    std::coroutine_handle<promise_type> h;
    ~Task() { h.destroy(); }
};

Task rehearsal() {
    std::println("Ana: first scene");
    co_await std::suspend_always{};
    std::println("Ana: second scene");
}

int main() {
    Task ana = rehearsal();
    std::println("Stage manager: begin");
    ana.h.resume();
    std::println("Stage manager: meanwhile, I change the scenery");
    ana.h.resume();
    std::println("Stage manager: finished? {}", ana.h.done());
}
```

```text
Stage manager: begin
Ana: first scene
Stage manager: meanwhile, I change the scenery
Ana: second scene
Stage manager: finished? true
```

Calling `rehearsal()` doesn't print anything: it creates its block, stops and returns the `Task`. Each `resume()` takes it to the next stop. In a real program nobody writes those `resume()` calls by hand: the executor is a loop that waits for the system to report something (the reply has arrived, the time is up) and wakes up the coroutine that was waiting for it. Separate libraries provide that, such as Boost.Asio. C++26 adds a task type to the standard, `std::execution::task` (approved in 2025), which GCC 15.2, the compiler used in this book, doesn't have yet.

In Rust, `async` and `.await` are the same idea: an `async` function returns a *future* that does nothing until someone pushes it along, and the standard library doesn't include an executor either (a separate library, such as Tokio, provides it).
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Starting a thread | `thrd_create` (C11, `<threads.h>`) | `std::jthread` | `std::thread::spawn` or `thread::scope` |
| Waiting for it to finish | `thrd_join`, by hand | `jthread`'s destructor | `join()`, or on leaving the `scope` |
| Lock | `mtx_lock` and `mtx_unlock`, by hand | `std::mutex` + `std::lock_guard` | `Mutex<T>`: the data goes **inside** the lock |
| Two threads that write the same thing | compiles; data race | compiles; data race | doesn't compile: *error[E0499]: cannot borrow `sold` as mutable more than once at a time* |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** **Amdahl's law**: if a fraction $s$ of the work can't be divided up, with $N$ threads the program goes at most

  $$\frac{1}{s + \dfrac{1 - s}{N}}$$

  times faster. With $s = 0.05$ (5% that only one can do), two threads give 1.9, four give 3.5 and eight give 5.9. Not even with infinitely many do you get past $1/s = 20$. The part that can't be divided up ends up in charge. Gene Amdahl published it in 1967, in an article without a single equation.
- **History.** In 1965 Edsger Dijkstra posed the problem of **mutual exclusion**: several processes that share memory, and only one at a time can be in its “critical section”. His one-page article is, probably, the first concurrent algorithm ever published. In his notes from those years, *Cooperating sequential processes*, he introduced semaphores and called the deadlock *the deadly embrace*. C and C++ knew nothing about threads until C11 and C++11: before that, programs used the system's libraries, such as Pthreads, without the language saying what happened in memory. In 2008, Hans Boehm and Sarita Adve published the memory model that entered the standard: programs without data races behave as if the threads took turns, and those that have races are left undefined.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/hilos","texto":"In Rust, the data race in this chapter doesn't compile: a mutable borrow belongs to just one, and Mutex keeps the data inside."},
{"libro":"go","ruta":"/capitulos/goroutines","texto":"In Go, putting someone else to work is writing go in front of a call: goroutines are lightweight threads."},
{"libro":"haskell","ruta":"/capitulos/stm","texto":"In Haskell, transactional memory: several changes that are made all together or not at all, with no locks to manage by hand."},
{"libro":"rust","ruta":"/capitulos/async","texto":"In Rust, async and .await are the coroutines from section 8: a function that stops and goes on later, and an executor that the standard library doesn't include."}
]}
```

## What is still missing

To find the data races we've had to compile in a different way and run the program with something watching it. Some errors can't be seen by reading the code or by running it once: you have to put it to the test, and repeat the tests each time something changes. How do you check, automatically, that a program does what it should? And what else can the sanitizers watch?

## Exercises

1. **The stacks.** In viewer 1, when both threads are inside `rehearse`, how many `scene` variables are there in memory? Why don't they clash?

2. **Without `jthread`.** Rewrite viewer 1 with `std::thread`. What do you have to add so that it doesn't abort?

3. **Another way of taking turns.** In viewer 2, imagine that thread 2 does its three lines one after another before thread 3 starts. What would the program print?

4. **The lock in its place.** In viewer 3, what would happen if the `lock_guard` came **after** `const int seen = sold;`?

5. **Half atomic.** With `std::atomic<int> sold`, is this safe?

   ```cpp
   const int seen = sold.load();
   sold.store(seen + 1);
   ```

6. **Dividing by four.** Adapt the sum in section 5 to four threads, each with its own quarter and its own variable.

::::{div}
:class: afondo
7. **Amdahl.** A program takes 100 s, and 20 s of it can't be divided up. How long will it take, at the very least, with 4 threads? And with infinitely many?

8. **The same order.** Without `scoped_lock`, how do you fix viewer 5 by changing only the order of two lines?
::::

## Answers

1. Two, one on each thread's stack, each with its own value (1 and 2). They don't clash because each call to `rehearse` has its own frame, on its own thread's stack.
2. Call `ana.join();` and `luis.join();` before they die (before the `{ }` close). Without that, `std::thread`'s destructor calls `std::terminate`.
3. “Sold: 2”. Thread 3 would read 1, because thread 2 would already have written. That's why you don't always see the race: it depends on how the turns fall.
4. A sale could be lost just the same: both threads could read `sold` before either of them takes the lock. The lock has to cover the read **and** the write.
5. No. Each operation is atomic, but between the `load` and the `store` another thread can slip in, as in viewer 2. It has to be done in a single operation: `sold.fetch_add(1)` or `sold++`.
6. With `const auto quarter = v.size() / 4;`, four variables `a`, `b`, `c`, `d` and four `std::jthread`, each with its own stretch: from `v.begin()` to `v.begin() + quarter`, from there to `v.begin() + 2 * quarter`, and so on. When the `{ }` close, `a + b + c + d`.

::::{div}
:class: afondo
7. With 4 threads: 20 + 80 / 4 = 40 s. With infinitely many: 20 s, never less.
8. Have Luis take the locks in the same order as Ana: first `lights` and then `sound`. If all the threads take the locks in the same order, the circle can't form.
::::
