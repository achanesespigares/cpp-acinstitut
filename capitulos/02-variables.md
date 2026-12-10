---
title: "Variables: auto y const"
subtitle: El reparto de la obra
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

A la entrada del teatro te dan un papel doblado, el programa de mano. Dentro está el **reparto**: quién sale en la obra y qué hace. *El rey: Luis. La criada: Ana.* Se imprimió antes del estreno, y en toda la noche no cambia. Luis puede ponerse una corona, quitársela, ganar una guerra o perderla. Lo que no puede es salir en el segundo acto haciendo de criada.

En la última línea del reparto pone *La estatua*. Esa ni siquiera se mueve: está en escena desde el principio hasta el final, siempre igual.

## La pregunta

En el capítulo 1, los programas no guardaban nada. Para guardar un dato hace falta una variable, y C++ quiere saber desde el ensayo qué papel hará. Pero si escribes un `7`, salta a la vista que es un número entero. ¿Por qué hay que decir lo que ya se ve? ¿Y qué se gana prometiendo que algo no se va a mover?

## La idea

Una **variable** es un sitio en la memoria con tres cosas:

- un **nombre**, que eliges tú;
- un **tipo**, que es su papel: dice cuántos bytes ocupa y qué significan;
- un **valor**, que es lo que guarda en cada momento.

El nombre y el tipo quedan fijados al compilar, como el reparto. **Lo que cambia durante la función es el valor.**

Con esos tres ingredientes se contestan las dos preguntas. Si el tipo se ve en el valor, basta con escribir `auto`, y el compilador lo rellena por ti. Y si el valor no tiene que cambiar, se escribe `const`, y el compilador vigila que nadie lo toque.

## Construcción

### 1 · Cuatro papeles

Para crear una variable se escribe el tipo, el nombre y, entre llaves, el primer valor. Estos son los cuatro tipos básicos:

| Tipo | Qué guarda | Ejemplo |
|---|---|---|
| `int` | un número entero | `17` |
| `double` | un número con decimales | `1.72` |
| `char` | una letra, entre comillas simples | `'A'` |
| `bool` | sí o no | `true`, `false` |

:::{tip} Predice
¿Ocuparán todas lo mismo en la memoria?
:::

```cpp
#include <print>

int main() {
    int edad{17};
    double altura{1.72};
    char fila{'A'};
    bool socio{true};
    std::println("{} {} {} {}", edad, altura, fila, socio);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-1.json","config":{"etiqueta":"int, double, char, bool","idea":"Cada variable aparece en la pila al pasar por su línea, con los bytes que pide su tipo.","titulo":"Cuatro variables"}}
```

Un `int` ocupa 4 bytes; un `double`, 8; un `char` y un `bool`, 1. Los bytes salen escritos en hexadecimal, y el primero es el de menos peso: el 17 es `11 00 00 00`, porque 17 es 1 · 16 + 1.

Mira los bytes de `fila`: hay un `41`, que es el número 65. En la memoria no hay letras, solo números; lo que hace que ese 65 sea una A es el papel que le has dado.

### 2 · Cambiar el valor

Para dar otro valor se usa `=`. No quiere decir «es igual a», como en matemáticas. Quiere decir **«pasa a valer»**: primero se calcula lo de la derecha, y después se guarda en lo de la izquierda.

```cpp
#include <print>

int main() {
    int puntos{10};
    puntos = puntos + 2;
    puntos += 5;
    std::println("{}", puntos);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-2.json","config":{"etiqueta":"=","idea":"El sitio es siempre el mismo. Lo que cambia son sus bytes.","titulo":"Un valor que cambia"}}
```

En una ecuación, `puntos = puntos + 2` no tiene solución. Aquí es una orden: coge lo que hay, súmale 2 y guárdalo en el mismo sitio. `puntos += 5` es la forma corta de `puntos = puntos + 5`.

Fíjate en la dirección: no cambia en ningún momento. Es el mismo actor, con otro sombrero.

### 3 · `auto`: que lo escriba el compilador

Si el valor ya dice de qué tipo es, no hace falta escribirlo. Se pone `auto` y el compilador mira lo que hay a la derecha.

:::{tip} Predice
Estos cuatro sietes se escriben igual en la terminal. ¿Serán iguales en la memoria?
:::

