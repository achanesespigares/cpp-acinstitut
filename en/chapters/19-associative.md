---
title: Containers
subtitle: The booking ledger, the guest list and the mail slots
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

At the theater's box office there is a **booking ledger** sorted by name. To find out how many tickets Luis has, the clerk doesn't read the whole ledger: she opens it to the L's. At the door, the doorman carries the **guest list**: each name appears only once, and all he needs to know is whether someone is on it or not. And in the corridor with the dressing rooms are the **mail slots**: a rule turns each actor's name into a slot number, and the mail carrier goes straight to it, without looking at the others.

So far, this book has stored everything in a `vector`. For a cast of ten names that's enough. But with ten thousand people in the audience, the question “how many tickets does Luis have?” forces you to look at them one by one, and the question “how many does each person have?” forces you to keep a list of pairs and go through all of it each time someone buys.

## The question

What other ways of storing data does the library have? How are they built internally, in memory? And which one is best for each question?

## The idea

Besides `vector`, the library has two families of **associative** containers: you don't ask “what is at position 3?”, but “what is there under the key `"Luis"`?”.

- `std::map<K, V>` stores **key → value** pairs, always sorted by key. It's the booking ledger. `std::set<K>` stores only keys, with no repeats and in order: the guest list. Internally, both are a **tree** of nodes on the heap. To search, you go down the tree choosing left or right, and with a million keys about 20 steps are enough.
- `std::unordered_map<K, V>` and `std::unordered_set<K>` don't keep any order. A function, the **hash**, turns each key into a number, and that number says which **bucket** it goes in. They're the mail slots: to search, you work out the number and go straight there.

Both ask something of the key. The tree has to be able to compare it with `<`. The mail slots need to work out its hash and compare it with `==`.

## Building it

### 1 · A `map`: the booking ledger

Three sales: two tickets for Luis, one for Ana and one more for Luis.

:::{tip} Predict
Luis buys first. In what order will the names come out when you go through the `map`?
:::

```cpp
#include <map>
#include <print>
#include <string>

int main() {
    std::map<std::string, int> tickets;
    tickets["Luis"] += 2;
    tickets["Ana"] += 1;
    tickets["Luis"] += 1;
    for (const auto& [name, n] : tickets) {
        std::println("{}: {}", name, n);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/19-asociativos-1.json","config":{"etiqueta":"map","idea":"Each pair lives in its own node on the heap, and the map goes through them in the order of the keys, not of arrival.","titulo":"A map: the booking ledger"}}
```

You can see three things in the viewer:

- **`tickets["Luis"]` does everything.** If `"Luis"` is already there, it gives his number. If he isn't, it **creates** him with the default value, which for an `int` is 0, and then the `+= 2` adds to it. That's why line 7 creates the pair and leaves it at 2 in one go.
- **Each pair is a node, with its own block on the heap.** The block for `"Luis"` takes up 72 bytes. It has the key (a `std::string`, 32 bytes), the number (4) and the tree's machinery: a color and three addresses, that of its parent and those of the nodes that hang on its left and on its right. A `vector` stores its elements together in a single block; a `map` spreads them over as many blocks as there are pairs.
- **The order is that of the key, not of arrival.** Ana arrived later and comes out first, because `"Ana" < "Luis"`.

The loop on line 10 uses **structured bindings**: `const auto& [name, n]` gives two names to the two halves of each pair. Both are references that point inside the node; nothing is copied.

### 2 · The trap in `[ ]`

It's convenient for counting that `[]` creates what it doesn't find, but it's a trap when you only want to ask.

:::{tip} Predict
How many people do lines 12 and 16 print?
:::

```cpp
#include <map>
#include <print>
#include <string>

int main() {
    std::map<std::string, int> tickets;
    tickets["Ana"] = 1;
    tickets["Luis"] = 3;
    if (tickets["Pepe"] > 0) {
        std::println("Pepe has tickets");
    }
    std::println("{} people", tickets.size());
    if (tickets.contains("Marta")) {
        std::println("Marta has tickets");
    }
    std::println("{} people", tickets.size());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/19-asociativos-2.json","config":{"etiqueta":"[ ] creates","idea":"Asking about Pepe with [ ] creates an empty booking for him; contains asks without touching anything.","titulo":"The trap in [ ]"}}
```

Line 9 only wanted to look, and it has added Pepe with 0 tickets: the `map` goes from 2 to 3 people and gains a node. Along the way, the tree is rearranged and gets a new root; section 6 explains why. Line 13 asks about Marta with `contains`, which looks without changing anything, and the size is still 3.

There are four ways to read a key, and each one behaves differently when the key isn't there:

| Form | If the key isn't there | What it's for |
|---|---|---|
| `tickets["Pepe"]` | Creates it with the default value | Counting or writing down |
| `tickets.at("Pepe")` | Throws `std::out_of_range` (chapter 15) | Reading something that has to be there |
| `tickets.contains("Pepe")` | Gives `false` (since C++20) | Knowing whether it's there |
| `tickets.find("Pepe")` | Gives `tickets.end()` | Knowing whether it's there and, if so, using it |

`find` returns an **iterator**: a position inside the container, which gives the key with `->first` and the value with `->second`. If it doesn't find anything, it returns `end()`, the position “after the last one”:

```cpp
const auto where = tickets.find("Luis");
if (where != tickets.end()) {
    std::println("Luis has {}", where->second);
}
```

A `[]` doesn't work on a constant `map` either, because it might have to write. If a function receives `const std::map<…>&`, the compiler makes you use `at`, `contains` or `find`.

### 3 · A `set`: the guest list

A `set` is a `map` without values: just keys, each one once.

:::{tip} Predict
Line 9 tries to add Luis a second time. How many names will the list have at the end?
:::

```cpp
#include <print>
#include <set>
#include <string>

int main() {
    std::set<std::string> guests;
    guests.insert("Luis");
    guests.insert("Ana");
    const bool is_new = guests.insert("Luis").second;
    std::println("Is Luis new? {}", is_new);
    guests.insert("Marta");
    std::println("{}", guests);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/19-asociativos-3.json","config":{"etiqueta":"set","idea":"The second Luis doesn't go in: the set already has him, and it doesn't ask for any new block.","titulo":"A set: the guest list"}}
```

`insert` returns a pair: where the element is (an iterator) and whether it has just gone in (`.second`). The second Luis doesn't go in: there is no new node on the heap and `is_new` is `false`. At the end there are three names, in order, and `println` knows how to print the whole `set`: `{"Ana", "Luis", "Marta"}`.

Removing the repeats from a list is the typical job for a `set`: you put them all in and count the ones that are left.

### 4 · An `unordered_map`: the mail slots

The same booking ledger, now in mail slots.

:::{tip} Predict
Luis, Ana and Marta go in, in that order. In what order will they come out?
:::

```cpp
#include <print>
#include <string>
#include <unordered_map>

int main() {
    std::unordered_map<std::string, int> tickets;
    tickets["Luis"] = 2;
    tickets["Ana"] = 1;
    tickets["Marta"] = 4;
    for (const auto& [name, n] : tickets) {
        std::println("{}: {}", name, n);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/19-asociativos-4.json","config":{"etiqueta":"hash","idea":"The hash of each name chooses one of the 13 buckets; the order they come out in is neither alphabetical nor that of arrival.","titulo":"An unordered_map: the mail slots"}}
```

This time there was no way to predict it: out come Marta, Ana and Luis. The viewer shows why:

- With the first pair, the `unordered_map` asks the heap for an array of **13 buckets**, 8 bytes each: 104 bytes.
- For each name its hash is worked out, a 64-bit number obtained from the letters, and the bucket is the remainder of dividing it by 13. `"Luis"` falls in bucket 4, `"Ana"` in 10 and `"Marta"` in 8.
- The nodes (56 bytes: the address of the next one, the pair and the hash already worked out) form a single linked row, and each bucket points to where its own begin. (To be exact, the bucket holds the address of the node just before, which is what you need to insert or remove one; the viewer already shows the first one in the bucket.) Going through the `unordered_map` means following that row. If a new node's bucket is empty, GCC puts the node at the front of the row; if not, next to the others in its bucket. That's why these three come out in the reverse of the order they went in.

To search for `"Ana"`, you work out her hash, go to bucket 10 and look at the few nodes that are there. It doesn't matter how many names the container has. To keep the buckets almost empty, the container watches its **load**: elements divided by buckets. When it's about to go past 1, it asks for a larger array and distributes all the nodes again. With GCC 15, an `unordered_map<int, int>` goes from 13 to 29 buckets when element 14 goes in, and then to 59, 127, 257, 541…

### 5 · Choosing

The question you're going to ask the data chooses the container:

| Question | Container |
|---|---|
| What is at position *i*? Going through it in the order of arrival | `std::vector` |
| What value does this key have? Going through it **in order** of the keys | `std::map` |
| What value does this key have? The order doesn't matter | `std::unordered_map` |
| Is it there or not? No repeats, in order | `std::set` |
| Is it there or not? No repeats, the order doesn't matter | `std::unordered_set` |

