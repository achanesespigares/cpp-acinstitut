---
title: "Project: a ray tracer"
subtitle: Dürer's machine
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Starting point

In 1525, Albrecht Dürer published a book in Nuremberg on the art of measuring, *Underweysung der Messung* (“Instruction in Measurement”). Almost at the end there is a print with two men drawing a lute that is on a table.

Into the wall they have driven a needle with a wide eye, which stands for the painter's eye. A long string passes through it. One of the men takes the end of the string to a point on the lute. Between the wall and the lute there is a wooden frame, and the other man adjusts two threads that cross exactly where the string goes through the frame. Then he closes a little door with a sheet of paper on it and marks a point where the threads cross. One point of the lute has passed onto the paper. And then they start over, point by point, until the paper has the whole lute, in perspective.

It's a drawing machine made with a needle, a string and a frame. And the frame is the same thing as a theater's proscenium arch: the opening through which the audience sees the stage.

## The question

Project 26 was reading and counting. Memory did the real work: where each word was and how many times a block was asked for.

This one is the other way around. It reads nothing: it has to make up an image, point by point, calculating with real numbers. How do you organize a program like that in C++? Which pieces of the book do you need this time? How long does it take, and can the work be divided up well between two cores?

## The idea

Dürer's machine, in a program. For each point of the image, a **ray** leaves the eye and goes through the frame at that point. You look for the first shape it hits. And at the point where it hits, you ask how much light gets there.

| Dürer | In the theater | In the program |
|---|---|---|
| The needle in the wall | The seat | `eye` |
| The frame | The proscenium arch | The image: 640 × 360 pixels |
| The string | The line of sight | A `Ray` |
| The lute | The stage and the actors | Four `Sphere`s |
| | The spotlight | `light` |

The ray goes the opposite way to the light. Light leaves the spotlight, bounces everywhere and only a part of it reaches the eye. If you follow the rays from the eye, you only calculate the ones that matter: one per pixel.

The pieces are few: a `struct` for the vectors, with operators (chapter 13), an `optional` for the hit that may not happen (chapter 14), a `vector` with the scene and, at the end, threads (chapter 23) and measurements (chapter 25).

## Building it

### 1 · Vectors that speak

Everything is points and directions in space: three real numbers. A `Vec3` has no rule to protect (any three numbers are a vector), so a `struct` with public fields is enough, with no constructor or methods (chapter 6). What it does need is to speak as on the blackboard, with free operators (chapter 13):

```cpp
struct Vec3 {
    double x;
    double y;
    double z;
};

Vec3 operator+(Vec3 a, Vec3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 operator-(Vec3 a, Vec3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Vec3 operator*(double k, Vec3 a) {
    return {k * a.x, k * a.y, k * a.z};
}

double dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 unit(Vec3 a) {
    return (1 / std::sqrt(dot(a, a))) * a;
}
```

`Vec3` takes up 24 bytes. It's small, and small things are passed by value (chapter 5).

`2 * v` multiplies by a number. The dot product, however, has a name: `dot(a, b)`. Writing it with `*` would be ambiguous, because there is more than one way to multiply two vectors, and an operator has to do what its symbol promises (chapter 13).

`unit` divides a vector by its length, $\sqrt{a \cdot a}$, so that it measures 1. The directions of the rays will always be unit vectors.

### 2 · A ray against a sphere

A ray leaves an `origin` $O$ in a `direction` $D$. Its points are $O + tD$, with $t \ge 0$ the distance traveled. A sphere with center $C$ and radius $r$ is the set of points at distance $r$ from $C$. The ray hits it when

$$|O + tD - C|^2 = r^2.$$

With $D$ a unit vector, and writing $b = (O - C) \cdot D$ and $c = |O - C|^2 - r^2$, that is a quadratic equation:

$$t^2 + 2bt + c = 0, \qquad t = -b \pm \sqrt{b^2 - c}.$$

