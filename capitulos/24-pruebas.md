---
title: Pruebas y sanitizers
subtitle: La prueba técnica antes de cada función
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

Antes de cada función, el equipo técnico hace la **prueba técnica**. Con una lista en la mano, el regidor da cada entrada y comprueba que pasa lo que tiene que pasar. Luz 12: se enciende el cenital. Efecto 3: suena el trueno. Telón: baja. Lo comprueba también lo que funcionaba ayer, porque alguien puede haber movido un cable. Y durante la función, un técnico vigila desde un lateral lo que el público no ve.

Hasta ahora, la forma de saber si un programa estaba bien ha sido ejecutarlo y mirar la salida. Así se comprueba un caso, una vez, y hay que acordarse de mirar. Y en el capítulo anterior apareció un error que no se veía mirando: la carrera de datos.

## La pregunta

¿Cómo se comprueba de forma automática que un programa hace lo que debe, y se repite la comprobación cada vez que algo cambia? ¿Qué errores no salen en ninguna prueba, y quién los vigila?

## La idea

Una **prueba** es un trozo de código que llama al programa con datos conocidos y comprueba el resultado. La lista de pruebas se ejecuta entera cada vez que se toca algo. Si una falla, el cambio ha roto algo que funcionaba.

Las pruebas solo comprueban lo que alguien pensó en comprobar. Para lo demás están los **sanitizers**: el compilador añade al programa comprobaciones que vigilan, mientras se ejecuta, cada acceso a memoria, cada cuenta con signo o cada dato compartido entre hilos. Avisan en el momento y en la línea exacta.

El ejemplo de todo el capítulo es el calendario de funciones del teatro: un año es **bisiesto** si es múltiplo de 4, salvo los múltiplos de 100, que solo lo son si además son múltiplos de 400. Por eso 2024 es bisiesto y 2023 no, y también por eso 1900 no lo fue y 2000 sí.

## Construcción

### 1 · `assert`: comprobar o parar

`assert(condición)` comprueba la condición al ejecutarse. Si se cumple, no hace nada. Si no, escribe dónde ha fallado y **detiene** el programa. Esta primera versión de `es_bisiesto` se olvida de la regla de los siglos.

:::{tip} Predice
¿Cuál de los tres `assert` detendrá el programa? ¿Se escribirá «Todas las pruebas pasan»?
:::

```cpp
#include <cassert>
#include <print>

bool es_bisiesto(int anio) {
    return anio % 4 == 0;
}

int main() {
    assert(es_bisiesto(2024));
    assert(!es_bisiesto(2023));
    assert(!es_bisiesto(1900));
    std::println("Todas las pruebas pasan");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/24-pruebas-1.json","config":{"etiqueta":"assert","idea":"El tercer assert falla: el programa escribe la condición y la línea, y se para.","titulo":"assert: comprobar o parar"}}
```

Las dos primeras comprobaciones pasan sin dejar rastro. La tercera falla, y `assert` escribe el programa, el archivo, la línea, la función y **la condición tal como está escrita**:

```text
programa: programa.cpp:11: int main(): Assertion `!es_bisiesto(1900)' failed.
```

Después llama a `abort`, que para el programa con la señal `SIGABRT`.

`assert` es una macro, y tiene un interruptor. Si se compila con `-DNDEBUG`, todos los `assert` desaparecen del programa, y este escribe «Todas las pruebas pasan» aunque el error sigue ahí. Por eso `assert` sirve para vigilar lo que **no debería pasar nunca**, como el invariante de una clase (capítulo 6). Nunca se pone dentro de un `assert` algo que el programa necesita hacer de verdad, porque con `-DNDEBUG` no se haría.

### 2 · Un banco de pruebas propio

Parar en el primer fallo tiene un inconveniente: no se sabe si las pruebas que venían detrás pasaban. Una clase pequeña puede apuntar los fallos y seguir. Para saber **en qué línea** se escribió cada comprobación, usa `std::source_location` (C++20).

:::{tip} Predice
¿Qué línea escribirá el aviso: la 12, donde está `source_location::current()`, o la de la llamada en `main`?
:::

```cpp
#include <print>
#include <source_location>
#include <string_view>

bool es_bisiesto(int anio) {
    return anio % 4 == 0;
}

