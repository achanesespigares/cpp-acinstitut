---
title: Algoritmos y rangos
subtitle: Las órdenes del regidor y el apuntador
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

Durante la función, el regidor no explica a los técnicos cómo hacer su trabajo. Dice «oscuro», «telón», «entra la música», y cada orden tiene un nombre que todos entienden. Nadie describe paso a paso cómo se baja un telón: se dice la palabra, y la palabra trae el procedimiento entero.

Detrás del decorado está el apuntador. No le pasa al actor el texto completo de la obra, fotocopiado: le susurra la frase siguiente justo cuando hace falta, y si la escena se corta, las frases que quedaban no llegan a decirse.

En los capítulos anteriores han ido apareciendo `std::ranges::sort`, `count_if`, `find` y `transform`, cada uno por su lado. Son órdenes de regidor: un nombre por cada tarea que se repite en todos los programas.

## La pregunta

¿Qué órdenes trae la biblioteca, cómo se les dice lo que tienen que mirar, y se pueden encadenar («los que tienen más de dos entradas, los dos primeros») sin escribir bucles ni copiar los datos a cada paso?

## La idea

Un **algoritmo** de la biblioteca es una función plantilla con nombre que recorre un rango (un `vector`, un `array`, un `string`, un `map`…) y hace una tarea: buscar, contar, ordenar, transformar, acumular. Están en `<algorithm>` y `<numeric>`, y en `std::ranges` hay 96 con GCC 15.

Casi todos aceptan dos ayudantes:

- un **comparador** o una condición: qué significa «menor» o qué se busca;
- una **proyección**: qué parte de cada elemento hay que mirar.

Y devuelven **iteradores**, posiciones dentro del rango, en lugar de copias.

Una **vista** es el apuntador: un objeto pequeño que no guarda datos, sino una receta para sacarlos de otro rango, uno a uno y cuando se le piden. Las vistas se encadenan con `|`:

```cpp
entradas | std::views::filter(mas_de_dos) | std::views::take(2)
```

## Construcción

### 1 · La proyección: mirar un campo

Tres espectadores en un `array`. ¿Quién tiene más entradas? ¿Dónde está Ana?

:::{tip} Predice
`max_element` no devuelve un número, sino una posición. ¿A qué elemento de `sala` señalará `mejor`?
:::

```cpp
#include <algorithm>
#include <array>
#include <print>
#include <string>

struct Espectador {
    std::string nombre;
    int entradas;
};

int main() {
    const std::array<Espectador, 3> sala{{{"Luis", 3}, {"Ana", 1}, {"Marta", 4}}};
    const auto mejor = std::ranges::max_element(sala, {}, &Espectador::entradas);
    std::println("{} tiene más: {}", mejor->nombre, mejor->entradas);
    const auto ana = std::ranges::find(sala, "Ana", &Espectador::nombre);
    std::println("Ana tiene {}", ana->entradas);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/20-algoritmos-1.json","config":{"etiqueta":"proyección","idea":"Los algoritmos devuelven posiciones: mejor y ana señalan dentro de sala, no copian a nadie.","titulo":"La proyección: mirar un campo"}}
```

Los tres argumentos de la línea 13 se leen así:

- `sala`: dónde buscar.
- `{}`: el comparador por defecto, `std::ranges::less`, el `<` de siempre.
- `&Espectador::entradas`: la **proyección**. Es un puntero a un campo: dice que, de cada `Espectador`, hay que mirar solo `entradas`. Sin ella, `max_element` intentaría comparar espectadores enteros con `<`, y `Espectador` no lo tiene (capítulo 18).

`mejor` no es Marta: **señala** a Marta, `sala[2]`. En un `array` o un `vector`, una posición es un puntero o algo que se porta como tal, y por eso se usa con `->`. La línea 15 busca con otra proyección, `&Espectador::nombre`: compara el nombre de cada uno con `"Ana"`.

Con la misma idea se ordena por un campo. En un `vector` de cuatro espectadores, `std::ranges::sort(sala, std::ranges::greater{}, &Espectador::entradas)` los deja de más a menos: Marta 4, Luis 3, Pepe 2 y Ana 1. Para ordenar, el `sort` tiene que mover espectadores enteros de sitio; para buscar el mayor, no mueve nada.