```cpp
#include <print>
#include <string>

int main() {
    auto entero = 7;
    auto real = 7.0;
    auto letra = '7';
    auto texto = std::string{"7"};
    std::println("{} {} {} {}", entero, real, letra, texto);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-3.json","config":{"etiqueta":"auto","idea":"El compilador elige el tipo mirando el valor. En la memoria, los cuatro sietes no se parecen en nada.","titulo":"Cuatro sietes"}}
```

El `7` es un `int`; el `7.0`, un `double`; el `'7'`, un `char`, y por dentro es el número 55 (`37` en hexadecimal). El último es un texto, un `std::string`: ocupa 32 bytes, aunque solo lleve una letra. Qué hace con tanto sitio es cosa del capítulo 5.

### 4 · `auto` no es un comodín

Se diría que una variable `auto` puede ser cualquier cosa. No: el tipo se elige **una vez**, en el ensayo, y ya es para siempre.

```cpp
#include <print>

int main() {
    auto n = 7;
    n = "siete";
    std::println("{}", n);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-4.json","config":{"etiqueta":"no compila","idea":"n se ha quedado con el papel de entero. Darle un texto ya no vale.","titulo":"Un cambio de papel","traduce":{"invalid conversion from 'const char*' to 'int'":"un texto no se puede convertir en un `int`"}}}
```

El mensaje llama `const char*` al texto `"siete"`: es su tipo, uno muy antiguo que viene de C. Lo que importa es el resto: `to 'int'`. El compilador sabe que `n` es un `int`, y lo sabe desde la línea 4.

En Python, la misma variable puede ser un número ahora y un texto después. Allí el papel lo lleva el valor; aquí, la variable.

### 5 · Lo que se pierde por el camino

¿Y si el valor nuevo es un número, pero no del mismo tipo?

:::{tip} Predice
`nota` es un `int`. ¿Qué pasará al darle 7.9? ¿No compilará, valdrá 8 o valdrá 7?
:::

```cpp
#include <print>

int main() {
    int nota{7};
    nota = 7.9;
    std::println("{}", nota);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-5.json","config":{"etiqueta":"=","idea":"Un número con decimales en un sitio para enteros. Mira la terminal: ¿ha dicho algo el compilador?","titulo":"Un 7.9 en un entero","notas":{"4":"El 7.9 ha perdido los decimales, y queda el mismo 7 de antes."}}}
```

Vale **7**. Compila, no avisa, y los decimales se han perdido sin redondear. Es el carácter de C++ que viste en el capítulo 1: confía en ti.

Aquí entran las llaves. Al crear una variable se puede escribir `int nota = 7.9;`, con `=`, o `int nota{7.9};`, con llaves. Parecen lo mismo, pero las llaves son más estrictas:

```cpp
#include <print>

int main() {
    int nota{7.9};
    std::println("{}", nota);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-6.json","config":{"etiqueta":"no compila","idea":"El mismo 7.9, entre llaves.","titulo":"Las llaves vigilan"}}
```

*Narrowing conversion* quiere decir «conversión que estrecha»: pasar algo grande por una puerta pequeña. Entre llaves no se permite si se puede perder algo por el camino. (El `7.9000000000000004` no es una errata: 7.9 no se puede escribir exacto en binario, y el ordenador guarda el más cercano que puede.)

:::{important} Llaves al nacer, `=` para cambiar
Es la costumbre de este libro: las variables nacen con llaves, `int nota{7};`, y cambian con `=`, `nota = 8;`. Con `auto`, donde no hay nada que estrechar, se escribe `auto nota = 7;`.
:::

### 6 · `const`: la estatua

Hay datos que no tienen que cambiar: el aforo de la sala, el número π, tu fecha de nacimiento. Si al crearlos escribes `const`, el compilador se encarga de que nadie los toque.

```cpp
#include <print>

int main() {
    const int aforo{200};
    aforo += 1;
    std::println("{}", aforo);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-7.json","config":{"etiqueta":"no compila","idea":"Una estatua a la que se le pide que dé un paso.","titulo":"const"}}
```

`read-only` es «de solo lectura». Se puede mirar cuantas veces quieras, pero no cambiar.

Parece que así te atas las manos, y es justo al revés. En un programa de mil líneas, si ves `const`, sabes que ese valor es el mismo en la línea 1 y en la 1000, y no tienes que leer las 998 de en medio para estar seguro. Por eso la costumbre de quien programa bien en C++ es esta: **`const` siempre que se pueda**, y sin `const` solo lo que de verdad tenga que moverse.

### 7 · El papel sin actor

¿Y si no das ningún valor? Con las llaves vacías, la variable nace a cero.

