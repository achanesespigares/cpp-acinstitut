---
title: Decidir y repetir
subtitle: La obra con dos finales
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

Hay una obra policíaca que se representa con dos finales. Antes del último acto, el público vota quién es el culpable. Los actores se saben los dos finales, han ensayado los dos, y en el guion pone algo así: *si gana el mayordomo, página 80; si no, página 94*.

En los ensayos, el director usa otra clase de frase: *esta escena, otra vez*. Y otra. *Hasta que salga.*

Con esas dos frases, «si pasa esto» y «otra vez», se puede contar cualquier historia.

## La pregunta

Un programa va de arriba abajo, línea a línea. ¿Cómo se le dice que se salte un trozo? ¿Y que vuelva atrás?

## La idea

Todo gira alrededor de una **condición**: una pregunta que se contesta con sí o no. En C++, con `true` o `false`.

- **Decidir** es hacer la pregunta una vez, y entrar en un trozo del programa solo si la respuesta es sí. Se escribe con `if`.
- **Repetir** es hacer la misma pregunta **una y otra vez**: mientras la respuesta sea sí, se vuelve a hacer lo de dentro. Se escribe con `while` o con `for`.

Las preguntas se escriben así:

| Se escribe | Se lee |
|---|---|
| `a == b` | ¿son iguales? |
| `a != b` | ¿son distintos? |
| `a < b`, `a > b` | ¿es menor?, ¿es mayor? |
| `a <= b`, `a >= b` | ¿menor o igual?, ¿mayor o igual? |

## Construcción

### 1 · Dos finales

`if` va seguido de la condición entre paréntesis y, entre llaves, de lo que se hace si se cumple. `else` es «si no».

:::{tip} Predice
Han votado 130 de 200 personas. ¿Por qué líneas pasará la flecha?
:::

```cpp
#include <print>

int main() {
    const int aforo{200};
    const int votos{130};
    if (votos > aforo / 2) {
        std::println("Final feliz");
    } else {
        std::println("Final triste");
    }
    std::println("Cae el telón");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-1.json","config":{"etiqueta":"if, else","idea":"El programa tiene dos finales escritos. En cada función solo se representa uno.","titulo":"Dos finales"}}
```

La línea 9 no se ejecuta nunca: está escrita, está compilada, y esta noche no toca. Después, los dos caminos se juntan y el telón cae igual.

### 2 · Más de dos

Cuando hay más de dos posibilidades, se encadenan: `else if`. Se prueban **en orden**, de arriba abajo, y en cuanto una se cumple, las demás ya ni se miran.

```cpp
#include <print>

int main() {
    const int edad{15};
    int precio{20};
    if (edad < 12) {
        precio = 5;
    } else if (edad < 18) {
        precio = 8;
    } else if (edad >= 65) {
        precio = 10;
    }
    std::println("{} euros", precio);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-2.json","config":{"etiqueta":"else if","idea":"El precio empieza en 20. Se prueban las condiciones en orden, hasta que una se cumple.","titulo":"El precio de la entrada"}}
```

Aquí no hay un `else` al final. No hace falta: si no se cumple ninguna, `precio` se queda en los 20 con los que nació.

### 3 · Un `=` no es un `==`

El error más famoso de la familia de C ocupa un solo carácter.

:::{tip} Predice
`fila` vale 7. ¿Qué escribirá este programa?
:::

```cpp
#include <print>

int main() {
    int fila{7};
    if (fila = 1) {
        std::println("Estás en primera fila");
    }
    std::println("Fila {}", fila);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-3.json","config":{"etiqueta":"aviso","idea":"Falta un =. Mira lo que le pasa a fila al hacer la pregunta.","titulo":"La pregunta que cambia la respuesta"}}
```

`fila = 1` no pregunta: **ordena**. Pone un 1 en `fila`, y el resultado de la orden es ese 1. En C++, un número en el sitio de una condición cuenta como «sí» si no es cero. Así que el `if` se cumple siempre, y de paso la fila 7 se ha convertido en la 1.

El compilador avisa, con una frase enrevesada: *suggest parentheses around assignment used as truth value*. Quiere decir: «has puesto una asignación donde iba una pregunta; si es a propósito, ponle otro paréntesis».

Pero hay una defensa mejor, y ya la conoces. La fila de una entrada no cambia: es una estatua.

