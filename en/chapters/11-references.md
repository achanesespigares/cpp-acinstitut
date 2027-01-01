---
title: References that outlive their owner
subtitle: Talking to an actor who has already left
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

A company prints the evening's program with the cast list. Halfway through the season, an actor leaves. The program still gives his name, and whoever reads it will look on stage for someone who is no longer there. The paper hasn't made a mistake: it has gone out of date.

A reference or a pointer is just that, a name or an address in a printed program. If what it points to dies first, the reference is still there, with the same address, pointing to nobody. It is said to **dangle**.

In chapter 10, `get()` gave us an address like that: the `unique_ptr` died and the address lived on.

## The question

In what situations does a reference outlive what it points to? Which ones does the compiler detect, which ones does a tool detect at runtime, and which ones does nobody detect?

## The idea

A single rule sums it up: **what is borrowed has to live longer than whoever borrows it**. The C++ compiler doesn't fully check it. It warns in the cases that are easy to see, it keeps quiet in the others, and the program does something undefined: sometimes it turns out fine, sometimes it prints garbage, sometimes it stops.

The three typical ways to break the rule:

- Returning a reference to a **local** variable, or its address: the variable dies when the function ends.
- Keeping a reference to an element of a `vector` that later **relocates**.
- Keeping in a **field** a reference to something that dies before the object does.

## Building it

### 1 · The actor who has already left

This function returns the address of its variable `grade`:

:::{tip} Predict
`grade` is 7. What does line 10 print?
:::

```cpp
#include <print>

int* prepare() {
    int grade{7};
    return &grade;
}

int main() {
    int* p = prepare();
    std::println("{}", *p);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/11-referencias-1.json","config":{"etiqueta":"-Wreturn-local-addr","idea":"Read the compiler's warning. Then look at the value of p when prepare has already ended.","titulo":"An address in a frame that no longer exists","notas":{"7":"p isn't the address of grade: GCC returns nullptr on purpose, so that the error blows up as soon as it's used."}}}
```

It doesn't print anything: the program stops with `SIGSEGV`. First, the warning: *address of local variable 'grade' returned* [-Wreturn-local-addr]. `grade` lives in `prepare`'s frame, and that frame disappears at the `return`. Its address no longer belongs to anyone.

And then a surprise: `p` isn't that address, but `nullptr`. When GCC sees that the address of a local variable is being returned, it returns `nullptr` instead, on purpose. That way the error doesn't go unnoticed: reading `*p` stops the program on the spot, instead of reading whatever has been left on the stack. Another compiler could return the real address, and then `*p` would give 7, or anything else, depending on who had used that piece of the stack since.

With a reference it's the same: `const std::string& greeting() { std::string s{"hello"}; return s; }` gives *reference to local variable 's' returned*. And since C++23, the simplest case doesn't even compile: `int& f(int a) { return a; }` is an error, because the `return` of a local variable treats it as something that is leaving (chapter 9), and an ordinary reference can't be bound to that.

### 2 · The relocation that leaves the reference in midair

A reference to an element of a `vector` points inside its block on the heap. If the `vector` relocates, the old block is returned:

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> grades{7, 9};
    int& first = grades[0];
    std::println("first: {}", first);
    grades.push_back(6);
    std::println("grades: {}", grades);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/11-referencias-2.json","config":{"etiqueta":"invalidating","idea":"Before the push_back, first is another name for grades[0]. Look at where it points afterward.","titulo":"The relocation"}}
```

`grades` had room for 2. The `push_back` asks for a block for 4, copies the grades, and returns the old block. `first` still points to the old block, **already freed**. The program doesn't read it again, and that's why it ends well. If it printed `first` after line 8, it would read memory that has been returned: undefined behavior, and GCC doesn't warn.

That's why the documentation for `vector` talks about **invalidating**: `push_back` invalidates all references, pointers and iterators to its elements **if it relocates**. `reserve` prevents the relocations, but the safe rule is simpler: don't keep a reference to an element while the `vector` can grow. Keep the index.

### 3 · A poster with a borrowed name

In chapter 7, `DressingRoom` had a field that was a reference to the keys in `main`, which lived longer than it did. Here it's the other way around:

```cpp
#include <print>
#include <string>

class Poster {
public:
    explicit Poster(const std::string& name) : name_{name} {}

private:
    const std::string& name_;
};

Poster make_poster() {
    std::string name{"Ana Martínez Ruiz"};
    Poster poster{name};
    return poster;
}

