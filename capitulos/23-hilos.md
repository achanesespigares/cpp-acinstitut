---
title: Hilos
subtitle: Varios actores en escena a la vez
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

Hasta ahora, cada programa del libro ha sido una obra con un solo actor. Hace todos los papeles, uno detrás de otro: cuando dice una frase, nadie más habla. Es fácil de seguir, pero lento. El ordenador en el que se ejecuta tiene varios núcleos, varios actores que podrían trabajar a la vez, y un programa de un solo hilo deja a todos menos uno sentados en el camerino.

Con varios actores en escena hay que ensayar de otra manera. Cada uno lleva su papel y su propio guion, pero comparten el escenario y el atrezo. Si dos cogen a la vez la misma taza, la escena se rompe. Y nadie puede decir de antemano quién llegará primero.

## La pregunta

¿Cómo se pone a trabajar a otro actor? ¿Qué es suyo y qué es de todos? ¿Qué pasa cuando dos hilos tocan el mismo dato a la vez, y cómo se evita? ¿Compensa repartir el trabajo?

## La idea

Un **hilo** es otra línea de ejecución dentro del mismo programa. Cada hilo tiene **su propia pila**: sus funciones, sus marcos, sus variables locales. Lo demás es **de todos**: el montón y cualquier variable que un hilo le preste a otro por referencia.

`std::jthread` (C++20) pone en marcha un hilo con la función que se le dé. Cuando muere, al cerrarse sus `{ }`, espera a que su hilo termine. Mientras tanto, el sistema operativo reparte los núcleos entre los hilos a su manera, y cambia de una ejecución a otra.

Dos hilos que leen y escriben el mismo dato sin ponerse de acuerdo provocan una **carrera de datos**. Hay dos formas de ponerse de acuerdo: un **cerrojo** (`std::mutex`), que solo un hilo puede tener a la vez, o una variable **atómica** (`std::atomic`), que se cambia de una vez y sin cortes.

:::{important} Cómo reparte los turnos el visualizador
Para que cada vez se vea lo mismo, el visualizador reparte turnos fijos: **una línea cada hilo**, por orden de nacimiento. El hilo de `main` es el 1; los que pone en marcha, el 2, el 3… Un programa de verdad no reparte así, y por eso su salida puede cambiar de una ejecución a otra. El visualizador enseña **una** de las formas posibles de repartir los turnos.
:::

## Construcción

### 1 · Dos actores a la vez

`main` pone en marcha dos hilos con la misma función, cada uno con su escena.

:::{tip} Predice
¿Cuántas pilas habrá en la memoria? ¿Quién escribe primero en la terminal?
:::

```cpp
#include <print>
#include <thread>

void ensayar(int escena) {
    const int minutos = escena * 10;
    std::println("Escena {}: {} minutos", escena, minutos);
}

int main() {
    {
        std::jthread ana{ensayar, 1};
        std::jthread luis{ensayar, 2};
    }
    std::println("Fin del ensayo");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/23-hilos-1.json","config":{"etiqueta":"dos hilos","idea":"Cada hilo tiene su propia pila: hay dos llamadas a ensayar a la vez, cada una con su escena y sus minutos.","titulo":"Dos actores a la vez"}}
```

`std::jthread ana{ensayar, 1};` crea el hilo 2 y le da su tarea: llamar a `ensayar(1)`. Desde ese momento hay **dos pilas**. La del hilo 1 tiene el marco de `main`, y la del hilo 2 el de `ensayar`. Con `luis` llega una tercera, con otra llamada a `ensayar` y otra `escena`. Las dos `minutos` no chocan: cada una vive en la pila de su hilo.

Al cerrarse las `{ }`, `luis` y `ana` mueren, y sus destructores **esperan** a que sus hilos terminen. Por eso «Fin del ensayo» sale siempre el último.

La forma antigua, `std::thread` (C++11), no espera sola. Hay que llamar a `.join()` antes de que muera. Si se olvida, el programa no sigue sin más:

```text
terminate called without an active exception
```

y aborta. `std::jthread` hace el `join` en su destructor: es RAII, como el `unique_ptr` del capítulo 10.