And the cost of searching for a key, measured with GCC 15 and `-O2` on `int` keys (outside the automatic checks, on one machine; the exact numbers change from one to another, the proportions don't):

| Elements | `vector` (`ranges::find`) | `map` (`find`) | `unordered_map` (`find`) |
|---|---|---|---|
| 1,000 | ~170 ns | ~60 ns | ~3 ns |
| 100,000 | ~16,000 ns | ~400 ns | ~17 ns |
| 1,000,000 | ~200,000 ns | ~1,400 ns | ~27 ns |

With a thousand times more data, the `vector` takes about a thousand times longer: it goes through all of it. The `map` takes about 25 times longer, instead of the 2 times that going from 10 to 20 levels would call for. The difference comes from its nodes, spread all over the heap: each step down a level can be a slow visit to memory. The `unordered_map` is the one that changes least: it takes no more steps, but its nodes are spread all over memory too.

Even so, there is still a place for the `vector`. With few elements, going through one contiguous block is very fast. And if the data is loaded once and after that only looked up, a sorted `vector` with binary search (`std::ranges::lower_bound`, in the next chapter) uses less memory than a `map` and is just as fast or faster.

::::{div}
:class: afondo

### 6 · Inside the tree

A `set<int>` with rows 1, 2, 3, 4 and 5, inserted in order:

```cpp
#include <print>
#include <set>

int main() {
    std::set<int> rows;
    for (int i = 1; i <= 5; i++) {
        rows.insert(i);
    }
    std::println("{}", rows);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/19-asociativos-5.json","config":{"etiqueta":"red-black","idea":"When 3 goes in, the root becomes a different node: the tree rotates so as not to turn into a single row.","titulo":"The tree rebalances itself"}}
```

It's a **binary search tree**: at each node, what hangs on the left is smaller and what hangs on the right is larger. To search for 4, you start at the root and choose a side at each node.

If the numbers arrive in order and nobody does anything, each one hangs on the right of the one before. The tree turns into a row of five, and searching means checking them one by one again. The library's is a **red-black** tree. Each node has a color, and a few rules (the root is black, a red node has no red children and every path downward crosses the same number of blacks) force nodes to **rotate** when the tree leans to one side. In the viewer, when 3 goes in, the root is no longer 1 but 2. Thanks to those rules, a red-black tree with *n* nodes never goes past 2·log₂(*n* + 1) levels: at most about 40 for a million keys.

### 7 · Keys of your own

A `map` whose key is a `Color` needs to compare colors with `<`. Without that operator, `std::map<Color, int>` doesn't complain when it's declared: it complains when it's used. GCC 15's message takes up 66 lines, and the error is inside the library: *no match for 'operator<' (operand types are 'const Color' and 'const Color')*. It's what chapter 18 called a role with no requirements at the top.

The `<=>` from chapter 13 is enough. An `unordered_map` asks for more: `==` and a hash. Without a hash, you get 81 lines, with errors such as *use of deleted function* and, inside the library, *static assertion failed: hash function must be copy constructible*. The library comes with a hash for numbers, `string`s and pointers, and for a type of your own you write a specialization of `std::hash`:

```cpp
struct Color {
    int red;
    int green;
    int blue;
    auto operator<=>(const Color&) const = default;
};

template <>
struct std::hash<Color> {
    std::size_t operator()(const Color& c) const {
        return std::hash<int>{}(c.red * 65536 + c.green * 256 + c.blue);
    }
};
```

With this, `std::map<Color, int>` and `std::unordered_map<Color, int>` both work. A hash always has to give the same result for two equal keys. It doesn't have to give different numbers for different keys, but the more collisions there are, the fuller some buckets get and the closer searching gets to checking them one by one.
::::

:::{admonition} The same idea in three languages
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Pairs sorted by key | Nothing in the standard library (POSIX has `tsearch`) | `std::map` (red-black tree) | `BTreeMap` (B-tree) |
| Hash table | Nothing in the standard library (POSIX has `hsearch`) | `std::unordered_map` | `HashMap` |
| Sets | — | `std::set`, `std::unordered_set` | `BTreeSet`, `HashSet` |
| Reading a key that isn't there | — | `[]` creates it; `at` throws; `find` gives `end()` | `[]` stops the program (*panic*); `get` gives `None` |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Mathematics.** A `map` is a **function** with a finite domain: each key has one value, and a key can't have two (for that there is `std::multimap`). A `set` is a set, although in mathematics the elements have no order and in `std::set` they do. The buckets are **modular arithmetic**: the bucket is the remainder of dividing the hash by the number of buckets, and GCC chooses prime numbers (13, 29, 59, 127…). When you distribute by the remainder of dividing by a prime, keys that share a pattern (all of them even, for example) don't always fall in the same buckets.
- **History.** The idea of the hash is usually attributed to Hans Peter Luhn, an engineer at IBM, who proposed, in an internal memo in January 1953, splitting information up into “buckets” to search faster, with the elements of each bucket linked together: the row of nodes you can see in the viewer. The tree arrived two decades later. Rudolf Bayer published the “symmetric binary B-tree” in 1972, and in 1978 Leonidas Guibas and Robert Sedgewick got the red-black tree out of it. There are two versions of where the color comes from: that red was the one that came out best on the color laser printer they had at Xerox PARC, or that red and black were the pens they had at hand for drawing the trees. `std::map` and `std::set` come from Stepanov's STL (chapter 17); the `unordered_` ones arrived with C++11.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/colecciones","texto":"In Rust, `HashMap` and `BTreeMap`; reading a key that isn't there with `get` gives an `Option`, it doesn't create anything."},
{"libro":"go","ruta":"/capitulos/mapas","texto":"In Go, `map`s are hash tables, and reading a key that isn't there gives the zero value without creating it."},
{"libro":"haskell","ruta":"/capitulos/map-set","texto":"In Haskell, `Data.Map` is a balanced tree that never changes: inserting gives you a new tree."}
]}
```

## What is still missing

In these chapters `std::ranges::sort`, `count_if`, `find` and `transform` have been turning up, each on its own. The library has more than a hundred algorithms like these. How do you find the one you need? And can they be chained, for example “the people with more than two tickets, sorted and without repeats”, without writing a loop or copying the data at each step?

## Exercises

1. **In what order?** A `std::map<std::string, int>` receives `"Marta"`, `"Ana"` and `"Luis"`, in that order. What does a `for` that goes through it print? And if it were a `std::unordered_map`?

2. **The trap.** What is `tickets.size()` at the end?

   ```cpp
   std::map<std::string, int> tickets;
   tickets["Ana"] = 2;
   if (tickets["Luis"] == 0) {
       std::println("Luis has none");
   }
   const int pepe = tickets["Pepe"];
   ```

3. **Counting words.** With a `std::map<std::string, int>`, count how many times each word appears in `{"a", "b", "a", "c", "b", "a"}` and print the result with `println`.

4. **No repeats.** Given a `std::vector<std::string>` with the names of the people who have bought a ticket (some of them several times), print how many different people have bought one.

5. **Which one would you choose?** A container for each case:
   1. The grades on an exam, to get the average.
   2. The price of each seat, looked up by code (`"A12"`), and a price list in the order of the codes.
   3. The ID numbers already registered, to reject a repeated one.

6. **Look, don't touch.** Write `int how_many(const std::map<std::string, int>& m, const std::string& name)`, which returns `name`'s tickets, or 0 if the name isn't there. Why can't you use `m[name]`?

::::{div}
:class: afondo
7. **The tree that leans.** If you put 1, 2, 3, 4 and 5 into a search tree that never rotates, how tall would it be? How many levels, at most, does a red-black tree with 1,000,000 nodes have?

8. **A hash for `Color`.** Does this hash meet its obligation? What would happen to the `unordered_map`?

   ```cpp
   std::size_t operator()(const Color& c) const {
       return 7;
   }
   ```
::::

## Answers

1. `Ana`, `Luis`, `Marta`: you always go through a `map` in order of the keys. With an `unordered_map`, the order depends on the hashes, the number of buckets and the order in which the names went in: with GCC 15 you get `Luis`, `Ana`, `Marta`, but you can't count on any order.
2. 3. `tickets["Luis"]` creates Luis with 0 (and prints “Luis has none”), and `tickets["Pepe"]` creates Pepe.
3. `std::map<std::string, int> f; for (const std::string p : {"a", "b", "a", "c", "b", "a"}) { f[p]++; } std::println("{}", f);` prints `{"a": 3, "b": 2, "c": 1}`. Here the trap in `[]` is just what you need: the first time, it creates the word with 0.
4. `const std::set<std::string> distinct(names.begin(), names.end()); std::println("{}", distinct.size());`. An `unordered_set` will do too.
5. A `vector` (you only go through them). A `map` (you search by key and want the order). An `unordered_set` (all that matters is whether it's there), or a `set` if you also want them in order.
6. `const auto where = m.find(name); return where == m.end() ? 0 : where->second;` (or `m.contains(name) ? m.at(name) : 0`, which searches twice). `m[name]` doesn't compile: `m` is `const`, and `[]` might have to create the key.

::::{div}
:class: afondo
7. Five levels: a row, with each number hanging on the right of the one before. A red-black tree with a million nodes has at most 2·log₂(1,000,001) ≈ 40 levels; a perfectly balanced one would have 20.
8. Yes, it does: two equal colors give the same hash. But all the colors fall in the same bucket, that bucket's row contains everything, and searching for a color is looking at them one by one, as in an unsorted `vector`. The program works, but everything the `unordered_map` gains is lost.
::::
