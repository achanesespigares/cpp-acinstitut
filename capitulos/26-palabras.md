---
title: "Proyecto: contar palabras, de C a C++"
subtitle: El retablo de maese Pedro
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

En los capítulos XXV y XXVI de la segunda parte del *Quijote*, llega a la venta maese Pedro con su retablo: un teatro de títeres. Él se mete dentro y mueve las figuras. Fuera se pone un muchacho, el **trujamán**, que hace de «intérprete y declarador de los misterios del tal retablo». Tiene una varilla en la mano, y con ella señala las figuras que van saliendo y cuenta lo que hacen.

El muchacho se emociona y empieza a adornar la historia. Don Quijote lo corta: «seguid vuestra historia línea recta, y no os metáis en las curvas o transversales». Maese Pedro, desde dentro, le dice lo mismo a su manera: «sigue tu canto llano, y no te metas en contrapuntos, que se suelen quebrar de sotiles». Y poco después, cuando el chico vuelve a lucirse: «Llaneza, muchacho; no te encumbres, que toda afectación es mala».

Este libro tiene su trujamán desde el primer capítulo: el visualizador, que señala con su flecha cada línea y va contando lo que pasa en escena. Y en este proyecto el consejo de maese Pedro es para quien programa.

## La pregunta

Cerca del final del libro de C de esta colección hay un proyecto: un programa que lee el *Quijote* entero y dice qué palabras usa más Cervantes. Tiene 173 líneas, con su tabla hash hecha a mano, sus `malloc` y sus `free`.

¿Cómo queda ese programa en C++? Después de veinticinco capítulos hay muchas piezas a mano: clases, plantillas, conceptos, rangos, hilos… ¿Cuáles hacen falta de verdad, y cuáles serían afectación? ¿Pide el programa de C++ más memoria o menos? ¿Es más rápido?

## La idea

El programa de C hace cinco cosas, una detrás de otra. C++ tiene una pieza para cada una:

| Lo que hace | En C | En C++ |
|---|---|---|
| **Leer** el libro | `fread` y `realloc` en un bucle | `std::ifstream` y un `std::string` del tamaño justo |
| **Partir** en palabras | Copiar cada palabra a un array | Un `std::string_view` que señala la palabra dentro del texto |
| **Contar** | Una tabla hash a mano | `std::unordered_map` |
| **Ordenar** | `qsort` con su función `compara` | `std::ranges::sort` con una lambda |
| **Liberar** | Una función `vacia` y varios `free` | Nada: cada objeto libera lo suyo al morir |

La traducción tiene que ser **fiel**: con el mismo libro y las mismas reglas, tiene que escribir exactamente lo mismo. Las reglas son las de toda la colección:

- Una **palabra** es un trozo de letras seguidas. Cualquier otra cosa la corta: un espacio, una coma, una raya o un número.
- Todo se pasa a **minúsculas**, pero las tildes se quedan: `á` no es `a`.
- Se **ordenan** de más a menos veces y, si dos empatan, por sus bytes, como `strcmp`.
- Se escribe el total, cuántas son distintas y las diez primeras.

Y la llaneza: este programa no necesita clases con herencia, ni plantillas propias, ni conceptos. Usa `string`, `string_view`, `vector`, `unordered_map`, una lambda y una excepción. Lo demás, si hace falta, llegará cuando una medida lo pida.

## Construcción

### 1 · Leer el libro entero

:::{tip} Predice
¿Qué tiene que pasar si el archivo no está?
:::

```cpp
std::string lee_todo(const std::string& nombre) {
    std::ifstream f{nombre, std::ios::binary};
    if (!f) {
        throw std::runtime_error{"No se puede leer " + nombre};
    }
    std::string texto(std::filesystem::file_size(nombre), '\0');
    f.read(texto.data(), texto.size());
    return texto;
}
```

El programa de C no sabía de antemano cuánto ocupaba el archivo. Pedía 4096 bytes, leía, y duplicaba el bloque con `realloc` cada vez que se llenaba. Aquí `std::filesystem::file_size` lo dice antes de empezar: 2 168 288 bytes. El `std::string` se crea de ese tamaño, con una sola petición al montón, y `read` lo llena de una vez.

`std::ios::binary` pide los bytes tal cual. No hace falta cerrar el archivo: `f` es un objeto, y su destructor lo cierra al salir de la función, pase lo que pase (capítulo 7).

Si el archivo no está, `f` queda en mal estado, `!f` es verdadero, y la función **lanza** una excepción (capítulo 15). No hay un valor especial que devolver ni un `NULL` que comprobar en cada llamada: el error sube hasta `main`, que lo recoge.

### 2 · Qué es una letra

