---
title: Conceptos
subtitle: Los requisitos del casting
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

Un anuncio de casting dice lo que hace falta **antes** de la prueba: «se busca actriz que cante y sepa montar a caballo». Quien no canta no pasa de la puerta. Sería absurdo descubrirlo en mitad del segundo acto, con el público delante, cuando el personaje rompe a cantar.

Eso es lo que pasó con el `Color` del capítulo anterior. El papel en blanco, `mayor`, no decía qué pedía. El compilador escribió la copia para `Color`, avanzó por ella y se encontró el problema en la línea 5, dentro de la plantilla, en mitad de la función: `a < b` no existía. Con plantillas de la biblioteca, ese descubrimiento tardío llena pantallas.

## La pregunta

¿Se puede escribir en la cabecera de una plantilla lo que pide al tipo, para que el compilador lo compruebe **en la puerta**, en la llamada, y diga con claridad qué falta?

## La idea

Un **concepto** es un requisito con nombre sobre un tipo: «se puede comparar con `<`», «es un número entero», «se puede copiar». Se escribe en lugar de `typename`:

```cpp
template <std::totally_ordered T>
T mayor(const T& a, const T& b);
```

Ahora el papel dice lo que pide. Antes de escribir ninguna copia, el compilador comprueba si el tipo lo cumple. Si no, el error sale en la llamada y dice qué requisito ha fallado. Los conceptos están en el lenguaje desde C++20, y la biblioteca trae muchos ya hechos en `<concepts>`.

Un concepto es una pregunta que se responde al compilar: `std::totally_ordered<int>` vale `true`, y `std::totally_ordered<Color>`, `false`.

## Construcción

### 1 · El requisito en la cabecera

El mismo `mayor` del capítulo anterior, con un concepto de la biblioteca en lugar de `typename`, y el mismo `Color` sin comparaciones:

:::{tip} Predice
En el capítulo 17, el error salía en la línea 5, dentro de la plantilla. ¿Dónde saldrá ahora?
:::

```cpp
#include <concepts>
#include <print>

template <std::totally_ordered T>
T mayor(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

struct Color {
    int rojo;
    int verde;
    int azul;
};

int main() {
    const Color rojo{255, 0, 0};
    const Color azul{0, 0, 255};
    const Color c = mayor(rojo, azul);
    std::println("{} {} {}", c.rojo, c.verde, c.azul);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/18-conceptos-1.json","config":{"etiqueta":"concepto","idea":"El error sale en la línea 21, en la llamada: Color no pasa de la puerta.","titulo":"El requisito en la cabecera"}}
```

El error está ahora en la **llamada**, la línea 21, y dice dos cosas:

- *no matching function for call to 'mayor(const Color&, const Color&)'*: no hay ningún `mayor` que acepte un `Color`.
- *constraints not satisfied*: el motivo. `mayor` pide `totally_ordered`, y `Color` no lo cumple.

Las notas que siguen señalan la línea 5, pero ya no el `a < b` del cuerpo: señalan la cabecera de `mayor`, la candidata que se ha quedado fuera. Después, GCC añade una lista de notas que bajan hasta el fondo del concepto. Allí aparece una sorpresa: la primera expresión que falla no es `a < b`, sino `a == b`. `std::totally_ordered` pide más que `<`: pide los seis operadores de comparación (`<`, `>`, `<=`, `>=`, `==` y `!=`), y que todos estén de acuerdo en un mismo orden total. Al leer el concepto en la cabecera se sabe exactamente qué hay que darle al `Color`.

### 2 · Un concepto propio

Si `mayor` solo usa `<`, pedir los seis operadores es pedir demasiado. Un concepto propio pide justo lo que hace falta:

```cpp
#include <concepts>
#include <print>

template <typename T>
concept Ordenable = requires(const T& a, const T& b) {
    { a < b } -> std::convertible_to<bool>;
};

template <Ordenable T>
T mayor(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

struct Color {
    int rojo;
    int verde;
    int azul;
};

int main() {
    const Color rojo{255, 0, 0};
    const Color azul{0, 0, 255};
    const Color c = mayor(rojo, azul);
    std::println("{} {} {}", c.rojo, c.verde, c.azul);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/18-conceptos-2.json","config":{"etiqueta":"requires","idea":"El compilador señala la línea 6: la expresión que el concepto pide y que Color no sabe hacer.","titulo":"Un concepto propio"}}
```

Se lee así:

- `concept Ordenable = …` define el concepto: un nombre y una condición que se calcula al compilar.
- `requires(const T& a, const T& b) { … }` imagina dos valores de tipo `T`, `a` y `b`, sin crearlos, y enumera lo que tiene que poder escribirse con ellos.
- `{ a < b } -> std::convertible_to<bool>;` pide que `a < b` compile y que lo que da se pueda usar como un `bool`.

Ahora la nota del error apunta a nuestra línea 6: *the required expression '(a < b)' is invalid*. Es el mensaje del capítulo 17, pero en la cabecera del papel, no en el segundo acto.

### 3 · Cumplir el requisito

Para que `Color` pase la puerta, basta con darle lo que pide. Con el `<=>` del capítulo 13, el compilador escribe el `<`:

```cpp
#include <compare>
#include <concepts>
#include <print>

template <typename T>
concept Ordenable = requires(const T& a, const T& b) {
    { a < b } -> std::convertible_to<bool>;
};

template <Ordenable T>
T mayor(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

struct Color {
    int rojo;
    int verde;
    int azul;

    auto operator<=>(const Color&) const = default;
};

int main() {
    const Color rojo{255, 0, 0};
    const Color azul{0, 0, 255};
    const Color c = mayor(rojo, azul);
    std::println("{} {} {}", c.rojo, c.verde, c.azul);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/18-conceptos-3.json","config":{"etiqueta":"Color ordenable","idea":"El concepto no deja rastro al ejecutar: mayor<Color> es una función normal.","titulo":"Cumplir el requisito"}}
```

Con el requisito cumplido, el programa se ejecuta como cualquier otro: aparece `mayor<Color>`, compara campo a campo y devuelve el rojo, porque el primer campo ya decide (255 frente a 0). El concepto **no cuesta nada** al ejecutar: es una comprobación del compilador, y en el programa que corre no queda ni rastro de ella.

### 4 · Elegir según el tipo

Un concepto también sirve para tener dos versiones de una función y que el compilador elija según lo que llegue. La forma corta, `std::integral auto`, es una plantilla con el requisito escrito en el parámetro:

:::{tip} Predice
`'a'` es un `char`. ¿A cuál de las dos versiones irá?
:::

```cpp
#include <concepts>
#include <print>

void describir(std::integral auto x) {
    std::println("{} es un entero", x);
}

void describir(std::floating_point auto x) {
    std::println("{} es un real", x);
}

int main() {
    describir(7);
    describir(7.5);
    describir('a');
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/18-conceptos-4.json","config":{"etiqueta":"sobrecarga","idea":"Tres llamadas, tres funciones distintas: describir<int>, describir<double> y describir<char>.","titulo":"Elegir según el tipo"}}
```

`std::integral` acepta todos los tipos enteros, y `char` es uno de ellos: por dentro es un número pequeño. Por eso `describir('a')` va a la versión de los enteros, y `println` lo escribe como letra porque sabe que es un `char`.

Es lo mismo que hacía `if constexpr` en el capítulo 17, pero repartido en funciones distintas. Si llegara un tipo que no cumple ninguno de los dos conceptos, como un `std::string`, no compilaría: *no matching function for call to 'describir(std::string)'*.

### 5 · Los mensajes de la biblioteca

Donde más se nota la diferencia es en la biblioteca. Ordenar un `vector<Color>` sin comparaciones da errores muy distintos según la versión de `sort`:

| Llamada | Líneas | Dónde señala |
|---|---|---|
| `std::sort` | 131 | Tres veces dentro de la biblioteca |
| `std::ranges::sort` | 36 | En nuestra llamada |

