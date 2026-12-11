---
title: "Lo que puede faltar: optional y variant"
subtitle: El papel que puede quedarse sin actor
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

En el reparto de una obra hay papeles que pueden quedarse vacíos. El suplente de esta noche, por ejemplo: a lo mejor hay uno, a lo mejor no. El regidor no apunta «suplente: nadie» como si «nadie» fuera un actor. Deja la casilla **en blanco**, y quien la lee sabe que tiene que mirar antes de llamar a nadie.

Hasta ahora, cuando algo podía faltar, se ha usado un valor especial: `nullptr` para el puntero que no señala nada, `-1` para «no encontrado», el negro para «sin color». Funciona mientras todo el mundo recuerde la convención. Pero el compilador no la conoce: un `-1` se suma, se imprime y se usa como índice sin una queja.

## La pregunta

¿Cómo se dice en C++ «aquí puede no haber nada» de forma que el compilador lo sepa, y que no se pueda usar el valor sin mirar antes si está? ¿Y cómo se dice «aquí hay una cosa **o** la otra»?

## La idea

`std::optional<T>` es una caja con sitio para **un** `T` y una marca que dice si está lleno. Vacío, no hay ningún `T` dentro: no es un `T` con un valor raro, es que no hay. Para sacar el valor hay que pedirlo, y lo natural es mirar antes.

`std::variant<A, B>` es la misma idea con más de una posibilidad: una caja con sitio para un `A` **o** para un `B`, nunca los dos, y una marca que dice cuál vive dentro.

Los dos están en la biblioteca desde C++17. Ninguno usa el montón: la caja es una variable normal, del tamaño de lo que guarda más la marca.

## Construcción

### 1 · Buscar sin `-1`

Una función que busca a un actor en el reparto y devuelve su puesto. Si no está, no hay puesto que devolver:

:::{tip} Predice
`buscar` devuelve `i` en un sitio y `std::nullopt` en otro. ¿Qué tipo tiene que tener lo que devuelve para que valgan las dos cosas?
:::

```cpp
#include <optional>
#include <print>
#include <string>
#include <vector>

std::optional<std::size_t> buscar(const std::vector<std::string>& reparto, const std::string& nombre) {
    for (std::size_t i = 0; i < reparto.size(); ++i) {
        if (reparto[i] == nombre) {
            return i;
        }
    }
    return std::nullopt;
}

int main() {
    const std::vector<std::string> reparto{"Ana", "Luis", "Marta"};
    const std::optional<std::size_t> luis = buscar(reparto, "Luis");
    const std::optional<std::size_t> pepe = buscar(reparto, "Pepe");
    if (luis) {
        std::println("Luis está en el puesto {}", *luis);
    }
    if (!pepe) {
        std::println("Pepe no está en el reparto");
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/14-opcional-1.json","config":{"etiqueta":"optional","idea":"Mira la pila al final: luis guarda un 1 y pepe está vacío, con su marca a 0.","titulo":"Buscar sin -1"}}
```

Tres cosas nuevas, todas cortas:

- `return i;` mete el puesto en la caja: el `std::size_t` se convierte solo en un `std::optional<std::size_t>` lleno.
- `return std::nullopt;` devuelve la caja **vacía**. `std::nullopt` es la forma de escribir «nada» para cualquier `optional`.
- `if (luis)` pregunta si la caja está llena, y `*luis` saca lo que hay dentro, como si fuera un puntero. `luis.has_value()` es la pregunta con todas las letras.

En la memoria, `luis` y `pepe` ocupan 16 bytes cada uno: 8 del `std::size_t`, uno de la marca y 7 de relleno. En `pepe`, los 8 primeros no son de nadie: no hay ningún número dentro, ni siquiera un 0.

Con `-1` habría sido peor de lo que parece: `std::size_t` no tiene negativos, y un `-1` guardado ahí vale 18446744073709551615. Un índice enorme que compila y que, usado en `reparto[...]`, lee fuera del almacén.

### 2 · La casilla del suplente

Un `optional` no solo sirve para devolver. También puede ser una variable que empieza vacía, se llena y se vacía:

```cpp
#include <optional>
#include <print>
#include <string>

int main() {
    std::optional<std::string> suplente;
    std::println("Suplente: {}", suplente.value_or("nadie"));
    suplente = "Marta";
    std::println("Suplente: {}", suplente.value_or("nadie"));
    suplente.reset();
    std::println("¿Hay suplente? {}", suplente.has_value());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/14-opcional-2.json","config":{"etiqueta":"value_or","idea":"La caja ocupa 40 bytes siempre: 32 del string y la marca. Lo que cambia es si dentro vive un string.","titulo":"La casilla del suplente"}}
```

- Sin nada entre llaves, un `optional` nace **vacío**.
- `value_or("nadie")` da lo que hay dentro o, si está vacío, el valor de repuesto. Es la forma más corta de usar un `optional` sin arriesgarse.
- Asignar un `std::string` lo llena; `reset()` lo vacía (`suplente = std::nullopt;` hace lo mismo). Al vaciarse, el `string` de dentro **muere**: si tuviera un bloque en el montón, lo devolvería, como cualquier `string` que muere.

### 3 · Butaca o zona

Una entrada de teatro puede llevar un número de butaca o el nombre de una zona sin butacas numeradas, «anfiteatro». Nunca las dos cosas:

:::{tip} Predice
`sitio` guarda primero un `int` y luego un `std::string`. ¿Ocupa más memoria la segunda vez?
:::

```cpp
#include <print>
#include <string>
#include <variant>

int main() {
    std::variant<int, std::string> sitio = 12;
    if (std::holds_alternative<int>(sitio)) {
        std::println("Butaca {}", std::get<int>(sitio));
    }
    sitio = "anfiteatro";
    if (std::holds_alternative<std::string>(sitio)) {
        std::println("Zona {}", std::get<std::string>(sitio));
    }
    std::println("Ocupa {} bytes", sizeof(sitio));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/14-opcional-3.json","config":{"etiqueta":"variant","idea":"En la línea 10 el int deja de existir y su sitio pasa a ser del string: la marca cambia de 0 a 1.","titulo":"Butaca o zona"}}
```

- `std::holds_alternative<int>(sitio)` pregunta qué hay dentro ahora mismo.
- `std::get<int>(sitio)` lo saca. Si se pide el tipo que no está, no hay nada que sacar: el programa **lanza una excepción** (el capítulo siguiente).
- `sitio.index()` da el número de la alternativa: 0 para `int`, 1 para `std::string`, en el orden en que se escribieron.

Los 40 bytes no cambian: un `variant` se reserva el sitio de su alternativa **más grande** (aquí, los 32 del `string`) más la marca. El `int` y el `string` no viven a la vez: comparten los mismos bytes por turnos, y la marca dice de quién son ahora.

### 4 · Cada caso, su función

Mirar alternativa por alternativa con `if` se hace largo. `std::visit` llama a la función que corresponde al tipo que hay dentro, y esa función puede ser un objeto con varios `operator()`, como el `Atenuar` del capítulo anterior:

```cpp
#include <print>
#include <string>
#include <variant>
#include <vector>

using Sitio = std::variant<int, std::string>;

struct Anunciar {
    void operator()(int butaca) const {
        std::println("Butaca {}", butaca);
    }
    void operator()(const std::string& zona) const {
        std::println("Zona {}", zona);
    }
};

int main() {
    const std::vector<Sitio> entradas{12, "anfiteatro", 7};
    for (const Sitio& entrada : entradas) {
        std::visit(Anunciar{}, entrada);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/14-opcional-4.json","config":{"etiqueta":"std::visit","idea":"La misma línea 20 llama a un operator() u otro según lo que guarde cada entrada.","notas":{"3":"La flecha pasa un momento por la línea 22 porque GCC marca ahí una parte de la construcción del \"anfiteatro\". La lista se construye en la línea 18."},"titulo":"Cada caso, su función"}}
```

- `using Sitio = …;` pone un nombre corto a un tipo largo.
- `Anunciar` tiene un `operator()` por alternativa. `std::visit` mira la marca y llama al que toca: es una elección al ejecutar, como la de `virtual` del capítulo 12, pero sin herencia.
- Si a `Sitio` se le añade una alternativa nueva y `Anunciar` no sabe atenderla, el programa **no compila**. El compilador obliga a cubrir todos los casos.

### 5 · Abrir la caja sin mirar

`*` sobre un `optional` vacío es un error del programa, y el lenguaje no promete nada de lo que pase: comportamiento indefinido, como leer fuera de un `vector` con `[ ]` en el capítulo 5. Y pasa lo mismo que allí. GCC 15 compila sin quejarse, y al ejecutar depende de cómo se compile:

- Sin optimizar, la biblioteca de GCC 15 comprueba la marca y para el programa: *Assertion 'this->_M_is_engaged()' failed*.
- Con `-O2` no comprueba nada y escribe un 0 que no estaba en ninguna parte.

Para eso está `value()`: hace lo mismo que `*`, pero si la caja está vacía **siempre** lanza una excepción, `std::bad_optional_access`. Sin nadie que la recoja, el programa acaba con *terminate called after throwing an instance of 'std::bad_optional_access'*. La regla corta: **mirar antes** (`if`), **dar un repuesto** (`value_or`) o, si que falte es un error, **`value()`**.

::::{div}
:class: afondo

### 6 · Encadenar sin `if`: C++23

Desde C++23, un `optional` sabe aplicar una función a lo que lleva dentro sin abrirlo: `transform` la aplica si está lleno y, si está vacío, sigue vacío:

```cpp
std::size_t numero(std::size_t puesto) {
    return puesto + 1;
}

buscar(reparto, "Luis").transform(numero).value_or(0);   // 2: el segundo de la lista
buscar(reparto, "Pepe").transform(numero).value_or(0);   // 0: no hay puesto
```

`and_then` hace lo mismo con funciones que también pueden fallar (devuelven otro `optional`), y `or_else` da un repuesto calculado. Con las lambdas del capítulo 16 se escriben sin poner nombre a la función.

Y si «no hay» no basta y hay que decir **por qué**, C++23 trae `std::expected<T, E>`: o un `T`, o un error de tipo `E`:

```cpp
std::expected<std::size_t, std::string> encontrar(const std::vector<std::string>& reparto, const std::string& nombre) {
    // … el mismo for, con return i;
    return std::unexpected("no está en el reparto: " + nombre);
}

auto r = encontrar(reparto, "Pepe");
if (!r) {
    std::println("{}", r.error());   // no está en el reparto: Pepe
}
```

Es un `variant` con nombres que dicen lo que significa cada lado, y es una de las dos formas de avisar de un fallo. La otra es la del capítulo siguiente.

### 7 · Cuánto ocupa una caja

| Tipo | Bytes | Por qué |
|---|---|---|
| `int` | 4 | |
| `std::optional<int>` | 8 | 4 + la marca + 3 de relleno |
| `std::optional<std::size_t>` | 16 | 8 + la marca + 7 de relleno |
| `std::optional<std::string>` | 40 | 32 + la marca + 7 de relleno |
| `std::variant<int, std::string>` | 40 | el mayor, 32, + la marca + relleno |