El *Quijote* está en UTF-8. Las letras de la `a` a la `z` ocupan un byte, pero `ñ`, `á` o `Ñ` ocupan dos: siempre `0xC3` seguido de otro byte entre `0x80` y `0xBF`. `Ñ` es `0xC3 0x91`, y `ñ`, `0xC3 0xB1`. Entre esos caracteres hay dos que no son letras, `×` (`0xC3 0x97`) y `÷` (`0xC3 0xB7`).

`letra` dice cuántos bytes ocupa la letra que empieza en la posición `i`: 1, 2, o 0 si ahí no empieza ninguna:

:::{tip} Predice
En `"SEÑOR"`, la `Ñ` ocupa las posiciones 2 y 3. ¿Qué devolverá `letra(s, 2)`? ¿Y `letra(s, 3)`?
:::

```cpp
#include <print>
#include <string>
#include <string_view>

int letra(std::string_view t, std::size_t i) {
    const unsigned char c = t[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        return 1;
    }
    if (c == 0xC3 && i + 1 < t.size()) {
        const unsigned char d = t[i + 1];
        if (d >= 0x80 && d <= 0xBF && d != 0x97 && d != 0xB7) {
            return 2;
        }
    }
    return 0;
}

int main() {
    const std::string s = "SEÑOR";
    const int k = letra(s, 2);
    const int m = letra(s, 3);
    std::println("{} {}", k, m);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/26-palabras-1.json","config":{"etiqueta":"letra","idea":"En la posición 2 empieza la Ñ, que ocupa dos bytes. En la 3 está su segundo byte, que solo no es nada.","titulo":"Una letra, uno o dos bytes"}}
```

Es la misma función que la de C, casi carácter por carácter: los bytes de UTF-8 son los mismos en los dos lenguajes. Lo que cambia es el tipo. En C recibía un puntero y un tamaño por separado. Aquí recibe un `std::string_view`, que son los dos juntos. Le vale un `std::string`, como `s`, y también un trozo de otro texto, como se verá en la sección 3.

`c` se guarda como `unsigned char` porque, en este tipo de procesador (x86-64), un `char` de GCC tiene signo, y `0xC3` sería un número negativo.

Para pasar a minúsculas, las de un byte suben 32 (de `0x41`, `A`, a `0x61`, `a`). En las de dos bytes, las mayúsculas van de `0x80` a `0x9E`, y su minúscula está `0x20` más arriba en el segundo byte: `Ñ`, `0xC3 0x91`, pasa a `ñ`, `0xC3 0xB1`. Como ninguna letra cambia de tamaño, el texto se puede cambiar en su sitio, sin copiarlo:

:::{tip} Predice
¿Cuántas vueltas dará el `for` con `"SEÑOR"`, que tiene seis bytes?
:::

```cpp
#include <print>
#include <string>
#include <string_view>

int letra(std::string_view t, std::size_t i) {
    const unsigned char c = t[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        return 1;
    }
    if (c == 0xC3 && i + 1 < t.size()) {
        const unsigned char d = t[i + 1];
        if (d >= 0x80 && d <= 0xBF && d != 0x97 && d != 0xB7) {
            return 2;
        }
    }
    return 0;
}

void minusculas(std::string& t) {
    for (std::size_t i = 0; i < t.size(); i++) {
        const int k = letra(t, i);
        if (k == 1 && t[i] <= 'Z') {
            t[i] += 'a' - 'A';
        }
        if (k == 2) {
            i++;
            if (static_cast<unsigned char>(t[i]) <= 0x9E) {
                t[i] += 0x20;
            }
        }
    }
}

int main() {
    std::string s = "SEÑOR";
    minusculas(s);
    std::println("{}", s);
}
```

En este visualizador, la flecha no entra en `letra`, que ya se ha visto: cada llamada es un solo paso.

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/26-palabras-2.json","sin_entrar":["letra"],"config":{"etiqueta":"minúsculas","idea":"Cinco vueltas para seis bytes: con la Ñ, el i++ de dentro salta su segundo byte, que pasa de 0x91 a 0xB1.","titulo":"Minúsculas en su sitio"}}
```

Cinco vueltas. Cuando `letra` dice 2, el `i++` de dentro avanza al segundo byte y lo cambia; el `i++` del `for` salta al siguiente carácter. `minusculas` recibe `t` por referencia (capítulo 4): cambia el texto de quien la llama.

### 3 · Partir sin copiar

En C, cada palabra se copiaba a un array, `pal`, y luego a la tabla con `strdup`. Pero las palabras ya están escritas en el texto. Basta con apuntar dónde empieza cada una y cuántos bytes ocupa, y eso es exactamente un `std::string_view` (capítulo 11): una dirección y un tamaño, 16 bytes, sin copia del texto.

:::{tip} Predice
¿Cuántos bloques pedirá `palabras` al montón para guardar las dos palabras de `"Niño, niño"`? ¿Se copiará alguna letra?
:::

```cpp
#include <print>
#include <string>
#include <string_view>
#include <vector>

