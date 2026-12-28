---
title: Cabeceras, módulos y CMake
subtitle: El libreto de cada departamento
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

En un teatro de verdad, nadie trabaja con el libreto entero. El jefe de luces tiene su cuaderno de luces, el de sonido el suyo y la regidora el guion con todas las entradas. Los cuadernos se preparan por separado y cada departamento ensaya a su ritmo. Lo único que tienen que compartir son las **señales**: «cuando la actriz diga “ya es tarde”, oscuro». Si una señal está en un cuaderno y nadie la ha escrito en el otro, se descubre en el ensayo general, cuando todo se junta.

Hasta ahora, cada programa de este libro ha cabido en un solo archivo. Los programas de verdad tienen cientos o miles de archivos, los escribe mucha gente a la vez y tardan minutos en compilar enteros. No se pueden tratar como un bloque.

## La pregunta

¿Cómo se parte un programa en archivos? ¿Qué es una cabecera, qué hace el enlazador y por qué protesta? ¿Qué cambian los módulos de C++20? ¿Y quién se acuerda de qué hay que volver a compilar cuando se toca un archivo?

## La idea

Un programa de C++ se reparte en **unidades de traducción**: cada `.cpp`, con todo lo que incluye, se compila **por separado** y da un archivo objeto (`.o`). Después, el **enlazador** junta los objetos en un ejecutable.

Para que esto funcione hay que distinguir dos cosas:

- una **declaración** dice que algo existe y cómo se usa: `int butacas(int filas, int por_fila);`;
- una **definición** dice qué hace: la función con su cuerpo.

Las declaraciones que varios archivos necesitan se escriben una vez en una **cabecera** (`.h`), y cada `.cpp` la incluye con `#include`. La cabecera es la señal compartida; cada `.cpp` es el cuaderno de un departamento.

Los visualizadores de este capítulo enseñan los archivos uno detrás de otro, cada uno con su nombre encima. El compilador los recibe por separado: la orden de la terminal los nombra (`g++ … sala.cpp main.cpp -o programa`).

## Construcción

### 1 · Tres archivos

El aforo de una sala, repartido en tres archivos: la cabecera con la declaración, un `.cpp` con la definición y el `main`.

:::{tip} Predice
`main.cpp` no ve el cuerpo de `butacas`. ¿Cómo sabe el compilador que la llamada está bien escrita? ¿Adónde saltará la flecha?
:::

```cpp
// ── sala.h ──
#pragma once

int butacas(int filas, int por_fila);

// ── sala.cpp ──
#include "sala.h"

int butacas(int filas, int por_fila) {
    return filas * por_fila;
}

// ── main.cpp ──
#include <print>

#include "sala.h"

int main() {
    const int aforo = butacas(20, 12);
    std::println("Caben {}", aforo);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/22-cabeceras-1.json","config":{"etiqueta":"tres archivos","idea":"La flecha salta de main.cpp a sala.cpp y vuelve: al ejecutar, los tres archivos son ya un solo programa.","titulo":"Tres archivos"}}
```

Al compilar `main.cpp`, el compilador solo necesita la declaración: con ella comprueba que `butacas(20, 12)` lleva dos `int` y devuelve un `int`. No necesita saber cómo se calcula. Al ejecutar no queda rastro de los archivos: la flecha pasa de la línea 6 de `main.cpp` a la línea 4 de `sala.cpp` y vuelve.

`#include` no tiene nada de especial: **copia y pega** el archivo entero en su sitio antes de compilar. Lo hace el **preprocesador**, que trabaja con texto y no sabe nada de C++. `g++ -E` enseña lo que queda después. Con `sala.h` es una línea, la declaración. Con `<print>`, el programa de cinco líneas que escribe «hola» se convierte en **más de 65 000 líneas**: todo lo que la biblioteca necesita para `std::println`. Y eso se repite en cada `.cpp` que incluye `<print>`.

`#pragma once` le pide al preprocesador que no copie dos veces la misma cabecera en un mismo `.cpp`, aunque llegue por dos caminos. En código antiguo se ve la forma clásica, una *guarda de inclusión*:

```cpp
#ifndef SALA_H
#define SALA_H
int butacas(int filas, int por_fila);
#endif
```

Compilar a mano por separado son tres órdenes:

```text
$ g++ -std=c++23 -c sala.cpp          → sala.o
$ g++ -std=c++23 -c main.cpp          → main.o
$ g++ sala.o main.o -o programa       → enlazar
```

