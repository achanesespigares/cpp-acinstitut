---
title: "Rendimiento: abstraer sin pagar"
subtitle: El contrapeso de la tramoya
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

Encima del escenario, en la tramoya, cuelgan los decorados. Un telón de fondo puede pesar doscientos kilos, y un solo tramoyista lo sube tirando de una cuerda con una mano. El truco es el **contrapeso**: al otro lado de la polea cuelgan doscientos kilos de hierro. El tramoyista no levanta el decorado; solo lo mueve. Un contrapeso bien montado no se nota. Uno mal montado, o que falta, convierte el mismo gesto en un esfuerzo enorme.

Este libro ha ido subiendo decorados cada vez más grandes: `vector`, `string`, clases, plantillas, lambdas, rangos. Cada uno escribe menos y dice más que el bucle a mano que sustituye. La pregunta es si llevan el contrapeso puesto.

## La pregunta

¿Cuestan algo las abstracciones de C++? ¿Cómo se mide bien lo que tarda un programa? ¿Qué lo hace lento de verdad: el lenguaje, las copias, la memoria?

## La idea

El principio de diseño de C++ lo formuló Bjarne Stroustrup así: lo que no usas no lo pagas, y lo que usas no podrías escribirlo mejor a mano. Es el **coste cero**: una lambda dentro de un algoritmo debería terminar siendo el mismo bucle que se escribiría con índices.

La condición es que el compilador pueda hacer su trabajo. Sin optimizar (`-O0`), cada abstracción es una llamada de verdad, y se paga. Con `-O2`, el compilador las desmonta y deja solo el trabajo. Lo que queda caro casi nunca es el lenguaje. Es pedir memoria muchas veces, copiar lo que no hacía falta, o saltar por la memoria en vez de recorrerla en orden.

Los tiempos de este capítulo son de este ordenador (dos núcleos, GCC 15.2, `-O2`). En otra máquina cambiarán los números, pero no las proporciones.

## Construcción

### 1 · Medir bien

Para medir, `std::chrono::steady_clock`: un reloj que solo avanza, aunque alguien cambie la hora del sistema. Tres reglas:

- **Compilar con `-O2`.** Medir sin optimizar es medir otro programa.
- **Repetir y quedarse con la mediana.** La primera vuelta suele ser más lenta: la memoria aún no está en la caché, el procesador aún no ha subido la frecuencia…
- **Usar el resultado.** El compilador quita lo que no sirve para nada.

La tercera sorprende. Este programa suma cien millones de unos y escribe cuánto ha tardado:

```cpp
std::vector<int> v(100'000'000, 1);
const auto t = std::chrono::steady_clock::now();
long s = 0;
for (const int x : v) {
    s += x;
}
const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
std::println("{:.3f} ms", ms);
```

Con `-O2` escribe `0.000 ms`. Nadie usa `s`, así que el compilador ha quitado el bucle entero. Basta con escribir también la suma (`std::println("{:.3f} ms, suma {}", ms, s);`) para que el bucle vuelva y tarde lo que tiene que tardar: unos 49 ms.

### 2 · Cuatro formas de sumar

La misma suma, escrita cuatro veces, cada vez con más abstracción:

```cpp
long con_indices(const std::vector<int>& v) {
    long s = 0;
    for (std::size_t i = 0; i < v.size(); i++) {
        s += v[i];
    }
    return s;
}

long con_for(const std::vector<int>& v) {
    long s = 0;
    for (const int x : v) {
        s += x;
    }
    return s;
}

long con_fold(const std::vector<int>& v) {
    return std::ranges::fold_left(v, 0L, std::plus{});
}

long con_lambda(const std::vector<int>& v) {
    long s = 0;
    std::ranges::for_each(v, [&s](int x) { s += x; });
    return s;
}
```

Sumando cien millones de `int` (mediana de cinco vueltas):

| Forma | `-O0` | `-O2` |
|---|---|---|
| índices | ~366 ms | ~82 ms |
| `for` de rango | ~230 ms | ~71 ms |
| `ranges::fold_left` | ~516 ms | ~69 ms |
| `for_each` con lambda | ~732 ms | ~68 ms |

