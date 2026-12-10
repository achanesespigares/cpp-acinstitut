---
title: Funciones y referencias
subtitle: El número que sale en tres obras
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

La compañía tiene un número cómico que siempre funciona: un actor sube una escalera que no lleva a ninguna parte. Lo mete en tres obras distintas, y para eso lo ha copiado en los tres guiones.

Un día el número mejora: un tropiezo nuevo en el tercer escalón. Lo cambian en dos guiones y se olvidan del tercero. Esa noche, en la tercera obra, el actor hace la versión vieja, y nadie entiende por qué.

Las compañías con oficio no copian los números. Los escriben una vez, al final del guion, con un nombre, y donde toca ponen solo una línea: *aquí, el número de la escalera*.

## La pregunta

¿Cómo se escribe un trozo de programa una sola vez y se usa en muchos sitios? Y si ese trozo tiene que cambiar algo, ¿cambia el original o una copia?

## La idea

Una **función** es un trozo de programa con nombre. Se escribe una vez y se **llama** tantas veces como haga falta.

- Puede recibir datos: los **parámetros**, entre paréntesis.
- Puede devolver un resultado, con `return`.
- Cada vez que se la llama, tiene su propio sitio en la memoria: su **marco**, encima del marco de quien la llama. Cuando termina, su marco desaparece.

Y una forma de pasarle los datos que cambia mucho las cosas: por **valor**, una fotocopia, o por **referencia**, `&`, el original.

## Construcción

### 1 · Escribir un número y llamarlo

Antes de `int main()` se puede escribir otra función. Esta calcula cuánta gente cabe en una sala:

:::{tip} Predice
Cuando se llame a `aforo`, ¿qué aparecerá en la memoria? ¿Y qué quedará cuando termine?
:::

```cpp
#include <print>

int aforo(int filas, int butacas) {
    return filas * butacas;
}

int main() {
    const int sala{aforo(20, 12)};
    std::println("Caben {} personas", sala);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-1.json","config":{"etiqueta":"función","idea":"Mira la pila: al llamar a aforo, aparece un marco nuevo encima del de main.","titulo":"El aforo de la sala"}}
```

Se lee así, de izquierda a derecha:

1. `int`: lo que **devuelve**, un entero.
2. `aforo`: su nombre.
3. `(int filas, int butacas)`: lo que **recibe**. Cada parámetro, con su tipo.

Al llamar a `aforo(20, 12)`, `filas` nace valiendo 20 y `butacas`, 12. Viven en el marco de `aforo`, no en el de `main`. `return` calcula el resultado, el marco desaparece con todo lo que tenía, y lo que queda es el número: 240. Con él nace `sala`.

### 2 · La fotocopia

Una función que sube el precio de la entrada dos euros. Parece que tiene que funcionar.

:::{tip} Predice
¿Qué precio escribe?
:::

```cpp
#include <print>

void subir(int precio) {
    precio = precio + 2;
}

int main() {
    int precio{20};
    subir(precio);
    std::println("{} euros", precio);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-2.json","config":{"etiqueta":"por valor","idea":"Hay dos variables que se llaman precio, cada una en su marco. Mira cuál cambia.","titulo":"Subir el precio, sin subirlo"}}
```

Veinte euros. `void` significa que `subir` no devuelve nada.

En la memoria se ve por qué: hay **dos** `precio`, cada una en su marco y en su dirección. Al llamar a `subir(precio)`, el valor 20 se copia en el parámetro. La función sube **su copia** a 22, termina, y la copia desaparece con el marco. La de `main` no se ha enterado.

Pasar **por valor** es darle al actor una fotocopia del guion: puede tachar lo que quiera, que el original sigue intacto.

### 3 · El original: `&`

Un solo carácter lo cambia todo:

```cpp
#include <print>

void subir(int& precio) {
    precio = precio + 2;
}

int main() {
    int precio{20};
    subir(precio);
    std::println("{} euros", precio);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-3.json","config":{"etiqueta":"por referencia","idea":"Con &, el precio de subir no es una copia: es otro nombre para el de main.","titulo":"Subir el precio de verdad"}}
```

