---
title: Contenedores
subtitle: El libro de reservas, la lista de la puerta y los casilleros
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

En la taquilla del teatro hay un **libro de reservas** ordenado por nombre. Para saber cuántas entradas tiene Luis, la taquillera no lee el libro entero: lo abre por la L. En la puerta, el portero lleva la **lista de invitados**: cada nombre aparece una sola vez, y le basta con saber si alguien está o no. Y en el pasillo de los camerinos están los **casilleros del correo**: una regla convierte el nombre de cada actor en un número de casillero, y el cartero va directo al suyo, sin mirar los demás.

Hasta ahora, este libro lo ha guardado todo en un `vector`. Para un reparto de diez nombres basta. Pero con diez mil espectadores, la pregunta «¿cuántas entradas tiene Luis?» obliga a mirarlos uno por uno, y la pregunta «¿cuántas tiene cada uno?» obliga a llevar una lista de parejas y recorrerla entera cada vez que alguien compra.

## La pregunta

¿Qué otras formas de guardar datos trae la biblioteca? ¿Cómo están hechas por dentro, en la memoria? ¿Y cuál conviene para cada pregunta?

## La idea

La biblioteca trae, además de `vector`, dos familias de contenedores **asociativos**: no se pregunta «¿qué hay en la posición 3?», sino «¿qué hay con la clave `"Luis"`?».

- `std::map<K, V>` guarda parejas **clave → valor**, siempre ordenadas por la clave. Es el libro de reservas. `std::set<K>` guarda solo claves, sin repetir y en orden: la lista de la puerta. Por dentro, los dos son un **árbol** de nodos en el montón. Buscar es bajar por el árbol eligiendo izquierda o derecha, y con un millón de claves bastan unos 20 pasos.
- `std::unordered_map<K, V>` y `std::unordered_set<K>` no guardan ningún orden. Una función, el **hash**, convierte cada clave en un número, y ese número dice en qué **cubeta** va. Son los casilleros: para buscar se calcula el número y se va directo.

Los dos piden algo a la clave. El árbol tiene que poder compararla con `<`. Los casilleros necesitan calcular su hash y compararla con `==`.

## Construcción

### 1 · Un `map`: el libro de reservas

Tres ventas: dos entradas para Luis, una para Ana y otra más para Luis.

:::{tip} Predice
Luis compra primero. ¿En qué orden saldrán los nombres al recorrer el `map`?
:::

```cpp
#include <map>
#include <print>
#include <string>

int main() {
    std::map<std::string, int> entradas;
    entradas["Luis"] += 2;
    entradas["Ana"] += 1;
    entradas["Luis"] += 1;
    for (const auto& [nombre, n] : entradas) {
        std::println("{}: {}", nombre, n);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/19-asociativos-1.json","config":{"etiqueta":"map","idea":"Cada pareja vive en su propio nodo del montón, y el map los recorre por orden de clave, no de llegada.","titulo":"Un map: el libro de reservas"}}
```

Tres cosas se ven en el visualizador:

- **`entradas["Luis"]` sirve para todo.** Si `"Luis"` ya está, da su número. Si no está, lo **crea** con el valor por defecto, que en un `int` es 0, y luego el `+= 2` le suma. Por eso la línea 7 crea la pareja y la deja en 2 de una vez.
- **Cada pareja es un nodo, con su propio bloque del montón.** El bloque de `"Luis"` ocupa 72 bytes. Lleva la clave (un `std::string`, 32 bytes), el número (4) y la maquinaria del árbol: un color y tres direcciones, la del padre y las de los nodos que cuelgan a su izquierda y a su derecha. Un `vector` guarda sus elementos juntos en un solo bloque; un `map` los reparte en tantos bloques como parejas.
- **El orden es el de la clave, no el de llegada.** Ana llegó después y sale antes, porque `"Ana" < "Luis"`.

El bucle de la línea 10 usa **enlaces estructurados**: `const auto& [nombre, n]` pone dos nombres a las dos mitades de cada pareja. Los dos son referencias que señalan dentro del nodo; no se copia nada.

### 2 · El cepo de `[ ]`

Que `[]` cree lo que no encuentra es cómodo para contar, y es una trampa para preguntar.

:::{tip} Predice
¿Cuántos espectadores escriben las líneas 12 y 16?
:::