Sin optimizar, la versión con lambda es la más lenta: por cada elemento hay una llamada a la lambda, que pasa por `std::invoke`, y varias más a los operadores del iterador. Con `-O2`, las cuatro tardan casi lo mismo, y las más abstractas van un poco **por delante**. (El `for` del apartado 1 tardaba menos porque allí el compilador ve cuántos elementos tiene el `vector`, y suma varios a la vez.)

El ensamblador lo explica. En las cuatro, el bucle que se repite cien millones de veces tiene cinco instrucciones, y en las tres últimas son exactamente estas:

```text
movsxd rcx,DWORD PTR [rax]    ; lee el int y lo pasa a 64 bits
add    rax,0x4                ; avanza al siguiente
add    rdx,rcx                ; lo suma
cmp    rax,rsi                ; ¿se ha llegado al final?
jne    …                      ; si no, otra vuelta
```

De la lambda no queda nada: ni objeto, ni llamada. El compilador ha metido su cuerpo dentro del bucle, la ha **integrado**. Es el contrapeso puesto: la abstracción está al escribir y desaparece al ejecutar.

### 3 · Pedir memoria una sola vez

Un `vector` que crece con `push_back` no sabe cuántos elementos vendrán. Cuando se le acaba el sitio, pide un bloque el **doble** de grande, copia todo y devuelve el viejo (capítulo 5).

:::{tip} Predice
Para guardar cinco números, ¿cuántos bloques pedirá `filas` al montón?
:::

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> filas;
    for (int i = 1; i <= 5; i++) {
        filas.push_back(i * 10);
    }
    std::println("{} filas, sitio para {}", filas.size(), filas.capacity());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/25-rendimiento-1.json","config":{"etiqueta":"sin reserve","idea":"Cuatro bloques para cinco números: de 4, 8, 16 y 32 bytes, y en cada cambio se copia todo lo anterior.","titulo":"Pedir memoria cuatro veces"}}
```

Cuatro peticiones al montón, de 4, 8, 16 y 32 bytes, y tres mudanzas. Si se sabe de antemano cuántos elementos vendrán, `reserve` pide el sitio de una vez:

:::{tip} Predice
¿Y ahora?
:::

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> filas;
    filas.reserve(5);
    for (int i = 1; i <= 5; i++) {
        filas.push_back(i * 10);
    }
    std::println("{} filas, sitio para {}", filas.size(), filas.capacity());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/25-rendimiento-2.json","config":{"etiqueta":"con reserve","idea":"Un solo bloque de 20 bytes, pedido antes de empezar: ningún push_back tiene que mudarse.","titulo":"Pedir memoria una vez"}}
```

Un solo bloque, de 20 bytes. Con diez millones de `push_back`, la diferencia se mide: unos **32 ms** sin `reserve` y unos **6 ms** con él.

### 4 · Copias sin querer

El capítulo 5 lo dejó escrito como regla: lo grande que solo se lee, por `const &`. Aquí se ve por qué.

:::{tip} Predice
Las dos funciones devuelven lo mismo. ¿Cuál pide un bloque al montón?
:::

```cpp
#include <print>
#include <vector>

int primera_por_copia(std::vector<int> filas) {
    return filas[0];
}

int primera_prestada(const std::vector<int>& filas) {
    return filas[0];
}

int main() {
    const std::vector<int> filas{10, 20, 30, 40, 50};
    const int a = primera_por_copia(filas);
    const int b = primera_prestada(filas);
    std::println("{} {}", a, b);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/25-rendimiento-3.json","config":{"etiqueta":"copia o préstamo","idea":"Por valor, la función recibe una copia entera, con su propio bloque, para mirar un solo número.","titulo":"Copias sin querer"}}
```

`primera_por_copia` recibe su propio `vector`, con su propio bloque y los cinco números copiados, para leer uno solo y tirarlo todo al acabar. `primera_prestada` mira el de `main`. Con un `vector` de diez millones de `int`, la copia cuesta unos **7 ms en cada llamada**; el préstamo, nada que se pueda medir. Ninguna optimización arregla esto: el programa ha pedido una copia, y el compilador se la da.

### 5 · La memoria manda

`std::vector` y `std::list` guardan una secuencia y se recorren igual, en orden, una vez cada elemento. Pero el `vector` tiene los elementos uno detrás de otro en un solo bloque, y la `list` tiene cada uno en un nodo suelto del montón (capítulo 19).

| Recorrer 10 millones de `int` | Tiempo |
|---|---|
| `std::vector<int>` | ~4,6 ms |
| `std::list<int>` | ~40 ms |

