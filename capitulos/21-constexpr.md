---
title: "Calcular al compilar: constexpr"
subtitle: Las marcas en el suelo del escenario
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

En los ensayos se decide dónde se coloca cada actor, y el regidor lo marca en el suelo con cinta adhesiva. El día del estreno nadie mide nada: el actor busca su cinta y se pone encima. Las cuentas se hicieron una vez, antes, y en cada función solo se aprovechan.

Un programa también tiene cuentas cuyos datos se conocen al escribirlo. El aforo de una sala de 20 filas de 12 butacas es 240 ayer, hoy y en cada ejecución. Los diez primeros números primos no cambian nunca. Hasta ahora, el programa los calculaba **cada vez que arrancaba**, como si el actor midiera el escenario en cada función.

## La pregunta

¿Puede el compilador hacer esas cuentas una sola vez, al compilar, y dejar el resultado escrito en el programa? ¿Y qué gana el programa con ello, además de tiempo?

## La idea

`constexpr` (de *constant expression*, expresión constante) pide que algo se pueda calcular **al compilar**:

- Una **variable** `constexpr` tiene que recibir un valor que el compilador sepa calcular. Si no puede, no compila.
- Una **función** `constexpr` *puede* ejecutarse al compilar, si sus argumentos se conocen entonces. Si no, se ejecuta al ejecutar, como cualquier otra.
- Una función `consteval` (C++20) **solo** puede ejecutarse al compilar.

Lo que el compilador calcula deja de ser trabajo del programa: queda escrito como un número dentro del código máquina. Además, un valor conocido al compilar sirve donde el lenguaje exige uno: el tamaño de un `std::array`, un argumento de plantilla, un `static_assert`.

## Construcción

### 1 · La misma función, dos momentos

La misma `butacas` se llama dos veces: una con números escritos en el programa y otra con una variable.

:::{tip} Predice
¿Cuántas veces aparecerá el marco de `butacas` en la pila?
:::

```cpp
#include <print>

constexpr int butacas(int filas, int por_fila) {
    return filas * por_fila;
}

int main() {
    constexpr int aforo = butacas(20, 12);
    int filas = 15;
    const int otro = butacas(filas, 12);
    std::println("{} {}", aforo, otro);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/21-constexpr-1.json","config":{"etiqueta":"constexpr","idea":"aforo aparece ya valiendo 240 sin que nadie llame a butacas; otro sí necesita la llamada.","titulo":"La misma función, dos momentos"}}
```

La línea 8 no llama a nadie: `aforo` aparece directamente con 240. El compilador ejecutó `butacas(20, 12)` mientras compilaba y escribió el resultado en el programa. Las instrucciones de máquina de `main` (con `objdump -d`) lo confirman: en la línea 8 hay un `mov DWORD PTR [rbp-0x2c], 0xf0`, que guarda 240 (0xf0 en hexadecimal) en la variable, y ninguna llamada.

La línea 10 sí llama: `filas` es una variable, y su valor podría cambiar antes de esa línea, así que la cuenta tiene que esperar a la ejecución. Allí aparece el marco de `butacas`.

El visualizador enseña `aforo` como `const int`. Una variable `constexpr` es también `const`: una vez calculada, no puede cambiar.

### 2 · Comprobar al compilar: `static_assert`

Si una cuenta se hace al compilar, también se puede **comprobar** al compilar. `static_assert(condición, "mensaje")` detiene la compilación si la condición es falsa.

:::{tip} Predice
¿Compilará? ¿Qué dirá GCC?
:::

```cpp
constexpr int butacas(int filas, int por_fila) {
    return filas * por_fila;
}

static_assert(butacas(20, 12) == 250, "el aforo no es 250");

int main() {
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/21-constexpr-2.json","config":{"etiqueta":"static_assert","idea":"La comprobación falla al compilar, y GCC enseña las dos mitades: 240 frente a 250.","titulo":"Comprobar al compilar"}}
```

GCC 15 se niega a compilar con *static assertion failed: el aforo no es 250* y añade una nota con la cuenta reducida: *the comparison reduces to '(240 == 250)'*. Es una prueba que no hace falta ejecutar: si el programa existe, la condición se cumple.

Un valor `constexpr` también sirve para dar tamaño a un `std::array`, que exige un número conocido al compilar. `std::array<int, butacas(2, 3)> sala{};` es un `array` de 6 enteros.

### 3 · `consteval`: solo al compilar