```cpp
#include <print>
#include <string>

int main() {
    int n{};
    double x{};
    bool hay{};
    std::string texto{};
    std::println("{} {} {} \"{}\"", n, x, hay, texto);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-8.json","config":{"etiqueta":"{}","idea":"Llaves vacías: cada variable empieza en el cero de su tipo.","titulo":"Empezar de cero"}}
```

El cero de un `int` es 0; el de un `bool`, `false`; el de un texto, el texto vacío.

Pero si tampoco pones las llaves, `int n;`, la cosa cambia. La variable se queda con **lo que hubiera en esos bytes**, los restos de otra función que pasó por allí antes. Puede salir 0, puede salir 32 767, y mañana otra cosa. Y lo peor es que el compilador no siempre avisa: en el programa `int n; std::println("{}", n);` no dice nada.

:::{important} Ninguna variable sin llaves
Aunque vayan vacías. Dos caracteres te ahorran uno de los errores más difíciles de encontrar que existen: el que unas veces sale y otras no.
:::

::::{div}
:class: afondo
### 8 · Cuánto cabe

Un `int` son 4 bytes, 32 bits. Con ellos se puede contar desde −2 147 483 648 hasta 2 147 483 647. ¿Y si te pasas? Se ve mejor con un tipo pequeño. `std::uint8_t`, de `<cstdint>`, es un entero sin signo de 8 bits, un solo byte: llega hasta 255.

```cpp
#include <cstdint>
#include <print>

int main() {
    std::uint8_t c{250};
    c += 10;
    std::println("{}", c);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-9.json","config":{"etiqueta":"uint8_t","idea":"250 + 10 son 260, y en un byte no caben más de 256 valores, del 0 al 255.","titulo":"Dar la vuelta"}}
```

Da la vuelta, como un cuentakilómetros: 260 − 256 = 4. En los tipos sin signo está garantizado. En los que llevan signo, como `int`, pasarse es **comportamiento indefinido**: el lenguaje no promete nada de lo que pase después, ni siquiera que dé la vuelta.

Cuando un `int` se queda corto, está `long long`, de 8 bytes, que pasa de los nueve trillones. Y para leer mejor los números grandes se pueden partir con apóstrofos: `2'147'483'647`.

### 9 · La estatua que echa a andar

En *Don Juan Tenorio*, la estatua del comendador baja del pedestal y se presenta a cenar. La cosa acaba mal. C++ tiene una forma de bajar del pedestal a una constante, `const_cast`, y también acaba mal.

```cpp
#include <print>

int main() {
    const int aforo{200};
    const_cast<int&>(aforo) = 201;
    int doble{aforo * 2};
    std::println("{} {}", aforo, doble);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/02-variables-10.json","config":{"etiqueta":"no lo hagas","idea":"Se cambia a la fuerza una constante. Mira cuánto vale aforo y cuánto vale su doble.","titulo":"El comendador"}}
```

`aforo` vale 201 y su doble vale 400. ¿Cómo puede ser? Porque tú prometiste que no cambiaría, y el compilador te creyó: en el ensayo hizo la cuenta, 200 · 2, y dejó escrito el 400. Cambiar una constante a la fuerza es también comportamiento indefinido. El programa no da un error: **se contradice**.

Que el compilador pueda hacer cuentas en el ensayo es, usado bien, una de las mejores armas de C++. Se llama `constexpr`, y es el capítulo 21.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Que elija el compilador | `auto n = 7;` | `auto n = 7;` | `let n = 7;` |
| Que **no** cambie | `const int n = 7;` | `const int n{7};` | `let n = 7;` |
| Que **sí** cambie | `int n = 7;` | `int n{7};` | `let mut n = 7;` |
| Guardar 7.9 en un entero | 7, sin avisar | Con `=`, 7 sin avisar; con llaves, no compila | No compila |

Comprobado con GCC 15.2 y Rust 1.97. El `auto` de C es de 2023, y lo copió de C++. Rust le dio la vuelta a la costumbre: allí todo es una estatua, y lo que hay que pedir es permiso para moverse.
:::

## Conexiones

