---
title: Lambdas
subtitle: La indicación en el margen del guion
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

Un guion está lleno de notas a lápiz en el margen: «aquí, más despacio», «mira a la ventana», «espera a que se apague el foco». Son instrucciones pequeñas, para un momento concreto, y por eso se escriben **justo ahí**. Nadie las pasaría a limpio en un cuaderno aparte, con título y número de página, para usarlas una sola vez.

En los dos últimos capítulos ha pasado lo contrario. Para que `std::visit` anunciara cada entrada hubo que escribir una clase entera, `Anunciar`. Para sumar uno a un puesto en un `transform` hubo que darle nombre a una función de una línea, `numero`. Cuaderno aparte para una nota de margen.

## La pregunta

¿Se puede escribir una función pequeña **justo donde se usa**, sin ponerle nombre? ¿Y puede esa función recordar datos del sitio donde se escribió, como el umbral que se está buscando o el contador que hay que ir subiendo?

## La idea

Una **lambda** es una función sin nombre escrita en mitad del código:

```cpp
[](int aforo) { return aforo >= 100; }
```

Los corchetes `[ ]` la abren y dicen qué se lleva del sitio donde nace (lo que **captura**); luego van los parámetros y el cuerpo, como en cualquier función. Se puede pasar a otra función, guardar en una variable y llamar como a cualquier función.

Por dentro no hay magia: el compilador escribe una clase sin nombre con un `operator()`, como el `Atenuar` del capítulo 13, y cada captura es un campo de esa clase. La lambda es un objeto de esa clase.

## Construcción

### 1 · Ordenar con una nota al margen

`std::ranges::sort` ordena un `vector`. Sin más, ordena los textos por orden alfabético. Para ordenarlos por longitud hay que decirle cómo comparar dos, y esa regla se escribe allí mismo:

:::{tip} Predice
¿Cuántas veces crees que `sort` tendrá que llamar a la lambda para ordenar tres nombres?
:::

```cpp
#include <algorithm>
#include <print>
#include <string>
#include <vector>

int main() {
    std::vector<std::string> reparto{"Marta", "Luis", "Ana"};
    std::ranges::sort(reparto, [](const std::string& a, const std::string& b) {
        return a.size() < b.size();
    });
    for (const std::string& nombre : reparto) {
        std::println("{}", nombre);
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/16-lambdas-1.json","config":{"etiqueta":"lambda","idea":"sort, que es de la biblioteca, llama una y otra vez a la lambda que hemos escrito en la línea 8.","titulo":"Ordenar con una nota al margen"}}
```

La lambda de las líneas 8 a 10 recibe dos nombres y dice si el primero va antes. `sort` la llama tantas veces como necesita, con los pares que va comparando, y la usa para decidir el orden. Nosotros no la llamamos nunca: solo la escribimos y se la damos.

Una función con nombre, `bool mas_corto(const std::string& a, const std::string& b)`, habría servido igual. La lambda tiene dos ventajas: la regla se lee justo donde se usa, y no ocupa un nombre en todo el programa para algo que solo se usa aquí.

### 2 · Capturar por copia

Ahora, contar las salas con al menos 100 butacas. La lambda necesita el número 100, que vive en `main`. Lo **captura** escribiéndolo entre los corchetes:

:::{tip} Predice
Dentro de la lambda, ¿es `minimo` la misma variable que la de `main` o una copia?
:::

```cpp
#include <algorithm>
#include <print>
#include <vector>

int main() {
    const std::vector<int> aforos{120, 80, 300, 45};
    const int minimo = 100;
    const auto grande = [minimo](int aforo) {
        return aforo >= minimo;
    };
    const auto cuantas = std::ranges::count_if(aforos, grande);
    std::println("{} salas grandes", cuantas);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/16-lambdas-2.json","config":{"etiqueta":"[minimo]","idea":"Compara las direcciones: el minimo de la lambda no es el de main. Es la copia que se llevó al nacer.","titulo":"Capturar por copia"}}
```

