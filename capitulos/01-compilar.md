---
title: Compilar y ejecutar
subtitle: Lo que se deja resuelto antes de levantar el telón
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

Una compañía de teatro ensaya una obra durante semanas. En el ensayo se descubre que falta una silla, que dos actores entran a la vez por la misma puerta, que alguien no se sabe su frase. Se para, se arregla y se sigue.

El día del estreno ya no se para. Se levanta el telón y la obra va de principio a fin, deprisa y sin pensar, porque **todo lo que se podía decidir antes ya está decidido**. Lo que falle ahora, lo verá el público.

## La pregunta

¿Qué partes de un programa se pueden dejar resueltas antes de que empiece? ¿Y cuáles no se saben hasta que está en marcha?

## La idea

El procesador de un ordenador no entiende C++. Entiende **código máquina**: instrucciones muy sencillas, escritas como números. Alguien tiene que traducir el programa entero, y ese alguien es el **compilador**. En este libro, GCC; su orden para C++ se llama `g++`.

Por eso hay dos momentos, y conviene no confundirlos.

1. **Compilar**: el ensayo. GCC lee `programa.cpp` entero, comprueba que todo encaja y, si es así, crea un archivo nuevo, `programa`, con el código máquina.
2. **Ejecutar**: la función. Pones en marcha `programa`. El compilador ya no está.

En una terminal, los dos momentos son dos órdenes:

```text
g++ -std=c++23 -Wall -Wextra programa.cpp -o programa
./programa
```

La primera compila. `-std=c++23` elige la versión del lenguaje: C++ se renueva cada tres años, y este libro usa la de 2023. `-Wall -Wextra` le piden que avise de todo lo sospechoso, y `-o programa` es el nombre del archivo que crea. La segunda ejecuta: `./` quiere decir «el que está en esta carpeta».

:::{important} Un error al compilar no es un error al ejecutar
Si GCC encuentra un error, no hay programa: no se ha ejecutado ni una línea, y el público no se ha enterado. Un error al ejecutar pasa con el telón levantado.
:::

C++ lleva esta idea más lejos que casi ningún otro lenguaje: intenta que en el ensayo se haga **todo lo posible**, para que en la función no quede casi nada que hacer. Por eso sus programas tardan en compilar y vuelan al ejecutarse.

## Construcción

### 1 · Hola, mundo

El programa más pequeño que hace algo visible. Tiene tres partes.

- `#include <print>` trae la parte de la biblioteca que sabe escribir en la terminal.
- `int main()` es la **función principal**. Todo programa en C++ empieza por `main`, esté donde esté en el archivo. Lo que hace va entre llaves.
- `std::println` escribe una línea. `std` es el nombre de la **biblioteca estándar**, la caja de herramientas que viene con el lenguaje, y `::` quiere decir «de»: el `println` de `std`.

Cada instrucción acaba en punto y coma.

:::{tip} Predice
¿Cuántas líneas se van a ejecutar? ¿Qué hay en la memoria mientras tanto?
:::

```cpp
#include <print>

int main() {
    std::println("Hola, mundo");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/01-compilar-1.json","config":{"etiqueta":"std::println","idea":"El compilador traduce el archivo entero antes de ejecutar nada. Después, el programa empieza por main.","titulo":"Hola, mundo"}}
```

Solo hace algo una línea, la de `println`. En la pila hay un único marco, el de `main`, y está vacío: este programa no tiene variables. Las tendrá en el capítulo 2.

Fíjate en la terminal. Antes de `./programa` está la orden que compila, y el compilador no dice nada. Que no diga nada es buena señal: el ensayo ha salido bien.

### 2 · Escribir números

`println` también escribe números. En el texto se pone `{}` donde va cada valor, y los valores van después, separados por comas, en el mismo orden.

:::{tip} Predice
¿Cuánto vale `7 / 2` en C++? ¿Y `7 / 2.0`?
:::