A veces conviene **prohibir** que una función se ejecute al ejecutar: una tabla de precios que tiene que estar calculada antes del estreno, o una comprobación que no debe costar nada después. Para eso está `consteval`.

:::{tip} Predice
Esta `butacas` es `consteval`. ¿Cuál de las dos llamadas protestará?
:::

```cpp
consteval int butacas(int filas, int por_fila) {
    return filas * por_fila;
}

int main() {
    constexpr int aforo = butacas(20, 12);
    int filas = 15;
    const int otro = butacas(filas, 12);
    return aforo + otro;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/21-constexpr-3.json","config":{"etiqueta":"consteval","idea":"Con consteval, la llamada con una variable ya no espera a la ejecución: no compila.","titulo":"consteval: solo al compilar"}}
```

La línea 6 compila: sus argumentos se conocen. La línea 8 no: *call to consteval function 'butacas(filas, 12)' is not a constant expression*, porque *the value of 'filas' is not usable in a constant expression*. GCC añade el motivo: *'int filas' is not const*.

Hay tres grados, de más permisivo a más estricto:

| Palabra | Cuándo se calcula | Si no se puede al compilar |
|---|---|---|
| (nada) | Al ejecutar (el optimizador puede adelantarlo, pero no se promete) | — |
| `constexpr` en una función | Al compilar si los argumentos se conocen; si no, al ejecutar | Se ejecuta al ejecutar |
| `consteval` | Siempre al compilar | No compila |

Y en una variable, `constexpr` exige siempre poder calcular al compilar. `constexpr int otro = butacas(filas, 12);` tampoco compila, con el mismo mensaje sobre `filas`.

### 4 · Una tabla hecha antes del estreno

Una función `constexpr` puede tener variables, bucles y `if`, como cualquier otra. Esta busca los diez primeros primos probando divisores:

:::{tip} Predice
La función tiene dos bucles anidados. ¿Cuántos pasos dará el visualizador dentro de ellos?
:::

```cpp
#include <array>
#include <print>

constexpr std::array<int, 10> primeros_primos() {
    std::array<int, 10> primos{};
    int n = 0;
    for (int c = 2; n < 10; c++) {
        bool es_primo = true;
        for (int d = 2; d * d <= c; d++) {
            if (c % d == 0) {
                es_primo = false;
            }
        }
        if (es_primo) {
            primos[n] = c;
            n++;
        }
    }
    return primos;
}

int main() {
    constexpr auto primos = primeros_primos();
    static_assert(primos[9] == 29);
    std::println("{}", primos);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/21-constexpr-4.json","config":{"etiqueta":"tabla","idea":"Los bucles se ejecutaron dentro del compilador: el programa empieza con la tabla ya llena.","titulo":"Una tabla hecha antes del estreno"}}
```

Ninguno. La tabla aparece llena de golpe en la línea 23, `{2, 3, 5, 7, 11, 13, 17, 19, 23, 29}`, y el programa pasa directamente a escribirla. Todos los bucles se ejecutaron dentro del compilador. Hasta la comprobación de la línea 24, que el décimo primo es 29, se hizo antes de que existiera el programa: en la ejecución esa línea no tiene ni paso.

El compilador ejecuta estas funciones con un **intérprete** propio, mucho más lento que el procesador, y con límites para no quedarse colgado. En GCC 15, un bucle de más de 262 144 vueltas se corta con *'constexpr' loop iteration count exceeds limit of 262144 (use '-fconstexpr-loop-limit=' to increase the limit)*. Las cuentas grandes siguen siendo cosa de la ejecución; `constexpr` es para tablas pequeñas, constantes y comprobaciones.

### 5 · Lo que no cabe en una constante

Desde C++20, dentro de una función `constexpr` se pueden usar `std::vector` y `std::string`, con su memoria del montón:

```cpp
constexpr int suma() {
    std::vector<int> v{1, 2, 3};
    int s = 0;
    for (const int x : v) {
        s += x;
    }
    return s;
}
static_assert(suma() == 6);
```

Compila: el `vector` nace y muere dentro del cálculo. Lo que no se puede es que la memoria del montón **sobreviva** a la compilación, porque cuando el programa arranque ese montón no existirá. `constexpr std::vector<int> v{1, 2, 3};` no compila: *is not a constant expression because it refers to a result of 'operator new'*. Lo que sale del compilador tiene que caber en el programa tal cual, como un `std::array`.