```cpp
#include <map>
#include <print>
#include <string>

int main() {
    std::map<std::string, int> entradas;
    entradas["Ana"] = 1;
    entradas["Luis"] = 3;
    if (entradas["Pepe"] > 0) {
        std::println("Pepe tiene entradas");
    }
    std::println("{} espectadores", entradas.size());
    if (entradas.contains("Marta")) {
        std::println("Marta tiene entradas");
    }
    std::println("{} espectadores", entradas.size());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/19-asociativos-2.json","config":{"etiqueta":"[ ] crea","idea":"Preguntar por Pepe con [ ] le crea una reserva vacía; contains pregunta sin tocar nada.","titulo":"El cepo de [ ]"}}
```

La línea 9 solo quería mirar, y ha apuntado a Pepe con 0 entradas: el `map` pasa de 2 a 3 espectadores y gana un nodo. De paso, el árbol se reorganiza y cambia de raíz; el apartado 6 cuenta por qué. La línea 13 pregunta por Marta con `contains`, que mira sin cambiar nada, y el tamaño sigue en 3.

Hay cuatro formas de leer una clave, y cada una se porta distinto cuando la clave no está:

| Forma | Si la clave no está | Para qué |
|---|---|---|
| `entradas["Pepe"]` | La crea con el valor por defecto | Contar o apuntar |
| `entradas.at("Pepe")` | Lanza `std::out_of_range` (capítulo 15) | Leer algo que tiene que estar |
| `entradas.contains("Pepe")` | Da `false` (desde C++20) | Saber si está |
| `entradas.find("Pepe")` | Da `entradas.end()` | Saber si está y, si está, usarla |

`find` devuelve un **iterador**: una posición dentro del contenedor, que con `->first` da la clave y con `->second` el valor. Si no encuentra nada, devuelve `end()`, la posición de «después del último»:

```cpp
const auto donde = entradas.find("Luis");
if (donde != entradas.end()) {
    std::println("Luis tiene {}", donde->second);
}
```

Un `[]` tampoco funciona sobre un `map` constante, porque podría tener que escribir. Si una función recibe `const std::map<…>&`, el compilador obliga a usar `at`, `contains` o `find`.

### 3 · Un `set`: la lista de la puerta

Un `set` es un `map` sin valores: solo claves, cada una una vez.

:::{tip} Predice
La línea 9 intenta apuntar a Luis por segunda vez. ¿Cuántos nombres tendrá la lista al final?
:::

```cpp
#include <print>
#include <set>
#include <string>

int main() {
    std::set<std::string> invitados;
    invitados.insert("Luis");
    invitados.insert("Ana");
    const bool nuevo = invitados.insert("Luis").second;
    std::println("¿Luis es nuevo? {}", nuevo);
    invitados.insert("Marta");
    std::println("{}", invitados);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/19-asociativos-3.json","config":{"etiqueta":"set","idea":"El segundo Luis no entra: el set ya lo tiene, y no pide ningún bloque nuevo.","titulo":"Un set: la lista de la puerta"}}
```

`insert` devuelve una pareja: dónde está el elemento (un iterador) y si acaba de entrar (`.second`). El segundo Luis no entra: no hay nodo nuevo en el montón y `nuevo` vale `false`. Al final hay tres nombres, ordenados, y `println` sabe escribir el `set` entero: `{"Ana", "Luis", "Marta"}`.

Quitar los repetidos de una lista es la tarea típica de un `set`: se meten todos y se cuentan los que quedan.

### 4 · Un `unordered_map`: los casilleros

El mismo libro de reservas, ahora en casilleros.

:::{tip} Predice
Entran Luis, Ana y Marta, en ese orden. ¿En qué orden saldrán?
:::

```cpp
#include <print>
#include <string>
#include <unordered_map>

int main() {
    std::unordered_map<std::string, int> entradas;
    entradas["Luis"] = 2;
    entradas["Ana"] = 1;
    entradas["Marta"] = 4;
    for (const auto& [nombre, n] : entradas) {
        std::println("{}: {}", nombre, n);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/19-asociativos-4.json","config":{"etiqueta":"hash","idea":"El hash de cada nombre elige una de las 13 cubetas; el orden de salida no es el alfabético ni el de llegada.","titulo":"Un unordered_map: los casilleros"}}
```

Esta vez no había manera de predecirlo: salen Marta, Ana y Luis. El visualizador enseña por qué:

- Con la primera pareja, el `unordered_map` pide al montón un array de **13 cubetas**, de 8 bytes cada una: 104 bytes.
- Para cada nombre se calcula su hash, un número de 64 bits sacado de las letras, y la cubeta es el resto de dividirlo entre 13. `"Luis"` cae en la 4, `"Ana"` en la 10 y `"Marta"` en la 8.
- Los nodos (56 bytes: la dirección del siguiente, la pareja y el hash ya calculado) forman una sola fila encadenada, y cada cubeta señala dónde empiezan los suyos. (Para ser exactos, la cubeta guarda la dirección del nodo de justo antes, que es lo que hace falta para meter o quitar uno; el visualizador enseña ya el primero de la cubeta.) Recorrer el `unordered_map` es seguir esa fila. Si la cubeta de un nodo nuevo está vacía, GCC pone el nodo al principio de la fila; si no, junto a los de su cubeta. Por eso estos tres salen al revés de como entraron.

Buscar `"Ana"` es calcular su hash, ir a la cubeta 10 y mirar los pocos nodos que haya allí. No importa cuántos nombres tenga el contenedor. Para que las cubetas sigan casi vacías, el contenedor vigila la **carga**: elementos entre cubetas. Cuando pasaría de 1, pide un array mayor y vuelve a repartir todos los nodos. Con GCC 15, un `unordered_map<int, int>` pasa de 13 a 29 cubetas al meter el elemento 14, y luego a 59, 127, 257, 541…

### 5 · Elegir

La pregunta que se le va a hacer a los datos elige el contenedor:

| Pregunta | Contenedor |
|---|---|
| ¿Qué hay en la posición *i*? Recorrer en el orden en que llegaron | `std::vector` |
| ¿Qué valor tiene esta clave? Recorrer **por orden** de clave | `std::map` |
| ¿Qué valor tiene esta clave? El orden da igual | `std::unordered_map` |
| ¿Está o no está? Sin repetidos, en orden | `std::set` |
| ¿Está o no está? Sin repetidos, el orden da igual | `std::unordered_set` |

Y el coste de buscar una clave, medido con GCC 15 y `-O2` en claves `int` (fuera del CI, en una máquina; los números exactos cambian de una a otra, las proporciones no):

| Elementos | `vector` (`ranges::find`) | `map` (`find`) | `unordered_map` (`find`) |
|---|---|---|---|
| 1 000 | ~170 ns | ~60 ns | ~3 ns |
| 100 000 | ~16 000 ns | ~400 ns | ~17 ns |
| 1 000 000 | ~200 000 ns | ~1 400 ns | ~27 ns |

Con mil veces más datos, el `vector` tarda unas mil veces más: lo recorre. El `map` tarda unas 25 veces más, en vez de las 2 que pediría el paso de 10 a 20 niveles. La diferencia la ponen sus nodos, repartidos por el montón: cada salto de nivel puede ser una visita lenta a la memoria. El `unordered_map` es el que menos cambia: no da más pasos, pero también tiene los nodos repartidos por la memoria.

Aun así, el `vector` no está de más. Con pocos elementos, recorrer un bloque seguido es muy rápido. Y si los datos se cargan una vez y luego solo se consultan, un `vector` ordenado con búsqueda binaria (`std::ranges::lower_bound`, en el capítulo siguiente) gasta menos memoria que un `map` y es igual de rápido o más.

::::{div}
:class: afondo

### 6 · El árbol por dentro

Un `set<int>` con las filas 1, 2, 3, 4 y 5, metidas en orden:

```cpp
#include <print>
#include <set>

int main() {
    std::set<int> filas;
    for (int i = 1; i <= 5; i++) {
        filas.insert(i);
    }
    std::println("{}", filas);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/19-asociativos-5.json","config":{"etiqueta":"rojo-negro","idea":"Al meter el 3, la raíz cambia de nodo: el árbol gira para no convertirse en una fila.","titulo":"El árbol se reequilibra"}}
```

Es un **árbol binario de búsqueda**: en cada nodo, lo que cuelga a la izquierda es menor y lo que cuelga a la derecha es mayor. Buscar el 4 es empezar en la raíz y elegir lado en cada nodo.