If the discriminant $b^2 - c$ is negative, there is no solution: the ray misses the sphere. Otherwise, the first hit is the smaller root, $-b - \sqrt{b^2 - c}$, as long as it's positive; if it isn't, the sphere is behind (or the ray starts inside it, which doesn't happen here). Since the hit may not happen, `hit` returns a `std::optional<double>`:

:::{tip} Predict
The eye is at $(0, 1, 0)$ and the yellow sphere has its center at $(0, 1, 5)$ and radius 1. At what distance will a ray that looks straight ahead hit it? And one that looks up a little?
:::

```cpp
#include <cmath>
#include <optional>
#include <print>

struct Vec3 {
    double x;
    double y;
    double z;
};

Vec3 operator+(Vec3 a, Vec3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 operator-(Vec3 a, Vec3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Vec3 operator*(double k, Vec3 a) {
    return {k * a.x, k * a.y, k * a.z};
}

double dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 unit(Vec3 a) {
    return (1 / std::sqrt(dot(a, a))) * a;
}

struct Ray {
    Vec3 origin;
    Vec3 direction;
};

struct Sphere {
    Vec3 center;
    double radius;
    Vec3 color;
};

std::optional<double> hit(const Ray& r, const Sphere& e) {
    const Vec3 oc = r.origin - e.center;
    const double b = dot(oc, r.direction);
    const double c = dot(oc, oc) - e.radius * e.radius;
    const double d = b * b - c;
    if (d < 0) {
        return std::nullopt;
    }
    const double t = -b - std::sqrt(d);
    if (t < 1e-9) {
        return std::nullopt;
    }
    return t;
}

int main() {
    const Sphere yellow{{0, 1, 5}, 1, {0.95, 0.85, 0.3}};
    const Vec3 eye{0, 1, 0};
    const Ray straight{eye, {0, 0, 1}};
    const Ray upward{eye, unit({0, 0.5, 1})};
    const std::optional<double> t1 = hit(straight, yellow);
    const std::optional<double> t2 = hit(upward, yellow);
    std::println("{} {}", t1.value_or(-1), t2.value_or(-1));
}
```

The arrow doesn't go into the operators or into `dot` and `unit`: each call is one step.

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/27-rayos-1.json","sin_entrar":["operator+","operator-","operator*","dot","unit"],"config":{"etiqueta":"hit","idea":"Straight ahead, b = -5, c = 24 and the discriminant is 1: the ray hits at distance 4. Looking up a little, the discriminant is negative and hit returns an empty optional.","titulo":"A ray against a sphere"}}
```

Straight ahead, $b = -5$, $c = 24$, the discriminant is 1 and $t = 5 - 1 = 4$: the ray touches the sphere at its nearest point, $(0, 1, 4)$. Upward, the discriminant is $-4$, and `t2` is left empty. `value_or(-1)` prints it as `-1`. No magic numbers inside `hit`: the “it doesn't hit” travels in the type.

### 3 · Light: Lambert and the shadows

Once the ray has hit a shape at point $p$, you still have to know how much light gets there. You need two unit vectors: the **normal** $n$, which leaves the surface outward (on a sphere, from its center toward $p$), and the direction toward the light, $L$.

A matte surface receives more light the more directly it faces the spotlight: what gets there is proportional to the cosine of the angle between $n$ and $L$, which is their dot product. If it's negative, the spotlight is behind and nothing gets there:

$$\text{brightness} = \max(0,\; n \cdot L).$$

And before accepting that, a second ray leaves $p$ toward the spotlight: if it hits some shape before getting there, the point is in **shadow**. So that nothing is completely black, 10% of ambient light is added.

:::{tip} Predict
This ray looks a little down and to the right, and lands on the floor, just behind the yellow sphere as seen from the spotlight. What will `brightness` be at the end?
:::

```cpp
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <print>
#include <vector>

struct Vec3 {
    double x;
    double y;
    double z;
};

Vec3 operator+(Vec3 a, Vec3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 operator-(Vec3 a, Vec3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Vec3 operator*(double k, Vec3 a) {
    return {k * a.x, k * a.y, k * a.z};
}

double dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 unit(Vec3 a) {
    return (1 / std::sqrt(dot(a, a))) * a;
}

struct Ray {
    Vec3 origin;
    Vec3 direction;
};

struct Sphere {
    Vec3 center;
    double radius;
    Vec3 color;
};

std::optional<double> hit(const Ray& r, const Sphere& e) {
    const Vec3 oc = r.origin - e.center;
    const double b = dot(oc, r.direction);
    const double c = dot(oc, oc) - e.radius * e.radius;
    const double d = b * b - c;
    if (d < 0) {
        return std::nullopt;
    }
    const double t = -b - std::sqrt(d);
    if (t < 1e-9) {
        return std::nullopt;
    }
    return t;
}

Vec3 color(const Ray& r, const std::vector<Sphere>& scene, Vec3 light) {
    std::optional<double> nearest;
    std::size_t which = 0;
    for (std::size_t i = 0; i < scene.size(); i++) {
        const std::optional<double> t = hit(r, scene[i]);
        if (t && (!nearest || *t < *nearest)) {
            nearest = t;
            which = i;
        }
    }
    if (!nearest) {
        return {0.02, 0.02, 0.05};
    }
    const Sphere& e = scene[which];
    const Vec3 p = r.origin + *nearest * r.direction;
    const Vec3 n = unit(p - e.center);
    const Vec3 to_light = unit(light - p);
    double brightness = std::max(0.0, dot(n, to_light));
    const Ray shadow{p + 1e-6 * n, to_light};
    const double light_distance = std::sqrt(dot(light - p, light - p));
    for (const Sphere& other : scene) {
        const std::optional<double> t = hit(shadow, other);
        if (t && *t < light_distance) {
            brightness = 0;
        }
    }
    return (0.1 + 0.9 * brightness) * e.color;
}

int main() {
    const std::vector<Sphere> scene = {
        {{0, -1000, 0}, 1000, {0.6, 0.45, 0.3}},
        {{0, 1, 5}, 1, {0.95, 0.85, 0.3}},
    };
    const Vec3 light{-3, 5, 1};
    const Ray r{{0, 1, 0}, unit({0.2, -0.18, 1})};
    const Vec3 c = color(r, scene, light);
    std::println("{:.3f} {:.3f} {:.3f}", c.x, c.y, c.z);
}
```

The stage floor is a huge sphere, with radius 1000 and its center a thousand units below: close up it's almost flat, and that way all the shapes are of the same class. The arrow doesn't go into `hit` here either.

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/27-rayos-2.json","sin_entrar":["operator+","operator-","operator*","dot","unit","hit"],"config":{"etiqueta":"color","idea":"The ray misses the yellow sphere and hits only the floor. Lambert gives a brightness of 0.62, but the shadow ray hits the yellow sphere before it gets to the spotlight, and the brightness becomes 0.","titulo":"Light and shadow"}}
```

The first loop looks for the nearest shape: `nearest` starts out empty, and each closer hit replaces it. `which` remembers which shape it was, by its index in the `vector` (chapter 11: indexes, not references, into a `vector`).

On the floor, Lambert gives a brightness of 0.62. But the shadow ray hits the yellow sphere on its way to the spotlight, and the brightness becomes 0. Only the ambient light is left: 10% of the floor's color.

The shadow ray starts a tiny bit away from the surface, `1e-6 * n`: that way there's no risk, because of the rounding, of it hitting the very shape it leaves.

### 4 · The image, pixel by pixel

What's left is going through the frame. The simplest image format of all is **PPM**: the header `P3`, the width and the height, the maximum value (255), and then three numbers per pixel, red, green and blue, row by row. It's text, and almost any image program can open it.

For the pixel in column `col` and row `row`, the ray points to the center of its square in the frame, which is at distance 1.5 from the eye. `x` goes from left to right and `y` from top to bottom, with the center of the image at $(0, 0)$:

:::{tip} Predict
With an image of 3 × 3 pixels, which ones will see the yellow sphere, which ones the floor and which ones the background?
:::

```cpp
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <print>
#include <vector>

struct Vec3 {
    double x;
    double y;
    double z;
};

Vec3 operator+(Vec3 a, Vec3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 operator-(Vec3 a, Vec3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Vec3 operator*(double k, Vec3 a) {
    return {k * a.x, k * a.y, k * a.z};
}

double dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 unit(Vec3 a) {
    return (1 / std::sqrt(dot(a, a))) * a;
}

struct Ray {
    Vec3 origin;
    Vec3 direction;
};

struct Sphere {
    Vec3 center;
    double radius;
    Vec3 color;
};

std::optional<double> hit(const Ray& r, const Sphere& e) {
    const Vec3 oc = r.origin - e.center;
    const double b = dot(oc, r.direction);
    const double c = dot(oc, oc) - e.radius * e.radius;
    const double d = b * b - c;
    if (d < 0) {
        return std::nullopt;
    }
    const double t = -b - std::sqrt(d);
    if (t < 1e-9) {
        return std::nullopt;
    }
    return t;
}

Vec3 color(const Ray& r, const std::vector<Sphere>& scene, Vec3 light) {
    std::optional<double> nearest;
    std::size_t which = 0;
    for (std::size_t i = 0; i < scene.size(); i++) {
        const std::optional<double> t = hit(r, scene[i]);
        if (t && (!nearest || *t < *nearest)) {
            nearest = t;
            which = i;
        }
    }
    if (!nearest) {
        return {0.02, 0.02, 0.05};
    }
    const Sphere& e = scene[which];
    const Vec3 p = r.origin + *nearest * r.direction;
    const Vec3 n = unit(p - e.center);
    const Vec3 to_light = unit(light - p);
    double brightness = std::max(0.0, dot(n, to_light));
    const Ray shadow{p + 1e-6 * n, to_light};
    const double light_distance = std::sqrt(dot(light - p, light - p));
    for (const Sphere& other : scene) {
        const std::optional<double> t = hit(shadow, other);
        if (t && *t < light_distance) {
            brightness = 0;
        }
    }
    return (0.1 + 0.9 * brightness) * e.color;
}

int byte(double c) {
    return static_cast<int>(255 * std::clamp(c, 0.0, 1.0));
}

int main() {
    const int width = 3;
    const int height = 3;
    const std::vector<Sphere> scene = {
        {{0, -1000, 0}, 1000, {0.6, 0.45, 0.3}},
        {{0, 1, 5}, 1, {0.95, 0.85, 0.3}},
    };
    const Vec3 eye{0, 1, 0};
    const Vec3 light{-3, 5, 1};
    std::println("P3\n{} {}\n255", width, height);
    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++) {
            const double x = (2 * (col + 0.5) / width - 1) * width / height;
            const double y = 1 - 2 * (row + 0.5) / height;
            const Ray r{eye, unit({x, y, 1.5})};
            const Vec3 c = color(r, scene, light);
            std::println("{} {} {}", byte(c.x), byte(c.y), byte(c.z));
        }
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/27-rayos-3.json","sin_entrar":["operator+","operator-","operator*","dot","unit","hit","color","byte"],"config":{"etiqueta":"image","idea":"Nine rays, nine pixels. The top row and the sides of the middle one see the background; the center, the yellow sphere; the bottom row, the floor.","titulo":"The smallest image"}}
```

Nine rays, nine lines in the terminal. The top row looks over everything and sees the background, almost black. In the middle one, so do the sides, and the center finds the yellow sphere. The bottom row looks at the floor. `byte` turns each component, from 0 to 1, into a number from 0 to 255; `std::clamp` (C++17) cuts off whatever goes outside.

### 5 · The whole scene

With the pieces above, `main` just sets the stage: the floor, three actors (a red sphere, the yellow one and a blue one) and the spotlight at the top left.

:::{tip} Predict
The image has 640 × 360 pixels. How many rays will the program cast, counting the shadow ones? How long do you think it will take?
:::

```cpp
int main() {
    const int width = 640;
    const int height = 360;
    const std::vector<Sphere> scene = {
        {{0, -1000, 0}, 1000, {0.6, 0.45, 0.3}},
        {{-1.4, 0.7, 4.2}, 0.7, {0.85, 0.15, 0.2}},
        {{0, 1, 5}, 1, {0.95, 0.85, 0.3}},
        {{1.3, 0.5, 3.6}, 0.5, {0.2, 0.4, 0.9}},
    };
    const Vec3 eye{0, 1, 0};
    const Vec3 light{-3, 5, 1};
    std::println("P3\n{} {}\n255", width, height);
    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++) {
            const double x = (2 * (col + 0.5) / width - 1) * width / height;
            const double y = 1 - 2 * (row + 0.5) / height;
            const Ray r{eye, unit({x, y, 1.5})};
            const Vec3 c = color(r, scene, light);
            std::println("{} {} {}", byte(c.x), byte(c.y), byte(c.z));
        }
    }
}
```

```text
$ g++ -std=c++23 -Wall -Wextra -O2 rays.cpp -o rays
$ ./rays > scene.ppm
```

```{figure} ../images/27-scene.png
:alt: Three spheres, red, yellow and blue, on a brown floor, with their shadows to the right and a dark background.
:width: 100%

The whole scene: 640 × 360 pixels, 230,400 sight rays and 115,223 shadow rays.
```

The whole program has 114 lines and takes about 40 ms. It casts 230,400 sight rays, one per pixel, plus one shadow ray for each ray that hits something: 115,223 more. Each ray tries all four spheres.

At the back, the edge of the stage curves down: the floor is a sphere, and you can tell from a distance. The shadows fall to the right and backward, away from the spotlight, and the red sphere covers a piece of the yellow one.

The file, `scene.ppm`, takes up 1,950,931 bytes, and its SHA-256 is the same on the computer the book was written on and on the GitHub machine that checks the original Spanish edition, whether you compile it without optimizing, with `-O2` or with `-march=native`. Calculations with `double` follow the IEEE 754 standard, and the square root always gives the nearest number exactly: the same program, with the same compiler, paints the same bytes. The whole project, with the versions from the following sections, is in the [book's repository](https://github.com/achanesespigares/cpp-acinstitut/tree/main/en/projects/rays).

### 6 · Where does the time go?

:::{tip} Predict
What do you think takes longer: calculating the colors or writing the file?
:::

To make it noticeable, a bigger image, 1920 × 1080, measuring separately how long it takes to calculate all the colors and how long it takes to write them (median of 11, `-O2`):

| Part | Time |
|---|---|
| Calculating the 2,073,600 colors | ~82 ms |
| Writing them in text PPM | ~286 ms |

Writing costs three and a half times as much as calculating. Each pixel is three numbers turned into text with `std::println`, 17.6 MB in total. It's the lesson of chapter 25: what weighs most isn't what you think, and you have to measure it.

PPM has a binary variant, `P6`: the same header, and then each component in a single byte, without turning anything into text. The colors are stored in a `vector`, turned into bytes and written all at once:

```cpp
std::vector<unsigned char> bytes;
bytes.reserve(image.size() * 3);
for (const Vec3& c : image) {
    bytes.push_back(static_cast<unsigned char>(byte(c.x)));
    bytes.push_back(static_cast<unsigned char>(byte(c.y)));
    bytes.push_back(static_cast<unsigned char>(byte(c.z)));
}
std::print("P6\n{} {}\n255\n", width, height);
std::fflush(stdout);
std::fwrite(bytes.data(), 1, bytes.size(), stdout);
```

Writing now takes about 22 ms, and the file takes up 6.2 MB. The pixels are exactly the same. The `fflush` isn't strictly necessary: `print` and `fwrite` use the same `stdout` buffer, so the header goes out before the bytes anyway.

Other things you could change, measured:

- **Without optimizing** (`-O0`), calculating takes about 343 ms, four times as long, and writing as text, 2.3 s.
- **With `float` instead of `double`**, ~88 ms: it gains nothing. There is almost no data to move here, and calculating with `float` isn't any cheaper.
- **With `-O3 -march=native`**, ~95 ms: it doesn't gain anything either, and the image is identical.

### 7 · Two threads

Each pixel is calculated without looking at any other. It's the ideal case for splitting up the work between two cores (chapter 23): each thread paints some rows in its part of the `vector`, and neither writes where the other one does.

:::{tip} Predict
The first idea: one thread paints the top half and another the bottom half. Will it take half the time?
:::

No. By halves, calculating goes down from ~82 ms to ~59, not to 41. In the top half, 94% of the pixels are background: their rays don't hit anything and don't cast a shadow ray. In the bottom half, only 5%. The top thread finishes early and is left waiting for the other one.

The fix is to hand out alternate rows: one thread gets the even ones and the other gets the odd ones. That way they both have the same sky and the same floor:

```cpp
void paint(std::vector<Vec3>& image, int first, int step) {
    for (int row = first; row < height; row += step) {
        for (int col = 0; col < width; col++) {
            const double x = (2 * (col + 0.5) / width - 1) * width / height;
            const double y = 1 - 2 * (row + 0.5) / height;
            const Ray r{eye, unit({x, y, 1.5})};
            image[row * width + col] = color(r, scene, light);
        }
    }
}
```

```cpp
std::vector<Vec3> image(width * height);
{
    std::jthread a{[&image] { paint(image, 0, 2); }};
    std::jthread b{[&image] { paint(image, 1, 2); }};
}
```

Now it works: ~41 ms, exactly half. With four threads, ~50 ms: on a computer with two cores, the extra threads only get in the way. The image is identical byte by byte, and ThreadSanitizer doesn't find any race.

With binary writing and two threads, the whole 640 × 360 program takes about 10 ms instead of 40. Unlike project 26, almost nothing here is left in a single thread: no letters to turn into lowercase and no tables to join.

::::{div}
:class: afondo

### 8 · Mirrors

In 1980, Turner Whitted took the step that made ray tracing what it is today: when a ray hits a surface that reflects, you cast **another ray**, the reflected one, and its color is mixed with the color of the surface. And that ray can hit another mirror, and cast another one…

The reflected direction is calculated with the normal: $D' = D - 2(D \cdot n)\,n$. In the code, `color` calls itself, and a counter of `bounces` sets the limit:

```cpp
    const Vec3 own = (0.1 + 0.9 * brightness) * e.color;
    if (e.mirror == 0 || bounces == 0) {
        return own;
    }
    const Vec3 bounce = r.direction - 2 * dot(r.direction, n) * n;
    const Vec3 reflection = color({p + 1e-6 * n, bounce}, scene, light, bounces - 1);
    return (1 - e.mirror) * own + e.mirror * reflection;
}
```

`Sphere` gains a field, `mirror`, from 0 (matte) to 1 (a perfect mirror). With the yellow one at 70%:

```{figure} ../images/27-mirrors.png
:alt: The same scene, with the yellow sphere turned into a golden mirror that reflects the floor, the red sphere and the blue one.
:width: 100%

The yellow sphere, turned into a mirror: you can see the floor and the other two in it.
```

It costs little: ~89 ms compared with ~85 to calculate the big image, because only the pixels of the golden sphere cast one more ray. A function that calls itself (the recursion in chapter 4) always needs an end. Here `bounces` provides it: without it, between two mirrors facing each other, a ray could bounce forever, and each bounce is one more frame on the stack.

### 9 · Shapes of two classes

A flat floor would be more faithful than a huge sphere: the horizon would come out straight. But then there are two classes of shapes, and each one is hit and has its normal in its own way. C++ offers two paths, and both are in the book:

- **Inheritance** (chapter 12): an abstract base class `Shape` with virtual `hit`, `normal` and `color`, `Sphere` and `Plane` inheriting from it, and the scene as a `std::vector<std::unique_ptr<Shape>>`.
- **`variant`** (chapter 14): `Sphere` and `Plane` are still unrelated `struct`s, with functions `hit` and `normal` for each one, the scene is a `std::vector<std::variant<Sphere, Plane>>`, and you choose with `std::visit` and a generic lambda (chapter 16):

```cpp
const std::optional<double> t = std::visit([&r](const auto& f) { return hit(r, f); }, scene[i]);
```

The plane, at level 0, is hit where the ray comes down to that level: $t = (0 - O_y)/D_y$, if the ray goes downward.

```{figure} ../images/27-plane.png
:alt: The scene with the flat floor: the horizon is straight and the floor gets darker in the distance.
:width: 100%

With a flat floor, the horizon comes out straight.
```

The two versions give the same image, byte by byte. But here is how long each one takes to calculate the big image:

| | GCC 15 | Clang 18 |
|---|---|---|
| With `virtual` | ~62 ms | ~56 ms |
| With `variant` and `visit` | ~198 ms | ~56 ms |

With GCC, the version with `variant` is three times slower. With Clang, and with the same standard library, the two take the same time. If you look at the assembly (chapter 25), inside `color` GCC's version with `variant` touches the stack in 76 instructions, compared with 44 in the `virtual` one: it keeps copying the `optional` that `hit` returns from one place on the stack to another.

It isn't the language: it's how one particular compiler translates one particular piece of code. Neither of the two paths is “the fast one”. The only way to know is to measure, with the compiler that you'll actually be using.
::::

:::{admonition} The same idea in three languages
:class: seealso
A ray hitting a sphere, with its three-component vector:

```c
// C
struct vec3 { double x, y, z; };
struct vec3 subtract(struct vec3 a, struct vec3 b);   // no operators: functions with a name

bool hit(struct vec3 o, struct vec3 d, struct vec3 c, double r, double *t) {
    struct vec3 oc = subtract(o, c);
    double b = dot(oc, d);
    double disc = b * b - (dot(oc, oc) - r * r);
    if (disc < 0) return false;
    *t = -b - sqrt(disc);
    return *t >= 1e-9;
}
```

```cpp
// C++
std::optional<double> hit(const Ray& r, const Sphere& e) {
    const Vec3 oc = r.origin - e.center;                   // operator-
    const double b = dot(oc, r.direction);
    const double d = b * b - (dot(oc, oc) - e.radius * e.radius);
    if (d < 0) {
        return std::nullopt;
    }
    const double t = -b - std::sqrt(d);
    if (t < 1e-9) {
        return std::nullopt;
    }
    return t;
}
```

```rust
// Rust
fn hit(origin: Vec3, dir: Vec3, center: Vec3, radius: f64) -> Option<f64> {
    let oc = origin - center;                              // impl Sub for Vec3
    let b = dot(oc, dir);
    let d = b * b - (dot(oc, oc) - radius * radius);
    if d < 0.0 {
        return None;
    }
    let t = -b - d.sqrt();
    if t < 1e-9 { None } else { Some(t) }
}
```

| | C | C++ | Rust |
|---|---|---|---|
| `a - b` with vectors | You can't: `subtract(a, b)` | free `operator-` | `impl Sub for Vec3` |
| Passing a `Vec3` by value | It's copied | It's copied | It's moved, unless it has `#[derive(Clone, Copy)]` |
| “It doesn't hit” | A `bool` and the result through a pointer | `std::optional<double>` | `Option<f64>` |
| `2 * v` | `scale(2, v)` | `operator*(double, Vec3)` | `impl Mul<Vec3> for f64` |

Checked with GCC 15.2 and Rust 1.97.
:::

## Connections

- **Physics.** The cosine rule in section 3 is Lambert's law. Johann Heinrich Lambert published it in 1760 in *Photometria*, in Augsburg, a book about how to measure light. A perfectly matte surface, a “Lambertian” one, looks equally bright from any angle, and what it receives is proportional to the cosine of the angle at which the light reaches it. No real surface follows it completely (the Moon, for example, doesn't get darker toward the line that separates day from night, although it should), but it's so simple that it's still the basis of almost every graphics program.
- **History.** Dürer's machine took more than four centuries to get into a computer. In 1968, Arthur Appel, at IBM's research center in Yorktown Heights, presented a paper on how to shade machine-made drawings of solids. He cast one ray for each point, to see which surface was in front, and another toward the light, to know whether it was in shadow: the two rays in section 3. In June 1980, Turner Whitted, from Bell Labs, published “An Improved Illumination Model for Shaded Display” in *Communications of the ACM*. For each pixel, a tree of rays: the one that leaves the eye, the ones that bounce off mirrors, the ones that go through what is transparent and the ones that go to the lights. It's section 8. Today many graphics cards have circuits dedicated to casting rays.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"julia","ruta":"/chapters/vectors","texto":"In Julia, vectors belong to the language: adding, scaling and the dot product, without writing a single operator."},
{"libro":"rust","ruta":"/capitulos/traits","texto":"In Rust, Add, Sub and Mul are traits: the same idea as Vec3's operators, with the compiler checking each use."},
{"libro":"julia","ruta":"/chapters/plots","texto":"Drawing with Julia: from the numbers to the image, without writing the pixels by hand."}
]}
```

## And now

With this project the book comes to an end. It started with a program that printed one line, and it ends with one that paints a scene with lights, shadows and mirrors. Along the way almost all the pieces of C++ have come up: the objects that are born and die, the owners of memory, the references that can't outlive what they point to, the templates, the containers, the threads and the measurements. And at each step, the viewer has been the trujamán: it has pointed with its arrow to the line that was running and has told you what was happening in memory.

From here on, the path is yours. The two projects are in the book's repository for you to change: more actors, another spotlight, glass that bends the light, a camera that moves. Or a project of your own, one that you need, written with simplicity and checked with tests and measurements.

## Exercises

1. **Another actor.** Add a small green sphere to the scene, in front of the blue one. Do you have to change anything other than the scene's list?

2. **Without the offset.** Predict: if the shadow ray leaves from exactly `p`, without the `1e-6 * n`, will dark specks appear on the spheres? Try it.

3. **Two spotlights.** Add a second spotlight at $(3, 4, 0)$. Each one provides half the brightness. How many shadows will each sphere have now?

4. **Gamma correction.** Screens don't show brightness in proportion to the number: a 0.5 looks quite a bit darker than half. Write `std::sqrt(c)` instead of `c` inside `byte`. How does the image change?

5. **Smooth edges.** The edges of the spheres look like a staircase. Cast four rays per pixel, at the centers of the four quarters of its square, and take the average. How many pixels change? How long does it take?

6. **Why a `struct`?** `Vec3` is a `struct` with its fields in full view. Why not a class with private fields, like the `Hall` in chapter 6?

::::{div}
:class: afondo
7. **Four threads.** Generalize `paint` to divide the rows among `n` threads. How do you divide them? Is the image still the same?

8. **How many bounces?** With the golden sphere, compare the image with 0, 1, 3 and 10 bounces. Which images are the same? Why?
::::

## Answers

1. One more line in the scene is enough, for example `{{0.7, 0.3, 2.8}, 0.3, {0.2, 0.7, 0.3}}`. `color` goes through all the shapes, however many there are. 3658 pixels change: the sphere and its shadow.
2. Not one pixel changes, and none would change with the threshold in `hit` at 0 either. A ray that leaves the surface outward has $b = (O - C) \cdot D > 0$, so the smaller root, $-b - \sqrt{b^2 - c}$, is negative: `hit` doesn't see the sphere itself. Moving it away is a precaution, which other shapes do need.
3. With `for (const Vec3& light : lights)` around the calculation of the brightness and the shadow, adding up `brightness / lights.size()`. Each sphere has two shadows, one to each side, lighter where they only block one of the two spotlights. 110,826 pixels change.
4. The image gets lighter: the average value of the bytes goes from 44.6 to 90.8. `sqrt` raises small values more than big ones, and you can see the dim areas better.
5. 1714 pixels change, almost all of them on the edges of the spheres and of the shadows. The drawing takes about four times as long: four rays per pixel.
6. Because `Vec3` has no rule to protect: any three numbers are a valid vector. The `Hall` had an invariant (never more tickets sold than seats), and that's why it hid its fields. It's the convention from chapter 6: `struct` for cards without rules, `class` when there is something to guard. Making the ones in `Vec3` private would only force you to write `v.x()` instead of `v.x`, without protecting anything.

::::{div}
:class: afondo
7. `paint(image, k, n)` for `k` from 0 to `n - 1`, each one in its `jthread`, inside a `vector<std::jthread>`. The image is identical with 2 and with 4 threads. On a computer with two cores, four threads take longer than two (~50 ms compared with ~41).
8. 1, 3 and 10 bounces give exactly the same image, and 0 bounces gives the same one as without a mirror. With a single mirror, and a convex one, a reflected ray goes outward and can no longer hit it again: the second bounce never happens. With two mirrors, the bounces would change the image.
::::