`nm`, que lista los nombres de un objeto, enseña lo que lleva cada uno. `sala.o` **define** `butacas` (marcada con `T`, de *text*, el código). `main.o` la **necesita** (marcada con `U`, *undefined*). El enlazador empareja cada `U` con una `T`.

### 2 · El enlazador protesta

Ahora la definición de `sala.cpp` no coincide con la cabecera: el segundo parámetro es `long`.

:::{tip} Predice
Cada archivo, por separado, está bien escrito. ¿Compilará? ¿Quién protestará?
:::

```cpp
// ── sala.h ──
#pragma once

int butacas(int filas, int por_fila);

// ── sala.cpp ──
#include "sala.h"

int butacas(int filas, long por_fila) {
    return filas * por_fila;
}

// ── main.cpp ──
#include <print>

#include "sala.h"

int main() {
    const int aforo = butacas(20, 12);
    std::println("Caben {}", aforo);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/22-cabeceras-2.json","config":{"etiqueta":"undefined reference","idea":"El compilador acepta cada archivo; el enlazador no encuentra ninguna butacas(int, int) que emparejar.","titulo":"El enlazador protesta"}}
```

El compilador no protesta. En C++ puede haber dos funciones con el mismo nombre y distintos parámetros (la sobrecarga del capítulo 4). Así que `sala.cpp` define tranquilamente **otra** función, `butacas(int, long)`, y `main.cpp` sigue usando la `butacas(int, int)` que promete la cabecera. Protesta el enlazador: *undefined reference to 'butacas(int, int)'*. La señal está en un cuaderno y nadie la ha escrito en el otro.

Si no se compila con `-g`, los errores del enlazador no llevan número de línea. El enlazador no lee código, sino objetos, y lo único que dice es en qué archivo se usa lo que falta (`main.cpp`) y qué falta.

### 3 · Una definición por programa

El error contrario: escribir la **definición** en la cabecera e incluirla desde dos `.cpp`.

:::{tip} Predice
`#pragma once` evita copiar la cabecera dos veces. ¿Salvará este programa?
:::

```cpp
// ── sala.h ──
#pragma once

int butacas(int filas, int por_fila) {
    return filas * por_fila;
}

// ── informe.cpp ──
#include <print>

#include "sala.h"

void informe() {
    std::println("Aforo: {}", butacas(20, 12));
}

// ── main.cpp ──
#include "sala.h"

void informe();

int main() {
    informe();
    return butacas(1, 1) - 1;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/22-cabeceras-3.json","config":{"etiqueta":"multiple definition","idea":"Cada .cpp trae su propia copia del cuerpo de butacas, y el enlazador encuentra dos.","titulo":"Una definición por programa"}}
```

No lo salva. `#pragma once` actúa dentro de **un** `.cpp`, y aquí hay dos: cada uno pega la cabecera una vez y compila su propia copia de `butacas`. Al juntar, el enlazador encuentra dos definiciones: *multiple definition of 'butacas(int, int)'*.

Es la **regla de una definición** (*one definition rule*, ODR): en todo el programa, cada función y cada variable global se definen una sola vez. Hay dos arreglos:

- dejar en la cabecera solo la declaración y llevar el cuerpo a un `.cpp`, como en la sección 1;
- marcar la función `inline`: `inline int butacas(int filas, int por_fila) { … }`. `inline` le dice al enlazador que las copias son la misma función y que se quede con una.

Las funciones definidas **dentro** de una clase y las funciones `constexpr` son `inline` sin decirlo, y las plantillas tienen la misma excepción. Por eso pueden vivir en las cabeceras.

### 4 · Una clase en dos archivos

Lo normal en un programa de verdad: la clase se declara en la cabecera, con sus campos y la firma de sus métodos, y los cuerpos van en el `.cpp`. Junto a ella, en la cabecera, una plantilla del capítulo 17.

:::{tip} Predice
`mayor` está en `sala.h`. ¿En qué archivo estará la flecha cuando se ejecute?
:::