### 2 · Dos hilos, una variable

La taquilla tiene dos vendedores. Cada uno mira cuántas entradas van vendidas, suma una y apunta el resultado. Los dos trabajan sobre el **mismo** `vendidas`, el de `main`, que la lambda captura por referencia.

:::{tip} Predice
Cada hilo vende una entrada. ¿Escribirá el programa «Vendidas: 2»?
:::

```cpp
#include <print>
#include <thread>

int main() {
    int vendidas = 0;
    const auto vender = [&vendidas] {
        const int leidas = vendidas;
        const int nuevas = leidas + 1;
        vendidas = nuevas;
    };
    {
        std::jthread ana{vender};
        std::jthread luis{vender};
    }
    std::println("Vendidas: {}", vendidas);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/23-hilos-2.json","config":{"etiqueta":"carrera de datos","idea":"Los dos hilos leen 0 antes de que el otro escriba: se pierde una venta.","titulo":"Dos hilos, una variable"}}
```

Con estos turnos, el hilo 3 lee `vendidas` cuando el hilo 2 ya ha leído pero todavía no ha escrito. Los dos leen 0, los dos calculan 1 y los dos escriben 1: **se pierde una venta**.

Escribir `vendidas++` en una sola línea no lo arregla. Para el procesador, `++` también es leer, sumar y escribir, y otro hilo puede colarse entre medias. Con dos hilos que hacen un millón de `vendidas++` cada uno, compilado sin optimizar, cinco ejecuciones seguidas han dado 1 000 000, 1 067 728, 1 083 897, 1 042 335 y 1 110 420. Nunca los 2 000 000 que tocaban. Con `-O2` salen 2 000 000, pero por casualidad: el compilador convierte el bucle en una sola suma.

En C++, dos hilos que tocan el mismo dato a la vez sin ponerse de acuerdo, y al menos uno escribe, es una **carrera de datos**. No es un resultado raro: es **comportamiento indefinido**, como salirse de un `vector`. El programa puede hacer cualquier cosa.

### 3 · El cerrojo

Un `std::mutex` es un cerrojo: lo coge un hilo, y cualquier otro que quiera cogerlo **espera** hasta que lo suelte. Se coge con un `std::lock_guard`, que lo suelta al morir.

:::{tip} Predice
¿Qué hará el hilo 3 cuando llegue a la línea del `lock_guard` y el hilo 2 tenga ya la taquilla?
:::

```cpp
#include <mutex>
#include <print>
#include <thread>

int main() {
    int vendidas = 0;
    std::mutex taquilla;
    const auto vender = [&vendidas, &taquilla] {
        const std::lock_guard turno{taquilla};
        const int leidas = vendidas;
        const int nuevas = leidas + 1;
        vendidas = nuevas;
    };
    {
        std::jthread ana{vender};
        std::jthread luis{vender};
    }
    std::println("Vendidas: {}", vendidas);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/23-hilos-3.json","config":{"etiqueta":"std::mutex","idea":"El hilo 3 se queda esperando en la línea del cerrojo hasta que el hilo 2 lo suelta: las dos ventas cuentan.","titulo":"El cerrojo"}}
```

El hilo 3 llega al cerrojo y lo encuentra cogido: se queda **parado** en esa línea. Cuando el hilo 2 termina, `turno` muere y suelta `taquilla`. Entonces el hilo 3 lo coge, lee 1 y escribe 2.

Las líneas entre coger y soltar el cerrojo son una **sección crítica**: solo un hilo puede estar dentro. El `lock_guard` es otra vez RAII. Si algo lanza una excepción a mitad, el cerrojo se suelta igual. Nunca se queda cogido para siempre por un `return` en el que alguien olvidó soltarlo.

### 4 · Atómicos

Para algo tan pequeño como sumar uno a un contador, hay una herramienta más directa: `std::atomic<int>`. Sus operaciones se hacen **de una vez**, sin que otro hilo pueda colarse a mitad.

:::{tip} Predice
Sin cerrojo, ¿puede perderse ahora una venta?
:::

