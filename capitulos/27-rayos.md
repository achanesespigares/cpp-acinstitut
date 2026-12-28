---
title: "Proyecto: un trazador de rayos"
subtitle: La máquina de Durero
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

En 1525, Alberto Durero publicó en Núremberg un libro sobre el arte de medir, *Underweysung der Messung*. Casi al final hay un grabado con dos hombres dibujando un laúd que está encima de una mesa.

En la pared han clavado una aguja de ojo ancho, que hace de ojo del pintor. Por ella pasa una cuerda larga. Uno de los hombres lleva la punta de la cuerda a un punto del laúd. Entre la pared y el laúd hay un marco de madera, y el otro hombre ajusta dos hilos que se cruzan justo donde la cuerda atraviesa el marco. Después cierra una portezuela con una hoja de papel y marca un punto en el cruce de los hilos. Un punto del laúd ha pasado al papel. Y vuelta a empezar, punto a punto, hasta que el papel tiene el laúd entero, en perspectiva.

Es una máquina de dibujar hecha con una aguja, una cuerda y un marco. Y el marco es lo mismo que la embocadura de un teatro: el hueco por el que el público ve la escena.

## La pregunta

El proyecto 26 era leer y contar. El trabajo de verdad lo hacía la memoria: dónde estaba cada palabra y cuántas veces se pedía un bloque.

Este es al revés. No lee nada: tiene que inventarse una imagen, punto a punto, haciendo cuentas con números reales. ¿Cómo se organiza un programa así en C++? ¿Qué piezas del libro hacen falta esta vez? ¿Cuánto tarda, y se reparte bien entre dos núcleos?

## La idea

La máquina de Durero, en un programa. Para cada punto de la imagen, un **rayo** sale del ojo y atraviesa el marco por ese punto. Se busca la primera figura con la que choca. Y en el punto del choque se pregunta cuánta luz le llega.

| Durero | En el teatro | En el programa |
|---|---|---|
| La aguja de la pared | La butaca | `ojo` |
| El marco | La embocadura | La imagen: 640 × 360 píxeles |
| La cuerda | La mirada | Un `Rayo` |
| El laúd | El escenario y los actores | Cuatro `Esfera` |
| | El foco | `luz` |

El rayo va al revés que la luz. La luz sale del foco, rebota en todas partes y solo una parte llega al ojo. Siguiendo los rayos desde el ojo, solo se calculan los que importan: uno por píxel.

Las piezas son pocas: una `struct` para los vectores, con operadores (capítulo 13), un `optional` para el choque que puede no ocurrir (capítulo 14), un `vector` con la escena y, al final, hilos (capítulo 23) y medidas (capítulo 25).

## Construcción

### 1 · Vectores que hablan

Todo son puntos y direcciones en el espacio: tres números reales. Un `Vec3` no tiene ninguna regla que proteger (cualquier terna de números es un vector), así que basta con una `struct` de campos públicos, sin constructor ni métodos (capítulo 6). Lo que sí necesita es hablar como en la pizarra, con operadores libres (capítulo 13):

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