::::{div}
:class: afondo

### 6 · El compilador como detector

Calcular al compilar tiene un efecto secundario muy valioso. El compilador no ejecuta las funciones `constexpr` a ciegas: **se niega** a hacer nada con comportamiento indefinido. Una lectura fuera de un array, que al ejecutar pasa en silencio, al compilar es un error:

```cpp
constexpr int fila(int i) {
    const int filas[5]{10, 12, 15, 20, 23};
    return filas[i];
}

int main() {
    constexpr int sexta = fila(5);
    return sexta;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/21-constexpr-5.json","config":{"etiqueta":"detector","idea":"Al compilar, leer filas[5] es un error; al ejecutar, habría devuelto basura sin avisar.","titulo":"El compilador como detector"}}
```

GCC 15 dice *array subscript value '5' is outside the bounds of array 'filas' of type 'const int [5]'* y señala la línea 3, dentro de la función, *in 'constexpr' expansion of 'fila(5)'*. Con `const int sexta = fila(5);` en lugar de `constexpr`, el mismo programa compila sin un aviso con `-Wall -Wextra` y escribe lo que haya en la memoria de al lado. Solo lo cazan AddressSanitizer (*stack-buffer-overflow*) y `-fsanitize=undefined`, del capítulo 24 (*index 5 out of bounds*). Lo mismo con un desbordamiento: `constexpr int x = 2147483647 + 1;` da *overflow in constant expression*.

Esto convierte `static_assert` en una forma barata de probar funciones. Unas pocas comprobaciones al compilar sobre una función `constexpr` revisan el resultado y, de paso, que no haya nada indefinido en el camino.

### 7 · Lo que no puede ser `constexpr`

No todo cabe en el intérprete del compilador. Una función `constexpr` no puede, al ejecutarse al compilar:

- leer o escribir fuera del programa: la terminal, un archivo, la hora;
- usar memoria del montón que sobreviva al cálculo (sección 5);
- tener comportamiento indefinido (sección 6);
- llamar a una función que no sea `constexpr`.

Esas reglas solo se exigen cuando se ejecuta al compilar. Por eso una función `constexpr` puede contener un `std::println` en una rama que el cálculo de compilación no visite. Si la visita, deja de ser una expresión constante.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Constante calculada al compilar | `#define AFORO (20 * 12)` o, desde C23, `constexpr int aforo = 20 * 12;` | `constexpr int aforo = butacas(20, 12);` | `const AFORO: i32 = butacas(20, 12);` |
| Funciones que se ejecutan al compilar | No: en C23, `constexpr` solo vale para variables | `constexpr` y `consteval` | `const fn` |
| Un índice fuera de rango al compilar | — | Error: *array subscript value '5' is outside the bounds* | Error: *index out of bounds: the length is 5 but the index is 5* |