Nueve veces más lenta, haciendo las mismas sumas. El procesador no lee la memoria de número en número, sino de **línea de caché** en línea de caché: 64 bytes de una vez, que caben 16 `int`. En un `vector`, cada lectura trae los 15 números siguientes de regalo. En una `list`, cada nodo está en otro sitio y cada salto puede obligar a ir a buscarlo a la memoria principal, mucho más lenta que la caché. Y eso que aquí los nodos se pidieron seguidos y han quedado cerca. Con nodos pedidos en desorden, la diferencia crece.

Por eso, en C++, el contenedor por defecto es `vector` (capítulo 19), incluso para cosas en las que la teoría diría otra cosa.

### 6 · Elegir al compilar o al ejecutar

`virtual` (capítulo 12) decide al ejecutar qué función llamar. Una plantilla (capítulo 17) lo decide al compilar. Sumando el brillo de diez millones de luces:

| Cómo | Tiempo |
|---|---|
| `vector<unique_ptr<Luz>>` y `brillo()` virtual | ~35 ms |
| `vector<FocoT>` y una plantilla | ~7 ms |

La versión virtual pierde por dos razones. Cada luz está en su propio bloque del montón, así que se salta por la memoria, como en la `list`. Y la llamada pasa por la tabla virtual, de modo que el compilador no puede integrarla. Eso no hace de `virtual` algo que haya que evitar: cuando de verdad no se sabe qué clase de luz llegará hasta ejecutar el programa, es la herramienta. Lo que conviene es no pagarla cuando se sabe al compilar.

El ejemplo clásico es ordenar. En C, `qsort` recibe la comparación como puntero a función y la llama en cada comparación. En C++, `std::sort` es una plantilla, recibe la comparación como tipo y la integra:

| Ordenar 10 millones de `int` | Tiempo |
|---|---|
| `qsort` de C | ~1310 ms |
| `std::sort` de C++ | ~700 ms |

La abstracción de más alto nivel es la **más rápida**. Es el coste cero en su mejor versión.

::::{div}
:class: afondo

### 7 · Mirar el ensamblador

Para saber qué ha hecho el compilador con una función, hay que leer lo que ha escrito. Dos formas:

```text
$ g++ -std=c++23 -O2 -c sumas.cpp
$ objdump -d -M intel --no-show-raw-insn sumas.o
```

o pegar el código en **Compiler Explorer** (godbolt.org), que enseña el ensamblador de cada línea en colores y deja cambiar de compilador y de opciones al momento. No hace falta saber ensamblador para sacarle partido. Basta con contar las instrucciones del bucle, buscar si queda alguna `call` dentro, o comparar dos versiones de la misma función.

### 8 · Por qué depurar es lento