int letra(std::string_view t, std::size_t i) {
    const unsigned char c = t[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        return 1;
    }
    if (c == 0xC3 && i + 1 < t.size()) {
        const unsigned char d = t[i + 1];
        if (d >= 0x80 && d <= 0xBF && d != 0x97 && d != 0xB7) {
            return 2;
        }
    }
    return 0;
}

std::vector<std::string_view> palabras(std::string_view t) {
    std::vector<std::string_view> todas;
    std::size_t i = 0;
    while (i < t.size()) {
        if (letra(t, i) == 0) {
            i++;
        } else {
            const std::size_t inicio = i;
            while (i < t.size() && letra(t, i) > 0) {
                i += letra(t, i);
            }
            todas.push_back(t.substr(inicio, i - inicio));
        }
    }
    return todas;
}

int main() {
    const std::string frase = "Niño, niño";
    const std::vector<std::string_view> todas = palabras(frase);
    for (const std::string_view p : todas) {
        std::println("{}", p);
    }
}
```

La frase es del retablo: así llama don Quijote al trujamán cuando se va por las ramas. La flecha tampoco entra aquí en `letra`.

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/26-palabras-3.json","sin_entrar":["letra"],"config":{"etiqueta":"palabras","idea":"Cada palabra es una vista: dónde empieza dentro de frase y cuántos bytes ocupa. El vector pide memoria para las vistas, pero ninguna letra se copia.","titulo":"Partir sin copiar"}}
```

El `while` de fuera salta lo que no son letras. Cuando encuentra una, apunta en `inicio` dónde empieza, y el `while` de dentro avanza letra a letra: uno o dos bytes cada vez, así que nunca se para en medio de una `ñ`. `t.substr(inicio, i - inicio)` no copia nada: da otra vista, más corta, del mismo texto.

`todas` sí pide memoria, para guardar las vistas, de 16 bytes cada una. Las letras no se copian: siguen en `frase`, que es dueña del texto.

Eso tiene un precio, el de toda referencia: las vistas valen mientras viva el texto al que señalan. Si `frase` muriera antes que `todas`, cada vista señalaría a memoria que ya no es de nadie (capítulo 11). En este programa el texto vive en `main` hasta el final, así que el trato se cumple.

### 4 · Contar y ordenar

Con las palabras en una lista, contar es un `unordered_map` (capítulo 19) que va de cada palabra a sus veces. Y ordenar, `std::ranges::sort` (capítulo 20) con una lambda (capítulo 16) que dice quién va antes. Para devolver el resultado, una pequeña `struct` con la palabra y sus veces:

:::{tip} Predice
`de` e `y` salen dos veces cada una. ¿Cuál quedará antes?
:::

```cpp
#include <algorithm>
#include <print>
#include <string_view>
#include <unordered_map>
#include <vector>

struct Cuenta {
    std::string_view palabra;
    long veces;
};

std::vector<Cuenta> cuenta(const std::vector<std::string_view>& todas) {
    std::unordered_map<std::string_view, long> veces;
    for (const std::string_view p : todas) {
        veces[p]++;
    }
    std::vector<Cuenta> lista;
    lista.reserve(veces.size());
    for (const auto& [palabra, n] : veces) {
        lista.push_back({palabra, n});
    }
    std::ranges::sort(lista, [](const Cuenta& a, const Cuenta& b) {
        if (a.veces != b.veces) {
            return a.veces > b.veces;
        }
        return a.palabra < b.palabra;
    });
    return lista;
}

int main() {
    const std::vector<std::string_view> todas = {"y", "de", "que", "de", "y", "que", "que"};
    const std::vector<Cuenta> lista = cuenta(todas);
    for (const Cuenta& c : lista) {
        std::println("{:7} {}", c.veces, c.palabra);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/26-palabras-4.json","config":{"etiqueta":"cuenta","idea":"veces[p]++ crea la palabra con 0 la primera vez y suma 1 todas: tres nodos para siete palabras. Luego, la lambda decide el orden.","notas":{"48":"GCC ordena a su manera el final de cuenta: destruye veces, en la llave de la línea 29, antes de pasar por el return. lista no se copia: el main la recibe en el mismo bloque 6."},"titulo":"Contar y ordenar"}}
```