```cpp
#include <atomic>
#include <print>
#include <thread>

int main() {
    std::atomic<int> vendidas{0};
    const auto vender = [&vendidas] {
        vendidas.fetch_add(1);
    };
    {
        std::jthread ana{vender};
        std::jthread luis{vender};
    }
    std::println("Vendidas: {}", vendidas.load());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/23-hilos-4.json","config":{"etiqueta":"std::atomic","idea":"fetch_add lee, suma y escribe en un solo paso indivisible: ningún hilo puede colarse a mitad.","titulo":"Atómicos"}}
```

`fetch_add(1)` lee, suma y escribe en **una sola operación indivisible**. En un procesador x86 es una sola instrucción con el prefijo `lock` (con `-O2`, `lock add`), que no deja a ningún otro núcleo tocar ese dato mientras dura. Ningún orden de turnos puede perder una venta. `vendidas++` sobre un `std::atomic` hace lo mismo.

Ponerse de acuerdo cuesta. Con dos hilos que suman 10 millones de veces cada uno, medido en este ordenador con `-O2`:

| Cómo | Tiempo | Resultado |
|---|---|---|
| Un hilo, sin compartir nada | ~5 ms | 20 000 000 |
| Dos hilos con `std::atomic` | ~500 ms | 20 000 000 |
| Dos hilos con `std::mutex` | ~900 ms | 20 000 000 |

Los dos hilos que comparten son **cien veces más lentos** que uno solo: se pasan el tiempo turnándose el contador. La regla práctica: que cada hilo trabaje con **lo suyo**, y juntar los resultados al final.

### 5 · Repartir el trabajo

Sumar 200 millones de números, cada hilo su mitad, sin compartir nada mientras trabaja:

```cpp
std::vector<long> v(200'000'000, 1);
long a = 0;
long b = 0;
{
    const auto mitad = v.begin() + v.size() / 2;
    std::jthread primero{[&v, &a, mitad] { a = std::accumulate(v.begin(), mitad, 0L); }};
    std::jthread segundo{[&v, &b, mitad] { b = std::accumulate(mitad, v.end(), 0L); }};
}
std::println("{}", a + b);
```

Cada hilo escribe en su propia variable, `a` o `b`, y nadie lee ninguna hasta que los dos han terminado: no hay carrera. Medido en este ordenador, de dos núcleos: un hilo, unos 170 ms; dos hilos, unos 80 ms. Casi la mitad. `std::thread::hardware_concurrency()` dice cuántos hilos puede ejecutar la máquina a la vez (aquí, 2): más hilos que núcleos no hacen ir más deprisa.

::::{div}
:class: afondo

### 6 · El abrazo mortal

Dos cerrojos, `luces` y `sonido`. Ana coge primero las luces y luego el sonido. Luis los coge al revés.

:::{tip} Predice
¿Qué pasa si Ana tiene las luces y Luis el sonido, y cada uno quiere el del otro?
:::

```cpp
#include <mutex>
#include <print>
#include <thread>

int main() {
    std::mutex luces;
    std::mutex sonido;
    const auto ensaya_ana = [&luces, &sonido] {
        const std::lock_guard a{luces};
        std::println("Ana tiene las luces");
        const std::lock_guard b{sonido};
        std::println("Ana tiene también el sonido");
    };
    const auto ensaya_luis = [&luces, &sonido] {
        const std::lock_guard b{sonido};
        std::println("Luis tiene el sonido");
        const std::lock_guard a{luces};
        std::println("Luis tiene también las luces");
    };
    {
        std::jthread ana{ensaya_ana};
        std::jthread luis{ensaya_luis};
    }
    std::println("Fin del ensayo");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/23-hilos-5.json","config":{"etiqueta":"interbloqueo","idea":"Cada hilo tiene un cerrojo y espera el otro: nadie puede avanzar, y el programa se queda colgado.","titulo":"El abrazo mortal"}}
```

Ana espera el sonido, que tiene Luis. Luis espera las luces, que tiene Ana. Y `main` espera a que terminen los dos. Nadie puede avanzar: es un **interbloqueo**. No hay error ni mensaje: el programa se queda parado para siempre. Ejecutado de verdad, a veces termina y a veces no. Repetido 20 000 veces en un bucle, se ha colgado antes de diez segundos.