```cpp
#include <print>

int main() {
    std::println("{} + {} = {}", 2, 3, 2 + 3);
    std::println("7 / 2 = {}", 7 / 2);
    std::println("7 / 2.0 = {}", 7 / 2.0);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/01-compilar-2.json","config":{"etiqueta":"{}","idea":"Cada {} del texto se cambia por el siguiente valor. La cuenta se hace antes de escribir.","titulo":"Números en println"}}
```

`7 / 2` da **3**. `7` y `2` son enteros, y la división entre dos enteros da un entero: se quitan los decimales, sin redondear. En `7 / 2.0`, el 2.0 lleva decimales; C++ convierte también el 7, sin decir nada, y la cuenta da 3.5.

### 3 · Un punto y coma de menos

Ahora un error. Falta el punto y coma del primer `println`.

:::{tip} Predice
¿En qué línea dirá el compilador que está el error?
:::

```cpp
#include <print>

int main() {
    std::println("Hola, mundo")
    std::println("Adiós, mundo");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/01-compilar-3.json","config":{"etiqueta":"no compila","idea":"Si algo no está bien escrito, no hay programa que ejecutar. Avanza para ver qué ha visto el compilador.","titulo":"Un error al compilar"}}
```

El mensaje se lee así:

- `programa.cpp:4:32` es el sitio: el archivo, la línea y la columna.
- `error:` y lo que pasa: `expected ';' before 'std'`, «esperaba un `;` antes de `std`».
- Debajo copia las líneas, marca el sitio con `^` y hasta escribe el `;` que falta.

Los mensajes están en inglés, y en este libro los verás tal cual, como en tu ordenador. Un consejo que sirve para siempre: cuando haya muchos, **lee solo el primero**. Los demás suelen ser consecuencia suya.

### 4 · El apellido

Otro error muy común: escribir `println` a secas.

```cpp
#include <print>

int main() {
    println("Hola, mundo");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/01-compilar-4.json","config":{"etiqueta":"no compila","idea":"println existe, pero su nombre completo es std::println.","titulo":"println, a secas"}}
```

El compilador no conoce a ningún `println`, pero conoce a uno que se apellida `std`, y lo propone: *did you mean 'std::println'?*

:::{important} Para qué sirve el apellido
En una compañía puede haber dos Anas, y por eso en el cartel sale el apellido. En un programa grande, tú puedes escribir una función que se llame igual que otra de la biblioteca. `std::` deja claro de cuál hablas. Verás programas que empiezan con `using namespace std;`, que quita el apellido a todo. Es cómodo hasta el día en que aparecen dos Anas; en este libro no se usa.
:::

### 5 · Un fallo con el telón levantado

¿Y si el fallo no es de escritura? Esta línea está perfectamente escrita. El problema es lo que pide.

:::{tip} Predice
¿Se creará el programa? ¿Qué escribirá?
:::

```cpp
#include <print>

int main() {
    std::println("Se levanta el telón");
    std::println("{}", 7 / 0);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/01-compilar-5.json","config":{"etiqueta":"aviso","idea":"El compilador ve venir el problema y avisa. Pero crea el programa.","titulo":"Dividir entre cero"}}
```

GCC lo ha visto venir: `warning: division by zero`. Pero un **aviso** (*warning*) no es un **error**. El error impide crear el programa; el aviso señala algo sospechoso y te deja seguir. Al ejecutarlo, la línea 4 escribe, y en la 5 el sistema para el programa en seco con la señal `SIGFPE`, la de los errores de cálculo.

:::{important} El compilador confía en ti
Es el carácter de C++, y lo hereda de C. Avisa, pero no se impone: si insistes, te deja. Por eso los avisos no se ignoran nunca: cada uno es un fallo que todavía no ha visto el público.
:::

### 6 · La otra forma de escribir

`println` llegó al lenguaje en 2023. Durante casi cuarenta años se ha escrito de otra manera, y la verás en casi todos los libros y en media internet:

```text
#include <iostream>

int main() {
    std::cout << "Hola, mundo" << '\n';
    std::cout << 7 / 2 << ' ' << 7 / 2.0 << '\n';
}
```

`std::cout` es la terminal, y `<<` es una flecha: «mete esto ahí». Cada cosa se mete por separado, también el salto de línea, `'\n'`. El programa escribe `Hola, mundo` y, debajo, `3 3.5`.

Las dos formas son correctas. En este libro se usa `println`, que se lee mejor.

::::{div}
:class: afondo
### 7 · Lo que pasa en el ensayo

Detrás de `g++` hay cuatro etapas seguidas.

1. **Preprocesar.** Cada `#include` se cambia por el texto entero del archivo que nombra. El Hola, mundo tiene 5 líneas; después de esta etapa tiene más de 65 000. Se ve con `g++ -std=c++23 -E programa.cpp`.
2. **Compilar.** Todo ese texto se traduce a **ensamblador**, que es el código máquina escrito con letras.
3. **Ensamblar.** El ensamblador se pasa a números.
4. **Enlazar.** Se junta con la biblioteca y sale el ejecutable.

Por eso un saludo de cinco líneas tarda cerca de un segundo en compilar: GCC lee 65 000. En la función, en cambio, nada de eso cuenta.

Y el ensayo llega más lejos de lo que parece. Aquí sobra un hueco:

```cpp
#include <print>

int main() {
    std::println("{} y {}", 7);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/01-compilar-6.json","config":{"etiqueta":"no compila","idea":"Dos huecos y un solo valor. El texto mismo se revisa al compilar.","titulo":"Un hueco de más","traduce":{"call to consteval function 'std::basic_format_string<char, int>(\"{} y {}\")' is not a constant expression":"al revisar este texto durante el ensayo, la revisión ha fallado"}}}
```

El mensaje es feo: en la terminal se ven las tripas de la biblioteca. Pero mira lo que ha pasado. La biblioteca lleva escrita una función que **se ejecuta mientras se compila**, la que cuenta los huecos y los valores. En C, el `printf` con un hueco de más se compila con un aviso, y al ejecutarlo escribe lo que encuentra por ahí. Aquí el fallo no llega al estreno. Cómo se escriben funciones así es el capítulo 21.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Compilar | `gcc programa.c -o programa` | `g++ programa.cpp -o programa` | `rustc programa.rs` |
| Escribir una línea | `printf("Hola, mundo\n");` | `std::println("Hola, mundo");` | `println!("Hola, mundo");` |
| `7 / 2.0` | 3.5 | 3.5 | No compila |
| Un hueco de más en el texto | Avisa | No compila | No compila |
| `7 / 0` | Avisa | Avisa | No compila |

Comprobado con GCC 15.2 y Rust 1.97. De izquierda a derecha, cada vez se descubren más cosas en el ensayo.
:::

## Conexiones