double punto(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 unitario(Vec3 a) {
    return (1 / std::sqrt(punto(a, a))) * a;
}
```

`Vec3` ocupa 24 bytes. Es pequeño, y lo pequeño se pasa por valor (capítulo 5).

`2 * v` multiplica por un número. El producto escalar, en cambio, lleva nombre: `punto(a, b)`. Escribirlo con `*` sería ambiguo, porque hay más de una forma de multiplicar dos vectores, y un operador tiene que hacer lo que promete su símbolo (capítulo 13).

`unitario` divide un vector entre su longitud, $\sqrt{a \cdot a}$, para que mida 1. Las direcciones de los rayos serán siempre unitarias.

### 2 · Un rayo contra una esfera

Un rayo sale de un `origen` $O$ en una `direccion` $D$. Sus puntos son $O + tD$, con $t \ge 0$ la distancia recorrida. Una esfera de centro $C$ y radio $r$ es el conjunto de puntos a distancia $r$ de $C$. El rayo choca cuando

$$|O + tD - C|^2 = r^2.$$

Con $D$ unitario, y llamando $b = (O - C) \cdot D$ y $c = |O - C|^2 - r^2$, eso es una ecuación de segundo grado:

$$t^2 + 2bt + c = 0, \qquad t = -b \pm \sqrt{b^2 - c}.$$

Si el discriminante $b^2 - c$ es negativo, no hay solución: el rayo pasa de largo. Si no, el primer choque es la raíz pequeña, $-b - \sqrt{b^2 - c}$, siempre que sea positiva; si no lo es, la esfera queda detrás (o el rayo sale desde dentro de ella, que aquí no ocurre). Como el choque puede no ocurrir, `choca` devuelve un `std::optional<double>`:

:::{tip} Predice
El ojo está en $(0, 1, 0)$ y la esfera amarilla tiene centro $(0, 1, 5)$ y radio 1. ¿A qué distancia chocará un rayo que mira de frente? ¿Y uno que mira un poco hacia arriba?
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

double punto(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 unitario(Vec3 a) {
    return (1 / std::sqrt(punto(a, a))) * a;
}

struct Rayo {
    Vec3 origen;
    Vec3 direccion;
};

struct Esfera {
    Vec3 centro;
    double radio;
    Vec3 color;
};

std::optional<double> choca(const Rayo& r, const Esfera& e) {
    const Vec3 oc = r.origen - e.centro;
    const double b = punto(oc, r.direccion);
    const double c = punto(oc, oc) - e.radio * e.radio;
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
    const Esfera amarilla{{0, 1, 5}, 1, {0.95, 0.85, 0.3}};
    const Vec3 ojo{0, 1, 0};
    const Rayo recto{ojo, {0, 0, 1}};
    const Rayo arriba{ojo, unitario({0, 0.5, 1})};
    const std::optional<double> t1 = choca(recto, amarilla);
    const std::optional<double> t2 = choca(arriba, amarilla);
    std::println("{} {}", t1.value_or(-1), t2.value_or(-1));
}
```

La flecha no entra en los operadores ni en `punto` y `unitario`: cada llamada es un paso.

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/27-rayos-1.json","sin_entrar":["operator+","operator-","operator*","punto","unitario"],"config":{"etiqueta":"choca","idea":"De frente, b = -5, c = 24 y el discriminante es 1: el rayo choca a distancia 4. Mirando un poco hacia arriba, el discriminante sale negativo y choca devuelve un optional vacío.","titulo":"Un rayo contra una esfera"}}
```

De frente, $b = -5$, $c = 24$, el discriminante vale 1 y $t = 5 - 1 = 4$: el rayo toca la esfera en su punto más cercano, $(0, 1, 4)$. Hacia arriba, el discriminante es $-4$, y `t2` queda vacío. `value_or(-1)` lo escribe como `-1`. Nada de números mágicos dentro de `choca`: el «no choca» viaja en el tipo.

### 3 · La luz: Lambert y las sombras

Una vez que el rayo ha chocado con una figura en el punto $p$, falta saber cuánta luz le llega. Hacen falta dos vectores unitarios: la **normal** $n$, que sale de la superficie hacia fuera (en una esfera, de su centro hacia $p$), y la dirección hacia el foco, $L$.

Una superficie mate recibe más luz cuanto más de frente la mira el foco: lo que llega es proporcional al coseno del ángulo entre $n$ y $L$, que es su producto escalar. Si sale negativo, el foco está por detrás y no llega nada:

$$\text{brillo} = \max(0,\; n \cdot L).$$

Y antes de darlo por bueno, un segundo rayo sale de $p$ hacia el foco: si choca con alguna figura antes de llegar, el punto está en **sombra**. Para que nada quede negro del todo, se suma un 10 % de luz ambiente.

:::{tip} Predice
Este rayo mira un poco hacia abajo y a la derecha, y cae en el suelo, justo detrás de la esfera amarilla según se mira desde el foco. ¿Cuánto valdrá `brillo` al final?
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

double punto(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 unitario(Vec3 a) {
    return (1 / std::sqrt(punto(a, a))) * a;
}

struct Rayo {
    Vec3 origen;
    Vec3 direccion;
};

struct Esfera {
    Vec3 centro;
    double radio;
    Vec3 color;
};

std::optional<double> choca(const Rayo& r, const Esfera& e) {
    const Vec3 oc = r.origen - e.centro;
    const double b = punto(oc, r.direccion);
    const double c = punto(oc, oc) - e.radio * e.radio;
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

Vec3 color(const Rayo& r, const std::vector<Esfera>& escena, Vec3 luz) {
    std::optional<double> cerca;
    std::size_t cual = 0;
    for (std::size_t i = 0; i < escena.size(); i++) {
        const std::optional<double> t = choca(r, escena[i]);
        if (t && (!cerca || *t < *cerca)) {
            cerca = t;
            cual = i;
        }
    }
    if (!cerca) {
        return {0.02, 0.02, 0.05};
    }
    const Esfera& e = escena[cual];
    const Vec3 p = r.origen + *cerca * r.direccion;
    const Vec3 n = unitario(p - e.centro);
    const Vec3 hacia_luz = unitario(luz - p);
    double brillo = std::max(0.0, punto(n, hacia_luz));
    const Rayo sombra{p + 1e-6 * n, hacia_luz};
    const double hasta_luz = std::sqrt(punto(luz - p, luz - p));
    for (const Esfera& otra : escena) {
        const std::optional<double> t = choca(sombra, otra);
        if (t && *t < hasta_luz) {
            brillo = 0;
        }
    }
    return (0.1 + 0.9 * brillo) * e.color;
}

int main() {
    const std::vector<Esfera> escena = {
        {{0, -1000, 0}, 1000, {0.6, 0.45, 0.3}},
        {{0, 1, 5}, 1, {0.95, 0.85, 0.3}},
    };
    const Vec3 luz{-3, 5, 1};
    const Rayo r{{0, 1, 0}, unitario({0.2, -0.18, 1})};
    const Vec3 c = color(r, escena, luz);
    std::println("{:.3f} {:.3f} {:.3f}", c.x, c.y, c.z);
}
```

El suelo del escenario es una esfera enorme, de radio 1000, con el centro mil unidades por debajo: de cerca es casi plano, y así todas las figuras son de la misma clase. Aquí la flecha tampoco entra en `choca`.

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/27-rayos-2.json","sin_entrar":["operator+","operator-","operator*","punto","unitario","choca"],"config":{"etiqueta":"color","idea":"El rayo no toca la esfera amarilla: solo choca con el suelo. Lambert da un brillo de 0,62, pero el rayo de sombra choca con la esfera amarilla antes de llegar al foco, y el brillo pasa a 0.","titulo":"Luz y sombra"}}
```

El primer bucle busca la figura más cercana: `cerca` empieza vacío, y cada choque más próximo lo sustituye. Con `cual` se recuerda qué figura era, por su índice en el `vector` (capítulo 11: índices, no referencias, en un `vector`).

En el suelo, Lambert da un brillo de 0,62. Pero el rayo de sombra choca con la esfera amarilla de camino al foco, y el brillo pasa a 0. Queda solo la luz ambiente: el 10 % del color del suelo.

El rayo de sombra sale un poquito separado de la superficie, `1e-6 * n`: así, por los redondeos, no corre el riesgo de chocar con la misma figura de la que sale.

### 4 · La imagen, píxel a píxel

Falta recorrer el marco. El formato de imagen más sencillo que existe es el **PPM**: la cabecera `P3`, el ancho y el alto, el valor máximo (255), y después tres números por píxel, rojo, verde y azul, fila a fila. Es texto, y casi cualquier programa de imágenes lo abre.

Para el píxel de la columna `col` y la fila `fila`, el rayo apunta al centro de su casilla en el marco, que está a distancia 1,5 del ojo. `x` va de izquierda a derecha y `y` de arriba abajo, con el centro de la imagen en $(0, 0)$:

:::{tip} Predice
Con una imagen de 3 × 3 píxeles, ¿cuáles verán la esfera amarilla, cuáles el suelo y cuáles el fondo?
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

double punto(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 unitario(Vec3 a) {
    return (1 / std::sqrt(punto(a, a))) * a;
}

struct Rayo {
    Vec3 origen;
    Vec3 direccion;
};

struct Esfera {
    Vec3 centro;
    double radio;
    Vec3 color;
};

std::optional<double> choca(const Rayo& r, const Esfera& e) {
    const Vec3 oc = r.origen - e.centro;
    const double b = punto(oc, r.direccion);
    const double c = punto(oc, oc) - e.radio * e.radio;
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

Vec3 color(const Rayo& r, const std::vector<Esfera>& escena, Vec3 luz) {
    std::optional<double> cerca;
    std::size_t cual = 0;
    for (std::size_t i = 0; i < escena.size(); i++) {
        const std::optional<double> t = choca(r, escena[i]);
        if (t && (!cerca || *t < *cerca)) {
            cerca = t;
            cual = i;
        }
    }
    if (!cerca) {
        return {0.02, 0.02, 0.05};
    }
    const Esfera& e = escena[cual];
    const Vec3 p = r.origen + *cerca * r.direccion;
    const Vec3 n = unitario(p - e.centro);
    const Vec3 hacia_luz = unitario(luz - p);
    double brillo = std::max(0.0, punto(n, hacia_luz));
    const Rayo sombra{p + 1e-6 * n, hacia_luz};
    const double hasta_luz = std::sqrt(punto(luz - p, luz - p));
    for (const Esfera& otra : escena) {
        const std::optional<double> t = choca(sombra, otra);
        if (t && *t < hasta_luz) {
            brillo = 0;
        }
    }
    return (0.1 + 0.9 * brillo) * e.color;
}

int byte(double c) {
    return static_cast<int>(255 * std::clamp(c, 0.0, 1.0));
}

int main() {
    const int ancho = 3;
    const int alto = 3;
    const std::vector<Esfera> escena = {
        {{0, -1000, 0}, 1000, {0.6, 0.45, 0.3}},
        {{0, 1, 5}, 1, {0.95, 0.85, 0.3}},
    };
    const Vec3 ojo{0, 1, 0};
    const Vec3 luz{-3, 5, 1};
    std::println("P3\n{} {}\n255", ancho, alto);
    for (int fila = 0; fila < alto; fila++) {
        for (int col = 0; col < ancho; col++) {
            const double x = (2 * (col + 0.5) / ancho - 1) * ancho / alto;
            const double y = 1 - 2 * (fila + 0.5) / alto;
            const Rayo r{ojo, unitario({x, y, 1.5})};
            const Vec3 c = color(r, escena, luz);
            std::println("{} {} {}", byte(c.x), byte(c.y), byte(c.z));
        }
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/27-rayos-3.json","sin_entrar":["operator+","operator-","operator*","punto","unitario","choca","color","byte"],"config":{"etiqueta":"imagen","idea":"Nueve rayos, nueve píxeles. La fila de arriba y los lados de la del medio ven el fondo; el centro, la esfera amarilla; la fila de abajo, el suelo.","titulo":"La imagen más pequeña"}}
```

Nueve rayos, nueve líneas de la terminal. La fila de arriba mira por encima de todo y ve el fondo, casi negro. En la del medio, los lados también, y el centro da con la esfera amarilla. La fila de abajo mira al suelo. `byte` pasa cada componente, de 0 a 1, a un número de 0 a 255; `std::clamp` (C++17) corta lo que se salga.

### 5 · La escena entera

Con las piezas de arriba, `main` solo monta el escenario: el suelo, tres actores (una esfera roja, la amarilla y una azul) y el foco arriba a la izquierda.

:::{tip} Predice
La imagen tiene 640 × 360 píxeles. ¿Cuántos rayos lanzará el programa, contando los de sombra? ¿Cuánto crees que tardará?
:::

```cpp
int main() {
    const int ancho = 640;
    const int alto = 360;
    const std::vector<Esfera> escena = {
        {{0, -1000, 0}, 1000, {0.6, 0.45, 0.3}},
        {{-1.4, 0.7, 4.2}, 0.7, {0.85, 0.15, 0.2}},
        {{0, 1, 5}, 1, {0.95, 0.85, 0.3}},
        {{1.3, 0.5, 3.6}, 0.5, {0.2, 0.4, 0.9}},
    };
    const Vec3 ojo{0, 1, 0};
    const Vec3 luz{-3, 5, 1};
    std::println("P3\n{} {}\n255", ancho, alto);
    for (int fila = 0; fila < alto; fila++) {
        for (int col = 0; col < ancho; col++) {
            const double x = (2 * (col + 0.5) / ancho - 1) * ancho / alto;
            const double y = 1 - 2 * (fila + 0.5) / alto;
            const Rayo r{ojo, unitario({x, y, 1.5})};
            const Vec3 c = color(r, escena, luz);
            std::println("{} {} {}", byte(c.x), byte(c.y), byte(c.z));
        }
    }
}
```

```text
$ g++ -std=c++23 -Wall -Wextra -O2 rayos.cpp -o rayos
$ ./rayos > escena.ppm
```

```{figure} ../imagenes/27-escena.png
:alt: Tres esferas, roja, amarilla y azul, sobre un suelo marrón, con sus sombras hacia la derecha y fondo oscuro.
:width: 100%

La escena entera: 640 × 360 píxeles, 230 400 rayos de vista y 115 223 de sombra.
```

El programa entero tiene 114 líneas y tarda unos 40 ms. Lanza 230 400 rayos de vista, uno por píxel, y uno de sombra por cada rayo que da con algo: 115 223 más. Cada rayo prueba las cuatro esferas.

Al fondo, el borde del escenario se curva hacia abajo: el suelo es una esfera, y se nota a lo lejos. Las sombras caen hacia la derecha y hacia atrás, lejos del foco, y la roja tapa un trozo de la amarilla.

El archivo, `escena.ppm`, ocupa 1 950 931 bytes, y su SHA-256 es el mismo en este ordenador, en el de GitHub que comprueba el libro, sin optimizar, con `-O2` y con `-march=native`. Las cuentas con `double` siguen la norma IEEE 754, y la raíz cuadrada da siempre el número exacto más cercano: el mismo programa, con el mismo compilador, pinta los mismos bytes. El proyecto entero, con las versiones de las secciones siguientes, está en el [repositorio del libro](https://github.com/achanesespigares/cpp-acinstitut/tree/main/proyectos/rayos).

### 6 · ¿Dónde va el tiempo?

:::{tip} Predice
¿Qué crees que tarda más: calcular los colores o escribir el archivo?
:::

Para que se note, una imagen más grande, 1920 × 1080, midiendo por separado lo que tarda calcular todos los colores y lo que tarda escribirlos (mediana de 11, `-O2`):

| Parte | Tiempo |
|---|---|
| Calcular los 2 073 600 colores | ~82 ms |
| Escribirlos en PPM de texto | ~286 ms |

Escribir cuesta tres veces y media más que calcular. Cada píxel son tres números convertidos a texto con `std::println`, 17,6 MB en total. Es la lección del capítulo 25: lo que pesa no es lo que uno cree, y hay que medirlo.

El PPM tiene una variante binaria, `P6`: la misma cabecera, y después cada componente en un solo byte, sin convertir nada a texto. Se guardan los colores en un `vector`, se pasan a bytes y se escriben de una vez:

```cpp
std::vector<unsigned char> bytes;
bytes.reserve(imagen.size() * 3);
for (const Vec3& c : imagen) {
    bytes.push_back(static_cast<unsigned char>(byte(c.x)));
    bytes.push_back(static_cast<unsigned char>(byte(c.y)));
    bytes.push_back(static_cast<unsigned char>(byte(c.z)));
}
std::print("P6\n{} {}\n255\n", ancho, alto);
std::fflush(stdout);
std::fwrite(bytes.data(), 1, bytes.size(), stdout);
```

Escribir pasa a tardar unos 22 ms, y el archivo ocupa 6,2 MB. Los píxeles son exactamente los mismos. El `fflush` no es imprescindible: `print` y `fwrite` comparten el búfer de `stdout`, y la cabecera sale antes que los bytes de todas formas.

Otras cosas que se podrían tocar, medidas:

- **Sin optimizar** (`-O0`), calcular tarda unos 343 ms, cuatro veces más, y escribir en texto, 2,3 s.
- **Con `float` en vez de `double`**, ~88 ms: no gana nada. Aquí casi no hay datos que mover, y las cuentas con `float` no salen más baratas.
- **Con `-O3 -march=native`**, ~95 ms: tampoco gana, y la imagen sale idéntica.

### 7 · Dos hilos

Cada píxel se calcula sin mirar a ningún otro. Es el caso ideal para repartir el trabajo entre dos núcleos (capítulo 23): cada hilo pinta unas filas en su parte del `vector`, y ninguno escribe donde escribe el otro.

:::{tip} Predice
La primera idea: un hilo pinta la mitad de arriba y otro la de abajo. ¿Tardará la mitad?
:::

No. Por mitades, calcular baja de ~82 ms a ~59, no a 41. En la mitad de arriba, el 94 % de los píxeles es fondo: sus rayos no chocan con nada y no lanzan rayo de sombra. En la de abajo, solo el 5 %. El hilo de arriba termina pronto y se queda esperando al otro.

El arreglo es repartir filas alternas: un hilo las pares y otro las impares. Así los dos tienen el mismo cielo y el mismo suelo:

```cpp
void pinta(std::vector<Vec3>& imagen, int primera, int salto) {
    for (int fila = primera; fila < alto; fila += salto) {
        for (int col = 0; col < ancho; col++) {
            const double x = (2 * (col + 0.5) / ancho - 1) * ancho / alto;
            const double y = 1 - 2 * (fila + 0.5) / alto;
            const Rayo r{ojo, unitario({x, y, 1.5})};
            imagen[fila * ancho + col] = color(r, escena, luz);
        }
    }
}
```

```cpp
std::vector<Vec3> imagen(ancho * alto);
{
    std::jthread a{[&imagen] { pinta(imagen, 0, 2); }};
    std::jthread b{[&imagen] { pinta(imagen, 1, 2); }};
}
```

Ahora sí: ~41 ms, la mitad justa. Con cuatro hilos, ~50 ms: en un ordenador de dos núcleos, los hilos de más solo se estorban. La imagen es idéntica byte a byte, y ThreadSanitizer no encuentra ninguna carrera.

Con escritura binaria y dos hilos, el programa entero de 640 × 360 tarda unos 10 ms en vez de 40. A diferencia del proyecto 26, aquí casi nada se queda en un solo hilo: ni minúsculas que pasar ni tablas que juntar.

::::{div}
:class: afondo

### 8 · Espejos

En 1980, Turner Whitted dio el paso que convirtió el trazado de rayos en lo que es hoy: cuando un rayo choca con una superficie que refleja, se lanza **otro rayo**, el reflejado, y su color se mezcla con el de la superficie. Y ese rayo puede chocar con otro espejo, y lanzar otro…

La dirección reflejada se calcula con la normal: $D' = D - 2(D \cdot n)\,n$. En el código, `color` se llama a sí misma, y un contador de `rebotes` pone el límite:

```cpp
    const Vec3 propio = (0.1 + 0.9 * brillo) * e.color;
    if (e.espejo == 0 || rebotes == 0) {
        return propio;
    }
    const Vec3 rebote = r.direccion - 2 * punto(r.direccion, n) * n;
    const Vec3 reflejo = color({p + 1e-6 * n, rebote}, escena, luz, rebotes - 1);
    return (1 - e.espejo) * propio + e.espejo * reflejo;
}
```

`Esfera` gana un campo, `espejo`, de 0 (mate) a 1 (espejo perfecto). Con la amarilla al 70 %:

```{figure} ../imagenes/27-espejos.png
:alt: La misma escena, con la esfera amarilla convertida en un espejo dorado que refleja el suelo, la esfera roja y la azul.
:width: 100%

La esfera amarilla, convertida en espejo: se ven en ella el suelo y las otras dos.
```

Cuesta poco: ~89 ms frente a ~85 para calcular la imagen grande, porque solo los píxeles de la esfera dorada lanzan un rayo más. Una función que se llama a sí misma (la recursión del capítulo 4) necesita siempre un final. Aquí lo pone `rebotes`: sin él, entre dos espejos frente a frente un rayo podría rebotar sin fin, y cada rebote es un marco más en la pila.

### 9 · Figuras de dos clases

Un suelo plano sería más fiel que una esfera enorme: el horizonte saldría recto. Pero entonces hay dos clases de figuras, y cada una choca y tiene su normal a su manera. C++ ofrece dos caminos, y los dos están en el libro:

- **Herencia** (capítulo 12): una clase base abstracta `Figura` con `choca`, `normal` y `color` virtuales, `Esfera` y `Plano` que heredan, y la escena como `std::vector<std::unique_ptr<Figura>>`.
- **`variant`** (capítulo 14): `Esfera` y `Plano` siguen siendo `struct` sin parentesco, con funciones `choca` y `normal` para cada una, la escena es un `std::vector<std::variant<Esfera, Plano>>`, y se elige con `std::visit` y una lambda genérica (capítulo 16):

```cpp
const std::optional<double> t = std::visit([&r](const auto& f) { return choca(r, f); }, escena[i]);
```

El plano, a la altura 0, choca donde el rayo baja a esa altura: $t = (0 - O_y)/D_y$, si el rayo va hacia abajo.

```{figure} ../imagenes/27-plano.png
:alt: La escena con el suelo plano: el horizonte es recto y el suelo se oscurece a lo lejos.
:width: 100%

Con un suelo plano, el horizonte sale recto.
```

Las dos versiones dan la misma imagen, byte a byte. Pero al medirlas, calcular la imagen grande:

| | GCC 15 | Clang 18 |
|---|---|---|
| Con `virtual` | ~62 ms | ~56 ms |
| Con `variant` y `visit` | ~198 ms | ~56 ms |

Con GCC, la versión con `variant` es tres veces más lenta. Con Clang, y con la misma biblioteca estándar, las dos tardan lo mismo. Mirando el ensamblador (capítulo 25), dentro de `color` la versión de GCC con `variant` toca la pila en 76 instrucciones, frente a 44 en la de `virtual`: va copiando el `optional` que devuelve `choca` de un sitio a otro de la pila.

No es el lenguaje: es cómo un compilador concreto traduce un código concreto. Ninguno de los dos caminos es «el rápido». La única forma de saberlo es medir, con el compilador que se use de verdad.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
El choque de un rayo con una esfera, con su vector de tres componentes:

```c
// C
struct vec3 { double x, y, z; };
struct vec3 resta(struct vec3 a, struct vec3 b);   // sin operadores: funciones con nombre

bool choca(struct vec3 o, struct vec3 d, struct vec3 c, double r, double *t) {
    struct vec3 oc = resta(o, c);
    double b = punto(oc, d);
    double disc = b * b - (punto(oc, oc) - r * r);
    if (disc < 0) return false;
    *t = -b - sqrt(disc);
    return *t >= 1e-9;
}
```

```cpp
// C++
std::optional<double> choca(const Rayo& r, const Esfera& e) {
    const Vec3 oc = r.origen - e.centro;                   // operator-
    const double b = punto(oc, r.direccion);
    const double d = b * b - (punto(oc, oc) - e.radio * e.radio);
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
fn choca(origen: Vec3, dir: Vec3, centro: Vec3, radio: f64) -> Option<f64> {
    let oc = origen - centro;                              // impl Sub for Vec3
    let b = punto(oc, dir);
    let d = b * b - (punto(oc, oc) - radio * radio);
    if d < 0.0 {
        return None;
    }
    let t = -b - d.sqrt();
    if t < 1e-9 { None } else { Some(t) }
}
```

| | C | C++ | Rust |
|---|---|---|---|
| `a - b` con vectores | No se puede: `resta(a, b)` | `operator-` libre | `impl Sub for Vec3` |
| Pasar un `Vec3` por valor | Se copia | Se copia | Se mueve, salvo que lleve `#[derive(Clone, Copy)]` |
| «No choca» | Un `bool` y el resultado por un puntero | `std::optional<double>` | `Option<f64>` |
| `2 * v` | `escala(2, v)` | `operator*(double, Vec3)` | `impl Mul<Vec3> for f64` |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Física.** La regla del coseno de la sección 3 es la ley de Lambert. Johann Heinrich Lambert la publicó en 1760 en *Photometria*, en Augsburgo, un libro sobre cómo medir la luz. Una superficie perfectamente mate, «lambertiana», se ve igual de brillante desde cualquier ángulo, y lo que recibe es proporcional al coseno del ángulo con que le llega la luz. Ninguna superficie de verdad lo cumple del todo (la Luna, por ejemplo, no se oscurece hacia la línea que separa el día de la noche, como debería), pero es tan sencilla que sigue siendo la base de casi todos los programas de gráficos.
- **Historia.** La máquina de Durero tardó más de cuatro siglos en pasar a un ordenador. En 1968, Arthur Appel, en el centro de investigación de IBM en Yorktown Heights, presentó un artículo sobre cómo sombrear dibujos de sólidos hechos por máquina. Lanzaba un rayo por cada punto para ver qué superficie quedaba delante, y otro hacia la luz para saber si estaba en sombra: los dos rayos de la sección 3. En junio de 1980, Turner Whitted, de los Laboratorios Bell, publicó en *Communications of the ACM* «An Improved Illumination Model for Shaded Display». Para cada píxel, un árbol de rayos: el que sale del ojo, los que rebotan en los espejos, los que atraviesan lo transparente y los que van a las luces. Es la sección 8. Hoy muchas tarjetas gráficas tienen circuitos dedicados a lanzar rayos.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"julia","ruta":"/capitulos/vectores","texto":"En Julia, los vectores son del lenguaje: sumar, escalar y el producto escalar, sin escribir ningún operador."},
{"libro":"rust","ruta":"/capitulos/traits","texto":"En Rust, Add, Sub y Mul son traits: la misma idea que los operadores de Vec3, con el compilador comprobando cada uso."},
{"libro":"julia","ruta":"/capitulos/graficos","texto":"Dibujar con Julia: de los números a la imagen, sin escribir los píxeles a mano."}
]}
```

## Y ahora

Con este proyecto se acaba el libro. Empezó con un programa que escribía una línea, y termina con uno que pinta una escena con luces, sombras y espejos. Por el camino han salido casi todas las piezas de C++: los objetos que nacen y mueren, los dueños de la memoria, las referencias que no pueden sobrevivir a lo que señalan, las plantillas, los contenedores, los hilos y las medidas. Y en cada paso, el visualizador ha hecho de trujamán: ha señalado con su flecha la línea que se ejecutaba y ha contado lo que pasaba en la memoria.

A partir de aquí, el camino es tuyo. Los dos proyectos están en el repositorio del libro para cambiarlos: más actores, otro foco, cristales que tuerzan la luz, una cámara que se mueva. O un proyecto propio, uno que te haga falta, escrito con llaneza y comprobado con pruebas y medidas.

## Ejercicios

1. **Otro actor.** Añade a la escena una esfera verde pequeña, delante de la azul. ¿Hace falta cambiar algo más que la lista de la escena?

2. **Sin separar la sombra.** Predice: si el rayo de sombra sale justo de `p`, sin el `1e-6 * n`, ¿aparecerán motas oscuras en las esferas? Pruébalo.

3. **Dos focos.** Añade un segundo foco en $(3, 4, 0)$. Cada uno aporta la mitad del brillo. ¿Cuántas sombras tendrá ahora cada esfera?

4. **Corrección gamma.** Las pantallas no muestran el brillo en proporción al número: un 0,5 se ve bastante más oscuro que la mitad. Escribe `std::sqrt(c)` en vez de `c` dentro de `byte`. ¿Cómo cambia la imagen?

5. **Bordes suaves.** Los bordes de las esferas salen en escalera. Lanza cuatro rayos por píxel, en los centros de las cuatro cuartas partes de su casilla, y haz la media. ¿Cuántos píxeles cambian? ¿Cuánto tarda?

6. **¿Por qué `struct`?** `Vec3` es una `struct` con los campos a la vista. ¿Por qué no una clase con los campos privados, como la `Sala` del capítulo 6?

::::{div}
:class: afondo
7. **Cuatro hilos.** Generaliza `pinta` para repartir las filas entre `n` hilos. ¿Cómo se reparten? ¿La imagen sale igual?

8. **¿Cuántos rebotes?** Con la esfera dorada, compara la imagen con 0, 1, 3 y 10 rebotes. ¿Cuáles salen iguales? ¿Por qué?
::::

## Solucionario

1. Basta con una línea más en la escena, por ejemplo `{{0.7, 0.3, 2.8}, 0.3, {0.2, 0.7, 0.3}}`. `color` recorre todas las figuras, sean cuantas sean. Cambian 3658 píxeles: la esfera y su sombra.
2. No cambia ni un píxel, y tampoco cambiaría con el umbral de `choca` a 0. Un rayo que sale de la superficie hacia fuera tiene $b = (O - C) \cdot D > 0$, así que la raíz pequeña, $-b - \sqrt{b^2 - c}$, es negativa: `choca` no ve la propia esfera. La separación es una precaución, que en otras figuras sí hace falta.
3. Con `for (const Vec3& luz : luces)` alrededor del cálculo del brillo y de la sombra, sumando `brillo / luces.size()`. Cada esfera tiene dos sombras, una hacia cada lado, más claras donde solo tapan uno de los dos focos. Cambian 110 826 píxeles.
4. La imagen se aclara: el valor medio de los bytes pasa de 44,6 a 90,8. `sqrt` sube más los valores pequeños que los grandes, y las zonas en penumbra se ven mejor.
5. Cambian 1714 píxeles, casi todos en los bordes de las esferas y de las sombras. El dibujo tarda unas cuatro veces más: cuatro rayos por píxel.
6. Porque `Vec3` no tiene ninguna regla que proteger: cualquier terna de números es un vector válido. La `Sala` tenía un invariante (nunca más entradas vendidas que butacas), y por eso escondía sus campos. Es la costumbre del capítulo 6: `struct` para fichas sin reglas, `class` cuando hay algo que guardar. Hacer privados los de `Vec3` solo obligaría a escribir `v.x()` en vez de `v.x`, sin proteger nada.

::::{div}
:class: afondo
7. `pinta(imagen, k, n)` para `k` de 0 a `n - 1`, cada uno en su `jthread`, dentro de un `vector<std::jthread>`. La imagen sale idéntica con 2 y con 4 hilos. En un ordenador de dos núcleos, cuatro hilos tardan más que dos (~50 ms frente a ~41).
8. 1, 3 y 10 rebotes dan exactamente la misma imagen, y 0 rebotes, la misma que sin espejo. Con un solo espejo, y convexo, un rayo reflejado sale hacia fuera y ya no puede volver a darle: el segundo rebote no llega a ocurrir. Con dos espejos, los rebotes sí cambiarían la imagen.
::::