```cpp
// ── sala.h ──
#pragma once

#include <string>

class Sala {
public:
    Sala(std::string nombre, int filas, int por_fila);
    int aforo() const;

private:
    std::string nombre_;
    int filas_;
    int por_fila_;
};

template <typename T>
T mayor(const T& a, const T& b) {
    return a < b ? b : a;
}

// ── sala.cpp ──
#include "sala.h"

#include <utility>

Sala::Sala(std::string nombre, int filas, int por_fila)
    : nombre_{std::move(nombre)}, filas_{filas}, por_fila_{por_fila} {}

int Sala::aforo() const {
    return filas_ * por_fila_;
}

// ── main.cpp ──
#include <print>

#include "sala.h"

int main() {
    const Sala grande{"Grande", 20, 12};
    const Sala sotano{"Sótano", 8, 10};
    const int mas = mayor(grande.aforo(), sotano.aforo());
    std::println("La mayor tiene {} butacas", mas);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/22-cabeceras-4.json","config":{"etiqueta":"clase repartida","idea":"Los métodos se ejecutan en sala.cpp; mayor<int>, en la cabecera, porque el compilador la escribió para main.cpp.","titulo":"Una clase en dos archivos"}}
```

En el `.cpp`, cada método lleva delante el nombre de su clase: `Sala::aforo`. Así el compilador sabe que es el `aforo` de `Sala` y no una función suelta.

La flecha recorre los tres archivos. Los constructores y `aforo` se ejecutan en `sala.cpp`. `mayor<int>` se ejecuta en `sala.h`, porque la plantilla entera está allí. Es la promesa del capítulo 17: para escribir `mayor<int>`, el compilador necesita el cuerpo de la plantilla **en el archivo que la usa**, `main.cpp`. Si el cuerpo estuviera en un `.cpp` aparte, el compilador de `main.cpp` no podría escribir la copia para `int`, y el enlazador diría *undefined reference to 'int mayor<int>(int const&, int const&)'*. `nm -C main.o` lo confirma: `mayor<int>` está en el objeto de `main.cpp`, no en el de `sala.cpp`, marcada con `W` (*weak*, débil): una copia que el enlazador puede descartar si encuentra otra igual.

### 5 · Módulos: C++20

Las cabeceras tienen tres problemas de fondo. Son texto copiado, así que `<print>` se vuelve a leer en cada `.cpp`. Todo lo que hay en una cabecera queda a la vista de quien la incluye, también lo que era solo para uso interno. Y una macro o un `#include` en un orden distinto puede cambiar lo que significa el código.

Los **módulos** de C++20 cambian el copiar y pegar por **importar**. Un módulo se compila una sola vez a un archivo intermedio, y quien lo importa recibe solo lo que el módulo **exporta**:

```cpp
// sala.cppm
export module sala;

export int butacas(int filas, int por_fila) {
    return filas * por_fila;
}

int secreta() {
    return 7;
}
```

```cpp
// main.cpp
import std;
import sala;

int main() {
    std::println("Caben {}", butacas(20, 12));
}
```

Con GCC 15, los módulos se piden con `-fmodules`. Primero se compila la biblioteca estándar como módulo (una vez), después `sala` y al final `main`:

```text
$ g++ -std=c++23 -fmodules -fsearch-include-path -c bits/std.cc
$ g++ -std=c++23 -fmodules -x c++ -c sala.cppm -o sala.o
$ g++ -std=c++23 -fmodules -c main.cpp -o main.o
$ g++ main.o sala.o -o programa
$ ./programa
Caben 240
```

Los módulos compilados quedan en `gcm.cache/` (`std.gcm`, `sala.gcm`). Desde `main`, `secreta()` no existe: *'secreta' was not declared in this scope*. No hay forma de verla sin que `sala` la exporte.

Los módulos funcionan, pero el **orden** importa: `sala` tiene que estar compilado antes que quien lo importa. Con dos archivos se hace a mano; con doscientos hace falta una herramienta que lea los `import` y decida el orden. Por eso, en 2026, buena parte del código sigue con cabeceras, y los dos sistemas conviven.

### 6 · CMake: quién compila qué

Compilar a mano tres archivos es fácil. Con trescientos hay que saber cuáles han cambiado, en qué orden van y con qué opciones. Esa es la tarea de un **sistema de construcción**. En C++, el más extendido es **CMake**: se le describe el proyecto en un `CMakeLists.txt` y él genera las órdenes para otra herramienta, como Ninja o Make, que es la que compila.

```cmake
cmake_minimum_required(VERSION 3.28)
project(teatro LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

add_library(sala sala.cpp)
add_executable(teatro main.cpp)
target_link_libraries(teatro PRIVATE sala)
```