El arreglo: coger los dos cerrojos **a la vez**, con `std::scoped_lock`:

```cpp
const std::scoped_lock ambos{luces, sonido};
```

`scoped_lock` coge todos los cerrojos que se le den de una forma que no puede bloquearse, aunque otro hilo los pida en otro orden. Con él, las mismas 20 000 vueltas terminan siempre.

### 7 · ThreadSanitizer

Una carrera de datos no siempre se nota: con `-O2`, la versión de la sección 2 con un millón de `vendidas++` por hilo da el número bueno. Para encontrarlas está **ThreadSanitizer**, primo del AddressSanitizer del capítulo 11. Se compila con `-fsanitize=thread` y vigila cada acceso a memoria. Aquí, `carrera.cpp` es esa versión, con su `vendidas++` en la línea 8:

```text
$ g++ -std=c++23 -g -fsanitize=thread carrera.cpp -o carrera
$ ./carrera
==================
WARNING: ThreadSanitizer: data race
  Read of size 4 at 0x7ffd5bc91484 by thread T2:
    #0 operator() carrera.cpp:8
  Previous write of size 4 at 0x7ffd5bc91484 by thread T1:
    #0 operator() carrera.cpp:8
```

Señala la línea y los dos hilos: el T2 lee lo que el T1 acaba de escribir sin haberse puesto de acuerdo. El programa va bastante más lento, así que se usa para probar, no para entregar.
(corrutinas)=
### 8 · Corrutinas: pararse sin otro hilo

Un hilo es otro actor en escena. Hay otra manera de tener dos cosas a medias sin un segundo actor: el **mutis**. El actor sale de escena a mitad de la obra y, cuando vuelve, sigue en la frase siguiente, con todo lo que llevaba encima. Una **corrutina** es una función que hace eso: se para a mitad, devuelve el control a quien la llamó y, más tarde, sigue donde lo dejó. Todo en el mismo hilo.

Lo que convierte una función en corrutina es tener dentro `co_yield`, `co_await` o `co_return`. Nada más: la declaración no lo dice. El compilador la reescribe, y sus variables ya no viven en su marco de la pila, que desaparece cada vez que se para, sino en un bloque que pide al montón (en los dos programas de abajo, de 112 y de 32 bytes).

El caso más sencillo trae su tipo hecho en la biblioteca: `std::generator` (C++23), una función que va entregando valores con `co_yield`.

```cpp
#include <generator>
#include <print>

std::generator<int> butacas_pares(int desde, int hasta) {
    for (int b = desde; b <= hasta; b++) {
        if (b % 2 == 0) {
            co_yield b;
        }
    }
}

int main() {
    for (const int b : butacas_pares(1, 9)) {
        std::println("Libre: {}", b);
    }
}
```

```text
Libre: 2
Libre: 4
Libre: 6
Libre: 8
```

Cada vuelta del `for` de `main` despierta a `butacas_pares`, que sigue con su propio bucle hasta el siguiente `co_yield`, entrega la butaca y se para otra vez. Los dos bucles se turnan sin un segundo hilo. Es la pereza de las vistas del capítulo 20: el número siguiente no se calcula hasta que alguien lo pide.

Con `co_await`, la cosa cambia. `co_await` dice «para aquí hasta que esto esté listo»: una respuesta de la red, un temporizador. Eso deja dos preguntas sin contestar: qué devuelve la función mientras está parada, y quién la despierta después. La primera la contesta el **tipo de tarea** que devuelve la corrutina. La segunda, un **ejecutor**: lleva la cuenta de las corrutinas paradas y despierta a cada una cuando lo que espera está listo. El lenguaje no trae ninguno de los dos, y sin tipo de tarea ni siquiera compila:

```cpp
int funcion() {
    co_return 240;
}
```

```text
error: unable to find the promise type for this coroutine
```

El tipo de tarea se puede escribir a mano: una clase con un `promise_type` dentro, que le dice al compilador cómo empieza la corrutina, cómo acaba y qué hace con lo que devuelve. Esta `Tarea` se para nada más empezar, y el regidor es `main`, que la despierta con `resume()`:

```cpp
#include <coroutine>
#include <print>

struct Tarea {
    struct promise_type {
        Tarea get_return_object() { return Tarea{std::coroutine_handle<promise_type>::from_promise(*this)}; }
        std::suspend_always initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { throw; }
    };
    std::coroutine_handle<promise_type> h;
    ~Tarea() { h.destroy(); }
};

Tarea ensayo() {
    std::println("Ana: primera escena");
    co_await std::suspend_always{};
    std::println("Ana: segunda escena");
}

int main() {
    Tarea ana = ensayo();
    std::println("Regidor: que empiece");
    ana.h.resume();
    std::println("Regidor: mientras, cambio el decorado");
    ana.h.resume();
    std::println("Regidor: ¿ha terminado? {}", ana.h.done());
}
```

```text
Regidor: que empiece
Ana: primera escena
Regidor: mientras, cambio el decorado
Ana: segunda escena
Regidor: ¿ha terminado? true
```

Llamar a `ensayo()` no escribe nada: crea su bloque, se para y devuelve la `Tarea`. Cada `resume()` la lleva hasta la parada siguiente. En un programa de verdad nadie escribe esos `resume()` a mano: el ejecutor es un bucle que espera a que el sistema avise (ha llegado la respuesta, ha vencido el plazo) y despierta a la corrutina que lo esperaba. Eso lo ponen bibliotecas aparte, como Boost.Asio. C++26 añade al estándar un tipo de tarea, `std::execution::task` (aprobado en 2025), que todavía no tiene GCC 15.2, el compilador de este libro.

En Rust, `async` y `.await` son la misma idea: una función `async` devuelve un *future* que no hace nada hasta que alguien lo empuja, y la biblioteca estándar tampoco trae ejecutor (lo pone una biblioteca, como Tokio).
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Poner en marcha un hilo | `thrd_create` (C11, `<threads.h>`) | `std::jthread` | `std::thread::spawn` o `thread::scope` |
| Esperar a que termine | `thrd_join`, a mano | el destructor de `jthread` | `join()`, o al salir del `scope` |
| Cerrojo | `mtx_lock` y `mtx_unlock`, a mano | `std::mutex` + `std::lock_guard` | `Mutex<T>`: el dato va **dentro** del cerrojo |
| Dos hilos que escriben lo mismo | compila; carrera de datos | compila; carrera de datos | no compila: *error[E0499]: cannot borrow `vendidas` as mutable more than once at a time* |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** La **ley de Amdahl**: si una fracción $s$ del trabajo no se puede repartir, con $N$ hilos el programa va como mucho

  $$\frac{1}{s + \dfrac{1 - s}{N}}$$

  veces más deprisa. Con $s = 0{,}05$ (un 5 % que solo puede hacer uno), dos hilos dan 1,9; cuatro, 3,5; ocho, 5,9. Ni con infinitos se pasa de $1/s = 20$. La parte que no se reparte acaba mandando. Gene Amdahl lo publicó en 1967, en un artículo sin una sola ecuación.