`int&` se lee «referencia a un `int`». Una **referencia** no es una variable nueva con su propio sitio: es **otro nombre** para una variable que ya existe. En la memoria, el `precio` de `subir` no guarda un número: señala al de `main`. Lo que se le haga a uno se le hace al otro, porque son el mismo.

Es como el nombre artístico. Leo y «el galán» son la misma persona: si al galán le cortan el pelo, Leo sale de la peluquería con el pelo corto.

:::{important} Fíjate en la llamada
`subir(precio)` se escribe igual en los dos programas. Mirando solo la llamada no se sabe si la función puede cambiar tu variable: hay que mirar cómo está declarada. C++ confía en que lo mires.
:::

### 4 · Una referencia necesita a alguien

Si una referencia es otro nombre para una variable, ¿qué pasa si se le pasa un número suelto?

```cpp
#include <print>

void subir(int& precio) {
    precio = precio + 2;
}

int main() {
    subir(20);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-4.json","config":{"etiqueta":"no compila","idea":"Se le pide un nombre artístico a alguien que no existe.","titulo":"Un nombre para nadie"}}
```

No compila, y el mensaje lo dice con su jerga: no se puede atar una referencia `int&` a un *rvalue*, un valor suelto. Un 20 no es una variable: no tiene un sitio que se pueda cambiar. ¿Qué sería subirle dos euros al número 20?

Hay una variante que sí lo acepta: `const int&`, una referencia **que promete no cambiar nada**. Con ella, `subir(20)` compilaría, pero `subir` ya no podría subir el precio. Sirve para otra cosa: pasar algo grande sin fotocopiarlo, solo para leerlo. Para un `int`, que ocupa 4 bytes, la fotocopia es más barata que la referencia; le llegará su momento en el capítulo siguiente, con los textos.

### 5 · Cambiar de camerino

Con dos referencias se puede hacer algo que con valores es imposible: que una función cambie **dos** variables de quien la llama.

```cpp
#include <print>

void cambiar(int& a, int& b) {
    const int antes{a};
    a = b;
    b = antes;
}

int main() {
    int ana{3};
    int leo{5};
    cambiar(ana, leo);
    std::println("Ana, camerino {}. Leo, camerino {}", ana, leo);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-5.json","config":{"etiqueta":"dos referencias","idea":"a es otro nombre para ana, y b, para leo. Hace falta una tercera variable para no perder nada.","titulo":"Cambiar de camerino"}}
```

¿Por qué hace falta `antes`? Si se escribiera solo `a = b; b = a;`, en la primera línea el 3 de Ana se perdería para siempre, y los dos acabarían en el camerino 5. Es el problema de cambiar el contenido de dos vasos: hace falta un tercero.

La biblioteca ya trae esta función hecha, para cualquier tipo: `std::swap(ana, leo)`.

### 6 · La función que promete y no cumple

`int doble(int n)` promete devolver un entero. ¿Y si se olvida el `return`?

```cpp
#include <print>

int doble(int n) {
    2 * n;
}

int main() {
    std::println("{}", doble(21));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-6.json","config":{"etiqueta":"avisa y se para","idea":"Compila, con dos avisos. Mira qué pasa en cuanto se entra en doble, que no tiene nada que hacer antes de su final.","titulo":"Un 42 que no llega"}}
```

Compila, con dos avisos: la línea 4 calcula `2 * n` y no hace nada con el resultado, y `doble` llega al final sin `return`. Al ejecutarlo, el programa no escribe nada: se para con la señal `SIGILL`, *instrucción ilegal*.

Salir del final de una función que promete un valor es **comportamiento indefinido**: el lenguaje no dice qué pasa. Aquí, GCC ha puesto una trampa en ese sitio, una instrucción que el procesador se niega a ejecutar, para que el error explote donde está. Otro compilador, o este mismo con otras opciones, podría hacer otra cosa. El mismo programa en C, con GCC, escribe un número cualquiera y termina tan tranquilo.