Se lee de arriba abajo: el proyecto se llama `teatro` y es de C++23. `sala.cpp` forma una **biblioteca**, `libsala.a`, un paquete de objetos listo para enlazar. `main.cpp` es el ejecutable, y el ejecutable usa la biblioteca. Para construirlo:

```text
$ cmake -S . -B build -G Ninja
$ cmake --build build
[6/8] Linking CXX static library libsala.a
[7/8] Building CXX object CMakeFiles/teatro.dir/main.cpp.o
[8/8] Linking CXX executable teatro
$ ./build/teatro
Caben 240
```

Lo valioso viene después. Si solo se toca `main.cpp`, la siguiente construcción no vuelve a compilar `sala.cpp`: solo compila `main.cpp` y enlaza. Con miles de archivos, eso es la diferencia entre esperar segundos y esperar media hora.

::::{div}
:class: afondo

### 7 · Los nombres decorados

Si en C++ puede haber dos `butacas` con distintos parámetros, ¿cómo las distingue el enlazador, que solo ve nombres? Porque el compilador no usa `butacas` como nombre: lo **decora** con los tipos de los parámetros. `nm` sin `-C` lo enseña:

| Función | Nombre en el objeto |
|---|---|
| `butacas(int, int)` | `_Z7butacasii` |
| `butacas(int, long)` | `_Z7butacasil` |

`_Z` marca un nombre de C++, `7` es la longitud de `butacas`, y `ii` o `il` son los parámetros (`i` de `int`, `l` de `long`). `c++filt` deshace la decoración. Por eso el error de la sección 2 lo detecta el enlazador: busca `_Z7butacasii` y solo encuentra `_Z7butacasil`. En una función corriente, el tipo de retorno **no** entra en el nombre, y por eso dos funciones que solo se diferencian en lo que devuelven no pueden convivir.

C no decora: su función se llama `butacas` en el objeto. Para que un programa de C pueda llamar a una función de C++, esta se declara `extern "C"`, y `nm` la enseña como `butacas`, sin decorar (y sin poder sobrecargarse).

### 8 · Lo que no sale del archivo

A veces una función o una variable global solo sirve dentro de su `.cpp`. Si dos archivos tienen cada uno una variable global `contador`, el enlazador protesta: *multiple definition of 'contador'*. Con `static` delante, cada una es **interna** a su archivo y no choca con la otra:

```cpp
static int contador = 0;   // solo existe dentro de este .cpp
```

En C++ moderno se prefiere un **espacio de nombres anónimo**, que hace lo mismo con cualquier cosa, también con las clases:

```cpp
namespace {
int contador = 0;
}
```

Es la versión de los `.cpp` de lo que hacen los módulos con lo que no se exporta: lo que es de uso interno no sale de la sala.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Partir el programa | `.h` y `.c`, con `#include` | `.h` y `.cpp`, o módulos con `export` e `import` | `mod sala;` y un archivo `sala.rs`, sin cabeceras |
| Lo que se ve desde fuera | Todo lo que no sea `static` | Lo que no sea interno; en un módulo, solo lo exportado | Solo lo marcado `pub` |
| Usar algo no visible | Error del enlazador | *'secreta' was not declared in this scope* | *error[E0603]: function `secreta` is private* |
| Quién construye | `make` y similares | CMake (y Ninja o Make debajo) | Cargo, incluido con el lenguaje |

Comprobado con GCC 15.2, CMake 3.28 y Rust 1.97.
:::

## Conexiones