Comprobado con GCC 15.2 (también en C23) y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** Las tablas de logaritmos son el gran ejemplo de calcular una vez para que todos aprovechen la cuenta. Henry Briggs publicó en 1617 los logaritmos decimales de 1 a 1000, y en 1624, en su *Arithmetica logarithmica*, los de 1 a 20 000 y de 90 001 a 100 000, con catorce decimales, tras siete años de cálculo. Durante más de tres siglos, multiplicar dos números grandes fue buscar dos logaritmos en una tabla, sumarlos y deshacer: la cuenta difícil estaba hecha antes del estreno. Y un `static_assert` se parece a comprobar un caso en un problema: no demuestra que la función esté bien para todos los argumentos, pero si un caso falla, se sabe antes de empezar.
- **Historia.** Que el compilador de C++ podía calcular se descubrió casi por accidente. En la reunión del comité de marzo de 1994 en San Diego, Erwin Unruh, de Siemens, enseñó un programa con plantillas que no compilaba. Los mensajes de error del compilador, uno tras otro, contenían los números primos. Eran plantillas usadas como un lenguaje de cálculo, la **metaprogramación**: potentísima, pero con una sintaxis retorcida y errores interminables. `constexpr` nació para hacer lo mismo con funciones normales. Lo propusieron Gabriel Dos Reis y Bjarne Stroustrup («expresiones constantes generalizadas») y entró en C++11, muy restringido: una función `constexpr` era poco más que un `return`. C++14 permitió variables, `if` y bucles, con la propuesta de Richard Smith aprobada en Bristol en 2013. C++20 trajo `consteval` y el `vector` y el `string` dentro del cálculo.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/capitulos/optimizador","texto":"En C, el optimizador también adelanta cuentas al compilar, pero sin prometer nada: es una mejora, no una regla."},
{"libro":"c","ruta":"/capitulos/indefinido","texto":"El comportamiento indefinido que en C pasa en silencio, una función `constexpr` lo convierte en error al compilar."},
{"libro":"rust","ruta":"/capitulos/variables","texto":"En Rust, `const` da nombre a valores conocidos al compilar, y `const fn` son las funciones que pueden calcularlos."}
]}
```

## La grieta

Con este capítulo se cierra la parte IV. Todos los programas del libro han cabido en un solo archivo, con todo dentro: las clases, las plantillas, las funciones y `main`. Un programa de verdad tiene cientos o miles de archivos, lo escriben varias personas a la vez y tarda minutos en compilar. El capítulo 17 ya avisó de que las plantillas van en las cabeceras. ¿Cómo se parte un programa en piezas, qué es una cabecera, qué hace el enlazador, qué son los módulos de C++20, y quién se encarga de compilar cada pieza en su orden?

## Ejercicios

1. **¿Al compilar o al ejecutar?** Para cada línea, ¿se llama a `butacas` al ejecutar?

   ```cpp
   constexpr int a = butacas(3, 4);
   const int b = butacas(3, 4);
   int f = 3;
   const int c = butacas(f, 4);
   ```

2. **¿Compila?** Con `butacas` `constexpr`, ¿compila `constexpr int d = butacas(f, 4);` con `int f = 3;`? ¿Y con `const int f = 3;`?

3. **Un `static_assert` útil.** Escribe una función `constexpr int con_iva(int centimos)` que sume el 21 % (redondeando hacia abajo) y dos `static_assert` que la comprueben con 100 y con 1000 céntimos.

4. **El tamaño de un array.** Escribe `std::array<int, butacas(3, 4)> sala{};` y comprueba con un `static_assert` que `sala.size()` es 12.

5. **`consteval` o `constexpr`.** Una función calcula una tabla de conversión que solo se usa en constantes. Otra calcula el precio de una entrada con el número de butacas que escribe el usuario. ¿Cuál marcarías `consteval` y cuál `constexpr`?

6. **Factorial.** Escribe `constexpr long factorial(int n)` y comprueba con `static_assert` que `factorial(10)` vale 3 628 800.

::::{div}
:class: afondo
7. **El detector.** ¿Qué dice GCC si en el ejercicio 6 se pide `constexpr int f = factorial(20);` con `int` en lugar de `long` en `factorial`, en lo que devuelve y en `r`?

8. **El límite.** ¿Por qué no conviene calcular con `constexpr` los primeros cien mil primos con el método de la sección 4?
::::

## Solucionario

1. `a`: no (`constexpr` obliga a calcular al compilar). `b`: no se promete, pero `b` es un `const int` con una inicialización constante, así que el compilador la calcula al compilar (y GCC 15 lo hace incluso sin optimizar). `c`: sí, `f` es una variable.
2. Con `int f = 3;` no compila: *the value of 'f' is not usable in a constant expression*. Con `const int f = 3;` sí: un `const int` inicializado con una constante es una expresión constante.
3. `constexpr int con_iva(int centimos) { return centimos * 121 / 100; }`, con `static_assert(con_iva(100) == 121);` y `static_assert(con_iva(1000) == 1210);`.
4. `std::array<int, butacas(3, 4)> sala{}; static_assert(sala.size() == 12);`. `size()` de un `std::array` es `constexpr`.
5. La tabla, `consteval`: así nadie la recalcula por error al ejecutar. El precio, `constexpr` o una función normal: sus datos llegan al ejecutar.
6. `constexpr long factorial(int n) { long r = 1; for (int i = 2; i <= n; i++) { r *= i; } return r; }` y `static_assert(factorial(10) == 3628800);`.

::::{div}
:class: afondo
7. 20! no cabe en un `int` y se desborda: *overflow in constant expression*. Al ejecutar, el mismo desbordamiento sería comportamiento indefinido sin aviso.
8. Por el coste y por los límites. El intérprete del compilador es mucho más lento que el programa compilado, y los bucles pasarían del límite de 262 144 vueltas. Además, la tabla iría escrita dentro del ejecutable: 100 000 enteros son 400 KB.
::::