`veces[p]++` es la línea que en C eran veinte. Si `p` aún no está, `[]` la mete con 0, y el `++` la deja en 1 (en el capítulo 19, que `[]` creara la clave era una trampa; aquí es justo lo que se quiere). Si ya estaba, suma 1. Las claves son vistas: la tabla no copia ninguna palabra, solo guarda dónde está cada una.

La lambda es la función `compara` de C, en tres líneas y sin `void*` que convertir. Primero, más veces; si empatan, `a.palabra < b.palabra`. Comparar dos `string_view` compara sus bytes, como `strcmp`. Por eso `de` va antes que `y`, y por eso el orden no depende de cómo esté la tabla por dentro.

`lista.reserve(veces.size())` pide una sola vez el sitio justo para todas las cuentas (capítulo 25). Y al volver de `cuenta`, `veces` muere con todos sus nodos, pero las cuentas siguen valiendo: sus vistas no señalan a la tabla, sino a las palabras.

### 5 · El libro entero

Con las cinco funciones de arriba delante, `main` solo junta las piezas:

:::{tip} Predice
¿Cuál crees que es la palabra que más sale en el *Quijote*? ¿Cuántas veces pedirá memoria el programa?
:::

```cpp
int main() {
    try {
        std::string texto = lee_todo("quijote.txt");
        minusculas(texto);
        const std::vector<std::string_view> todas = palabras(texto);
        const std::vector<Cuenta> lista = cuenta(todas);
        std::println("{} palabras, {} distintas", todas.size(), lista.size());
        for (std::size_t j = 0; j < 10 && j < lista.size(); j++) {
            std::println("{:7} {}", lista[j].veces, lista[j].palabra);
        }
    } catch (const std::exception& e) {
        std::println("{}", e.what());
        return 1;
    }
}
```

```text
383633 palabras, 22943 distintas
  20769 que
  18410 de
  18272 y
  10492 la
   9876 a
   8285 en
   8265 el
   6346 no
   4769 los
   4752 se
```

Exactamente lo mismo que el programa de C, línea a línea. Con los `#include`, el programa entero tiene 106 líneas, frente a las 173 de C. Sin el archivo, escribe `No se puede leer quijote.txt` y termina con código 1.

Con Valgrind se ve cuánta memoria piden los dos:

| | Reservas | Memoria pedida, en total |
|---|---|---|
| C | 45 918 | 10,0 MB |
| C++ | 22 982 | 21,2 MB |

C++ pide memoria la mitad de veces, porque no copia ninguna palabra. C pedía dos bloques por palabra distinta: la entrada de la tabla y la copia con `strdup`. Aquí, 22 943 de las 22 982 reservas son los nodos de la tabla, uno por palabra distinta. Las demás: 12 para las cubetas, cada vez que la tabla crece, 20 para la lista de vistas, cada vez que crece, una para la lista de cuentas, dos para leer el archivo y unas pocas de la biblioteca.

Pero pide el doble de bytes: la lista de 383 633 vistas ocupa 6 MB, y al crecer se muda 19 veces (capítulo 25). Valgrind cuenta 22 982 liberaciones, tantas como reservas, y AddressSanitizer no encuentra nada. Nadie ha escrito un solo `free`.

### 6 · ¿Copiar o señalar?

Una traducción más literal de C copiaría cada palabra en un `std::string`. Basta con cambiar los tipos:

```cpp
std::vector<std::string> palabras(std::string_view t);          // antes, string_view
todas.push_back(std::string{t.substr(inicio, i - inicio)});      // una copia de cada palabra
std::unordered_map<std::string, long> veces;                     // claves que son copias
```

:::{tip} Predice
Hay 383 633 palabras. ¿Cuántas reservas más crees que hará esta versión?
:::

Solo 169 más: 23 151. Un `std::string` de GCC guarda dentro de sí, sin pedir memoria, los textos de hasta 15 bytes (es el `string` corto del capítulo 5). En el *Quijote*, una palabra más larga aparece solo 73 veces, y son 48 distintas. Son las únicas que piden un bloque: 73 en la lista, 48 en las claves de la tabla y 48 en las cuentas.

Pero cada palabra ocupa ahora 32 bytes, en vez de 16, y hay que copiarla: 38,7 MB en total, y el programa tarda casi un 40 % más (sección 8).

Y aquí hay una trampa. Si `Cuenta` sigue guardando un `string_view`, ahora sus vistas señalan a las claves de la tabla, que son copias. Al volver de `cuenta`, la tabla muere y libera sus nodos: todas las vistas de `lista` cuelgan (capítulo 11).

GCC compila sin un aviso. Y en este ordenador el programa escribe la salida correcta, porque la memoria liberada aún no se ha reutilizado. Solo AddressSanitizer lo ve:

```text
ERROR: AddressSanitizer: heap-use-after-free
```