- **Ingeniería.** Una cabecera es una **interfaz**, como el estándar de una rosca o el de un enchufe: mientras las dos piezas cumplan el estándar, se pueden fabricar por separado, en fábricas distintas, y encajarán. Las piezas intercambiables cambiaron la fabricación en el siglo XIX: un fusil se podía reparar con piezas de otro sin ajustar nada a mano. El enlazador es la mesa de montaje. Si una pieza no cumple la interfaz, no se descubre en la fábrica, sino al montar.
- **Historia.** El preprocesador llegó a C hacia 1973, a instancias de Alan Snyder, y por lo útil que había resultado la inclusión de archivos en BCPL y PL/I. Al principio solo hacía dos cosas: incluir archivos con `#include` y reemplazar texto con `#define`. C++ heredó el sistema entero, y durante décadas las cabeceras fueron la causa principal de que compilar C++ fuera lento. Los módulos tardaron años en llegar. Gabriel Dos Reis (Microsoft) y Richard Smith (Google) defendían diseños distintos y acabaron uniéndolos en una sola propuesta, que el comité aprobó para C++20 en la reunión de Kona de febrero de 2019.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/capitulos/ejecutable","texto":"En C, las mismas etapas: preprocesar, compilar cada archivo y enlazar, con los objetos y sus tablas de símbolos."},
{"libro":"rust","ruta":"/capitulos/modulos","texto":"En Rust no hay cabeceras: `mod` y `pub` dicen qué se reparte en archivos y qué se ve desde fuera."},
{"libro":"haskell","ruta":"/capitulos/modulos","texto":"En Haskell, cada módulo dice en su cabecera qué exporta, y quien lo usa lo importa por su nombre."}
]}
```

## La grieta

El programa ya se puede repartir entre muchos archivos y muchas personas. Pero al ejecutarse sigue haciendo **una sola cosa a la vez**: una línea detrás de otra, como un único actor que interpretara todos los papeles. El ordenador en el que corre tiene varios núcleos, capaces de trabajar a la vez. ¿Cómo se reparte el trabajo entre ellos? ¿Y qué pasa cuando dos partes del programa tocan el mismo dato al mismo tiempo?

## Ejercicios

1. **¿Declaración o definición?** Clasifica cada línea:

   ```cpp
   int butacas(int filas, int por_fila);
   int butacas(int filas, int por_fila) { return filas * por_fila; }
   class Sala;
   class Sala { int filas_; };
   ```

2. **¿Quién protesta?** `main.cpp` llama a `informe()`, que no está declarada en ningún sitio. ¿Protesta el compilador o el enlazador? ¿Y si está declarada pero nadie la define?

3. **El arreglo.** Arregla el programa de la sección 3 de las dos maneras: con `inline` y moviendo el cuerpo a un `.cpp`.

4. **`nm`.** En la sección 1, ¿qué letra pone `nm` a `butacas` en `sala.o`? ¿Y en `main.o`? ¿Qué pasaría al enlazar si `sala.o` faltara en la orden?

5. **La plantilla.** ¿Por qué `mayor` puede estar en `sala.h`, incluida desde dos `.cpp`, sin que el enlazador proteste como en la sección 3?

6. **Un `CMakeLists.txt`.** Escribe el de un proyecto con `sala.cpp`, `taquilla.cpp` y `main.cpp`, en el que `sala` y `taquilla` formen una biblioteca llamada `teatro`.

::::{div}
:class: afondo
7. **Descifrar.** ¿Qué función es `_Z7butacasid`? ¿Y `_Z5aforoi`?

8. **Dos contadores.** Dos `.cpp` tienen `static int contador = 0;` y `static int contador = 10;`, y cada uno una función que devuelve `++contador`. ¿Qué escribe un `main` que llama una vez a cada función?
::::

## Solucionario

1. Declaración, definición, declaración (una clase anunciada, sin cuerpo), definición.
2. Si no está declarada, protesta el **compilador**: *'informe' was not declared in this scope*. Si está declarada pero nadie la define, el compilador acepta la llamada y protesta el **enlazador**: *undefined reference to 'informe()'*.
3. Con `inline int butacas(…) { … }` en `sala.h`. O con `int butacas(int filas, int por_fila);` en `sala.h` y el cuerpo en un `sala.cpp`, que se compila junto con los demás.
4. `T` en `sala.o` (la define) y `U` en `main.o` (la necesita). Sin `sala.o`, la `U` se quedaría sin pareja: *undefined reference to 'butacas(int, int)'*.
5. Porque las plantillas tienen la misma excepción que `inline`. Cada `.cpp` que use `mayor<int>` escribe su copia (`nm` la marca con `W`), y el enlazador se queda con una.
6. `add_library(teatro sala.cpp taquilla.cpp)`, `add_executable(principal main.cpp)` y `target_link_libraries(principal PRIVATE teatro)`, después de `cmake_minimum_required`, `project` y `set(CMAKE_CXX_STANDARD 23)`.

::::{div}
:class: afondo
7. `butacas(int, double)` (`d` de `double`) y `aforo(int)`. `c++filt` lo confirma.
8. `1 11`: cada `contador` es de su archivo, y no chocan.
::::