La primera llamada es `std::sort(paleta.begin(), paleta.end())`; la segunda, `std::ranges::sort(paleta)`. Las líneas son las del mensaje de GCC 15.

`std::sort` es de antes de los conceptos y no dice lo que pide: el error salta en las tripas de la biblioteca, varias veces. `std::ranges::sort` pide `std::sortable`, y el compilador lo comprueba en la puerta. Por eso este libro ha usado siempre la versión de `ranges`.

::::{div}
:class: afondo

### 6 · Más formas de escribir requisitos

Un `requires` puede pedir varias cosas a la vez:

```cpp
template <typename T>
concept Contenedor = requires(const T& x) {
    typename T::value_type;                               // que tenga un tipo value_type dentro
    { x.size() } -> std::convertible_to<std::size_t>;      // que tenga size()
};
```

`Contenedor<std::vector<int>>` vale `true`, y `Contenedor<int>`, `false`. Los conceptos se combinan con `&&` y `||`:

```cpp
template <typename T>
    requires std::integral<T> || std::floating_point<T>
T doble(T x) {
    return 2 * x;
}
```

Y se pueden probar sin llamar a nada, con `static_assert(Ordenable<Color>);`, que para la compilación si el tipo no cumple. Es una buena forma de comprobar al escribir una clase que hace lo que tiene que hacer.

Cuando dos versiones encajan, gana **la más exigente**. Con una `tipo(std::integral auto)` y otra `tipo(std::signed_integral auto)`, `tipo(7)` va a la segunda, porque todo entero con signo es entero, pero no al revés; `tipo(7u)`, sin signo, solo encaja en la primera.

### 7 · Lo que el compilador no comprueba

`std::totally_ordered<double>` vale `true`: `double` tiene los seis operadores. Pero un `double` puede valer `NaN` («no es un número»), y con él `nan < 1.0`, `1.0 < nan` y hasta `nan == nan` dan `false`. No es un orden total: hay un valor que no se compara con nada, ni consigo mismo.

