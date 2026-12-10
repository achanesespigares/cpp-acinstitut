---
title: vector y string
subtitle: Un reparto que crece
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

La obra tiene treinta actores. Con lo que sabemos hasta ahora, serían treinta variables: `actor1`, `actor2`, `actor3`… Para escribirlos todos, treinta `println`. Y si mañana se suma una actriz al reparto, habría que cambiar el programa.

En el teatro nadie lo hace así. Hay **una lista**, el reparto, que se lee de arriba abajo y a la que se añade un nombre cuando hace falta. Y el título de la obra, que también es una lista: de letras.

## La pregunta

¿Cómo se guardan muchas cosas en una sola variable, si no se sabe cuántas van a ser? ¿Y dónde caben, si cada variable ocupa en la pila un número fijo de bytes?

## La idea

Una variable de la pila tiene un tamaño fijo, decidido en el ensayo. Así que una lista que crece **no puede vivir en la pila**. Vive en otro sitio de la memoria, el **montón**: el almacén del teatro, donde se guarda lo que no se sabe cuánto va a ocupar.

- En la pila queda una **ficha** de tamaño fijo: dónde está el bloque en el almacén, cuántas cosas hay y para cuántas hay sitio.
- En el montón está el bloque con las cosas, una detrás de otra.
- Cuando la variable sale de escena, devuelve el bloque al almacén. **Sin que nadie lo pida.**

`std::vector` es esa lista para cualquier tipo. `std::string`, la de letras.

## Construcción

### 1 · Un `vector`

Las entradas vendidas cada noche de la semana pasada:

:::{tip} Predice
`entradas` guarda tres números. ¿Cuántos bytes ocupará en la pila? ¿Y en el montón?
:::

```cpp
#include <print>
#include <vector>

int main() {
    const std::vector<int> entradas{120, 95, 140};
    std::println("{} noches", entradas.size());
    std::println("La segunda noche: {}", entradas[1]);
    int total{0};
    for (const int n : entradas) {
        total += n;
    }
    std::println("En total, {}", total);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-1.json","config":{"etiqueta":"vector","idea":"Mira las dos partes de entradas: la ficha en la pila y el bloque en el montón.","titulo":"Tres noches"}}
```

Lo que hay que saber de un `vector`:

- `std::vector<int>` es un vector **de** enteros. El tipo de lo que guarda va entre `< >`.
- `entradas.size()` dice cuántos hay.
- `entradas[1]` es el **segundo**. Se cuenta desde 0: `entradas[0]` es el primero.
- `for (const int n : entradas)` es el `for` de **rango**: da una vuelta por cada elemento, y en cada una `n` vale uno de ellos. Sin índices, sin `size()`, sin equivocarse en el último.

En la pila, `entradas` ocupa **24 bytes**, tenga tres números o tres millones: son los tres datos de la ficha. Los tres enteros, 12 bytes, están en el montón.

### 2 · Añadir al reparto

Un `vector` puede empezar vacío y crecer con `push_back`, «añadir al final»:

:::{tip} Predice
Después de cinco `push_back`, ¿para cuántos números habrá sitio?
:::

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> entradas;
    entradas.push_back(120);
    entradas.push_back(95);
    entradas.push_back(140);
    entradas.push_back(80);
    entradas.push_back(110);
    std::println("{} noches, sitio para {}", entradas.size(), entradas.capacity());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-2.json","config":{"etiqueta":"push_back","idea":"Mira el montón: el bloque no crece. Cuando se llena, el vector pide otro más grande y se muda.","titulo":"La mudanza"}}
```

Un bloque del montón **no puede crecer**: lo que tiene detrás puede estar ocupado. Así que cuando el `vector` se llena, hace una **mudanza**:

1. Pide al almacén un bloque **el doble** de grande.
2. Copia en él todo lo que tenía.
3. Devuelve el bloque viejo.

Con cinco `push_back` hay cuatro mudanzas: a sitio para 1, para 2, para 4 y para 8. `size()` es cuántos hay; `capacity()`, para cuántos hay sitio. Que el sitio se doble cada vez es la clave: un millón de `push_back` hacen unas veinte mudanzas, no un millón.

### 3 · Recorrer con índices

A veces hace falta saber en qué vuelta se está. Entonces vuelve el `for` clásico, con un índice:

```cpp
#include <print>
#include <vector>