El depurador necesita un programa sin optimizar, en el que cada variable esté en su sitio y cada línea se ejecute en orden. Por eso el programa de este libro se traza con `-g -O0`. Pero un programa compilado así va, en la tabla de la sección 2, entre tres y once veces más lento, y son precisamente las abstracciones las que más pierden. Por eso se mide siempre con `-O2`, y por eso un programa en C++ moderno puede ir muy lento compilado para depurar y muy rápido compilado para entregar. `-Og` es un término medio: optimiza lo que no estorba al depurador.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Ordenar | `qsort`, con la comparación por puntero a función: no se integra | `std::sort`, plantilla: la comparación se integra | `sort_unstable`, genérico: el cierre se integra |
| Ordenar 10 millones de `int` | ~1310 ms | ~700 ms | ~210 ms (otro algoritmo, más moderno, y otros datos) |
| Abstraer sin pagar | a mano, con macros | plantillas, lambdas, rangos, con `-O2` | iteradores y genéricos, con `-O` |
| Copias caras | cada `memcpy` se ve | una copia puede esconderse en un paso por valor | mover es lo normal; copiar es `.clone()` y se ve |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** La notación $O$, que se usa para comparar algoritmos, viene de la teoría de números. Paul Bachmann la introdujo en 1894, y Edmund Landau la hizo habitual en 1909. $O(n)$ dice cómo crece el coste con $n$, pero se calla las constantes. Recorrer un `vector` y recorrer una `list` son los dos $O(n)$, y uno va nueve veces más rápido que el otro. La notación sirve para elegir el algoritmo. Para elegir entre dos programas con el mismo algoritmo, hay que medir.
- **Historia.** Stroustrup escribió el principio del coste cero en *The Design and Evolution of C++* (1994), cuando había que convencer a programadores de C de que las clases no los hacían más lentos. Veinte años antes, Donald Knuth había dejado la advertencia opuesta, en su artículo de 1974 sobre `go to`: no hay que preocuparse de las pequeñas eficiencias el 97 % de las veces, porque optimizar antes de tiempo es la raíz de todos los males. Pero tampoco hay que dejar escapar el 3 % que sí importa. Las dos frases se leen juntas: escribir claro, medir, y optimizar solo donde la medida lo pide.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/capitulos/rendimiento","texto":"En C, el mismo trabajo sin abstracciones: lo que cuesta cada cosa se ve escrito, y la caché manda igual."},
{"libro":"rust","ruta":"/capitulos/medir","texto":"En Rust, medir con criterio y con las herramientas de cargo: los iteradores también se compilan al bucle de siempre."},
{"libro":"julia","ruta":"/capitulos/rendimiento","texto":"En Julia, un lenguaje de alto nivel que compila cada función para los tipos que recibe, como una plantilla al ejecutar."}
]}
```

## La grieta

El libro ya tiene todas las piezas: compilar, objetos que nacen y mueren, dueños de la memoria, plantillas, contenedores y algoritmos, archivos, hilos, pruebas y medidas. Pero cada capítulo las ha usado de una en una, en programas de pocas líneas. ¿Cómo se juntan en un programa de verdad? ¿Y cuánto cambia un programa escrito en C cuando se reescribe con todo lo que C++ ofrece?

## Ejercicios

1. **La medida vacía.** ¿Por qué el programa de la sección 1 escribía `0.000 ms`? Da dos formas de evitarlo.

2. **Cuántos bloques.** Sin `reserve`, ¿cuántos bloques pedirá un `vector<int>` para guardar 100 números? ¿De qué tamaños?

3. **`shrink_to_fit`.** Después del visualizador 1, `filas.capacity()` vale 8. ¿Qué crees que hace `filas.shrink_to_fit()`? ¿Pide memoria?

4. **La firma.** Cambia la firma de `primera_por_copia` para que no copie. ¿Qué más tienes que cambiar en `main`?

5. **Contenedor.** Un programa guarda 10 000 nombres, los recorre muchas veces y casi nunca borra. ¿`vector` o `list`?

6. **El orden de la memoria.** ¿Qué recorrido de una matriz guardada por filas en un `vector` de 1000 × 1000 crees que será más rápido: fila a fila o columna a columna? ¿Por qué?

::::{div}
:class: afondo
7. **Contar llamadas.** En el ensamblador de `con_lambda` con `-O2`, ¿cuántas instrucciones `call` hay dentro del bucle?

8. **Knuth y Stroustrup.** ¿Se contradicen las dos frases de las conexiones?
::::

## Solucionario

1. Porque nadie usaba `s`, y el compilador quitó el bucle. Se evita escribiendo el resultado, o guardándolo en una variable `volatile`, que el compilador está obligado a escribir.
2. Ocho: de capacidad 1, 2, 4, 8, 16, 32, 64 y 128, es decir, de 4, 8, 16, 32, 64, 128, 256 y 512 bytes.
3. Pide un bloque justo para los 5 números (20 bytes), copia y devuelve el de 32. Es otra mudanza: conviene solo si el `vector` va a vivir mucho y ya no crecerá.
4. `int primera_por_copia(const std::vector<int>& filas)`. En `main` no hay que cambiar nada: la llamada se escribe igual. Por eso las copias sin querer pasan inadvertidas.
5. `vector`: se recorre mucho, y recorrer en orden es donde la `list` más pierde.
6. Fila a fila. Los números de una fila están seguidos en memoria y cada línea de caché trae 16. Columna a columna, cada número está 4000 bytes más allá del anterior, y cada lectura va a otra línea.

::::{div}
:class: afondo
7. Ninguna: la lambda y `for_each` se han integrado. Queda el mismo bucle de cinco instrucciones que en `con_for`.
8. No. Knuth dice que no se optimice a ciegas lo que no importa. Stroustrup dice que las abstracciones no deben costar, para que escribir claro no obligue a escribir lento. Juntas: escribir claro, medir y optimizar donde la medida lo pida.
::::
