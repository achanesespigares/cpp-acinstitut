---
title: Plantillas
subtitle: El papel en blanco
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

Hay obras que dejan un papel **en blanco**. El guion dice lo que hace el personaje («entra, mira a los dos y elige al mayor»), pero no quién lo interpreta. Cada compañía pone a su actor, y el papel sirve para cualquiera que sepa hacer lo que el guion pide.

Con lo que hemos visto, escribir «el mayor de dos» obliga a escribirlo muchas veces: `mayor` para dos `int`, otra `mayor` para dos `double`, otra para dos `std::string`. Las tres son iguales letra por letra; solo cambia el tipo. Mientras tanto, `std::ranges::sort` ordena un `vector<std::string>` y un `vector<int>`, y `std::optional` guarda un `int` o un `Color` que nadie en la biblioteca conocía. Alguien ha escrito esas piezas **una sola vez**.

## La pregunta

¿Cómo se escribe una función, o una clase, que no sabe todavía para qué tipo va a trabajar? ¿Y qué hace el compilador con ella cuando por fin lo sabe?

## La idea

Una **plantilla** es código con el tipo en blanco:

```cpp
template <typename T>
T mayor(const T& a, const T& b);
```

`template <typename T>` avisa: lo que sigue usa un tipo que todavía no tiene nombre, `T`. No es una función todavía: es el guion. Cuando el programa llama a `mayor(3, 7)`, el compilador ve que `T` tiene que ser `int`, **escribe** una función `mayor` con `int` en cada hueco y la compila como cualquier otra. Si después se llama con dos `std::string`, escribe otra. A cada una de esas copias se la llama una **instanciación** de la plantilla.

Todo esto ocurre al compilar. Al ejecutar no hay plantillas: hay funciones normales, una por tipo, como si las hubiéramos escrito a mano.

## Construcción

### 1 · Un papel para cualquiera

:::{tip} Predice
`mayor` se llama dos veces, con tipos distintos. ¿Cuántas funciones `mayor` hay en el programa que se ejecuta?
:::

```cpp
#include <print>
#include <string>

template <typename T>
T mayor(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

int main() {
    const int entradas = mayor(120, 95);
    const std::string ana{"Ana"};
    const std::string luis{"Luis"};
    const std::string primero = mayor(ana, luis);
    std::println("{} entradas · {}", entradas, primero);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/17-plantillas-1.json","config":{"etiqueta":"template","idea":"Mira el nombre de los marcos: mayor<int> y mayor<std::string>. Son dos funciones distintas.","titulo":"Un papel para cualquiera"}}
```

En la pila aparecen dos marcos con nombres distintos: `mayor<int>` y `mayor<std::string>`. Son dos funciones que el compilador ha escrito a partir del mismo guion:

- En la primera, `a` y `b` son `const int&` y `a < b` compara números.
- En la segunda son `const std::string&` y `a < b` compara textos por orden alfabético, como en un diccionario: «Luis» va después de «Ana», así que es la mayor.

Nadie ha escrito `<int>` ni `<std::string>`: el compilador **deduce** `T` mirando los argumentos. El mismo `a < b` hace cosas muy distintas en cada copia, y por eso la plantilla funciona: solo usa operaciones que los dos tipos saben hacer.

### 2 · Dos actores distintos para un solo papel

La plantilla dice que `a` y `b` son del **mismo** tipo `T`. ¿Qué pasa si no lo son?

```cpp
#include <print>

template <typename T>
T mayor(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

int main() {
    const double precio = mayor(20, 17.5);
    std::println("{}", precio);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/17-plantillas-2.json","config":{"etiqueta":"deducción","idea":"20 dice que T es int; 17.5, que es double. El compilador no elige: se niega.","titulo":"Dos actores para un papel"}}
```

El compilador lo explica en una nota: *deduced conflicting types for parameter 'const T' ('int' and 'double')*. Con una función normal, el `20` se habría convertido en `double` sin más; con una plantilla, primero hay que saber qué es `T`, y cada argumento dice una cosa. No adivina.

Se arregla diciendo el tipo a mano, `mayor<double>(20, 17.5)`, o escribiendo `20.0`. Los `< >` tras el nombre son los mismos de `std::vector<int>`: rellenan el hueco.

### 3 · Lo que el papel pide