### 2 · Buscar en lo ordenado

En el capítulo anterior quedó pendiente la búsqueda binaria: buscar en un `vector` **ordenado** sin mirar uno por uno.

:::{tip} Predice
La fila 21 no existe. ¿Qué posición devolverá `lower_bound` para ella?
:::

```cpp
#include <algorithm>
#include <print>
#include <vector>

int main() {
    const std::vector<int> filas{10, 12, 15, 20, 23, 30};
    const auto donde = std::ranges::lower_bound(filas, 20);
    std::println("{} está en la posición {}", *donde, donde - filas.begin());
    const auto otra = std::ranges::lower_bound(filas, 21);
    std::println("21 iría en la posición {}", otra - filas.begin());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/20-algoritmos-2.json","config":{"etiqueta":"lower_bound","idea":"Un iterador es una posición dentro del vector; restar el principio da el número de casilla.","titulo":"Buscar en lo ordenado"}}
```

`lower_bound` devuelve la primera posición cuyo valor **no es menor** que el buscado. Para el 20 es la casilla 3, donde está. Para el 21 es la 4, donde está el 23: es el sitio donde habría que meter el 21 para que todo siguiera en orden. Restar `filas.begin()`, la posición del primero, convierte la posición en un número de casilla. Si solo interesa saber si está, `std::ranges::binary_search(filas, 21)` da `false`.

Por dentro, `lower_bound` mira la casilla del medio y descarta la mitad donde seguro que no está. Luego repite con la mitad que queda. Con un millón de filas bastan 20 miradas. Medido con GCC 15 y `-O2` (fuera del CI, en una máquina):

| Un millón de `int` | Tiempo por búsqueda |
|---|---|
| `std::ranges::find` en un `vector` | ~160 000 ns |
| `find` en un `std::map` (capítulo 19) | ~1 400 ns |
| `std::ranges::lower_bound` en un `vector` ordenado | ~180 ns |

El `vector` ordenado gana al `map` porque sus números están juntos en un solo bloque. La condición es que esté **ordenado**: con un `vector` desordenado, `lower_bound` compila igual y devuelve cualquier cosa. El compilador comprueba que hay un `<` (capítulo 18), no que los datos estén en orden.

### 3 · Quitar repetidos: `unique` no borra

Una lista de espectadores con nombres repetidos, para dejar uno de cada.

:::{tip} Predice
Después de la línea 9, ¿cuántos elementos tiene `nombres`?
:::

```cpp
#include <algorithm>
#include <print>
#include <string>
#include <vector>

int main() {
    std::vector<std::string> nombres{"Luis", "Ana", "Luis", "Marta", "Ana"};
    std::ranges::sort(nombres);
    const auto fin = std::ranges::unique(nombres).begin();
    nombres.erase(fin, nombres.end());
    std::println("{}", nombres);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/20-algoritmos-3.json","config":{"etiqueta":"unique","idea":"unique junta los distintos al principio pero no cambia el tamaño: el que borra es erase.","titulo":"Quitar repetidos: unique no borra"}}
```

`unique` solo quita los repetidos **seguidos**, y por eso va después de `sort`. Pero no borra: un algoritmo recibe un rango y no puede cambiar el tamaño del contenedor, porque ni siquiera sabe que hay un contenedor. Lo que hace es correr los distintos hacia el principio y decir dónde acaban. Tras la línea 9, `nombres` sigue teniendo 5 elementos: `"Ana"`, `"Luis"`, `"Marta"` y, detrás, dos restos (uno vale `"Luis"` y otro se ha quedado vacío al mover su texto). `fin` señala al primer resto, y `erase` los borra de verdad.

Para quitar por una condición hay un atajo desde C++20, que borra de una vez: `std::erase_if(v, condicion)`. Con `{1, 2, 3, 4, 5, 6}` y «es par», deja `{1, 3, 5}`.

### 4 · Una vista: el apuntador

Ahora, los dos primeros espectadores con más de dos entradas, sin copiar nada.

:::{tip} Predice
La lista tiene seis números. ¿A cuántos de ellos llegará a preguntar `mas_de_dos`?
:::