El relleno son los huecos del capítulo 6: un `int` empieza en una dirección múltiplo de 4, y un `std::size_t`, de 8. Para que en un `vector` de cajas cada una empiece bien, el tamaño se redondea hasta el siguiente múltiplo.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Puede no haber valor | Un valor especial: `NULL`, `-1` | `std::optional<T>` | `Option<T>` |
| Uno de varios tipos | Una `union` y un campo que diga cuál, a mano | `std::variant<A, B>` | Un `enum` con datos |
| Usarlo sin mirar | Nada lo impide | `*` compila; si está vacío, comportamiento indefinido | No compila: hay que abrirlo con `match`, o con `unwrap()`, que para el programa si está vacío |
| Un caso por tipo | `switch` sobre el campo | `std::visit` | `match`, que exige todos los casos |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** No toda función está definida en todo su dominio: dividir entre 0, la raíz de un negativo en los reales, el logaritmo de 0. Son **funciones parciales**, y un `optional` es la forma de escribir una sin mentir: «para este dato, no hay resultado». Contar valores lo dice también: un `struct` con dos campos tiene tantos valores como el **producto** de los de cada campo (por eso a esos tipos se los llama tipos producto); un `variant<A, B>`, la **suma** (tipos suma); y un `optional<T>`, los de `T` **más uno**, el vacío. Un `optional<bool>` tiene exactamente tres valores.
- **Historia.** El valor nulo se inventó en 1965: Tony Hoare lo metió en las referencias del lenguaje ALGOL W porque era muy fácil de implementar. En 2009, en la conferencia QCon de Londres, lo llamó su error de mil millones de dólares, por los fallos que ha causado desde entonces. Lo curioso es que ALGOL W ya tenía la otra salida: registros con variantes, la idea de este capítulo. En C++, `optional` viene de la biblioteca Boost.Optional de Fernando Cacciola (2003) y entró en el estándar con `variant` en C++17.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/option","texto":"En Rust no hay nulo: lo que puede faltar es un `Option<T>`, y no se puede usar sin abrirlo."},
{"libro":"haskell","ruta":"/capitulos/maybe-either","texto":"En Haskell, `Maybe` es el `optional` y `Either` el `expected`: la misma idea, cuarenta años antes en los lenguajes funcionales."},
{"libro":"go","ruta":"/capitulos/errores","texto":"En Go, una función que puede fallar devuelve dos cosas, el valor y el error, y se mira el error después de cada llamada."}
]}
```

## La grieta

`value()` y `std::get` con el tipo equivocado **lanzan una excepción**. ¿Qué es lanzar? ¿Adónde va lo lanzado, quién lo recoge y qué pasa con las variables de las funciones que se quedan a medias? Y si un fallo ocurre cinco llamadas más abajo, ¿hay que devolver un `optional` en cada una de las cinco para que suba?

## Ejercicios

1. **¿Qué escribe?** `std::optional<int> a; std::optional<int> b = 0;` y luego `a.has_value()`, `b.has_value()`, `a.value_or(5)`, `b.value_or(5)`.

2. **Dividir.** Escribe `std::optional<int> dividir(int a, int b)`, que no devuelva nada si `b` es 0. Úsala con `value_or`.

3. **El `-1`.** Una función devuelve `std::size_t` y `-1` cuando no encuentra nada. ¿Qué valor llega en realidad? ¿Qué pasa si quien la llama hace `reparto[posicion]` sin mirar?

4. **Predice el tamaño** de `std::optional<char>`, `std::optional<double>` y `std::variant<char, int>`.

5. **¿Qué alternativa?** Con `std::variant<int, double, std::string> w`, ¿qué índice tiene `w` tras `w = 3;`? ¿Y tras `w = 3.0;` y `w = "tres";`?

6. **Un palco.** A `Sitio` se le añade una tercera alternativa, `struct Palco { int numero; };`, y `Anunciar` se queda como está. ¿Qué pasa? Arréglalo.

::::{div}
:class: afondo
7. **La trampa del `bool`.** ¿Qué índice tiene `std::variant<bool, std::string> v = "hola";`? Pista: `"hola"` es un `const char*`, y un puntero se convierte en `bool`.

8. **Un `optional<bool>`.** Con `std::optional<bool> ob = false;`, ¿qué hace `if (ob)`? ¿Y `if (*ob)`? ¿Por qué es fácil equivocarse?
::::

## Solucionario

1. `false`, `true`, `5` y `0`. `b` no está vacío: guarda un 0, y un 0 es un valor.
2. `if (b == 0) { return std::nullopt; } return a / b;`. Y, por ejemplo, `dividir(7, 0).value_or(0)` da 0, y `dividir(7, 2).value_or(0)`, 3.
3. 18446744073709551615, el mayor `std::size_t`: no tiene negativos, y `-1` da la vuelta. `reparto[posicion]` lee muy lejos del almacén: comportamiento indefinido, casi seguro una violación de segmento.
4. 2, 16 y 8: el contenido más la marca, redondeado a la alineación del contenido (1, 8 y 4).
5. 0 (`int`), 1 (`double`) y 2 (`std::string`): cada valor va a la alternativa de su tipo exacto.
6. No compila: `std::visit` no encuentra a quién llamar con un `Palco` (*no type named 'type' in 'struct std::invoke_result<Anunciar, Palco&>'*). Se arregla con un tercer `void operator()(const Palco& palco) const`.

::::{div}
:class: afondo
7. 1, el `std::string`, con GCC 15. Con las reglas originales de C++17 se elegía el `bool`, porque convertir un puntero en `bool` es más directo que construir un `string`. Un arreglo de C++20 prohíbe esa conversión al elegir alternativa, y GCC lo aplica también con `-std=c++17`.
8. `if (ob)` pregunta si hay valor, y lo hay: entra. `if (*ob)` pregunta el valor, `false`: no entra. Las dos líneas compilan y parecen decir lo mismo; con un `optional<bool>`, mejor `ob.has_value()` y `ob.value()`, que no se confunden.
::::