- `[minimo]` captura **por copia**: la lambda guarda su propio `minimo`, con el valor que tenía al escribirse. En la memoria, `grande` es un objeto de 4 bytes, exactamente un `int`: la copia.
- `const auto grande = …` guarda la lambda en una variable. El tipo es esa clase sin nombre que escribe el compilador, así que no hay forma de escribirlo: se usa `auto` (capítulo 2).
- `std::ranges::count_if` llama a `grande` con cada aforo y cuenta las veces que devuelve `true`: 120 y 300, dos salas.

Al llamarla, la lambda tiene su marco como cualquier función, con su parámetro `aforo` y con lo que capturó. Ese `minimo` vive en otra dirección: `count_if` recibe la lambda por valor y trabaja con una copia del objeto, con su propia copia de `minimo`.

### 3 · Capturar por referencia

Si la lambda tiene que **cambiar** una variable de fuera, no basta una copia: necesita la variable misma. Con `&` delante, captura una referencia, otro nombre para ella (capítulo 4):

```cpp
#include <print>

int main() {
    int vendidas = 0;
    const auto vender = [&vendidas](int entradas) {
        vendidas += entradas;
    };
    vender(3);
    vender(2);
    std::println("Vendidas: {}", vendidas);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/16-lambdas-3.json","config":{"etiqueta":"[&vendidas]","idea":"Dentro de la lambda, vendidas es otro nombre para la de main: lo que cambia allí, cambia aquí.","titulo":"Capturar por referencia"}}
```

`vender` ocupa 8 bytes: lo que guarda es la dirección de `vendidas`. Cada llamada suma sobre la variable de `main`, y al final hay 5.

Con `[vendidas]`, sin `&`, no compilaría: la copia de una lambda es `const` por defecto, y GCC lo dice: *assignment of read-only variable 'vendidas'*. Las capturas que más se escriben:

| Captura | Qué se lleva |
|---|---|
| `[]` | Nada |
| `[x]` | Una copia de `x` |
| `[&x]` | `x` misma, por referencia |
| `[x, &y]` | Una copia de `x` y la propia `y` |
| `[=]` | Una copia de todo lo que use |
| `[&]` | Todo lo que use, por referencia |
| `[this]` | El objeto, dentro de un método |

`[=]` y `[&]` son cómodas, pero esconden qué se lleva la lambda. Escribir las capturas una a una deja el trato a la vista, como una firma (capítulo 10).

### 4 · Una lambda es un objeto

Lo que escribe el compilador para `grande` es, más o menos, esto:

```cpp
class SinNombre {
public:
    explicit SinNombre(int minimo) : minimo_{minimo} {}
    bool operator()(int aforo) const {
        return aforo >= minimo_;
    }

private:
    int minimo_;
};
```

Por eso su tamaño es el de sus capturas: `[]` ocupa 1 byte (un objeto no puede ocupar 0), `[minimo]` 4, `[&vendidas]` 8 y `[nombre]`, con un `std::string`, 32. Y por eso el `operator()` es `const`: llamar a una lambda no cambia sus copias.

Las capturas por copia nacen cuando nace la lambda, en la línea donde se escribe, no cuando se llama. Si `minimo` no fuera `const` y cambiara después en `main`, la lambda seguiría con el valor de antes (el ejercicio 3).

### 5 · La nota que cuelga

Una captura por referencia tiene el mismo peligro que cualquier referencia: lo capturado tiene que vivir más que la lambda.

```cpp
auto crear_saludo() {
    const std::string nombre{"Ana"};
    return [&nombre]() {
        return "Hola, " + nombre;
    };
}

const auto saludo = crear_saludo();
std::println("{}", saludo());   // nombre ya no existe
```