- **Matemáticas.** «Sea $n \in \mathbb{N}$» hace lo mismo que `int n`: antes de usar la letra dices en qué mundo vive, y quien lee ya sabe qué se le puede hacer y qué no.
- **Física.** La velocidad de la luz es `const` de verdad: desde 1983 vale 299 792 458 m/s exactos, por definición. No se mide; lo que se mide con ella es el metro.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/variables","texto":"La costumbre del revés: todo es una placa atornillada, y para poder cambiarlo se pide permiso."},
{"libro":"c","ruta":"/capitulos/variables","texto":"La misma memoria, vista como una pared de taquillas."},
{"libro":"go","ruta":"/capitulos/variables","texto":"Una variable sin valor no lleva restos nunca: el cuenco siempre está limpio."},
{"libro":"haskell","ruta":"/capitulos/nombres","texto":"Un lenguaje en el que no hay más que estatuas."}
]}
```

## La grieta

Todos los programas hasta aquí hacen lo mismo cada noche: empiezan arriba, bajan línea a línea y terminan. Pero hay obras con dos finales, y cuál se representa depende de lo que vote el público. Ahora que un programa puede **guardar** un dato, ¿cómo hace algo distinto según lo que valga?

## Ejercicios

1. **El reparto.** ¿De qué tipo es cada variable? `auto a = 3;` `auto b = 3.0;` `auto c = '3';` `auto d = true;` `auto e = 10 / 4;` `auto f = 10 / 4.0;`

2. **El intercambio.** Alguien quiere intercambiar los valores de dos variables y escribe: `int a{1}; int b{2}; a = b; b = a;`. ¿Cuánto valen al final? ¿Por qué? Arréglalo con una tercera variable.

3. **¿Compila?** Decide cuáles de estas líneas acepta el compilador: (a) `int a{3.0};` (b) `double b{3};` (c) `int c = 3.9;` (d) `const int d;` (e) `char f{65};`

4. **Fiebre.** Este programa pasa 37 grados Celsius a Fahrenheit: `int c{37}; std::println("{}", c * 9 / 5 + 32);`. Escribe 98, y lo correcto es 98.6. ¿Dónde se han perdido las seis décimas? Arréglalo cambiando una sola palabra.

5. **¿Estatua o actor?** En un programa para un teatro hay estas variables: el número de butacas, las entradas vendidas, el IVA, el nombre de la sala y los minutos que faltan para empezar. ¿Cuáles harías `const`?

6. **Pesar los tipos.** `sizeof(int)` da los bytes que ocupa un `int`. Escribe con un `println` lo que ocupan `int`, `double`, `char`, `bool` y `std::string`.

::::{div}
:class: afondo
7. **Siete más ocho.** ¿Qué crees que da cada una? (a) `"7" + "8"` (b) `std::string{"7"} + "8"` (c) `'7' + 1`. Compruébalo. Una no compila.

8. **Pruebas en el ensayo.** `static_assert(condición);` comprueba algo **al compilar**: si no se cumple, no hay programa. Declara `constexpr int aforo{12 * 18};` y comprueba así que son 216 butacas. ¿Qué dice el compilador si pones 217?
::::

## Solucionario

1. `a` es `int`; `b`, `double`; `c`, `char`; `d`, `bool`; `e`, `int`, porque la división entre enteros da un entero (vale 2), y `f`, `double` (vale 2.5).
2. Las dos valen 2. Al hacer `a = b`, el 1 de `a` se pierde: en ese sitio ya hay un 2, y `b = a` copia ese 2. Hay que guardar el 1 antes: `int copia{a}; a = b; b = copia;`.
3. Acepta (b), (c) y (e). La (a) no, porque pasar de `double` a `int` estrecha, aunque sea un 3 justo. La (c) se acepta, pero `c` vale 3. La (d) no: una estatua sin valor no lo tendría nunca. La (e) es la letra A.
4. En `c * 9 / 5`: 37 · 9 es 333, y 333 / 5, entre enteros, da 66 en lugar de 66.6. Basta con cambiar `int` por `double`.
5. `const`: las butacas, el IVA y el nombre de la sala. Las entradas vendidas y los minutos que faltan cambian mientras el programa funciona. (El IVA cambia de un año a otro, pero no durante una función.)
6. `std::println("{} {} {} {} {}", sizeof(int), sizeof(double), sizeof(char), sizeof(bool), sizeof(std::string));` escribe `4 8 1 1 32`. Hace falta `#include <string>`.

::::{div}
:class: afondo
7. La (a) no compila: los textos entre comillas son del tipo antiguo, y esos no se pueden sumar. La (b) da el texto `78`: basta con que uno de los dos sea un `std::string`. La (c) da 56: la letra `'7'` es el número 55.
8. Con 216 no dice nada, que es lo que se quiere. Con 217: `error: static assertion failed`, y debajo, `the comparison reduces to '(216 == 217)'`.
::::