```cpp
#include <print>

int main() {
    const int fila{7};
    if (fila = 1) {
        std::println("Estás en primera fila");
    }
    std::println("Fila {}", fila);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-4.json","config":{"etiqueta":"no compila","idea":"El mismo error, pero con const delante.","titulo":"La estatua se defiende"}}
```

Una palabra en la línea 4, y el error más famoso de la familia ya no pasa del ensayo.

### 4 · Juntar preguntas

Las preguntas se combinan con tres signos:

- `&&` es **y**: se tienen que cumplir las dos.
- `||` es **o**: basta con una.
- `!` es **no**: le da la vuelta.

Para saber si `x` está entre 1 y 10 se escribe `1 < x && x < 10`. Es tentador escribirlo como en matemáticas, `1 < x < 10`. Y compila.

```cpp
#include <print>

int main() {
    const int x{50};
    if (1 < x < 10) {
        std::println("{} está entre 1 y 10", x);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-5.json","config":{"etiqueta":"aviso","idea":"Una desigualdad doble, escrita como en la pizarra.","titulo":"¿50 está entre 1 y 10?"}}
```

C++ lee de izquierda a derecha. Primero hace `1 < x`, que es `true`. Después compara ese `true` con 10; para poder hacerlo lo convierte en número, y `true` es 1. La pregunta que queda es `1 < 10`. Siempre que sí.

El aviso no puede ser más claro: estas comparaciones *do not have their mathematical meaning*, no significan lo que en matemáticas.

### 5 · `while`: hasta que salga

`while` quiere decir «mientras». Se hace la pregunta; si se cumple, se ejecuta lo de dentro **y se vuelve a preguntar**.

En cada ensayo, la compañía corrige la mitad de los fallos. Empieza con 8.

:::{tip} Predice
¿Cuántos ensayos hacen falta para que no quede ninguno?
:::

```cpp
#include <print>

int main() {
    int fallos{8};
    int ensayos{0};
    while (fallos > 0) {
        fallos = fallos / 2;
        ensayos += 1;
    }
    std::println("{} ensayos", ensayos);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-6.json","config":{"etiqueta":"while","idea":"8, 4, 2, 1… La flecha vuelve a la pregunta después de cada ensayo.","titulo":"Ensayar hasta que salga"}}
```

Cuatro. El último es el interesante: con un solo fallo, la mitad es `1 / 2`, que entre enteros da 0.

Para que un `while` se acabe, **algo de dentro tiene que cambiar la respuesta**. Si te olvidas de la línea 7, `fallos` será siempre 8, y la compañía ensayará hasta el fin de los tiempos. Un programa así se para desde la terminal con Ctrl + C.

### 6 · `for`: cuando sabes cuántas

Si lo que quieres es contar, hay tres cosas que siempre van juntas: dónde empiezas, hasta cuándo sigues y cómo avanzas. `for` las pone en la misma línea, separadas por punto y coma.

```cpp
#include <print>

int main() {
    for (int acto{1}; acto <= 3; ++acto) {
        std::println("Acto {}", acto);
    }
    std::println("Cae el telón");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-7.json","config":{"etiqueta":"for","idea":"Empieza en 1, sigue mientras no pase de 3 y suma 1 en cada vuelta.","titulo":"Una obra en tres actos"}}
```

Se lee así:

1. `int acto{1}`: nace `acto`, y vale 1. Solo una vez, al empezar.
2. `acto <= 3`: la pregunta. Se hace antes de cada vuelta, también de la primera.
3. `++acto`: súmale 1. Se hace al terminar cada vuelta.

Y fíjate en lo que pasa al final: `acto` **desaparece**. Ha nacido para contar, ha contado y ha salido de escena. Si alguien lo llama después, ya no está:

```cpp
#include <print>

int main() {
    for (int acto{1}; acto <= 3; ++acto) {
        std::println("Acto {}", acto);
    }
    std::println("La obra tiene {} actos", acto);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-8.json","config":{"etiqueta":"no compila","idea":"acto vive dentro del for. Fuera, nadie lo conoce.","titulo":"Ya ha salido de escena"}}
```

El compilador no encuentra a ningún `acto` y, por si ha sido un error al teclear, propone lo más parecido que conoce: `auto`. No siempre acierta.

:::{important} Cada variable, en la escena más pequeña
Una variable que solo hace falta dentro de unas llaves se crea dentro de esas llaves. Cuanto menos tiempo esté en escena, menos sitios hay en los que alguien pueda tropezar con ella.
:::

### 7 · `break`: ya lo he encontrado