- Traducir antes o traducir sobre la marcha es la diferencia entre un compilador y un **intérprete**, como el de [Python](https://python.antonychanes.com).
- [Compiler Explorer](https://godbolt.org) enseña el código máquina que sale de cada línea de tu programa. Lo empezó Matt Godbolt en 2012, para ver en qué se convertían las distintas formas de escribir lo mismo en C++. Es la mejor manera de comprobar cuánto se ha quedado en el ensayo.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/capitulos/compilar","texto":"De donde viene C++. El mismo camino, con la receta traducida al japonés."},
{"libro":"rust","ruta":"/capitulos/compilar","texto":"Un compilador que confía menos en ti: lo que aquí es un aviso, allí es un error."},
{"libro":"haskell","ruta":"/capitulos/ghci","texto":"Otro compilador, y un programa que no dice qué hacer, sino qué es cada cosa."},
{"libro":"go","ruta":"/capitulos/compilar","texto":"La apuesta contraria: un lenguaje pequeño que compila en un suspiro."}
]}
```

## La grieta

Los programas de este capítulo no guardan nada: en el escenario no hay nadie. Para guardar un número hace falta una **variable**, y C++ quiere saber de qué **tipo** es desde el ensayo: un entero, un número con decimales, un texto. Pero si escribes `7`, salta a la vista que es un entero. ¿Por qué hay que decirle al compilador algo que ya está viendo?

## Ejercicios

1. **Tu saludo.** Cambia el Hola, mundo para que escriba dos líneas: `Hola, soy`, y tu nombre en la segunda. Hazlo con dos `println`. ¿Se puede con uno solo? Pista: dentro de un texto, `\n` es un salto de línea.

2. **Sin salto.** Existe otra función, `std::print`, sin `ln`. Cambia `println` por `print` en el Hola, mundo y ejecútalo en una terminal. ¿Dónde aparece lo siguiente que escribe la terminal?

3. **Divisiones.** ¿Qué escribe `std::println("{} {} {}", 10 / 4, 10 % 4, 10.0 / 4);`? El operador `%` da el resto de la división entera. Predícelo antes de comprobarlo.

4. **Sin la caja de herramientas.** Quita la línea `#include <print>` del Hola, mundo y compila. Lee el mensaje hasta el final: ¿qué te propone?

5. **Traducir.** Escribe con un solo `println` lo mismo que hace esta línea: `std::cout << 7 << " entre " << 2 << " son " << 7 / 2.0 << '\n';`

6. **¿En el ensayo o en la función?** Sin ejecutar nada, di cuáles de estos fallos impiden crear el programa y cuáles solo se ven al ejecutar: (a) falta una llave; (b) el archivo que el programa quiere leer no existe; (c) `std::printn("Hola");`, con una letra de menos; (d) el usuario escribe un 0 y el programa divide entre ese número.

::::{div}
:class: afondo
7. **El número que se queda.** Todo programa, al terminar, le deja un número a quien lo puso en marcha: es el **código de salida**. 0 quiere decir que todo ha ido bien. Añade `return 3;` al final del `main` del Hola, mundo, ejecútalo y escribe después `echo $?` en la terminal. ¿Qué sale? ¿Y sin el `return`?

8. **Tolerancia cero.** La opción `-Werror` convierte los avisos en errores. Compila con ella el programa del apartado 5. ¿Qué cambia? ¿Por qué muchos equipos la usan siempre?
::::

## Solucionario

1. Con dos: `std::println("Hola, soy");` y `std::println("Tony");`. Con uno solo: `std::println("Hola, soy\nTony");`. Escriben lo mismo.
2. El programa escribe `Hola, mundo` sin terminar la línea, y lo siguiente que escribe la terminal (el indicador, como `$`) aparece pegado detrás.
3. `2 2 2.5`. `10 / 4` es una división entre enteros y da 2; el resto, `10 % 4`, también es 2; `10.0 / 4` lleva decimales y da 2.5.
4. No compila: `'println' is not a member of 'std'`. Y debajo propone el arreglo: *this is probably fixable by adding '#include \<print>'*.
5. `std::println("{} entre {} son {}", 7, 2, 7 / 2.0);`. Escribe `7 entre 2 son 3.5`.
6. Impiden crear el programa (a) y (c): se descubren en el ensayo. Los otros dos solo se ven en la función: (b) porque depende de qué archivos haya ese día en ese ordenador, y (d) porque depende de lo que escriba alguien.

::::{div}
:class: afondo
7. Sale 3. Sin el `return` sale 0: si `main` llega al final sin decir nada, C++ entiende que todo ha ido bien. Solo pasa con `main`.
8. Ya no se crea el programa: `error: division by zero [-Werror=div-by-zero]`. Un aviso que deja seguir se acaba ignorando, y entre cien avisos viejos no se ve el nuevo. Con `-Werror`, un programa con avisos no llega nunca al estreno.
::::