int main() {
    Poster poster = make_poster();
    std::println("The poster is up");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/11-referencias-3.json","config":{"etiqueta":"reference field","idea":"Look at the name_ field of poster when make_poster has already ended.","titulo":"The out-of-date theater program","sso":true,"notas":{"9":"The arrow goes back to line 15 because GCC gives that line number to the code that leaves the function: the return isn't repeated."}}}
```

`poster.name_` is another name for the `name` in `make_poster`, which dies at the `return`, and its block on the heap with it. `poster` is still alive in `main`, with a field that points to nobody. And GCC doesn't warn about that: its only warning says that `poster` is never used. GCC doesn't follow a field's reference from one function to another. If `Poster` had a function that returned `name_` and `main` used it, it would print garbage, or it would stop, or it would print “Ana Martínez Ruiz” by chance.

**A reference in a field is a promise**: “what I point to will live longer than I do”. Sometimes it can be kept, as with the keys of the `DressingRoom`. When you can't be sure, the fix is to stop borrowing: the field becomes `std::string name_;`, a copy of the name that belongs to the poster and dies with it.

### 4 · Who warns and who doesn't

GCC with `-Wall -Wextra` sees some cases and doesn't see others. Checked with GCC 15.2:

| Situation | GCC 15 |
|---|---|
| Returning the address of a local variable | Warning: *address of local variable returned* (and it returns `nullptr`) |
| Returning a reference to a local variable | Warning: *reference to local variable returned* |
| `int& f(int a) { return a; }` | Error, since C++23 |
| Keeping the reference returned by a function that is passed a temporary | Warning: *possibly dangling reference to a temporary* [-Wdangling-reference] |
| Reference to an element and then `push_back` | Nothing |
| Reference field to something that dies first | Nothing |
| `std::string_view` of a temporary `string` | Nothing |

The fourth row deserves an example, because it's the most treacherous one:

```cpp
const std::string& longer(const std::string& a, const std::string& b) {
    return a.size() > b.size() ? a : b;
}

const std::string& winner = longer(std::string{"Ana Martínez Ruiz"}, "Luis");
```

`longer` is correct: it returns one of the two it has been lent. But both are temporaries that die at the semicolon, and `winner` is left dangling. GCC suspects it, and that's why it says *possibly*: it doesn't look inside `longer`, it only sees a reference coming out of a call with temporaries. If you write `std::string winner = …`, the string is copied before they die, and the warning disappears.

### 5 · The detector: `-fsanitize=address`

For the cases the compiler doesn't see there is a tool that looks **at runtime**: AddressSanitizer, which comes with GCC. You compile with `-fsanitize=address`, and the program watches every read and every write. As soon as one of them touches memory that no longer belongs to anyone, it stops and says so. With the programs from sections 2 and 3, adding the read that was missing:

- Reading `first` after the `push_back`: *ERROR: AddressSanitizer: heap-use-after-free*, using the heap after freeing it.
- Reading the name on the poster: *ERROR: AddressSanitizer: stack-use-after-return*, using the stack of a function that has already returned.

It has a cost: the program runs about twice as slowly and uses more memory. That's why you use it when testing, not in the program you hand over. Chapter 24 uses it in depth.

::::{div}
:class: afondo

### 6 · Making a temporary live longer

There is one case in which a reference to a temporary **is** safe:

```cpp
std::string title() {
    return "Hamlet";
}

const std::string& t = title();
std::println("{}", t);
```

It prints `Hamlet`. When a local `const&` reference is bound **directly** to a temporary, C++ extends the life of the temporary until the reference dies. But only directly: if the temporary goes through a function that returns a reference, like `longer`, the rule doesn't reach it, and it dies at the semicolon. The safe thing is still the simple thing: `std::string t = title();`, which with the elision from chapter 8 copies nothing.

### 7 · `string_view`, a reference by another name

`std::string_view` is a view of a string: an address and a length, with no text of its own. It's very useful for passing text to functions without copying it. But it's a loan, just like `const std::string&`, and nothing in its name says so:

```cpp
std::string_view view = std::string{"a rather long string"};
std::println("{}", view);
```

The temporary `string` dies at the semicolon on the first line, and its block on the heap with it. `view` points to a block that has been returned, without a single warning from GCC. With GCC it prints garbage; with AddressSanitizer, *heap-use-after-free*. A `string_view` makes a good parameter and a bad field: inside a function, the borrowed text lives as long as the call lasts; if you keep it, nobody knows how long.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Returning the address of a local | Warning (and GCC returns `NULL`) | Warning; error in the simple case since C++23 | Doesn't compile (E0106, E0515) |
| Reference to an element and then growing | Dangling pointer, no warning | Dangling reference, no warning | Doesn't compile (E0502) |
| What is borrowed dies first | No warning | No warning, except in a few cases | Doesn't compile (E0597) |
| Who checks the rule | Nobody (ASan at runtime) | Nobody entirely (warnings, ASan) | The compiler: the borrow checker |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Security.** This isn't an exam technicality. Microsoft reported in 2019 that about 70% of the vulnerabilities it assigns a CVE to each year are memory errors. The Chromium project, which makes Chrome, gives the same figure for its serious security bugs, and adds that half of them are uses of memory that has already been freed: references that outlive their owner.
- **Libraries.** A loan slip points to a book on a shelf. If the book is withdrawn from the collection and another one takes its place, the slip still says “bookcase 12, shelf 3”, and whoever goes there will find a book, but not the right one. That's use after free: the address is good, what is there no longer is.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/chapters/lifetimes","texto":"The lifetimes of references, checked by the compiler: what is borrowed has to live longer."},
{"libro":"c","ruta":"/chapters/sanitizers","texto":"AddressSanitizer in C: the same `heap-use-after-free`, with `malloc` and `free`."}
]}
```

## What is still missing

Part II has followed the life of an object from beginning to end: it is born, it is copied, it is moved, it has an owner and it is lent. But all the objects of a class have been alike. A company has spotlights, followspots and projectors: they all turn on and off, each in its own way. Can you write a program that turns on “a light” without knowing which one it is, and have each one do its own thing?

## Exercises

1. **Does it dangle?** Which of these functions return a dangling reference? (a) `int& first(std::vector<int>& v) { return v[0]; }` (b) `int& twice(int x) { x *= 2; return x; }` (c) `const std::string& name(const Actor& a) { return a.name; }`

2. **No relocation.** In the program from section 2, which line would you add before `int& first` so that `first` is still valid after the `push_back`? Why is it a fragile solution?

3. **The index.** Rewrite section 2 keeping the index instead of the reference. What does `grades[i]` give after the `push_back`?

4. **Fixing the poster.** Change the field in section 3 so that the poster has its own name. What changes on the heap, at the last step?

5. **Does it warn?** For each case, say whether GCC warns: (a) `int* p = &v[0]; v.push_back(1);` (b) `std::string_view s = std::string{"hello"};` (c) `const int& r = std::max(1, 2);`

6. **The stage name.** In chapter 4, a reference was a stage name. Why does a **parameter** reference, like `const Spotlight& f`, almost never dangle, while a reference in a **field** can?

::::{div}
:class: afondo
7. **Hamlet again.** Is this code safe, and what is the value of `t`? `const std::string& t = std::string{"Hamlet"}.substr(0, 3);` And this? `const std::string& t = longer(title(), "King Lear");`

8. **A view that lasts.** Why is `void greet(std::string_view name) { std::println("Hello, {}", name); }` safe even if you call it with `greet(std::string{"Ana"})`?
::::

## Answers

1. (a) No: `v` belongs to the caller and is still alive. (b) Yes: `x` is local; with GCC 15 and C++23 it doesn't even compile. (c) No, if the `Actor` you pass lives longer than the reference returned; if it's called with a temporary `Actor`, it does dangle.
2. `grades.reserve(3);` (or more): with no relocation, the block doesn't change. It's fragile because all it takes is for someone to add another `push_back` for it to relocate again, and nothing warns you.
3. `std::size_t i{0};` and then `grades[i]`: it gives 7. An index doesn't point to a block, but to a place inside the `vector`, whatever its block is.
4. `std::string name_;`. The poster has its own string and its own block on the heap, which lives as long as `poster` does. At the end of `main`, the block is freed along with `poster`.
5. (a) No. (b) No. (c) Yes: *possibly dangling reference to a temporary*, because `std::max` returns a reference to one of the two temporaries.
6. A parameter lives only as long as the call lasts, and what is lent belongs to the caller, which is still alive until the function returns. A field lives as long as the object does, which can be much longer than what was lent.

::::{div}
:class: afondo
7. The first one is safe: `substr` returns a new `string` (by value), and the reference is bound directly to that temporary, which lives as long as the reference does: if you print `t`, you get `Ham`. The second one isn't: both temporaries, the one from `title()` and the one made from `"King Lear"`, go through `longer`, which returns a reference, and both die at the semicolon; GCC warns with -Wdangling-reference.
8. The temporary `std::string{"Ana"}` dies at the end of the line that makes the call, that is, **after** `greet` has ended. The view is used only inside the call. A `string_view` parameter is the intended use: lending for as long as the call lasts.
::::