A veces no hace falta llegar al final. `break` sale del bucle en el acto. Este programa busca por qué número se puede dividir 91:

```cpp
#include <print>

int main() {
    const int n{91};
    for (int d{2}; d < n; ++d) {
        if (n % d == 0) {
            std::println("{} se puede dividir entre {}", n, d);
            break;
        }
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-9.json","config":{"etiqueta":"break","idea":"Prueba con 2, con 3, con 4… hasta que el resto sale cero.","titulo":"¿91 es primo?"}}
```

91 parece primo y no lo es: 7 · 13. El bucle podía haber llegado hasta 90, y ha parado en el 7.

`break` tiene un hermano, `continue`, que no sale del bucle: se salta lo que queda de **esta** vuelta y pasa a la siguiente.

::::{div}
:class: afondo
### 8 · `switch`: la lista de escenas

Cuando todas las preguntas son «¿vale esto?, ¿vale esto otro?», hay otra forma de escribirlas: `switch`. Mira el valor y salta directamente al `case` que toca. Lleva una trampa de cincuenta años.

```cpp
#include <print>

int main() {
    const int acto{1};
    switch (acto) {
        case 1:
            std::println("Planteamiento");
        case 2:
            std::println("Nudo");
            break;
        case 3:
            std::println("Desenlace");
            break;
        default:
            std::println("Ese acto no existe");
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-10.json","config":{"etiqueta":"aviso","idea":"Es el acto 1. Falta un break.","titulo":"La escena que se cuela"}}
```

Al acabar un `case` no se sale: **se cae al siguiente**. Para salir hace falta un `break`, y en la línea 7 no está. El aviso, *this statement may fall through*, lo da la opción `-Wextra`. Si caerse es lo que quieres, se dice escribiendo `[[fallthrough]];`.

### 9 · Dos formas cortas

Se puede crear una variable en el propio `if`, separada de la pregunta por un punto y coma. Vive lo que dura el `if`:

```cpp
#include <print>

int main() {
    const int aforo{200};
    const int vendidas{196};
    if (const int libres{aforo - vendidas}; libres > 0) {
        std::println("Quedan {}", libres);
    }
    const int precio{vendidas > 150 ? 20 : 15};
    std::println("{} euros", precio);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/03-decidir-11.json","config":{"etiqueta":"if con variable · ?:","idea":"libres entra y sale de escena con el if. El precio se decide sin ningún if.","titulo":"En la taquilla"}}
```