class Pruebas {
public:
    void comprueba(bool bien, std::string_view que,
                   std::source_location donde = std::source_location::current()) {
        if (!bien) {
            std::println("FALLA en la línea {}: {}", donde.line(), que);
            fallos_++;
        }
    }

    int fallos() const {
        return fallos_;
    }

private:
    int fallos_ = 0;
};

int main() {
    Pruebas p;
    p.comprueba(es_bisiesto(2024), "2024 es bisiesto");
    p.comprueba(!es_bisiesto(2023), "2023 no lo es");
    p.comprueba(!es_bisiesto(1900), "1900 no lo es");
    p.comprueba(es_bisiesto(2000), "2000 sí lo es");
    std::println("Fallos: {}", p.fallos());
    return p.fallos() == 0 ? 0 : 1;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/24-pruebas-2.json","config":{"etiqueta":"source_location","idea":"donde guarda la línea de la llamada, no la de la función: el aviso señala la línea 31 de main.","titulo":"Un banco de pruebas propio"}}
```

Un argumento por defecto se calcula **en el sitio de la llamada**. Por eso `donde` guarda la línea 31 de `main`, la de la comprobación que falla, y no la 12, donde está escrito `current()`. El banco de pruebas avisa del fallo, sigue con la prueba de 2000 y termina con el **código de salida 1**.

Ese código de salida importa. Cualquier herramienta que ejecute las pruebas, como CMake o el servidor que compila el proyecto en cada cambio, entiende 0 como «todo bien» y cualquier otro número como «algo falla». Es lo mismo que hace el CI de este libro: si un programa no escribe lo esperado, la publicación se para.

Las bibliotecas de pruebas, como GoogleTest o Catch2, hacen lo mismo que la clase `Pruebas`, con más comodidades. La sección 5 prueba Catch2.

### 3 · Arreglar con la prueba delante

Con la prueba de 1900 escrita y fallando, se arregla la función. Las pruebas son las mismas.

:::{tip} Predice
¿Hace falta cambiar alguna prueba? ¿Con qué código acabará el programa?
:::

```cpp
#include <print>
#include <source_location>
#include <string_view>

bool es_bisiesto(int anio) {
    if (anio % 400 == 0) {
        return true;
    }
    if (anio % 100 == 0) {
        return false;
    }
    return anio % 4 == 0;
}

class Pruebas {
public:
    void comprueba(bool bien, std::string_view que,
                   std::source_location donde = std::source_location::current()) {
        if (!bien) {
            std::println("FALLA en la línea {}: {}", donde.line(), que);
            fallos_++;
        }
    }

    int fallos() const {
        return fallos_;
    }

private:
    int fallos_ = 0;
};

int main() {
    Pruebas p;
    p.comprueba(es_bisiesto(2024), "2024 es bisiesto");
    p.comprueba(!es_bisiesto(2023), "2023 no lo es");
    p.comprueba(!es_bisiesto(1900), "1900 no lo es");
    p.comprueba(es_bisiesto(2000), "2000 sí lo es");
    std::println("Fallos: {}", p.fallos());
    return p.fallos() == 0 ? 0 : 1;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/24-pruebas-3.json","config":{"etiqueta":"en verde","idea":"Cada año entra por una rama distinta de es_bisiesto: 2024 llega al final, 1900 sale en el segundo if y 2000 en el primero.","titulo":"Arreglar con la prueba delante"}}
```

Las cuatro pruebas pasan y el programa acaba con 0. Fíjate en que cada año recorre un camino distinto dentro de `es_bisiesto`: 2000 sale por el primer `if`, 1900 por el segundo, y 2024 y 2023 llegan hasta el final. Entre las cuatro, cada línea de la función se ejecuta al menos una vez.

Escribir primero la prueba que falla y después el código que la hace pasar es el **desarrollo guiado por pruebas** (TDD, por sus siglas en inglés): rojo, verde, y a por la siguiente. La prueba de 1900 queda para siempre en la lista. Si alguien «simplifica» la función dentro de un año, se enterará en ese momento.

### 4 · CMake ejecuta las pruebas

El `CMakeLists.txt` del capítulo 22 puede apuntar qué programas son pruebas:

```cmake
cmake_minimum_required(VERSION 3.28)
project(teatro LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

add_executable(pruebas pruebas.cpp)

enable_testing()
add_test(NAME bisiesto COMMAND pruebas)
```

Después de construir, `ctest` ejecuta todas las pruebas apuntadas y mira cómo acaba cada una. Con la versión que se para en el `assert`:

```text
$ ctest
    Start 1: bisiesto
1/1 Test #1: bisiesto .........................Subprocess aborted***Exception

0% tests passed, 1 tests failed out of 1

The following tests FAILED:
	  1 - bisiesto (Subprocess aborted)
Errors while running CTest
```

### 5 · Una biblioteca de pruebas: Catch2

Catch2 es una de las bibliotecas de pruebas más usadas en C++. No viene con el compilador: CMake la descarga de GitHub y la compila junto al proyecto con `FetchContent`:

```cmake
cmake_minimum_required(VERSION 3.28)
project(teatro LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

include(FetchContent)
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1)
FetchContent_MakeAvailable(Catch2)

add_executable(pruebas pruebas.cpp)
target_link_libraries(pruebas PRIVATE Catch2::Catch2WithMain)

enable_testing()
add_test(NAME pruebas COMMAND pruebas)
```

`Catch2WithMain` trae el `main`: el archivo de pruebas solo tiene las funciones y las pruebas, agrupadas con nombre en `TEST_CASE`. Con la versión de `es_bisiesto` que olvida los siglos:

```cpp
#include <catch2/catch_test_macros.hpp>

bool es_bisiesto(int anio) {
    return anio % 4 == 0;
}

int dias_de_febrero(int anio) {
    return es_bisiesto(anio) ? 29 : 28;
}

TEST_CASE("los años normales") {
    CHECK(dias_de_febrero(2024) == 29);
    CHECK(dias_de_febrero(2023) == 28);
}

TEST_CASE("la regla de los siglos") {
    CHECK(dias_de_febrero(1900) == 28);
    CHECK(dias_de_febrero(2000) == 29);
}
```

```text
pruebas.cpp:17: FAILED:
  CHECK( dias_de_febrero(1900) == 28 )
with expansion:
  29 == 28

test cases: 2 | 1 passed | 1 failed
assertions: 4 | 3 passed | 1 failed
```

Lo que más se agradece es la línea *with expansion*: Catch2 escribe la comprobación tal como está en el código y también **los dos valores** que ha comparado, 29 y 28. `CHECK`, como `comprueba`, apunta el fallo y sigue; `REQUIRE` para el `TEST_CASE` en el primer fallo, como `assert`. El programa acaba con un código distinto de 0 (aquí, 42), y `ctest` lo cuenta como prueba fallida. La primera vez, descargar y compilar Catch2 lleva menos de un minuto; después, solo se recompilan las pruebas.

### 6 · Los vigilantes

Hay errores que ninguna prueba escrita a mano encuentra, porque el resultado puede salir bien por casualidad: salirse de un `vector`, desbordar un `int`, la carrera de datos. Para esos, el compilador añade vigilancia. Cada vigilante se pide con una opción al compilar:

| Opción | Vigila | Ejemplo de aviso | Tiempo (ordenar 5 millones de `int`, `-O2`) |
|---|---|---|---|
| ninguna | nada | — | ~360 ms |
| `-D_GLIBCXX_ASSERTIONS` | `[]` de `vector` y `string`, `*` de `optional`… | *Assertion '__n < this->size()' failed.* | ~415 ms |
| `-fsanitize=address` | memoria: fuera de límites, usar lo liberado (caps. 7, 11, 16, 20) | *AddressSanitizer: heap-buffer-overflow* | ~515 ms |
| `-fsanitize=undefined` | comportamiento indefinido: desbordar un `int`, desplazar demasiado | *runtime error: signed integer overflow: 2147483647 + 1 cannot be represented in type 'int'* | ~900 ms |
| `-fsanitize=thread` | carreras de datos (cap. 23) | *ThreadSanitizer: data race* | ~1200 ms |

El aviso de `-fsanitize=undefined` señala la línea y la columna: `ub.cpp:6:19`. Para un desplazamiento demasiado grande dice *shift exponent 33 is too large for 32-bit type 'int'*.

Desde GCC 15, `-D_GLIBCXX_ASSERTIONS` viene puesta sin pedirla al compilar **sin optimizar**: un `butacas[5]` en un `vector` de 5 para el programa con ese mensaje. Con `-O2` desaparece y el mismo programa escribe un 0 que no viene de ninguna parte.

Los vigilantes se combinan: `-fsanitize=address,undefined` es lo habitual al probar. `address` y `thread` no: *'-fsanitize=thread' is incompatible with '-fsanitize=address'*. Los tres `-fsanitize` no son para el programa que se entrega, porque lo hacen más lento y más grande. Se usan al probar: las pruebas se compilan con vigilantes y se ejecutan con ellos.

Hay un vigilante más, que no cuesta nada al ejecutar: los **avisos** del compilador. Con `-Werror`, cada aviso de `-Wall -Wextra` se convierte en un error, y el programa no compila hasta que se resuelve:

```text
w.cpp:3:1: error: no return statement in function returning non-void [-Werror=return-type]
cc1plus: all warnings being treated as errors
```

::::{div}
:class: afondo

### 7 · Probar al azar

Las pruebas escritas a mano solo prueban los casos que se le ocurren a quien las escribe. Otra forma: generar datos al azar y comparar con algo que se sabe correcto, aunque sea más lento o venga de otro sitio. Desde C++20, la biblioteca ya sabe qué años son bisiestos: `std::chrono::year{anio}.is_leap()`.

```cpp
#include <chrono>
#include <print>
#include <random>

bool es_bisiesto(int anio) {
    return anio % 4 == 0;
}

int main() {
    std::mt19937 azar{42};
    std::uniform_int_distribution<int> anios{1, 9999};
    for (int vuelta = 1; vuelta <= 1000; vuelta++) {
        const int anio = anios(azar);
        if (es_bisiesto(anio) != std::chrono::year{anio}.is_leap()) {
            std::println("Vuelta {}: falla con el año {}", vuelta, anio);
            return 1;
        }
    }
    std::println("1000 años al azar, sin fallos");
}
```

```text
Vuelta 12: falla con el año 1000
```

En la vuelta 12 sale un año acabado en 00, y la versión sin la regla de los siglos falla. La **semilla** fija (42) hace que los años «al azar» sean siempre los mismos: si una prueba falla, se puede repetir. Llevado al extremo, con datos construidos para romper el programa y los sanitizers vigilando, esto se llama *fuzzing*.

### 8 · Lo que las pruebas no tocan

¿Qué partes del programa no ha ejecutado ninguna prueba? Compilando con `--coverage`, el programa apunta cuántas veces se ejecuta cada línea, y `gcov` lo enseña. Con solo dos pruebas, 2024 y 2023, sobre la versión arreglada:

```text
        2:    4:    if (anio % 400 == 0) {
    #####:    5:        return true;
        2:    7:    if (anio % 100 == 0) {
    #####:    8:        return false;
        2:   10:    return anio % 4 == 0;
```

Las líneas marcadas con `#####` no se han ejecutado nunca: sin las pruebas de 1900 y 2000, las dos reglas de los siglos están sin probar. En total, *Lines executed: 77.78% of 9*. Una línea ejecutada no es una línea comprobada, pero una línea sin ejecutar seguro que no lo está.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Comprobar y parar | `assert` (`<assert.h>`) | `assert` (`<cassert>`) | `assert!`, `assert_eq!` |
| Pruebas | a mano, o una biblioteca | a mano, una biblioteca (Catch2, GoogleTest) y `ctest` | incluidas: `#[test]` y `cargo test` |
| Fallo de una prueba | lo que escriba la prueba | lo que escriba la prueba | *test result: FAILED. 1 passed; 1 failed* |
| Vigilantes | los mismos `-fsanitize=` | los mismos `-fsanitize=` | el préstamo ya evita muchos errores de memoria al compilar; desbordar un entero para el programa en modo depuración |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** Una prueba no es una demostración. El polinomio $n^2 + n + 41$, de Euler, da un número primo para $n = 0, 1, 2, \ldots, 39$: cuarenta pruebas seguidas que pasan. Para $n = 40$ da $1681 = 41^2$. Por muchos casos que se comprueben, el siguiente puede fallar. Lo dijo Edsger Dijkstra en sus *Notes on Structured Programming* (1970): las pruebas pueden enseñar que hay errores, pero nunca que no los hay. Por eso los sanitizers, las pruebas al azar y los avisos del compilador no sustituyen a pensar por qué el programa es correcto: lo acompañan.
- **Historia.** Kent Beck describió en 1989 un pequeño marco para probar programas de Smalltalk, el que luego se llamaría SUnit. En 1997, Beck y Erich Gamma escribieron su versión para Java, JUnit, que extendió la costumbre a casi todos los lenguajes. Los sanitizers son más recientes: AddressSanitizer, de Konstantin Serebryany y su equipo de Google, se presentó en 2012. Hacía los programas, de media, un 73 % más lentos, mucho menos que las herramientas anteriores, y ya había encontrado más de 300 errores desconocidos en el navegador Chromium.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/capitulos/sanitizers","texto":"En C, los mismos vigilantes con las mismas opciones, sobre un lenguaje que no comprueba nada por su cuenta."},
{"libro":"rust","ruta":"/capitulos/pruebas","texto":"En Rust, las pruebas vienen con el lenguaje: #[test] junto al código y cargo test para ejecutarlas."},
{"libro":"python","ruta":"/capitulos/probar-y-depurar","texto":"En Python, assert y las pruebas con pytest, en un lenguaje donde casi todo se descubre al ejecutar."}
]}
```

## La grieta

Las pruebas dicen que el programa hace lo que debe, y los vigilantes, que no comete errores escondidos. Pero ¿es **rápido**? A lo largo del libro han ido apareciendo `vector`, `string`, clases, lambdas, plantillas y rangos, cada uno con una promesa: que abstraer no cuesta nada. ¿Es verdad? ¿Cómo se mide, y qué cambia cuando se compila con `-O2`?

## Ejercicios

1. **El mensaje.** ¿Qué escribe el visualizador 1 si se cambia el tercer `assert` por `assert(!es_bisiesto(2100));`?

2. **Con `NDEBUG`.** ¿Por qué esto es un error?

   ```cpp
   assert(vendidas.erase("Pepe") == 1);
   ```

3. **La línea.** En el visualizador 2, ¿qué línea escribiría el aviso si `comprueba` no tuviera el argumento `donde` y llamara a `std::source_location::current()` dentro de su cuerpo?

4. **Una prueba más.** Añade al banco de pruebas una comprobación para el año 2100. ¿Pasa con la versión del visualizador 1? ¿Y con la del 3?

5. **El vigilante adecuado.** ¿Qué opción usarías para cada caso? (a) Un `int` que suma entradas y a veces sale negativo. (b) Un puntero que se usa después de `delete`. (c) Dos hilos que a veces dan resultados distintos.

6. **El código de salida.** Escribe una función `int pruebas()` que devuelva el número de fallos y un `main` que acabe con 0 si no hay ninguno y con 1 si hay alguno.

::::{div}
:class: afondo
7. **Al azar con otra semilla.** En la sección 7, ¿por qué conviene escribir la semilla en el mensaje del fallo cuando se usa una distinta en cada ejecución?

8. **Cobertura completa.** ¿Qué pruebas hay que añadir a las de 2024 y 2023 para que `gcov` no marque ninguna línea de `es_bisiesto` con `#####`?
::::

## Solucionario

1. ``programa: programa.cpp:11: int main(): Assertion `!es_bisiesto(2100)' failed.``: 2100 es múltiplo de 4 y la primera versión dice que es bisiesto, pero no lo es.
2. Con `-DNDEBUG`, el `assert` desaparece **con todo lo que tiene dentro**: Pepe no se borraría. Primero se hace la operación y después se comprueba: `const auto borrados = vendidas.erase("Pepe"); assert(borrados == 1);`.
3. La línea de dentro de `comprueba` donde se escribiera `current()`, la misma para todas las pruebas. El argumento por defecto es lo que hace que se calcule en la llamada.
4. `p.comprueba(!es_bisiesto(2100), "2100 no lo es");`. Con la versión del visualizador 1 falla; con la del 3 pasa (2100 sale por el segundo `if`).
5. (a) `-fsanitize=undefined` (desbordamiento con signo). (b) `-fsanitize=address` (*heap-use-after-free*). (c) `-fsanitize=thread`.
6. Por ejemplo: `int main() { return pruebas() == 0 ? 0 : 1; }`. No conviene devolver el número de fallos tal cual: el código de salida solo guarda un byte, y 256 fallos se verían como 0.

::::{div}
:class: afondo
7. Porque con otra semilla los datos serían otros, y sin saber cuál era no se podría repetir el fallo para arreglarlo.
8. Un múltiplo de 400 (por ejemplo, 2000) para la línea 5 y un múltiplo de 100 que no lo sea de 400 (por ejemplo, 1900) para la línea 8.
::::