`crear_saludo` devuelve una lambda que guarda otro nombre para `nombre`, y `nombre` muere al terminar la función. Es la referencia colgada del capítulo 11, escondida dentro de una lambda. GCC 15 no avisa ni con `-Wall -Wextra`. AddressSanitizer sí: *stack-use-after-return*. La solución es capturar por copia, `[nombre]`, para que la lambda se lleve su propio texto.

La regla corta: **por copia si la lambda puede salir del sitio donde nace** (se devuelve, se guarda, se pasa a otro hilo); por referencia solo si se usa allí mismo y enseguida, como en `count_if`.

::::{div}
:class: afondo

### 6 · Más formas de escribirlas

Una captura por copia que la lambda necesite cambiar se marca con `mutable`. Cambia su copia, no la variable de fuera:

```cpp
int contador = 0;
auto cuenta = [contador]() mutable {
    return ++contador;
};
cuenta();
cuenta();
std::println("{} y fuera {}", cuenta(), contador);   // 3 y fuera 0
```

Una lambda **genérica** usa `auto` en sus parámetros y sirve para cualquier tipo. Con ella, el `std::visit` del capítulo 14 ya no necesita la clase `Anunciar`:

```cpp
std::visit([](const auto& valor) {
    std::println("{}", valor);
}, entrada);
```

El compilador escribe un `operator()` para cada tipo con que se la llame: uno para `int` y otro para `std::string`. Y el `transform` del capítulo 14 se queda en una línea, sin la función `numero`:

```cpp
buscar(reparto, "Luis").transform([](std::size_t puesto) { return puesto + 1; })
```

### 7 · Guardar lambdas distintas: `std::function`

Cada lambda tiene su propio tipo, aunque dos se escriban igual. Para guardar en una misma variable, o en un `vector`, lambdas distintas con la misma forma está `std::function`:

```cpp
#include <functional>

std::function<int(int)> efecto = [](int x) { return x * 2; };
efecto = [minimo](int x) { return x + minimo; };   // otra lambda, mismo tipo de variable
```