Lo que no cambia es el consejo: **un aviso de `-Wall` es casi siempre un error**. Trátalo como tal.

### 7 · Presentar antes de llamar

El compilador lee de arriba abajo. ¿Y si la función está escrita después de `main`?

```cpp
#include <print>

int main() {
    std::println("Caben {}", aforo(20, 12));
}

int aforo(int filas, int butacas) {
    return filas * butacas;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-7.json","config":{"etiqueta":"no compila","idea":"aforo existe, pero más abajo. En la línea 4, el compilador todavía no la conoce.","titulo":"Todavía no la conozco"}}
```

Cuando llega a la línea 4, el compilador no sabe qué es `aforo`. Que esté escrita más abajo no importa: todavía no ha llegado.

Hay dos soluciones. Una, escribirla antes de `main`, como hasta ahora. La otra, **declararla** arriba con una sola línea, sin cuerpo, y dejar el cuerpo para el final:

```text
int aforo(int filas, int butacas);   // la declaración: el cartel

int main() {
    std::println("Caben {}", aforo(20, 12));
}

int aforo(int filas, int butacas) {  // la definición: el número entero
    return filas * butacas;
}
```

La declaración es el cartel que anuncia el número: con su nombre, lo que recibe y lo que devuelve, el compilador ya puede comprobar que la llamada está bien hecha. En el capítulo 22, las declaraciones se irán a un archivo aparte, la **cabecera**, y esto se convertirá en el pan de cada día.

### 8 · El mismo nombre, dos números

En C++, dos funciones pueden llamarse igual si reciben cosas distintas. Se llama **sobrecarga**:

```cpp
#include <print>

int doble(int n) {
    return 2 * n;
}

double doble(double x) {
    return 2 * x;
}

int main() {
    std::println("{}", doble(21));
    std::println("{}", doble(1.5));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-8.json","config":{"etiqueta":"sobrecarga","idea":"Dos funciones doble. Mira en la pila cuál se llama cada vez: el tipo del parámetro lo dice.","titulo":"Dos dobles"}}
```

`doble(21)` recibe un `int`, y el compilador elige la primera; `doble(1.5)` recibe un `double`, y elige la segunda. La elección se hace **en el ensayo**, mirando los tipos: cuando se levanta el telón, cada llamada ya sabe adónde va.

::::{div}
:class: afondo
### 9 · El número que se llama a sí mismo

¿De cuántas formas pueden salir a saludar cuatro actores, uno detrás de otro? El primero puede ser cualquiera de los cuatro. Después quedan tres, que pueden salir de las formas que salgan tres. Y así hasta que queda uno, que solo puede salir de una forma.

Esa forma de pensarlo se escribe tal cual: una función que, para resolver el problema, **se llama a sí misma** con un problema más pequeño. Se llama **recursión**.

```cpp
#include <print>

int formas(int actores) {
    if (actores <= 1) {
        return 1;
    }
    return actores * formas(actores - 1);
}

int main() {
    std::println("{} formas de salir a saludar", formas(4));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-9.json","config":{"etiqueta":"recursión","idea":"Cada llamada a formas tiene su propio marco y su propio actores. Mira cómo se apilan y cómo se deshacen.","titulo":"Cuatro actores saludan"}}
```

Hay **cuatro marcos** de `formas` a la vez, uno encima de otro, y cada uno tiene su `actores`: 4, 3, 2 y 1. No se pisan, porque cada llamada tiene su sitio. El de arriba es el único que puede contestar sin preguntar a nadie; los demás esperan, y cuando les llega la respuesta, multiplican y devuelven: 1, 2, 6, 24.

Toda recursión necesita dos cosas:

- **Un caso base**, que se contesta sin volver a llamar: aquí, uno o ningún actor.
- **Un paso que acerca al caso base**: aquí, `actores - 1`.