- **Historia.** Edsger Dijkstra planteó en 1965 el problema de la **exclusión mutua**: varios procesos que comparten memoria, y solo uno a la vez puede estar en su «sección crítica». Su artículo de una página es, probablemente, el primer algoritmo concurrente publicado. En sus apuntes de esos años, *Cooperating sequential processes*, introdujo los semáforos y llamó al interbloqueo *the deadly embrace*, el abrazo mortal. C y C++ no supieron nada de hilos hasta C++11 y C11: antes, los programas usaban las bibliotecas del sistema, como Pthreads, sin que el lenguaje dijera qué pasaba en memoria. Hans Boehm y Sarita Adve publicaron en 2008 el modelo de memoria que entró en el estándar: los programas sin carreras de datos se comportan como si los hilos se turnaran, y los que tienen carreras quedan indefinidos.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/hilos","texto":"En Rust, la carrera de datos de este capítulo no compila: el préstamo mutable es de uno solo, y Mutex guarda el dato dentro."},
{"libro":"go","ruta":"/capitulos/goroutines","texto":"En Go, poner a trabajar a otro es escribir go delante de una llamada: las goroutines son hilos ligeros."},
{"libro":"haskell","ruta":"/capitulos/stm","texto":"En Haskell, la memoria transaccional: varios cambios que se hacen todos o ninguno, sin cerrojos a mano."},
{"libro":"rust","ruta":"/capitulos/async","texto":"En Rust, async y .await son las corrutinas del apartado 8: una función que se para y sigue después, y un ejecutor que no trae la biblioteca estándar."}
]}
```

## La grieta

Para encontrar las carreras de datos ha hecho falta compilar de otra manera y ejecutar el programa vigilado. Algunos errores no se ven leyendo el código ni ejecutándolo una vez: hay que ponerlo a prueba, y repetir las pruebas cada vez que algo cambia. ¿Cómo se comprueba, de forma automática, que un programa hace lo que debe? ¿Y qué más pueden vigilar los sanitizers?

## Ejercicios

1. **Las pilas.** En el visualizador 1, cuando los dos hilos están dentro de `ensayar`, ¿cuántas variables `escena` hay en memoria? ¿Por qué no chocan?

2. **Sin `jthread`.** Reescribe el visualizador 1 con `std::thread`. ¿Qué hay que añadir para que no aborte?

3. **Otro reparto.** En el visualizador 2, imagina que el hilo 2 hace sus tres líneas seguidas antes de que el hilo 3 empiece. ¿Qué escribiría el programa?

4. **El cerrojo en su sitio.** En el visualizador 3, ¿qué pasaría si el `lock_guard` estuviera **después** de `const int leidas = vendidas;`?

5. **Atómico a medias.** Con `std::atomic<int> vendidas`, ¿es seguro esto?

   ```cpp
   const int leidas = vendidas.load();
   vendidas.store(leidas + 1);
   ```

6. **Repartir en cuatro.** Adapta la suma de la sección 5 a cuatro hilos, cada uno con su cuarta parte y su propia variable.

::::{div}
:class: afondo
7. **Amdahl.** Un programa tarda 100 s, y 20 s de ellos no se pueden repartir. ¿Cuánto tardará, como poco, con 4 hilos? ¿Y con infinitos?

8. **El mismo orden.** Sin `scoped_lock`, ¿cómo se arregla el visualizador 5 cambiando solo el orden de dos líneas?
::::

## Solucionario

1. Dos, una en la pila de cada hilo, cada una con su valor (1 y 2). No chocan porque cada llamada a `ensayar` tiene su propio marco, en la pila de su hilo.
2. Llamar a `ana.join();` y `luis.join();` antes de que mueran (antes de cerrar las `{ }`). Sin eso, el destructor de `std::thread` llama a `std::terminate`.
3. «Vendidas: 2». El hilo 3 leería 1, porque el hilo 2 ya habría escrito. Por eso la carrera no se ve siempre: depende de cómo caigan los turnos.
4. Se podría perder una venta igual: los dos hilos podrían leer `vendidas` antes de que ninguno coja el cerrojo. El cerrojo tiene que cubrir la lectura **y** la escritura.
5. No. Cada operación es atómica, pero entre el `load` y el `store` otro hilo puede colarse, como en el visualizador 2. Hay que hacerlo en una sola operación: `vendidas.fetch_add(1)` o `vendidas++`.
6. Con `const auto cuarto = v.size() / 4;`, cuatro variables `a`, `b`, `c`, `d` y cuatro `std::jthread`, cada uno con su tramo: de `v.begin()` a `v.begin() + cuarto`, de ahí a `v.begin() + 2 * cuarto`, etc. Al cerrarse las `{ }`, `a + b + c + d`.

::::{div}
:class: afondo
7. Con 4 hilos: 20 + 80 / 4 = 40 s. Con infinitos: 20 s, nunca menos.
8. Que Luis coja los cerrojos en el mismo orden que Ana: primero `luces` y después `sonido`. Si todos los hilos cogen los cerrojos en el mismo orden, no puede formarse el círculo.
::::