`std::function<int(int)>` acepta cualquier cosa que se pueda llamar con un `int` y devuelva un `int`: una lambda, una función o un objeto con `operator()`. El precio es una indirección en cada llamada y un tamaño fijo de 32 bytes (con GCC 15), con un bloque del montón si lo que guarda no cabe dentro. Si la lambda solo se pasa a una función de la biblioteca, como en `sort` o `count_if`, no hace falta: se pasa tal cual y el compilador puede copiar su cuerpo en el sitio de la llamada.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Función sin nombre | No hay: función con nombre y un puntero a ella | `[](int x) { return x * 2; }` | `\|x\| x * 2` |
| Llevarse datos de fuera | A mano: un `void*` con los datos, al lado | Capturas, `[x]` o `[&x]` | Las elige el compilador; `move` para llevárselas |
| Una captura que cuelga | — | Compila; ASan la ve | No compila: el verificador de préstamos lo impide |
| Guardar cualquiera | Un puntero a función | `std::function` | `Box<dyn Fn(i32) -> i32>` |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** El nombre viene del **cálculo lambda** de Alonzo Church, que apareció en su artículo de 1936 sobre problemas que ningún procedimiento puede resolver. En ese cálculo no hay nada más que funciones sin nombre: λx. x + 1 es «la función que a x le asocia x + 1», sin llamarla f. Según se cuenta, la letra salió de un acento circunflejo sobre la variable, que en la imprenta se fue desplazando delante hasta convertirse en una λ. Con tan poco se puede calcular cualquier cosa que calcule un ordenador: es una de las caras de la tesis de Church y Turing.
- **Historia.** John McCarthy tomó la notación de Church para su lenguaje LISP, que empezó en 1958 y describió en un artículo de 1960: las funciones sin nombre llevan desde entonces la palabra `lambda`. C++ las incorporó en 2011, más de cincuenta años después.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/closures","texto":"En Rust se llaman closures, y el verificador decide qué se llevan y no deja que una cuelgue."},
{"libro":"go","ruta":"/capitulos/closures","texto":"En Go, una función sin nombre captura por referencia todo lo que usa, y el recolector de basura evita que cuelgue."},
{"libro":"haskell","ruta":"/capitulos/map-filter","texto":"En Haskell, `\\x -> x * 2` es la notación de Church casi tal cual, y `map` y `filter` la usan a cada paso."}
]}
```

## La grieta

`std::ranges::sort` ordena un `vector<std::string>` y un `vector<int>`, y `std::optional` sirve para un `int`, un `std::string` o un `Color`. Son la misma función y la misma clase escritas **una sola vez** para tipos que ni conocían. Y una lambda genérica con `auto` hace lo mismo con sus parámetros. ¿Cómo se escribe código así, que no sabe todavía para qué tipo va a trabajar?

## Ejercicios

1. **¿Qué devuelve?** `const auto triple = [](int x) { return x * 3; };` y `std::println("{}", triple(triple(2)));`.

2. **Al revés.** Cambia la lambda de la sección 1 para que ordene del nombre más largo al más corto.

3. **Capturas.** `int precio = 20;` y luego `const auto subir = [precio]() { return precio + 5; };`. Después se hace `precio = 30;`. ¿Qué devuelve `subir()`? ¿Y con `[&precio]`?

4. **Contar letras.** Con `std::ranges::count_if` y una lambda, cuenta cuántos nombres del reparto tienen más de `n` letras, con `n` capturada.

5. **¿Cuánto ocupa?** Predice el tamaño de `[a, b]` con dos `int`, de `[&a, &b]` y de `[a, &b]`.

6. **¿Copia o referencia?** Una clase `Taquilla` guarda en un `vector<std::function<void()>>` tareas para hacer más tarde. ¿Deben esas lambdas capturar por copia o por referencia las variables locales de quien las crea? ¿Por qué?

::::{div}
:class: afondo
7. **`mutable`.** Con `int vueltas = 0;` y `auto paso = [vueltas]() mutable { return ++vueltas; };`, ¿qué escriben `paso()`, `paso()`, `vueltas`? ¿Y si se copia la lambda, `auto otro = paso;`, después de la primera llamada, y se llama a `otro()`?

8. **Dos lambdas iguales.** `auto a = [](int x) { return x; };` y `auto b = [](int x) { return x; };`. ¿Se puede hacer `a = b;`? ¿Por qué?
::::

## Solucionario

1. 18: `triple(2)` es 6 y `triple(6)` es 18.
2. `return a.size() > b.size();`: Marta, Luis, Ana.
3. Con `[precio]`, 25: la copia se hizo al escribir la lambda, cuando valía 20. Con `[&precio]`, 35: la lambda mira la variable, que ya vale 30.
4. `const auto largos = std::ranges::count_if(reparto, [n](const std::string& nombre) { return nombre.size() > n; });`. Con `n = 3` y Marta, Luis, Ana, son 2. (Si `n` es un `int` que no es `const` y `size()` un `std::size_t`, `-Wall` avisa de la comparación entre con signo y sin signo: mejor `std::size_t n`.)
5. 8, 16 y 16: dos `int` son 8 bytes; dos referencias, dos direcciones de 8; y un `int` con una dirección también da 16, porque la dirección tiene que empezar en un múltiplo de 8 y quedan 4 bytes de relleno.
6. Por copia. Las tareas se ejecutan más tarde, cuando las variables locales de quien las creó ya han muerto: capturarlas por referencia las dejaría colgando.

::::{div}
:class: afondo
7. `1`, `2` y `0`: `mutable` cambia la copia de la lambda, no la variable de fuera. `otro` es una copia del objeto lambda con su `vueltas` en 1, así que `otro()` devuelve 2 y no toca a `paso`.
8. No: aunque se escriban igual, cada lambda es una clase distinta, y no se puede asignar un objeto de una clase a otra. GCC dice *no match for 'operator='*. Con `std::function<int(int)>` sí se podría.
::::