El concepto solo comprueba la **sintaxis**: que las expresiones se puedan escribir. Lo que deben **cumplir** (que el orden sea transitivo, que todo par se pueda comparar) es una promesa del programador, escrita en la documentación del concepto. Ordenar un `vector<double>` con un `NaN` dentro es comportamiento indefinido, y el compilador no lo puede ver.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Decir qué se pide al tipo | — | `template <Ordenable T>` | `fn mayor<T: PartialOrd>` |
| Es obligatorio | — | No: `typename` no pide nada | Sí: sin el límite, no se puede usar `<` |
| Requisitos propios | — | `concept`, con `requires` | Un `trait` propio |
| El tipo lo declara | — | No: basta con que las expresiones funcionen | Sí: `impl PartialOrd for Color` |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** Un concepto es la lista de **hipótesis** de un teorema. «Sea (G, ·) un grupo» pide cuatro cosas: operación interna, asociativa, con neutro y con inversos. Quien quiera usar el teorema tiene que comprobarlas antes, no a mitad de la demostración. La diferencia es que el compilador solo comprueba que las operaciones existen, no que cumplan los axiomas: se puede ver que hay un `<`, pero no que sea transitivo. Por eso el `NaN` pasa la puerta y estropea el orden por dentro.
- **Historia.** La palabra viene de Stepanov: la documentación de la STL ya describía en los años noventa los «conceptos» que cada algoritmo pedía a sus tipos, pero en prosa, sin que el compilador los leyera. El comité votó meter los conceptos en el lenguaje en septiembre de 2008, y en julio de 2009, en la reunión de Fráncfort, los sacó otra vez: el diseño era demasiado complejo para cerrarlo a tiempo. Stroustrup, uno de sus autores, lo contó sin rodeos. Una versión mucho más sencilla, los «Concepts Lite», volvió a empezar desde cero y llegó por fin en C++20, más de once años después del primer voto.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/traits","texto":"En Rust, los límites `T: PartialOrd` son obligatorios: sin ellos, el cuerpo de la función no puede usar `<`."},
{"libro":"haskell","ruta":"/capitulos/clases","texto":"En Haskell, `Ord a =>` es el requisito, y un tipo lo cumple declarándolo con una instancia."},
{"libro":"go","ruta":"/capitulos/genericos","texto":"En Go, las restricciones son interfaces: `cmp.Ordered` es casi el `totally_ordered` de C++."}
]}
```

## La grieta

Hasta ahora todo se ha guardado en `vector`. Pero un `vector` es mala idea para algunas preguntas: ¿está «Luis» en un reparto de diez mil nombres?, ¿cuántas entradas ha comprado cada espectador? Para la primera hay que mirar uno por uno; para la segunda, una lista de parejas que hay que recorrer entera cada vez. ¿Qué otras formas de guardar tiene la biblioteca, y cuál conviene para cada pregunta?

## Ejercicios

1. **¿Pasa la puerta?** ¿Cumplen `std::totally_ordered` estos tipos: `int`, `std::string`, `std::vector<int>`, `Color` (sin comparaciones), `bool`?

2. **¿Qué versión?** Con los dos `describir` de la sección 4, ¿a cuál van `describir(7L)`, `describir(2.5f)` y `describir(true)`?

3. **Un concepto `Sumable`.** Escribe un concepto que pida que `a + b` compile. Úsalo en una plantilla `sumar_dos(a, b)`. ¿Lo cumple `std::string`? ¿Y `Color`?

4. **Menor con concepto.** Reescribe el `menor` del capítulo 17 con `Ordenable`.

5. **Lo justo.** ¿Por qué `Ordenable` es mejor requisito para `mayor` que `std::totally_ordered`? Piensa en un tipo que tenga `<` y no `==`.

6. **`static_assert`.** Escribe una línea que pare la compilación si `Color` deja de ser `Ordenable`.

::::{div}
:class: afondo
7. **El más exigente.** Con `tipo(std::integral auto)` y `tipo(std::signed_integral auto)`, ¿qué escriben `tipo(7)`, `tipo(7u)` y `tipo('a')`? Pista: en GCC para x86-64, `char` tiene signo.

8. **Ordenar con NaN.** `std::ranges::sort` de `{3.0, NaN, 1.0, 2.0}` compila. ¿Por qué el compilador no lo impide? ¿Qué se puede esperar del resultado?
::::

## Solucionario

1. `int`, `std::string`, `std::vector<int>` y `bool`, sí (un `vector` se compara elemento a elemento, como un diccionario). `Color` sin comparaciones, no.
2. `7L` es un `long`: entero. `2.5f` es un `float`: real. `true` es un `bool`, y `bool` cuenta como entero para `std::integral`: escribe «true es un entero».
3. `template <typename T> concept Sumable = requires(const T& a, const T& b) { a + b; };`. `std::string` lo cumple (`+` junta textos); `Color` solo si tiene un `operator+`, como el del capítulo 13.
4. `template <Ordenable T> T menor(const T& a, const T& b) { if (b < a) { return b; } return a; }`.
5. Porque pide solo lo que la plantilla usa. Con `std::totally_ordered`, un tipo con `<` pero sin `==` quedaría fuera aunque `mayor` funcionara perfectamente con él. Un requisito debe ser lo mínimo que hace falta.
6. `static_assert(Ordenable<Color>);`, justo después de la clase.

::::{div}
:class: afondo
7. «entero con signo», «entero» y «entero con signo»: `7` es `int`, con signo; `7u` es `unsigned`, sin signo, y solo encaja en la primera; `'a'` es un `char`, que en GCC para x86-64 tiene signo.
8. Porque `double` cumple `std::sortable` en la sintaxis: tiene `<`. Lo que falla es la semántica, que el compilador no comprueba: con un `NaN`, `<` deja de ser un orden. Es comportamiento indefinido. Con GCC 15 el resultado sale mal ordenado: `[1, 3, nan, 2]`. Y con otros datos, el algoritmo podría incluso leer fuera del `vector`.
::::