Sin caso base, los marcos se apilan hasta que la pila se acaba. Lo tienes en el ejercicio 7.

### 10 · Dos candidatas y ninguna gana

La sobrecarga tiene un riesgo: que haya más de una función que sirva y ninguna sea mejor. Con las dos `doble` del apartado 8, ¿qué pasa con un `7L`, un entero de tipo `long`?

```cpp
#include <print>

int doble(int n) {
    return 2 * n;
}

double doble(double x) {
    return 2 * x;
}

int main() {
    std::println("{}", doble(7L));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/04-funciones-10.json","config":{"etiqueta":"no compila","idea":"Un long no es un int ni un double. Convertirlo en cualquiera de los dos cuesta lo mismo.","titulo":"Dos candidatas"}}
```

Para usar cualquiera de las dos hay que convertir el `long`, y las dos conversiones cuentan igual. El compilador no echa a suertes: dice que la llamada es *ambigua*, enseña a las candidatas y te deja elegir a ti, por ejemplo con `doble(7)`.

Otra cosa que se puede hacer con los parámetros: darles un **valor por defecto**. Con `void aplaudir(int veces = 3)`, la llamada `aplaudir()` aplaude tres veces y `aplaudir(10)`, diez.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Una función que cambia tu variable | `void subir(int *p)`, llamada `subir(&precio)` | `void subir(int& p)`, llamada `subir(precio)` | `fn subir(p: &mut i32)`, llamada `subir(&mut precio)` |
| ¿Se ve en la llamada que te la pueden cambiar? | Sí: `&` | **No** | Sí: `&mut` |
| Dos funciones con el mismo nombre | No compila | Sobrecarga | No compila |
| Falta el `return` | Avisa; devuelve basura | Avisa; aquí, `SIGILL` | No compila |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** $f(x) = 2x$ es una función, y `doble` también. Pero no son lo mismo: una función matemática solo calcula, siempre lo mismo para lo mismo. Una de C++ puede, además, escribir en la terminal o cambiar tus variables a través de una referencia. A las que solo calculan, como `aforo` o `formas`, se las llama **puras**, y son las más fáciles de entender y de probar. Y `formas` es el factorial, $n! = n \cdot (n-1)!$ con $1! = 1$: la recursión es la inducción de toda la vida, escrita para que la haga una máquina.
- **Historia.** La función, llamada entonces *subrutina*, tiene inventor: David Wheeler, en Cambridge, programando el EDSAC hacia 1951. Aquella máquina no tenía pila. Para saber adónde volver, cada llamada escribía la dirección de vuelta **dentro de la propia subrutina**, y el salto se llamó *Wheeler jump*. Por eso una subrutina no podía llamarse a sí misma: la segunda llamada borraba la vuelta de la primera. Los marcos que se apilan en este capítulo son la solución a ese problema.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/capitulos/funciones","texto":"Sin referencias: para cambiar una variable de quien llama, hay que pasar su dirección."},
{"libro":"rust","ruta":"/capitulos/prestar","texto":"Prestar, `&` y `&mut`: el compilador vigila quién puede cambiar qué, y se ve en la llamada."},
{"libro":"haskell","ruta":"/capitulos/recursion","texto":"Todo son funciones puras, y repetir es llamarse a sí misma."},
{"libro":"python","ruta":"/capitulos/funciones","texto":"Las mismas funciones, sin tipos: ¿Python pasa una copia o el original?"}
]}
```

## La grieta

El reparto de la obra tiene treinta actores. Con lo que sabemos, serían treinta variables, `actor1`, `actor2`… y para escribirlos todos, treinta `println`. Si mañana se suma uno, hay que tocar el programa. ¿No se puede guardar **una lista** de cosas en una sola variable, que crezca cuando haga falta y que se recorra con un `for`? ¿Y guardar un nombre, que es una lista de letras?

## Ejercicios

1. **Por dentro.** Con `int triple(int n) { return 3 * n; }`, ¿qué escribe `std::println("{}", triple(triple(2)));`? ¿Cuántos marcos de `triple` llegan a estar en la pila a la vez?

2. **¿Copia u original?** ¿Qué escribe este programa? Cámbialo para que escriba 0.

   ```text
   void reiniciar(int x) { x = 0; }

   int main() {
       int fallos{8};
       reiniciar(fallos);
       std::println("{}", fallos);
   }
   ```

3. **El mayor de tres.** Escribe `int mayor(int a, int b)`, que devuelve el mayor de los dos. Úsala, sin escribir otra función, para obtener el mayor de 7, 12 y 9.

4. **Cambiar números.** ¿Por qué no compila `cambiar(3, 5)`, con el `cambiar` del apartado 5?

5. **Pares.** Escribe `bool es_par(int n)` y úsala en un `for` que escriba los pares del 1 al 10.

6. **¿Cuál se llama?** Con las dos `doble` del apartado 8, ¿qué escribe `doble(2)`? ¿Y `doble(2.0)`? ¿Y `doble('a')`? Pista: un `char` es un número pequeño, y pasar de `char` a `int` es más natural que pasar a `double`.

::::{div}
:class: afondo
7. **Sin caso base.** Quita el `if` de `formas`. ¿Qué avisa GCC? ¿Qué pasa al ejecutarlo, y por qué?

8. **Fibonacci.** Escribe `int fib(int n)`, recursiva: `fib(0)` es 0, `fib(1)` es 1, y las demás, la suma de las dos anteriores. ¿Cuánto vale `fib(10)`? Cuenta, con una variable global que se suma al entrar en `fib`, cuántas veces se llama a la función para calcularlo. ¿Por qué tantas?
::::

## Solucionario

1. Escribe 18: primero `triple(2)`, que da 6, y luego `triple(6)`. Nunca hay dos marcos de `triple` a la vez: el de dentro termina antes de que empiece el de fuera.
2. Escribe 8: `reiniciar` pone a cero su fotocopia. GCC hasta lo sospecha y avisa: `parameter 'x' set but not used`, al parámetro se le da un valor que nadie usa. Para que escriba 0, basta un carácter: `void reiniciar(int& x)`.
3. `int mayor(int a, int b) { if (a > b) { return a; } return b; }`, y luego `mayor(mayor(7, 12), 9)`, que da 12. (La biblioteca ya la trae: `std::max`.)
4. Porque `int&` tiene que ser otro nombre de una variable, y 3 y 5 son valores sueltos: no hay nada que cambiar. Es el error del apartado 4.
5. `bool es_par(int n) { return n % 2 == 0; }`, y luego `for (int i{1}; i <= 10; ++i) { if (es_par(i)) { std::println("{}", i); } }`. Escribe 2, 4, 6, 8 y 10.
6. 4, 4 y 194. `doble(2)` va a la del `int`; `doble(2.0)`, a la del `double`, que devuelve 4.0, y `println` lo escribe como `4`. La `'a'` es el número 97, que se convierte en `int` y da 194.

::::{div}
:class: afondo
7. GCC avisa: `infinite recursion detected [-Winfinite-recursion]`. Al ejecutarlo, cada llamada apila un marco nuevo, y ninguna termina. La pila tiene un tamaño fijo, unos 8 MB en Linux: cuando se llena, el programa se para con `SIGSEGV`. Es el error que da nombre a una web famosa, *stack overflow*, el desbordamiento de la pila.
8. `fib(10)` vale 55, y se llama a `fib` 177 veces. Cada llamada hace dos, y casi todo se calcula muchas veces: `fib(2)` se calcula 34 veces. El número de llamadas crece casi como el propio resultado. Con un `for` que vaya guardando los dos últimos, bastan diez vueltas.

   ```text
   int llamadas{0};

   int fib(int n) {
       llamadas += 1;
       if (n < 2) {
           return n;
       }
       return fib(n - 1) + fib(n - 2);
   }
   ```
::::