Hay dos arreglos: que `Cuenta` guarde un `std::string`, o volver a las vistas del texto, que vive en `main` hasta el final. La versión de las secciones 3 y 4 no tiene este problema porque todas sus vistas señalan al mismo sitio, a `texto`.

### 7 · Probar las piezas

Don Quijote, en el retablo, avisa de que «para sacar una verdad en limpio, menester son muchas pruebas y repruebas». Que el programa entero escriba lo mismo que el de C es una prueba buena, pero gruesa. Para probar cada pieza por separado, hay que sacarlas de `main`, como en el capítulo 22:

```text
proyectos/palabras/
    palabras.h       las declaraciones y Cuenta
    palabras.cpp     lee_todo, letra, minusculas, palabras y cuenta
    main.cpp         el main de la sección 5
    pruebas.cpp      las pruebas, con Catch2
    CMakeLists.txt
```

El proyecto entero está en el [repositorio del libro](https://github.com/achanesespigares/cpp-acinstitut/tree/main/proyectos/palabras), y el texto, en `textos/quijote.txt`. La cabecera dice qué piezas hay:

```cpp
#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

struct Cuenta {
    std::string_view palabra;
    long veces;
};

std::string lee_todo(const std::string& nombre);
int letra(std::string_view t, std::size_t i);
void minusculas(std::string& t);
std::vector<std::string_view> palabras(std::string_view t);
std::vector<Cuenta> cuenta(const std::vector<std::string_view>& todas);
```

Y `CMakeLists.txt` hace una biblioteca con las piezas, y dos ejecutables que la usan: el programa y las pruebas, con Catch2 (capítulo 24):

```cmake
cmake_minimum_required(VERSION 3.28)
project(palabras LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)

include(FetchContent)
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1)
FetchContent_MakeAvailable(Catch2)

add_library(piezas palabras.cpp)

add_executable(palabras main.cpp)
target_link_libraries(palabras PRIVATE piezas)

add_executable(pruebas pruebas.cpp)
target_link_libraries(pruebas PRIVATE piezas Catch2::Catch2WithMain)

enable_testing()
add_test(NAME pruebas COMMAND pruebas)
```

Las pruebas buscan los casos difíciles: la `Ñ` y su segundo byte, el `¿`, que ocupa dos bytes y no es una letra, el `×`, la raya larga de los diálogos, los números y un empate:

```cpp
#include <catch2/catch_test_macros.hpp>

#include <string>
#include <string_view>
#include <vector>

#include "palabras.h"

TEST_CASE("letra mira los bytes de UTF-8") {
    const std::string s = "SEÑOR, ¿×?";
    CHECK(letra(s, 0) == 1);   // S
    CHECK(letra(s, 2) == 2);   // Ñ, dos bytes: 0xC3 0x91
    CHECK(letra(s, 3) == 0);   // el segundo byte de la Ñ, solo, no es una letra
    CHECK(letra(s, 6) == 0);   // la coma
    CHECK(letra(s, 8) == 0);   // ¿, dos bytes que no son una letra
    CHECK(letra(s, 10) == 0);  // ×, el signo de multiplicar
}

TEST_CASE("minusculas conserva las tildes") {
    std::string s = "ÁNIMO, SEÑOR";
    minusculas(s);
    CHECK(s == "ánimo, señor");
}

TEST_CASE("palabras corta en todo lo que no es una letra") {
    const std::string s = "don Quijote—el de la Mancha—, 1605";
    const std::vector<std::string_view> esperadas = {"don", "Quijote", "el", "de", "la", "Mancha"};
    CHECK(palabras(s) == esperadas);
}

TEST_CASE("cuenta ordena por veces y, si empatan, por bytes") {
    const std::vector<std::string_view> todas = {"y", "de", "que", "de", "y", "que", "que"};
    const std::vector<Cuenta> lista = cuenta(todas);
    REQUIRE(lista.size() == 3);
    CHECK(lista[0].palabra == "que");
    CHECK(lista[1].palabra == "de");
    CHECK(lista[2].palabra == "y");
    CHECK(lista[2].veces == 2);
}
```

Para compilar con `-O2` (`Release`) y probar:

```text
$ cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
$ cmake --build build
$ ./build/pruebas
All tests passed (13 assertions in 4 test cases)
```

:::{tip} Predice
Imagina que `letra` olvida excluir `×` y `÷`. ¿Cambiará la salida del libro entero? ¿Y las pruebas?
:::

La salida del libro entero no cambia: el *Quijote* no tiene ni un solo `×`. Solo la prueba lo ve:

```text
pruebas.cpp:16: FAILED:
  CHECK( letra(s, 10) == 0 )
with expansion:
  2 == 0

test cases:  4 |  3 passed | 1 failed
assertions: 13 | 12 passed | 1 failed
```

Por eso hacen falta las dos clases de prueba. La de cada pieza, con casos pensados a propósito. Y la del todo: comparar la salida con la de otro programa, escrito de otra manera. Aquí, el de Python que sirve de referencia a toda la colección, que da exactamente lo mismo:

```python
from collections import Counter
texto = open("quijote.txt", encoding="utf-8").read()
palabras = "".join(c.lower() if c.isalpha() else " " for c in texto).split()
cuenta = Counter(palabras)
print(len(palabras), "palabras,", len(cuenta), "distintas")
for p, n in cuenta.most_common(10):
    print(f"{n:7d} {p}")
```

### 8 · ¿Más rápido que C?

Maese Pedro, antes de empezar la función, recomienda creer a las obras y no a las palabras: «operibus credite, et non verbis». Con el rendimiento pasa igual (capítulo 25). En este ordenador, el programa entero, de principio a fin, compilado con `-O2`, mediana de 101 veces:

| Programa | Tiempo |
|---|---|
| C | 28,3 ms |
| C++, el de la sección 5 | 38,5 ms |
| C++, copiando las palabras (sección 6) | 52,7 ms |
| Python, la referencia | ~360 ms |

:::{tip} Predice
El programa de C++ es más corto y pide la mitad de veces memoria. ¿Por qué crees que tarda más?
:::

C++ es unas diez veces más rápido que Python, pero más lento que C. No por el lenguaje, sino por cómo está escrito. Medido por partes:

| Parte | Tiempo |
|---|---|
| Pasar a minúsculas | ~7 ms |
| Partir en palabras | ~8 ms |
| Contar | ~13 ms |
| Ordenar las 22 943 | ~3 ms |

El programa de C lo hacía todo en una sola pasada: según iba leyendo cada palabra, la pasaba a minúsculas, la copiaba y la contaba. El de C++ da tres pasadas al texto y guarda una lista de 383 633 vistas que solo sirve para recorrerla una vez.

El arreglo llano es contar según se parte, sin la lista:

```cpp
std::vector<Cuenta> cuenta(std::string_view t, long& total) {
    std::unordered_map<std::string_view, long> veces;
    veces.reserve(32768);
    std::size_t i = 0;
    while (i < t.size()) {
        if (letra(t, i) == 0) {
            i++;
        } else {
            const std::size_t inicio = i;
            while (i < t.size() && letra(t, i) > 0) {
                i += letra(t, i);
            }
            veces[t.substr(inicio, i - inicio)]++;
            total++;
        }
    }
    // y lo de antes: pasar a la lista de cuentas y ordenarla
}
```

Sin la lista, el programa pide 4,4 MB en vez de 21,2, y tarda 33,4 ms. Con `veces.reserve(32768)`, que pide desde el principio las cubetas para las 22 943 palabras y evita que la tabla crezca doce veces, 30,5 ms. Casi lo de C.

Lo que queda es la pasada de las minúsculas. Haciéndola dentro del mismo bucle, letra a letra, el programa baja a 24,0 ms, por debajo de C. Pero `cuenta` pasaría a cambiar el texto y a contar a la vez, y el código ya no se lee de corrido. Esa es la decisión de maese Pedro: un bucle llano que casi iguala a C, o uno más enrevesado para ganar un 20 %. En un programa que tarda tres centésimas de segundo, la llaneza gana.

::::{div}
:class: afondo

### 9 · Dos hilos

Con dos núcleos, el texto se puede partir en dos mitades y contar cada una en su hilo (capítulo 23). Hay que cortar donde no se parta nada: ni una palabra ni una letra de dos bytes. Desde la mitad, se avanza mientras se esté en una letra o en un byte de continuación (los que empiezan por `10` en binario):

```cpp
std::size_t corte(std::string_view t) {
    std::size_t m = t.size() / 2;
    while (m < t.size() && (letra(t, m) > 0 || (static_cast<unsigned char>(t[m]) & 0xC0) == 0x80)) {
        m++;
    }
    return m;
}
```

En el *Quijote*, la mitad justa es el byte 1 084 144, que cae en medio de «puede caber en»: cortando ahí, `caber` serían dos palabras, `c` y `aber`, y saldrían 383 634 palabras y 22 944 distintas. `corte` avanza hasta el espacio, en el byte 1 084 148, el mismo corte que en los libros de Rust y Go.

Cada hilo cuenta su mitad en su propia tabla, así que no comparten nada que se escriba, y al final se juntan:

```cpp
long total1 = 0;
long total2 = 0;
std::unordered_map<std::string_view, long> veces1;
std::unordered_map<std::string_view, long> veces2;
{
    const std::string_view t = texto;
    const std::size_t m = corte(t);
    std::jthread a{[&veces1, &total1, t, m] { veces1 = veces_de(t.substr(0, m), total1); }};
    std::jthread b{[&veces2, &total2, t, m] { veces2 = veces_de(t.substr(m), total2); }};
}
for (const auto& [palabra, n] : veces2) {
    veces1[palabra] += n;
}
```

`veces_de` es el bucle de la sección 8, sin el `reserve`, y devuelve la tabla sin ordenar. Al cerrar la llave, los dos `jthread` esperan a que acabe su hilo. La salida es la misma, y ThreadSanitizer no encuentra ninguna carrera.

¿Cuánto se gana? Contando desde el texto ya leído, como en los libros de Rust y Go: partir solo, sin contar, baja de unos 6,5 ms a unos 3,3, la mitad justa. Contar con la tabla, de unos 18 a unos 10. Pero el programa entero, de unos 26 ms a unos 22. Pasar a minúsculas, juntar las dos tablas y ordenar siguen en un solo hilo, y es la ley de Amdahl del capítulo 23: lo que no se reparte pone el límite.

### 10 · Sin tabla

Hay otra forma de contar, sin tabla hash: ordenar la lista de palabras, con lo que las iguales quedan seguidas, y contar cuántas hay en cada tramo:

```cpp
std::vector<Cuenta> cuenta(std::vector<std::string_view> todas) {
    std::ranges::sort(todas);
    std::vector<Cuenta> lista;
    for (std::size_t i = 0; i < todas.size();) {
        std::size_t j = i;
        while (j < todas.size() && todas[j] == todas[i]) {
            j++;
        }
        lista.push_back({todas[i], static_cast<long>(j - i)});
        i = j;
    }
    // y ordenar lista como antes
}
```

Da la misma salida y pide memoria solo 43 veces: ningún nodo. Pero tarda 77,1 ms, el doble. Ordenar 383 633 vistas cuesta $O(n \log n)$ comparaciones de textos. La tabla hace $O(n)$ consultas, y la mayoría cae en una cubeta con una sola palabra. Pedir menos memoria no siempre es ir más rápido.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Leer el libro | `fread` y `realloc` en un bucle | `ifstream` y `file_size`: una sola reserva | `fs::read_to_string`, que además comprueba que sea UTF-8 |
| Una palabra | Una copia en `pal`, y otra con `strdup` si es nueva | Un `string_view` que señala al texto | Un `&str` prestado del texto |
| Contar | `cuenta(&t, pal)`, la tabla hecha a mano | `veces[p]++` | `*veces.entry(p).or_insert(0) += 1` |
| Reservas, contando el libro | 45 918 | 22 982: un nodo por palabra distinta | 28: su `HashMap` guarda todo en un solo array |
| Una vista que sobrevive a su texto | Un puntero colgado | Compila sin avisos; ASan lo ve al ejecutar | No compila: `error[E0515]: cannot return value referencing local variable` |
| Liberar | `vacia` y varios `free` | Nada: los destructores | Nada: los dueños |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** Cuantas más páginas se leen, más despacio aparecen palabras nuevas. En el *Quijote*, a las 10 000 palabras ya han salido 2 567 distintas; a las 100 000, 10 597; al final, 22 943. Diez veces más texto da unas cuatro veces más vocabulario. Es la **ley de Herdan**, que se suele llamar de Heaps: el número de palabras distintas crece más o menos como $K n^{\beta}$, con $\beta$ entre 0 y 1. Gustav Herdan la describió en 1960, y Harold Heaps volvió a encontrarla en 1978. Con el *Quijote*, $\beta \approx 0{,}6$. Por eso la tabla crece mucho más despacio que el texto: con un libro cuatro veces más largo, tendría solo unas dos veces más palabras.
- **Historia.** En 1986, Jon Bentley escribía en *Communications of the ACM* una columna, «Programming Pearls». Le pidió a Donald Knuth un programa que enseñara su programación literaria, y le puso el problema: dado un texto y un número $k$, escribir las $k$ palabras más frecuentes, de más a menos. Es este proyecto. Knuth escribió varias páginas, con una estructura de datos hecha a medida. Doug McIlroy, de los Laboratorios Bell, hizo la reseña: alabó el programa, y luego resolvió el problema con seis órdenes de Unix encadenadas (aquí, con $k = 10$):

  ```text
  tr -cs A-Za-z '\n' | tr A-Z a-z | sort | uniq -c | sort -rn | sed 10q
  ```

  Su conclusión fue que Knuth había enseñado a programar de forma inteligible, pero no sabia. Con el *Quijote*, la tubería tarda una décima de segundo… y se equivoca: `tr` trabaja con bytes, y parte `más` en `m` y `s`. Salen 410 289 palabras, `a` sube de 9 876 a 15 642 veces, y `n`, `s` y `m` entran entre las veinte primeras. La llaneza también tiene que ser fiel.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/capitulos/palabras","texto":"El original de esta traducción: leer a mano, una tabla hash que crece, Valgrind y Cachegrind."},
{"libro":"rust","ruta":"/capitulos/palabras","texto":"En Rust, el mismo proyecto: sin copias, con dos hilos, y con el compilador vigilando que ninguna vista sobreviva a su texto."},
{"libro":"go","ruta":"/capitulos/palabras","texto":"En Go, el mismo libro contado con goroutines, como los oficiales de la imprenta de Barcelona."}
]}
```

## La grieta

Este proyecto ha sido leer y contar: bytes, letras, enteros. El trabajo de verdad lo hacía la memoria: dónde está cada palabra y cuántas veces se pide un bloque.

El último proyecto del libro es al revés. Casi no lee nada y calcula muchísimo: un dibujo hecho rayo a rayo, con vectores en tres dimensiones que se suman y se multiplican, esferas y luces, y millones de números reales. ¿Cómo se organiza un programa así en C++, y qué piezas del libro hacen falta esta vez?

## Ejercicios

1. **Los personajes.** ¿Cuántas veces salen `quijote`, `sancho`, `dulcinea` y `rocinante`, y en qué puesto de la lista?

2. **Sin minúsculas.** Predice: si quitas la línea `minusculas(texto);`, ¿cuántas palabras distintas saldrán, más o menos? ¿Cambiará el orden de las diez primeras?

3. **La más larga.** ¿Cuál es la palabra más larga del *Quijote*? Escribe la línea que la busca en `lista`.

4. **Solo las diez primeras.** Para escribir diez palabras, el programa ordena las 22 943. Cambia `std::ranges::sort` por `std::ranges::partial_sort`. ¿Cambia la salida?

5. **Las que salen una vez.** ¿Cuántas palabras salen una sola vez? Cuéntalas con un algoritmo de la biblioteca.

6. **¿Por qué `string_view`?** Si `letra` recibiera `const std::string&`, ¿qué pasaría en `palabras`, que tiene un `std::string_view`?

::::{div}
:class: afondo
7. **Tres hilos.** Generaliza `corte` para partir el texto en tres trozos. ¿Dónde caen los cortes?

8. **El hash de C.** Usa en la tabla el hash djb2 del libro de C, con una `struct Djb2` que tenga un `operator()`. ¿Cambia la salida? Al final, la tabla tiene 42 043 cubetas: ¿cuántas quedan vacías con cada hash?
::::

## Solucionario

1. `quijote` sale 2241 veces y es la 21.ª; `sancho`, 2174, la 22.ª; `dulcinea`, 286, la 145.ª; y `rocinante`, 207, la 196.ª. Con `std::ranges::find(lista, "sancho", &Cuenta::palabra)`, el puesto es la distancia desde `lista.begin()` más uno.
2. Salen 24 484 distintas: `Que` y `que` cuentan aparte, igual que `Sancho` y `sancho`. Las diez primeras son las mismas, con menos veces (`que`, 20 668), pero `el` (8014) adelanta a `en` (7951), y `se` (4752), a `los` (4702).
3. `bienintencionadamente`, con 21 letras y 21 bytes. `std::ranges::max(lista, {}, [](const Cuenta& c) { return c.palabra.size(); })` la encuentra.
4. No cambia. `std::ranges::partial_sort(lista, lista.begin() + 10, …)` deja ordenadas las diez primeras y el resto sin ordenar, que no se escribe.
5. 11 151, casi la mitad de las distintas: `std::ranges::count_if(lista, [](const Cuenta& c) { return c.veces == 1; })`. Entre ellas está `trujamán`.
6. No compila: *invalid initialization of reference of type 'const std::string&' … from expression of type 'std::string_view'*. Un `string_view` no se convierte solo en un `string`, porque eso sería copiar el texto. Con `std::string_view` en el parámetro, `letra` sirve para los dos sin copiar nada.

::::{div}
:class: afondo
7. Desde un tercio y desde dos tercios del texto, avanzando igual que `corte`: los cortes caen en los bytes 722 766 y 1 445 530, y la salida es la misma.
8. La salida no cambia: el orden lo decide la lambda, no el hash. Con `std::hash` quedan 24 376 cubetas vacías, y con djb2, 24 325. Si las palabras cayeran en cubetas al azar, con 0,546 palabras por cubeta, quedarían vacías unas $42\,043 \cdot e^{-0{,}546} \approx 24\,360$: los dos hashes reparten como el azar.
::::