int main() {
    const std::vector<int> entradas{120, 95, 140};
    for (int i{0}; i < entradas.size(); ++i) {
        std::println("Noche {}: {}", i + 1, entradas[i]);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-3.json","config":{"etiqueta":"aviso","idea":"Funciona, pero lee lo que dice el compilador sobre la línea 6.","titulo":"Noche a noche"}}
```

Funciona, y aun así el compilador avisa: *comparison of integer expressions of different signedness*, comparas enteros con signo y sin signo. `size()` no devuelve un `int`: devuelve un `std::size_t`, un entero **sin signo**, porque un tamaño nunca es negativo. Comparar un `int` con él se puede, pero en el capítulo 3 ya viste que mezclar con y sin signo da sorpresas.

Dos arreglos: declarar el índice como `std::size_t i{0}`, o, mejor, no usar índices si no hacen falta. Casi nunca hacen falta.

### 4 · Una noche que no existe

Hay tres noches: `entradas[0]`, `[1]` y `[2]`. ¿Qué pasa si se pide la cuarta?

```cpp
#include <print>
#include <vector>

int main() {
    const std::vector<int> entradas{120, 95, 140};
    std::println("La cuarta noche: {}", entradas[3]);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-4.json","config":{"etiqueta":"se para","idea":"Compila sin avisos. Al ejecutarlo, mira la terminal.","titulo":"La cuarta noche"}}
```

Compila sin un solo aviso, y al ejecutarlo se para con `SIGABRT`. La terminal dice que ha fallado una comprobación: `__n < this->size()`, que el número pedido sea menor que el tamaño.

Esta comprobación es **nueva y no siempre está**. Leer fuera de un `vector` con `[ ]` es comportamiento indefinido: el lenguaje no promete nada. Desde GCC 15, la biblioteca comprueba el índice cuando se compila **sin optimizar**, que es como trabajas mientras escribes. Si compilas este mismo programa con `-O2`, como se compila lo que se entrega, la comprobación desaparece, y el programa escribe `La cuarta noche: 0` y termina tan tranquilo, con un número que nadie ha guardado ahí.

### 5 · Pedir con `.at()`

Si quieres que el índice se compruebe **siempre**, se pide de otra forma:

```cpp
#include <print>
#include <vector>

int main() {
    const std::vector<int> entradas{120, 95, 140};
    std::println("La cuarta noche: {}", entradas.at(3));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-5.json","config":{"etiqueta":"excepción","idea":"El mismo error, pedido con .at(3). Lee el mensaje de la terminal.","titulo":"Pedirlo con cuidado","notas":{"4":"Antes, .at(3) ha lanzado una excepción, std::out_of_range, y nadie la ha recogido: por eso el programa pide pararse."}}}
```

`.at(3)` mira el índice antes de leer y, si está fuera, **lanza una excepción**: `std::out_of_range`. Como nadie la recoge, el programa termina, y el mensaje dice exactamente qué ha pasado: pediste el 3 y el tamaño es 3. Con `-O2`, igual. En el capítulo 15 aprenderás a recoger las excepciones y seguir.

¿Por qué no comprueba siempre `[ ]`? Porque comprobar cuesta, poco pero algo, y C++ deja elegir: `[ ]` si ya sabes que el índice está bien, como en un `for` de rango; `.at()` si el índice viene de fuera y no te fías.

### 6 · Recorrer para cambiar

El `for` de rango da a `p`, en cada vuelta, un elemento. Pero ¿lo da a él o una fotocopia?

:::{tip} Predice
¿Qué escriben los dos `println`?
:::

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> precios{20, 15, 25};
    for (int p : precios) {
        p += 2;
    }
    std::println("{}", precios);
    for (int& p : precios) {
        p += 2;
    }
    std::println("{}", precios);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-6.json","config":{"etiqueta":"copia o &","idea":"Dos bucles casi iguales. En el primero cambia p; en el segundo, el vector.","titulo":"Subir los precios"}}
```

Es la lección del capítulo 4, otra vez. `int p` es una **fotocopia** de cada precio: se sube y se tira. `int& p` es **otro nombre** para cada elemento, y subirlo es subir el precio de verdad. El primer bucle no sirve para nada; el segundo deja `[22, 17, 27]`.

`println` sabe escribir un `vector` entero, con sus corchetes. Lo hace desde C++23.

### 7 · Un `string`

Un `std::string` es un texto que puede crecer. Tiene `size()`, `[ ]`, `.at()` y `for` de rango, como un `vector`, y además se le pueden pegar textos con `+=`.

:::{tip} Predice
¿Cuántos bytes ocupa `obra` en la pila? ¿Dónde está el texto?
:::

```cpp
#include <print>
#include <string>

int main() {
    std::string obra{"Hamlet"};
    std::println("{} letras, {} bytes", obra.size(), sizeof(obra));
    obra += ", príncipe de Dinamarca";
    std::println("{}", obra);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-7.json","config":{"etiqueta":"string","idea":"Al principio, el montón está vacío. Mira qué pasa cuando el título se alarga.","titulo":"Un título que crece","sso":true}}
```

`sizeof` dice cuántos bytes ocupa algo en la pila: un `std::string` ocupa **32**, el número prometido en el capítulo 2. Son la ficha (dónde está el texto, cuánto mide y para cuánto hay sitio) y **16 bytes de reserva**.

Esa reserva es un truco. La mayoría de los textos son cortos, y pedir un bloque al almacén para cada uno sería lento. Así que, si el texto cabe en esos 16 bytes (15 letras y el final), se guarda **en la propia ficha**, sin tocar el montón. «Hamlet» cabe. «Hamlet, príncipe de Dinamarca» no: en cuanto se alarga, el `string` pide un bloque y se muda. El truco se llama SSO, *small string optimization*.

### 8 · Una eñe que cuenta dos

```cpp
#include <print>
#include <string>

int main() {
    const std::string actriz{"Muñoz"};
    std::println("{} tiene {} letras", actriz, actriz.size());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-8.json","config":{"etiqueta":"bytes","idea":"Cuenta las letras de Muñoz. Luego mira cuántos bytes tiene el texto en la memoria.","titulo":"Muñoz","sso":true,"notas":{"3":"La memoria lo dice: longitud 6. La ñ se guarda en dos bytes, c3 y b1."}}}
```

Cinco letras, y `size()` dice **6**. `size()` no cuenta letras: cuenta **bytes**. El texto se guarda en UTF-8, donde las letras del inglés ocupan un byte y la `ñ`, la `á` o la `ü` ocupan dos. Por eso «Hamlet, príncipe de Dinamarca», con 29 letras, ocupaba 30 bytes.

Para una lista de entradas da igual. Para cortar un nombre por la mitad, no: si cortas entre los dos bytes de una `ñ`, rompes la letra. Contar letras de verdad en C++ pide una biblioteca aparte.

### 9 · Prestar un texto

En el capítulo 4 quedó pendiente para qué sirve `const &`. Aquí está:

:::{tip} Predice
Las dos funciones escriben lo mismo. ¿En qué se nota la diferencia en la memoria?
:::

```cpp
#include <print>
#include <string>

void copia(std::string obra) {
    std::println("{}", obra);
}

void prestada(const std::string& obra) {
    std::println("{}", obra);
}

int main() {
    const std::string titulo{"La vida es sueño"};
    copia(titulo);
    prestada(titulo);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-9.json","config":{"etiqueta":"const &","idea":"Fíjate en el montón cuando entra cada función.","titulo":"Copiar o prestar"}}
```

«La vida es sueño» son 17 bytes (18 en el bloque, con el cero que marca el final): no cabe en la reserva, así que vive en el montón. Al llamar a `copia`, el parámetro es un `string` **nuevo**: pide su propio bloque, copia los 17 bytes, escribe y, al terminar, lo devuelve. Al llamar a `prestada`, no se pide nada: `obra` es otro nombre para `titulo`, y `const` promete no tocarlo.

Con un texto de 17 bytes no se nota. Con el texto completo de la obra, sí. La regla de casi siempre:

- Lo pequeño (`int`, `double`, `char`, `bool`): **por valor**.
- Lo que puede ser grande (`string`, `vector`) y solo se va a leer: **por `const &`**.
- Lo que la función tiene que cambiar: **por `&`**.

::::{div}
:class: afondo
### 10 · Reservar sitio

Si sabes cuántos elementos va a haber, puedes ahorrar las mudanzas pidiendo el sitio de una vez:

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> entradas;
    entradas.reserve(5);
    entradas.push_back(120);
    entradas.push_back(95);
    entradas.push_back(140);
    entradas.push_back(80);
    entradas.push_back(110);
    std::println("{} noches, sitio para {}", entradas.size(), entradas.capacity());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-10.json","config":{"etiqueta":"reserve","idea":"El mismo programa que el apartado 2, con una línea más. Cuenta los bloques del montón.","titulo":"Sin mudanzas"}}
```

Un solo bloque, para cinco, y ninguna mudanza. `reserve` no cambia lo que hay (`size()` sigue siendo 0 tras él): solo el sitio.

### 11 · Hablarle al que se ha mudado

Las mudanzas tienen una consecuencia peligrosa. Una referencia a un elemento señala **una dirección del bloque**. Si el `vector` se muda, ¿qué señala?

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> entradas{120, 95};
    int& primera{entradas[0]};
    entradas.push_back(140);
    primera = 200;
    std::println("{}", entradas);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/05-contenedores-11.json","config":{"etiqueta":"sin aviso","idea":"Sigue la flecha de primera antes y después del push_back.","titulo":"Una referencia que se queda atrás","notas":{"6":"Pero sí ha pasado algo: primera ha escrito 200 en el bloque 1, que ya se había devuelto al montón. El vector no se entera."}}}
```

`primera` sigue señalando el bloque viejo, que ya se ha devuelto al almacén. Escribir 200 ahí no cambia el `vector`: escribe en memoria que ya no es de nadie. El programa escribe `[120, 95, 140]`, sin errores y sin avisos.

Es una **referencia colgante**: hablarle a un actor que ya se ha ido. Es comportamiento indefinido, y aquí ha salido bien de casualidad: ese bloque podría estar ya en manos de otra variable. El capítulo 11 entero va de esto.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Una lista que crece | `malloc` y `realloc`, a mano | `std::vector` | `Vec` |
| ¿Quién devuelve el bloque? | Tú, con `free` | El `vector`, al morir | El `Vec`, al morir |
| Leer fuera | Nada lo comprueba | `[ ]`: indefinido (GCC 15 sin optimizar lo comprueba); `.at()`: excepción | Siempre se comprueba: el programa se para |
| Una referencia y luego crecer | Puntero colgante, sin aviso | Referencia colgante, sin aviso | No compila (E0499) |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** En matemáticas, un vector tiene un número fijo de componentes y se suma y se multiplica por números. Un `std::vector` no hace nada de eso y además crece. Su creador, Alexander Stepanov, que diseñó la biblioteca de contenedores de C++, lamentó el nombre: lo tomó de Scheme y Lisp, y no casa con el significado matemático. Debería haberse llamado *array*. En el capítulo 13 harás un vector de verdad, con sus sumas, para el trazador de rayos.
- **La eñe.** UTF-8, la forma de guardar texto que hace que la `ñ` ocupe dos bytes, la dibujó Ken Thompson en el mantel de papel de un restaurante de Nueva Jersey, con Rob Pike delante, en septiembre de 1992. Funcionaba en su sistema operativo en una semana. Hoy la usa casi toda la web. Los dos, años después, crearon el lenguaje Go.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/capitulos/malloc","texto":"La mudanza hecha a mano: `malloc`, `realloc` y `free`, y todo lo que puede salir mal."},
{"libro":"c","ruta":"/capitulos/cadenas","texto":"Textos sin `string`: un array de `char` que acaba en un cero."},
{"libro":"rust","ruta":"/capitulos/colecciones","texto":"`Vec` y `String`, y un compilador que no deja guardar una referencia mientras crecen."},
{"libro":"haskell","ruta":"/capitulos/listas","texto":"Listas que no se cambian nunca: se hacen nuevas."},
{"libro":"python","ruta":"/capitulos/listas-a-fondo","texto":"La lista de Python, que también se muda, y que guarda de todo."}
]}
```

## La grieta

El reparto tiene, para cada actor, un nombre, una edad y un papel. Con lo que sabemos, son tres `vector`: `nombres`, `edades` y `papeles`, y el actor número 7 es la posición 7 de los tres. Basta con ordenar uno y olvidarse de los otros para que Leo pase a tener la edad de Ana y el papel de otro. ¿No se pueden juntar los datos de un actor en **una sola cosa**, que vaya siempre entera?

## Ejercicios

1. **Contar desde cero.** Con `std::vector<int> v{4, 8, 15, 16, 23, 42};`, ¿qué valen `v[0]`, `v[5]` y `v.size()`? ¿Cuál es el índice del último, en general?

2. **La mejor noche.** Escribe un programa que, con un `for` de rango, encuentre la noche con más entradas de `{120, 95, 140, 80, 110}`.

3. **Mudanzas.** Con 20 `push_back` sobre un `vector` vacío, ¿cuántas mudanzas hay y para cuántos hay sitio al final? Compruébalo con `capacity()`.

4. **Las letras.** ¿Qué devuelve `size()` para «Ana», «Íñigo» y «Mañana»? Compruébalo.

5. **¿Copia o préstamo?** Escribe `int suma(const std::vector<int>& v)`, que devuelve la suma. ¿Por qué `const &` y no por valor? ¿Y por qué no `&` a secas?

6. **Al revés.** Escribe un programa que escriba un `vector` del último al primero, con índices. Cuidado con el tipo del índice: recuerda el ejercicio 7 del capítulo 3.

::::{div}
:class: afondo
7. **La cuarta noche, optimizada.** Compila el programa del apartado 4 con `g++ -std=c++23 -Wall -Wextra -O2`. ¿Qué escribe? ¿Y con `-D_GLIBCXX_NO_ASSERTIONS` y sin `-O2`?

8. **El precio de la mudanza.** Cuenta cuántos números se copian en total, sumando todas las mudanzas, para llegar a 1 024 elementos con `push_back` desde un `vector` vacío. ¿Cuántos se copian, de media, por cada elemento?
::::

## Solucionario

1. `v[0]` es 4, `v[5]` es 42 y `v.size()` es 6. El último está en `v.size() - 1`: se empieza a contar en 0.
2. Escribe 140:

   ```text
   const std::vector<int> entradas{120, 95, 140, 80, 110};
   int mejor{entradas[0]};
   for (const int n : entradas) {
       if (n > mejor) {
           mejor = n;
       }
   }
   std::println("{}", mejor);
   ```

   (La biblioteca ya lo trae: `std::ranges::max(entradas)`, en el capítulo 20.)
3. Seis mudanzas, a sitio para 1, 2, 4, 8, 16 y 32. Al final, 20 elementos y sitio para 32.
4. 3, 7 y 7: la `Í` y la `ñ` ocupan dos bytes cada una, y la `ñ` de «Mañana», también.
5. `int suma(const std::vector<int>& v) { int s{0}; for (const int n : v) { s += n; } return s; }`. Por valor, cada llamada copiaría el `vector` entero, con su bloque. `const &` lo presta sin copiarlo; `&` a secas también, pero no admitiría un `vector` constante ni un valor suelto, y no prometería no tocarlo.
6. Un `std::size_t i` que baja hasta 0 no puede preguntar `i >= 0`: siempre es verdad, y al restar 1 a 0 da la vuelta. Una forma segura es contar hacia arriba y leer desde el final:

   ```text
   for (std::size_t i{0}; i < v.size(); ++i) {
       std::println("{}", v[v.size() - 1 - i]);
   }
   ```

   (Otra: `for (const int n : std::views::reverse(v))`, en el capítulo 20.)

::::{div}
:class: afondo
7. En los dos casos escribe `La cuarta noche: 0` y termina con código 0. El 0 no es de nadie: es lo que había en esa memoria. Otro día, con otro programa, podría ser cualquier cosa.
8. Se copian 1 + 2 + 4 + … + 512 = 1 023 números: menos de uno por elemento. Por eso `push_back` es rápido **de media**, aunque de vez en cuando toque una mudanza grande.
::::