Si los números llegan en orden y nadie hace nada, cada uno cuelga a la derecha del anterior. El árbol se convierte en una fila de cinco, y buscar vuelve a ser mirar uno por uno. El de la biblioteca es un árbol **rojo-negro**. Cada nodo lleva un color, y unas pocas reglas (la raíz es negra, un nodo rojo no tiene hijos rojos y todos los caminos hacia abajo cruzan los mismos negros) obligan a **girar** nodos cuando el árbol se tuerce. En el visualizador, al meter el 3 la raíz deja de ser el 1 y pasa a ser el 2. Gracias a esas reglas, un árbol rojo-negro con *n* nodos nunca pasa de 2·log₂(*n* + 1) niveles: como mucho unos 40 para un millón de claves.

### 7 · Claves propias

Un `map` cuya clave es un `Color` necesita comparar colores con `<`. Sin ese operador, `std::map<Color, int>` no protesta al declararse: protesta al usarse. El mensaje de GCC 15 ocupa 66 líneas, y el error está dentro de la biblioteca: *no match for 'operator<' (operand types are 'const Color' and 'const Color')*. Es lo que el capítulo 18 llamaba un papel sin requisitos en la cabecera.

Con el `<=>` del capítulo 13 basta. Un `unordered_map` pide más: `==` y un hash. Sin hash, son 81 líneas, con errores como *use of deleted function* y, dentro de la biblioteca, *static assertion failed: hash function must be copy constructible*. La biblioteca trae hash para los números, los `string` y los punteros, y para un tipo propio se escribe una especialización de `std::hash`:

```cpp
struct Color {
    int rojo;
    int verde;
    int azul;
    auto operator<=>(const Color&) const = default;
};

template <>
struct std::hash<Color> {
    std::size_t operator()(const Color& c) const {
        return std::hash<int>{}(c.rojo * 65536 + c.verde * 256 + c.azul);
    }
};
```