La otra es el operador `?:`, que es un `if` que **da un valor**. `vendidas > 150 ? 20 : 15` se lee «¿se han vendido más de 150? Pues 20; si no, 15». Gracias a él, `precio` puede ser `const`. Con un `if` normal, en el apartado 2, tuvo que nacer sin serlo para poder cambiar después.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Contar del 1 al 3 | `for (int i = 1; i <= 3; ++i)` | `for (int i{1}; i <= 3; ++i)` | `for i in 1..=3` |
| `if (fila = 1)` | Avisa | Avisa | No compila |
| `1 < x < 10` | Avisa | Avisa | No compila |
| El `break` olvidado | Avisa, con `-Wextra` | Avisa, con `-Wextra` | No existe: los casos de `match` no se caen |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** Coge un número. Si es par, divídelo entre 2; si es impar, multiplícalo por 3 y súmale 1. Repite hasta llegar a 1. Es un `while` con cinco líneas dentro, y **nadie ha podido demostrar que siempre se acabe**: es la conjetura de Collatz, de 1937. Lo tienes en el ejercicio 5.
- **Las llaves.** Con una sola instrucción, C++ deja escribir el `if` sin llaves. En 2014, Apple descubrió que sus teléfonos y ordenadores llevaban meses sin comprobar bien si una web segura era la auténtica. Alguien había repetido una línea, `goto fail;`, debajo de un `if` sin llaves: la primera era del `if`; la segunda, aunque estaba igual de sangrada, se ejecutaba siempre y se saltaba la comprobación ([CVE-2014-1266](https://nvd.nist.gov/vuln/detail/CVE-2014-1266)). En este libro, todos los `if` llevan llaves.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/decidir","texto":"El mismo `if`, pero da un valor. Y una condición tiene que ser una pregunta de verdad."},
{"libro":"haskell","ruta":"/capitulos/recursion","texto":"Repetir sin `while` ni `for`: una función que se llama a sí misma."},
{"libro":"go","ruta":"/capitulos/decidir","texto":"Un solo bucle, el `for`, que hace de todo. Y el `switch` no se cae."},
{"libro":"c","ruta":"/capitulos/decidir","texto":"De donde vienen el `switch` que se cae y el `=` que se cuela."}
]}
```

## La grieta

La compañía tiene un número cómico que gusta mucho, y lo mete en tres obras distintas. Para eso ha copiado el texto en los tres guiones. Un día mejora un chiste: lo cambia en dos y se olvida del tercero. Si un trozo de programa hace falta en varios sitios, ¿no se podría escribir **una sola vez**, ponerle un nombre y llamarlo?

## Ejercicios

1. **El orden importa.** En el programa del apartado 2, alguien cambia el orden de las dos primeras preguntas, cada una con su precio: primero `edad < 18` y después `edad < 12`. ¿Cuánto paga un niño de 9 años? ¿Por qué el programa no da ningún error?

2. **En matemáticas se escribe…** Pasa a C++: (a) $0 \le x \le 10$; (b) $x < 0$ o $x > 10$; (c) $x$ es múltiplo de 3 y no es múltiplo de 5. Pista para la (c): `%` da el resto.

3. **La tabla del 7.** Escribe con un `for` la tabla de multiplicar del 7, del 1 al 10, con líneas como `7 x 1 = 7`.

4. **El punto y coma.** ¿Cuántas veces escribe `Ensayo` este programa? `for (int i{1}; i <= 3; ++i); { std::println("Ensayo"); }`. Pista: mira bien lo que hay detrás del paréntesis.

5. **Collatz.** Escribe el programa de Collatz y cuenta cuántos pasos tarda el 27 en llegar a 1. Usa `long long`, que los números crecen.

6. **¿Cuántas vueltas?** Di cuántas veces se ejecuta lo de dentro: (a) `for (int i{0}; i < 5; ++i)` (b) `for (int i{0}; i <= 5; ++i)` (c) `for (int i{0}; i < 10; i += 3)` (d) `while (false)`.

::::{div}
:class: afondo
7. **La cuenta atrás.** Este bucle quiere contar 3, 2, 1, 0 y no se acaba nunca: `for (unsigned i{3}; i >= 0; --i)`. `unsigned` es un entero sin signo, sin negativos. ¿Qué pasa al restar 1 a un 0? ¿Qué aviso da el compilador?

8. **Números perfectos.** Un número es perfecto si es la suma de sus divisores, sin contarlo a él: 6 = 1 + 2 + 3. Encuentra, con un `for` dentro de otro, todos los perfectos menores que 1000.
::::

## Solucionario

1. Paga 8 euros. A los 9 años se cumple `edad < 18`, que ahora va primero, y la otra pregunta ya no se mira. No hay error porque el programa está bien escrito: hace exactamente lo que pone. Lo que está mal es lo que pone.
2. (a) `0 <= x && x <= 10`; (b) `x < 0 || x > 10`; (c) `x % 3 == 0 && x % 5 != 0`.
3. `for (int i{1}; i <= 10; ++i) { std::println("7 x {} = {}", i, 7 * i); }`
4. Una. El `;` de detrás del paréntesis es una instrucción vacía: el bucle da tres vueltas sin hacer nada, y después, ya fuera, vienen unas llaves sueltas que se ejecutan una vez. GCC sí avisa: *this 'for' clause does not guard...*.
5. Tarda 111 pasos:

   ```text
   long long n{27};
   int pasos{0};
   while (n != 1) {
       if (n % 2 == 0) {
           n = n / 2;
       } else {
           n = 3 * n + 1;
       }
       pasos += 1;
   }
   std::println("{} pasos", pasos);
   ```

6. (a) 5; (b) 6, porque también cuenta el 0 y el 5; (c) 4: con 0, 3, 6 y 9; (d) ninguna.

::::{div}
:class: afondo
7. Da la vuelta, como en el apartado «Cuánto cabe» del capítulo 2: después del 0 viene el número más grande que cabe, 4 294 967 295, que también es mayor o igual que 0. La pregunta se cumple siempre. GCC avisa con `-Wextra`: `comparison of unsigned expression in '>= 0' is always true`.
8. Son 6, 28 y 496:

   ```text
   for (int n{2}; n < 1000; ++n) {
       int suma{0};
       for (int d{1}; d < n; ++d) {
           if (n % d == 0) {
               suma += d;
           }
       }
       if (suma == n) {
           std::println("{}", n);
       }
   }
   ```
::::