```cpp
#include <print>
#include <ranges>
#include <vector>

int main() {
    const std::vector<int> entradas{1, 4, 2, 5, 3, 6};
    const auto mas_de_dos = [](int x) { return x > 2; };
    for (const int n : entradas | std::views::filter(mas_de_dos) | std::views::take(2)) {
        std::println("{}", n);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/20-algoritmos-4.json","config":{"etiqueta":"pereza","idea":"La vista pregunta a la lambda solo cuando el bucle pide el siguiente: el 6 nunca llega a mirarse.","titulo":"Una vista: el apuntador"}}
```

El visualizador enseña el orden real de las cosas. La lambda no se llama seis veces al principio: se llama cuando el bucle pide un elemento. Pregunta por el 1 (no) y por el 4 (sí), y el bucle escribe 4. Pregunta por el 2 y por el 5, y el bucle escribe 5. Para avanzar, la vista todavía pregunta por el 3; entonces `take(2)` ve que ya ha dado dos y el bucle termina. El 6 no se mira nunca, y en el montón no aparece ningún bloque nuevo: nada se ha copiado.

Eso es ser **perezoso**: no hacer el trabajo hasta que alguien lo pide, y no hacer el que nadie pide. Algunas vistas útiles:

| Vista | Qué da |
|---|---|
| `std::views::filter(f)` | Los elementos que cumplen `f` |
| `std::views::transform(f)` | `f` de cada elemento |
| `std::views::take(n)`, `drop(n)` | Los `n` primeros, o todos menos ellos |
| `std::views::reverse` | Del último al primero |
| `std::views::iota(1, 6)` | 1, 2, 3, 4, 5, sin guardarlos en ninguna parte |
| `std::views::enumerate(v)` (C++23) | Parejas (posición, elemento) |
| `std::views::zip(a, b)` (C++23) | Parejas con un elemento de cada rango |

### 5 · Guardar el resultado y plegar

Cuando sí hace falta guardar lo que da una vista, `std::ranges::to` (C++23) lo copia a un contenedor. Y `fold_left` (C++23) pliega un rango en un solo valor, por ejemplo sumándolo.

:::{tip} Predice
`grandes` va a tener cuatro elementos. ¿Cuántas veces se llamará a la lambda?
:::

```cpp
#include <algorithm>
#include <print>
#include <ranges>
#include <vector>

int main() {
    const std::vector<int> entradas{1, 4, 2, 5, 3, 6};
    const auto grandes = entradas | std::views::filter([](int x) { return x > 2; }) | std::ranges::to<std::vector>();
    const int total = std::ranges::fold_left(grandes, 0, std::plus{});
    std::println("{} suman {}", grandes, total);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/20-algoritmos-5.json","config":{"etiqueta":"to","idea":"to recorre la vista dos veces: una para contar y pedir el bloque justo, otra para copiar.","titulo":"Guardar el resultado y plegar"}}
```

La lambda se llama **diez** veces, no seis. `to` construye el `vector` con el constructor `from_range` de C++23, y ese constructor recorre la vista dos veces. La primera vez solo cuenta (seis preguntas, cuatro síes) y pide al montón un bloque para cuatro `int` exactos, 16 bytes, sin mudanzas. La segunda vez copia. Empieza directamente en el 4, porque la vista `filter` se guarda dónde estaba su primer elemento después de buscarlo una vez, y por eso solo hacen falta cuatro preguntas más.

`fold_left(grandes, 0, std::plus{})` parte de 0 y va sumando: 0 + 4 + 5 + 3 + 6 = 18. Con `std::multiplies{}` y 1 multiplicaría. `std::accumulate`, de `<numeric>`, hace lo mismo desde C++98.

### 6 · El catálogo

No hace falta aprenderse los 96. Basta saber qué familias hay, para sospechar que existe el que hace falta antes de escribir un bucle:

| Familia | Algunos algoritmos |
|---|---|
| Buscar | `find`, `find_if`, `contains` (C++23), `lower_bound`, `binary_search` |
| Contar y comprobar | `count`, `count_if`, `all_of`, `any_of`, `none_of` |
| Mínimo y máximo | `min`, `max`, `min_element`, `max_element`, `minmax_element` |
| Ordenar | `sort`, `stable_sort`, `partial_sort`, `nth_element` |
| Cambiar | `transform`, `replace`, `reverse`, `unique`, `remove`, `fill` |
| Plegar | `fold_left` (C++23); `accumulate`, en `<numeric>` |

Un bucle escrito a mano dice **cómo** se hace. Un algoritmo dice **qué** se hace, y el nombre ya lo explica a quien lea el programa.

::::{div}
:class: afondo

### 7 · Los algoritmos de antes: dos iteradores

Antes de C++20, los algoritmos recibían dos iteradores en lugar de un rango: `std::sort(v.begin(), v.end())`. Aún funcionan, y se ven en mucho código. Pero nada obliga a que los dos iteradores sean del mismo contenedor. `std::find(a.begin(), b.end(), 9)`, con `a` y `b` dos vectores distintos, compila sin un solo aviso con `-Wall -Wextra`, y recorre memoria que no es de nadie.

Los algoritmos de `std::ranges` reciben el rango entero y evitan ese error. También vigilan otro: buscar en un contenedor **temporal**, que muere al acabar la línea:

```cpp
std::vector<int> filas();   // devuelve un vector nuevo cada vez

const auto donde = std::ranges::find(filas(), 12);
return *donde;
```

Aquí `find` no devuelve un iterador, sino un `std::ranges::dangling`, un tipo vacío que no se puede usar para nada. GCC 15 se niega a compilar: *no match for 'operator\*' (operand type is 'const std::ranges::dangling')*. Es la referencia colgada del capítulo 11, detenida al compilar.

### 8 · Una vista no es dueña

Una vista sobre un `vector` guarda dónde está el `vector`, no sus datos. Si el `vector` muere, la vista cuelga:

```cpp
auto grandes() {
    const std::vector<int> v{1, 4, 2, 5};
    return v | std::views::filter([](int x) { return x > 2; });
}
```