Con esto, `std::map<Color, int>` y `std::unordered_map<Color, int>` funcionan los dos. Un hash tiene que dar siempre lo mismo para dos claves iguales. No hace falta que dé números distintos para claves distintas, pero cuantos más choques haya, más se llenan algunas cubetas y más se parece buscar a mirar uno por uno.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Parejas ordenadas por clave | Nada en la biblioteca estándar (POSIX tiene `tsearch`) | `std::map` (árbol rojo-negro) | `BTreeMap` (árbol B) |
| Tabla hash | Nada en la biblioteca estándar (POSIX tiene `hsearch`) | `std::unordered_map` | `HashMap` |
| Conjuntos | — | `std::set`, `std::unordered_set` | `BTreeSet`, `HashSet` |
| Leer una clave que no está | — | `[]` la crea; `at` lanza; `find` da `end()` | `[]` para el programa (*panic*); `get` da `None` |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** Un `map` es una **función** con dominio finito: a cada clave le corresponde un valor, y una clave no puede tener dos (para eso existe `std::multimap`). Un `set` es un conjunto, aunque en matemáticas los elementos no tienen orden y en `std::set` sí. Las cubetas son **aritmética modular**: la cubeta es el resto de dividir el hash entre el número de cubetas, y GCC elige números primos (13, 29, 59, 127…). Al repartir por el resto de dividir entre un primo, las claves que comparten un patrón (todas pares, por ejemplo) no caen siempre en las mismas cubetas.
- **Historia.** La idea del hash se suele atribuir a Hans Peter Luhn, ingeniero de IBM, que en enero de 1953 propuso en un memorando interno repartir la información en «cubetas» para buscar más deprisa, con los elementos de cada cubeta encadenados: la fila de nodos que se ve en el visualizador. El árbol llegó dos décadas después. Rudolf Bayer publicó en 1972 el «árbol B binario simétrico», y en 1978 Leonidas Guibas y Robert Sedgewick sacaron de él el árbol rojo-negro. Del color se cuentan dos versiones: que el rojo era el que mejor imprimía la impresora láser en color que tenían en Xerox PARC, o que eran los bolígrafos que tenían a mano para dibujar los árboles. `std::map` y `std::set` vienen de la STL de Stepanov (capítulo 17); los `unordered_` llegaron con C++11.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/colecciones","texto":"En Rust, `HashMap` y `BTreeMap`; leer una clave que no está con `get` da un `Option`, no crea nada."},
{"libro":"go","ruta":"/capitulos/mapas","texto":"En Go, los `map` son tablas hash, y leer una clave que no está da el valor cero sin crearla."},
{"libro":"haskell","ruta":"/capitulos/map-set","texto":"En Haskell, `Data.Map` es un árbol equilibrado que nunca cambia: insertar da un árbol nuevo."}
]}
```

## La grieta

En estos capítulos han ido apareciendo `std::ranges::sort`, `count_if`, `find` y `transform`, cada uno por su lado. La biblioteca tiene más de cien algoritmos así. ¿Cómo se encuentra el que hace falta? ¿Y se pueden encadenar, por ejemplo «los espectadores con más de dos entradas, ordenados y sin repetir», sin escribir un bucle ni copiar los datos a cada paso?

## Ejercicios

1. **¿En qué orden?** Un `std::map<std::string, int>` recibe `"Marta"`, `"Ana"` y `"Luis"`, en ese orden. ¿Qué escribe un `for` que lo recorre? ¿Y si fuera un `std::unordered_map`?

2. **El cepo.** ¿Cuánto vale `entradas.size()` al final?

   ```cpp
   std::map<std::string, int> entradas;
   entradas["Ana"] = 2;
   if (entradas["Luis"] == 0) {
       std::println("Luis no tiene");
   }
   const int pepe = entradas["Pepe"];
   ```

3. **Contar palabras.** Con un `std::map<std::string, int>`, cuenta cuántas veces aparece cada palabra de `{"a", "b", "a", "c", "b", "a"}` y escribe el resultado con `println`.

4. **Sin repetidos.** Dado un `std::vector<std::string>` con los nombres de los que han comprado una entrada (algunos varias veces), escribe cuántas personas distintas han comprado.

5. **¿Cuál elegirías?** Para cada caso, un contenedor:
   1. Las notas de un examen, para sacar la media.
   2. El precio de cada butaca, buscado por código (`"A12"`), y una lista de precios por orden de código.
   3. Los DNI ya registrados, para rechazar uno repetido.

6. **Mirar sin tocar.** Escribe `int cuantas(const std::map<std::string, int>& m, const std::string& nombre)`, que devuelva las entradas de `nombre` o 0 si no está. ¿Por qué no se puede usar `m[nombre]`?

::::{div}
:class: afondo
7. **El árbol que se tuerce.** Si se metieran 1, 2, 3, 4 y 5 en un árbol de búsqueda que nunca gira, ¿qué altura tendría? ¿Cuántos niveles, como mucho, tiene un árbol rojo-negro de 1 000 000 nodos?

8. **Un hash para `Color`.** ¿Cumple su obligación este hash? ¿Qué le pasaría al `unordered_map`?

   ```cpp
   std::size_t operator()(const Color& c) const {
       return 7;
   }
   ```
::::

## Solucionario

1. `Ana`, `Luis`, `Marta`: un `map` siempre recorre por orden de clave. Con un `unordered_map`, el orden depende de los hash, del número de cubetas y del orden en que entraron los nombres: con GCC 15 sale `Luis`, `Ana`, `Marta`, pero no se puede contar con ningún orden.
2. 3. `entradas["Luis"]` crea a Luis con 0 (y escribe «Luis no tiene»), y `entradas["Pepe"]` crea a Pepe.
3. `std::map<std::string, int> f; for (const std::string p : {"a", "b", "a", "c", "b", "a"}) { f[p]++; } std::println("{}", f);` escribe `{"a": 3, "b": 2, "c": 1}`. Aquí el cepo de `[]` es justo lo que hace falta: la primera vez crea la palabra con 0.
4. `const std::set<std::string> distintos(nombres.begin(), nombres.end()); std::println("{}", distintos.size());`. Con un `unordered_set` también vale.
5. Un `vector` (solo se recorren). Un `map` (se busca por clave y se quiere el orden). Un `unordered_set` (solo importa si está), o un `set` si además se quieren en orden.
6. `const auto donde = m.find(nombre); return donde == m.end() ? 0 : donde->second;` (o `m.contains(nombre) ? m.at(nombre) : 0`, que busca dos veces). `m[nombre]` no compila: `m` es `const`, y `[]` podría tener que crear la clave.

::::{div}
:class: afondo
7. Cinco niveles: una fila, con cada número colgando a la derecha del anterior. Un rojo-negro de un millón de nodos tiene como mucho 2·log₂(1 000 001) ≈ 40 niveles; uno perfectamente equilibrado tendría 20.
8. Sí la cumple: dos colores iguales dan el mismo hash. Pero todos los colores caen en la misma cubeta, la fila de esa cubeta lo contiene todo y buscar un color es mirarlos uno por uno, como en un `vector` sin orden. El programa funciona, pero se pierde todo lo que el `unordered_map` gana.
::::