La plantilla no dice qué tipos acepta, pero **usa** `a < b`. Un tipo sin `<` no puede hacer el papel:

```cpp
#include <print>

template <typename T>
T mayor(const T& a, const T& b) {
    if (a < b) {
        return b;
    }
    return a;
}

struct Color {
    int rojo;
    int verde;
    int azul;
};

int main() {
    const Color rojo{255, 0, 0};
    const Color azul{0, 0, 255};
    const Color c = mayor(rojo, azul);
    std::println("{} {} {}", c.rojo, c.verde, c.azul);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/17-plantillas-3.json","config":{"etiqueta":"instanciación","idea":"El error no está en la línea 20, donde se llama: está dentro de la plantilla, en la línea 5, que es donde se usa el <.","titulo":"Lo que el papel pide"}}
```

GCC escribe el mensaje en tres partes, y se lee así:

1. *In instantiation of 'T mayor(const T&, const T&) [with T = Color]'*: al escribir la copia para `Color`…
2. *required from here*, en la línea 20: … que hacía falta por esta llamada…
3. *no match for 'operator<' (operand types are 'const Color' and 'const Color')*, en la línea 5: … el compilador ha llegado a `a < b` y `Color` no sabe compararse.

El visualizador las recorre en el orden en que pasaron: primero la llamada de la línea 20, que pide la plantilla; luego la cabecera de `mayor`, donde el compilador empieza a escribir la copia para `Color`; y por último la línea 5, donde se rompe. Si una plantilla llama a otra, salen más líneas *required from*, una por cada paso de la cadena.

El error aparece **dentro** de la plantilla, en una línea que no escribió quien la llama. Con plantillas grandes, como las de la biblioteca, estos mensajes llegan a ocupar cientos de líneas, todas para decir que un tipo no sabía hacer algo. Se arregla dándole a `Color` su `operator<`, o su `<=>`, como en el capítulo 13. Y se evitaría el mensaje largo si la plantilla **dijera** desde el principio qué pide: eso es el capítulo siguiente.

### 4 · Una clase con el tipo en blanco

Las clases también pueden ser plantillas. Una **pila** es un montón de cosas donde la última en entrar es la primera en salir, como los decorados apilados entre bastidores:

```cpp
#include <print>
#include <string>
#include <utility>
#include <vector>

template <typename T>
class Pila {
public:
    void poner(T cosa) {
        cosas_.push_back(std::move(cosa));
    }
    T quitar() {
        T arriba = std::move(cosas_.back());
        cosas_.pop_back();
        return arriba;
    }
    bool vacia() const {
        return cosas_.empty();
    }

private:
    std::vector<T> cosas_;
};

int main() {
    Pila<std::string> decorados;
    decorados.poner("bosque");
    decorados.poner("palacio");
    while (!decorados.vacia()) {
        std::println("Sale {}", decorados.quitar());
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/17-plantillas-4.json","config":{"etiqueta":"Pila<T>","idea":"El palacio entra el último y sale el primero. Fíjate en los nombres: Pila<std::string>::poner.","titulo":"Una clase con el tipo en blanco"}}
```

- `Pila<std::string>` es una clase que el compilador escribe con `std::string` en cada `T`. `Pila<int>` sería otra clase distinta, con su `vector<int>` dentro. Las dos ocupan 24 bytes, los del `vector`.
- Las funciones de una clase plantilla solo se escriben si se usan. Si nadie llama a `vacia()` para un tipo, esa copia no existe.
- `poner` recibe por valor y mueve, como el `Luz{std::move(nombre)}` del capítulo 12; `quitar` mueve lo de arriba antes de sacarlo, para no copiar un texto que va a desaparecer.

`quitar` sobre una pila vacía llamaría a `back()` de un `vector` vacío: comportamiento indefinido. Con lo del capítulo 14, una mejor `quitar` devolvería un `std::optional<T>`.

### 5 · Números como parámetros

Lo que va entre `< >` no tiene por qué ser un tipo. `std::array<int, 4>` es un array de tamaño fijo, y el 4 forma parte del tipo: `std::array<int, 3>` y `std::array<int, 4>` son tipos distintos, de 12 y 16 bytes, sin nada en el montón. Una plantilla puede recibir ese número:

```cpp
template <typename T, std::size_t N>
T sumar(const std::array<T, N>& datos) {
    T total{};
    for (const T& x : datos) {
        total += x;
    }
    return total;
}
```

`sumar` deduce `T` y `N` de lo que recibe: con un `std::array<int, 3>` escribe `sumar<int, 3>`, y con uno de 4, `sumar<int, 4>`. El tamaño se conoce al compilar, y el compilador puede aprovecharlo, por ejemplo, para desenrollar el bucle.

::::{div}
:class: afondo

### 6 · `auto` en los parámetros y `if constexpr`

La lambda genérica del capítulo 16 tenía `auto` en los parámetros. Desde C++20 una función normal también puede:

```cpp
auto mayor(const auto& a, const auto& b) {
    if (a < b) {
        return b;
    }
    return a;
}
```

Es una plantilla escrita en corto, con una diferencia: cada `auto` es un tipo en blanco **distinto**. `mayor(3, 7.5)` ahora compila, y el compilador escribe `mayor<int, double>`. Pero esta versión tiene su propia trampa: los dos `return` devuelven tipos distintos (`double` y `int`) y no compila hasta que los dos coincidan, por ejemplo con el operador `? :`.

Dentro de una plantilla, a veces el trabajo depende del tipo. `if constexpr` decide **al compilar**, y la rama que no toca ni siquiera se escribe en esa copia:

```cpp
template <typename T>
void describir(const T& x) {
    if constexpr (std::is_integral_v<T>) {
        std::println("{} es un entero", x);
    } else {
        std::println("{} no es un entero", x);
    }
}
```

`std::is_integral_v<T>` (de `<type_traits>`) es una pregunta sobre el tipo que se responde al compilar: `true` para `int`, `false` para `double` o `std::string`.

### 7 · Dónde vive el código de una plantilla

`nm -C`, que lista las funciones de un ejecutable, enseña lo que ha escrito el compilador para un programa con `mayor`, `Pila` y `sumar`:

```text
int mayor<int>(int const&, int const&)
double mayor<double>(double const&, double const&)
char mayor<char>(char const&, char const&)
std::string mayor<std::string>(std::string const&, std::string const&)
Pila<int>::poner(int const&)
Pila<int>::quitar()
int sumar<int, 3ul>(std::array<int, 3ul> const&)
int sumar<int, 4ul>(std::array<int, 4ul> const&)
```

(El nombre de la de `std::string` sale mucho más largo: así se llama `std::string` por dentro.) Hay dos consecuencias prácticas:

- **Una copia por tipo**: el ejecutable crece con cada tipo distinto. A cambio, cada copia es tan rápida como si se hubiera escrito a mano para ese tipo: el compilador sabe exactamente qué es `T`.
- **La plantilla entera tiene que estar a la vista** de quien la usa, porque el compilador necesita el guion completo para escribir cada copia. Por eso las plantillas se escriben enteras en los ficheros de cabecera, y no solo su declaración: el capítulo 22.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Código para cualquier tipo | Macros, o `void*` y tamaños a mano | `template <typename T>` | `fn mayor<T: PartialOrd>(…)` |
| Cuándo se comprueba lo que pide | Nunca: lo descubre la ejecución | Al escribir cada copia (o con conceptos, cap. 18) | Siempre, en la firma: `T: PartialOrd` |
| Una copia por tipo | — | Sí | Sí |
| Un número como parámetro | — | `std::array<int, 4>` | `[i32; 4]`, `const N: usize` |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** Un teorema de teoría de grupos se demuestra una vez, «para todo grupo G», usando solo lo que todo grupo tiene: una operación asociativa, un neutro, inversos. Después vale para los enteros con la suma, para los giros de un cuadrado o para las permutaciones, sin demostrarlo otra vez. Una plantilla es lo mismo: código escrito «para todo `T`» que solo usa lo que pide de `T`. Y como en matemáticas, si un objeto no cumple las hipótesis (un `Color` sin `<`), el resultado no se le aplica.
- **Historia.** El comité de C++ aceptó las plantillas en 1990, pero durante años nadie supo sacarles todo el partido. Alexander Stepanov llevaba desde los setenta pensando en algoritmos genéricos: con David Musser publicó en 1987 una biblioteca en Ada, y en HP, con Meng Lee, la reescribió en C++. La presentaron al comité en noviembre de 1993 con una respuesta muy favorable, y la propuesta recibió la aprobación final en julio de 1994: era la STL, de donde vienen `vector`, `sort` y casi todo lo que usa este libro. Stroustrup lo resumió así: las plantillas eran la clave, pero hasta que llegó Stepanov nadie había construido con ellas una solución general, elegante y eficiente.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/traits","texto":"En Rust, los genéricos dicen en la firma lo que piden (`T: PartialOrd`), y el error sale en la llamada, no dentro."},
{"libro":"go","ruta":"/capitulos/genericos","texto":"Go añadió genéricos en 2022, con restricciones escritas como interfaces."},
{"libro":"haskell","ruta":"/capitulos/clases","texto":"En Haskell, `mayor :: Ord a => a -> a -> a`: el tipo en blanco y lo que pide, en la misma línea."}
]}
```

## La grieta

El error del `Color` sin `<` salió **dentro** de la plantilla, en la línea 5, y con plantillas de la biblioteca ocupa pantallas enteras. El papel en blanco no decía qué pedía al actor: había que leerse el guion entero para descubrirlo. ¿Se puede escribir en la cabecera del papel lo que hace falta para interpretarlo, para que el compilador lo compruebe en la puerta?

## Ejercicios

1. **¿Qué devuelve?** `mayor(3, 9)`, `mayor('a', 'B')` y `mayor(std::string{"Ana"}, std::string{"ana"})`.

2. **Arreglar la llamada.** Escribe dos formas de que `mayor(20, 17.5)` compile y devuelva 20.

3. **Menor.** Escribe la plantilla `menor` usando solo `<`.

4. **¿Cuántas copias?** Un programa llama a `mayor(1, 2)`, `mayor(3, 4)`, `mayor(1.5, 2.5)` y `mayor<double>(1, 2)`. ¿Cuántas funciones `mayor` escribe el compilador?

5. **`Pila<int>`.** Usa la `Pila` de la sección 4 con números: pon 1, 2 y 3, y sácalos. ¿En qué orden salen? ¿Cuánto ocupa una `Pila<int>`?

6. **Arreglar el `Color`.** Haz que `mayor(rojo, azul)` compile con el `Color` de la sección 3. ¿Cuál sale, y por qué?

::::{div}
:class: afondo
7. **Dos `auto`.** ¿Compila `auto mayor(const auto& a, const auto& b) { return a < b ? b : a; }` con `mayor(3, 7.5)`? ¿Qué tipo devuelve? ¿Y la versión de la sección 6 con dos `return`?

8. **`sumar` de `std::string`.** ¿Qué devuelve `sumar` con un `std::array<std::string, 3>{"a", "b", "c"}`? ¿Qué hace `T total{}` en ese caso?
::::

## Solucionario

1. `9`; `'a'`, porque en la tabla de caracteres las minúsculas van después de las mayúsculas (97 frente a 66); y `"ana"`, por lo mismo: `'a'` va después de `'A'`.
2. `mayor<double>(20, 17.5)` o `mayor(20.0, 17.5)`. En los dos casos `T` es `double` y el resultado, 20.
3. `template <typename T> T menor(const T& a, const T& b) { if (b < a) { return b; } return a; }`. Con un solo operador, `<`, basta: así la plantilla pide lo mínimo.
4. Dos: `mayor<int>` (para las dos primeras llamadas) y `mayor<double>` (para las dos últimas). Una copia por tipo, no por llamada.
5. 3, 2 y 1. Una `Pila<int>` ocupa 24 bytes, como cualquier `vector`: lo de dentro está en el montón.
6. Con `auto operator<=>(const Color&) const = default;` dentro de `Color` (y `bool operator==(const Color&) const = default;`, si se quiere `==`). Sale el rojo, `{255, 0, 0}`: la comparación va campo a campo, y el primero, `rojo`, ya decide.

::::{div}
:class: afondo
7. Sí, y devuelve `double`: el operador `? :` lleva sus dos lados a un tipo común. La versión con dos `return` no compila: *inconsistent deduction for auto return type: 'double' and then 'int'*.
8. `"abc"`. `T total{}` es un `std::string` vacío, y `+=` va pegando los textos. La misma plantilla suma números y junta textos.
::::