Compila sin avisos. Al recorrer `grandes()` en `main`, la vista busca un `v` que ya ha desaparecido, y AddressSanitizer lo detecta: *stack-use-after-return*. Hay dos arreglos. Uno es devolver el `vector` y filtrarlo donde se use. El otro es darle la propiedad a la vista: con `std::move(v) | std::views::filter(…)` (y `v` sin `const`), la vista se queda con el `vector` dentro y lo destruye al morir ella (capítulo 9). Es la misma regla del capítulo 11: lo prestado tiene que vivir más que quien lo usa.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Ordenar y buscar | `qsort` y `bsearch`, con punteros `void*` y una función de comparar | `std::ranges::sort`, `lower_bound`, `binary_search` | `v.sort()`, `binary_search` (da `Ok(3)` o `Err(4)`) |
| Quitar repetidos seguidos | A mano | `unique` y luego `erase` | `v.dedup()`, que sí borra |
| Cadenas perezosas | — | Vistas con `\|`: `filter`, `take`… | Iteradores: `.iter().filter(…).take(2)` |
| Guardar el resultado | — | `std::ranges::to<std::vector>()` | `.collect()` |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** Encadenar vistas es **componer funciones**: `x | f | g` es g(f(x)), escrito en el orden en que ocurre, de izquierda a derecha. Y la búsqueda binaria es el **método de la bisección** con el que se buscan las raíces de una función continua: si en un extremo es negativa y en el otro positiva, por el teorema de Bolzano hay una raíz en medio; se mira el punto medio y se descarta la mitad que no la tiene. Cada paso divide el intervalo entre dos, y por eso un millón de casillas se reduce a una en log₂ 1 000 000 ≈ 20 pasos.
- **Historia.** Los algoritmos genéricos son de la STL de Stepanov (capítulo 17). Los rangos vienen de range-v3, una biblioteca de Eric Niebler. Pasaron por una propuesta de 2014 (N4128) y una especificación técnica, publicada en 2017, y la versión final, P0896R4 («The One Ranges Proposal»), entró en el borrador de C++20 en noviembre de 2018. Entró incompleta a propósito: C++20 traía más de cien algoritmos pero solo 17 adaptadores y vistas, y faltaba `ranges::to`, que llegó en C++23 junto con `enumerate`, `zip` y `fold_left`.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"haskell","ruta":"/capitulos/pereza","texto":"En Haskell, la pereza no es una vista: todo el lenguaje la tiene, y una lista puede ser infinita."},
{"libro":"python","ruta":"/capitulos/comprensiones","texto":"En Python, una comprensión entre paréntesis es un generador: tan perezoso como una vista."},
{"libro":"rust","ruta":"/capitulos/closures","texto":"En Rust, los cierres van en cadenas de iteradores perezosos: `.iter().filter(…).map(…).collect()`."}
]}
```

## La grieta

Todo lo de este capítulo ocurre **al ejecutar**: ordenar, buscar o sumar las entradas cuesta tiempo cada vez que el programa arranca. Pero hay cálculos cuyos datos se conocen al escribir el programa: el tamaño de una tabla, los primeros números primos, el precio de una butaca con el IVA. ¿Puede el compilador hacer esas cuentas una vez, al compilar, y dejar escrito el resultado?

## Ejercicios

1. **El de menos.** Con el `array` `sala` de la sección 1, escribe la línea que encuentra al espectador con menos entradas y escribe su nombre.

2. **¿Qué posición?** Con `filas{10, 12, 15, 20, 23, 30}`, ¿qué devuelven `lower_bound(filas, 5) - filas.begin()` y `lower_bound(filas, 40) - filas.begin()`? ¿Se puede leer `*` en el segundo caso?

3. **Sin ordenar.** Con `std::vector<int> v{3, 1, 3, 2, 1}`, ¿qué deja `unique` seguido de `erase`, sin ordenar antes?

4. **Contar sin bucle.** Escribe con un algoritmo cuántos números de `{1, 4, 2, 5, 3, 6}` son pares.

5. **La cadena.** Escribe un `for` sobre una vista que dé el doble de los tres primeros números mayores que 2 de `{1, 4, 2, 5, 3, 6}`. ¿Qué escribe?

6. **¿Cuántas preguntas?** En la sección 4, con `take(1)` en lugar de `take(2)`, ¿cuántas veces se llama a `mas_de_dos`?

::::{div}
:class: afondo
7. **Mezclar iteradores.** ¿Por qué `std::ranges::find(a, 9)` no puede cometer el error de `std::find(a.begin(), b.end(), 9)`?

8. **¿Cuelga?** ¿Cuelga esta vista? ¿Por qué?

   ```cpp
   const std::vector<int> v{1, 4, 2, 5};
   auto vista = v | std::views::filter([](int x) { return x > 2; });
   for (const int n : vista) {
       std::println("{}", n);
   }
   ```
::::

## Solucionario

1. `std::println("{}", std::ranges::min_element(sala, {}, &Espectador::entradas)->nombre);` escribe `Ana`.
2. 0 (el 5 iría delante de todo) y 6: la posición de «después del último», `filas.end()`. No se puede leer con `*`: no hay ningún elemento allí. Antes de leer, se compara con `filas.end()`.
3. `{3, 1, 3, 2, 1}`: no hay repetidos seguidos, así que no cambia nada. Por eso se ordena antes.
4. `std::ranges::count_if(v, [](int x) { return x % 2 == 0; })` da 3.
5. `for (const int n : v | std::views::filter([](int x) { return x > 2; }) | std::views::take(3) | std::views::transform([](int x) { return x * 2; }))` escribe 8, 10 y 6.
6. Cuatro: el 1 y el 4 para dar el primero, y después el 2 y el 5. Al avanzar, `take` primero mueve la vista de debajo, que busca el siguiente que cumpla, y solo después cuenta que ya ha dado uno. Es la misma razón por la que, con `take(2)`, se pregunta por el 3.

::::{div}
:class: afondo
7. Porque recibe el rango entero, `a`, y saca de él los dos extremos. Ya no hay dos iteradores que puedan venir de contenedores distintos.
8. No cuelga: `v` y `vista` viven en el mismo bloque y `v` se creó antes, así que muere después. La vista solo cuelga si sale de donde vive el contenedor, como en la sección 8.
::::
