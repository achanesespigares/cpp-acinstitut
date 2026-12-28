---
title: Operadores propios
subtitle: El idioma de la obra
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

En el teatro, la luz se mezcla. Un foco con filtro rojo y otro con filtro verde, apuntando al mismo sitio, dan **amarillo**. Con el azul encima, blanco. El técnico de luces no dice «mezcla el primero con el segundo»: dice «rojo **más** verde».

`5 + 3`, `std::string{"Ana"} + " Ruiz"`, `a == b`: los tipos del lenguaje y de la biblioteca hablan con símbolos. Una clase propia, como un `Color`, no: hasta ahora habría que escribir `mezclar(rojo, verde)` o `iguales(a, b)`.

## La pregunta

¿Puede una clase propia hablar el mismo idioma que los tipos del lenguaje, con `+`, `==`, `<` o `println`? ¿Y qué reglas debe seguir para no confundir a quien la lea?

## La idea

Un operador es una función con un nombre especial: `a + b` es otra forma de escribir `operator+(a, b)`. Si se escribe una función llamada `operator+` que reciba dos `Color`, `rojo + verde` la llama. Lo mismo con casi todos los símbolos: `operator==`, `operator<`, `operator+=`, `operator[]`…

La única regla de verdad es de sentido común: **un operador debe hacer lo que su símbolo promete**. `+` suma o junta, `==` compara, `<` ordena. Si `+` borrara un fichero, el programa compilaría y nadie lo entendería.

## Construcción

### 1 · Rojo más verde

Un color de luz es una ficha con tres intensidades, de 0 a 255. Sumar dos luces es sumar cada intensidad, sin pasar de 255:

:::{tip} Predice
Sin la función `operator+`, ¿compilaría `rojo + verde`? ¿Y qué vale `amarillo` con ella?
:::

```cpp
#include <algorithm>
#include <print>

struct Color {
    int rojo;
    int verde;
    int azul;
};

Color operator+(const Color& a, const Color& b) {
    Color mezcla{};
    mezcla.rojo = std::min(a.rojo + b.rojo, 255);
    mezcla.verde = std::min(a.verde + b.verde, 255);
    mezcla.azul = std::min(a.azul + b.azul, 255);
    return mezcla;
}

int main() {
    const Color rojo{255, 0, 0};
    const Color verde{0, 255, 0};
    const Color amarillo = rojo + verde;
    std::println("amarillo: {} {} {}", amarillo.rojo, amarillo.verde, amarillo.azul);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/13-operadores-1.json","config":{"etiqueta":"operator+","idea":"La línea 21 parece una suma, pero mira la pila: se llama a una función.","titulo":"Rojo más verde"}}
```

`rojo + verde` es una **llamada a función**: aparece el marco de `operator+`, con `a` y `b` como otros nombres para `rojo` y `verde`. Dentro se construye `mezcla` intensidad a intensidad, y la función la devuelve: es el `amarillo` de `main`. Sin esa función, GCC diría *no match for 'operator+' (operand types are 'Color' and 'Color')*: no sabe sumar colores hasta que se le enseña.

Dos decisiones del diseño:

- Los parámetros van por `const Color&`, como siempre que se lee algo que no es pequeño (capítulo 5), y la función devuelve un `Color` nuevo: `rojo` y `verde` no cambian, igual que `5 + 3` no cambia el 5.
- Es una **función libre**, fuera de la clase. Así trata igual a los dos operandos, y se lee como lo que es: una operación entre dos colores.

`std::min(…, 255)` es la saturación: un foco no puede dar más que el máximo. Con ella, `Color{200, 0, 0} + Color{100, 50, 0}` da `{255, 50, 0}`.

### 2 · Comparar sin escribir nada

`==` tampoco viene de serie: comparar dos `Color` es un error, *no match for 'operator=='*. Desde C++20, para comparar campo a campo, basta con pedirlo:

:::{tip} Predice
`<=>` ordena campo a campo, empezando por el primero. ¿Es `rojo < verde`?
:::

```cpp
#include <compare>
#include <print>

struct Color {
    int rojo;
    int verde;
    int azul;

    bool operator==(const Color&) const = default;
    auto operator<=>(const Color&) const = default;
};

int main() {
    const Color rojo{255, 0, 0};
    const Color verde{0, 255, 0};
    const Color amarillo{255, 255, 0};
    std::println("¿amarillo == {{255, 255, 0}}? {}", amarillo == Color{255, 255, 0});
    std::println("¿amarillo != rojo? {}", amarillo != rojo);
    std::println("¿rojo < verde? {}", rojo < verde);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/13-operadores-2.json","config":{"etiqueta":"== y <=>","idea":"Las comparaciones las escribe el compilador: no aparece ningún marco nuevo.","titulo":"Comparar sin escribir nada"}}
```

`= default` le pide al compilador que escriba la comparación campo a campo, como en el capítulo 12 pedíamos el destructor. Y con esas dos líneas salen **los seis** operadores:

- `==` compara `rojo` con `rojo`, `verde` con `verde` y `azul` con `azul`. `!=` no hace falta escribirlo: el compilador lo reescribe como `!(a == b)`.
- `<=>`, la **comparación de tres vías** (por su forma, el operador «nave espacial»), dice de una vez si un color es menor, igual o mayor que otro. El compilador escribe con ella `<`, `<=`, `>` y `>=`.

El orden es el del diccionario: primero se mira `rojo`, y solo si empata, `verde`. Por eso `rojo < verde` es `false`: 255 no es menor que 0. Es un orden arbitrario para un color, pero sirve para algo concreto: guardar colores en un `std::set` o ordenar una paleta.

`{{` en el texto de `println` escribe una llave: `{` sola abriría un hueco para un valor.

### 3 · Que `println` sepa escribirlo

`std::println("{}", amarillo)` tampoco compila sin ayuda. La salida es larga, pero el primer error lo dice todo: *std::formatter must be specialized for each type being formatted*. `println` busca un `std::formatter<Color>`, una pequeña clase que sepa escribir un `Color`, y hay que dársela:

```cpp
#include <format>
#include <print>

struct Color {
    int rojo;
    int verde;
    int azul;
};

template <>
struct std::formatter<Color> {
    constexpr auto parse(std::format_parse_context& ctx) {
        return ctx.begin();
    }

    auto format(const Color& c, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "rgb({}, {}, {})", c.rojo, c.verde, c.azul);
    }
};

int main() {
    const Color amarillo{255, 255, 0};
    std::println("La luz es {}", amarillo);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/13-operadores-3.json","config":{"etiqueta":"std::formatter","idea":"println no sabe nada de colores: llama a la función format que hemos escrito.","titulo":"Que println sepa escribirlo"}}
```

El visualizador lo enseña: `println` no sabe nada de colores, pero al llegar al hueco `{}` llama primero a `parse` y luego a `format`, las dos funciones que hemos escrito. Son siempre las mismas:

- `parse` lee lo que va dentro de las llaves, como el `:.2f` de un número. Aquí no se admite nada, así que devuelve el principio sin leer.
- `format` escribe el color en `ctx.out()`, la salida que está preparando `println`. `std::format_to` funciona como `println`, pero escribe allí.

`template <>` es la forma de decir «para el caso concreto de `Color`»: `std::formatter` es una plantilla, el guion con el papel en blanco del capítulo 17. Antes de C++20 se usaba `operator<<` con `std::cout`: `std::cout << amarillo`. Sigue funcionando si se escribe ese operador, y es lo que se encuentra en mucho código.

### 4 · `+=` y `+`, en pareja

`a += b` cambia `a`; `a + b` hace uno nuevo. Lo habitual es escribir primero `+=`, que es un método porque cambia el objeto, y sacar `+` de él:

```cpp
#include <algorithm>
#include <print>

struct Color {
    int rojo;
    int verde;
    int azul;

    Color& operator+=(const Color& otro) {
        rojo = std::min(rojo + otro.rojo, 255);
        verde = std::min(verde + otro.verde, 255);
        azul = std::min(azul + otro.azul, 255);
        return *this;
    }
};

Color operator+(Color a, const Color& b) {
    a += b;
    return a;
}

int main() {
    Color escena{0, 0, 0};
    escena += Color{255, 0, 0};
    escena += Color{0, 0, 255};
    const Color blanco = escena + Color{0, 255, 0};
    std::println("escena: {} {} {}", escena.rojo, escena.verde, escena.azul);
    std::println("blanco: {} {} {}", blanco.rojo, blanco.verde, blanco.azul);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/13-operadores-4.json","config":{"etiqueta":"+= y +","idea":"operator+ recibe a por valor: una copia que puede cambiar sin tocar escena.","titulo":"En pareja"}}
```

- `operator+=` devuelve `*this`, el propio objeto, por referencia: así `a += b += c` funciona como con los `int`. `*this` es el objeto al que señala `this` (capítulo 6).
- `operator+` recibe `a` **por valor**: es una copia (capítulo 8), la cambia con `+=` y la devuelve. `escena` no se toca, y la saturación solo se escribe una vez.

### 5 · Lo que no conviene

Casi todo se puede redefinir, pero no todo conviene:

- `&&` y `||` redefinidos pierden el **cortocircuito**: el de verdad no evalúa el segundo lado si el primero ya decide (en `x != 0 && 10 / x > 1`, la división no llega a hacerse si `x` vale 0); uno propio es una función normal y evalúa los dos siempre.
- La coma `,` y la dirección `&` se pueden redefinir, y casi nadie debería.
- No se pueden inventar símbolos nuevos (`**` no existe) ni cambiar la prioridad: `a + b * c` multiplica primero, sea `int` o `Color`.

Y una regla para los que sí se escriben: que respeten las propiedades del símbolo. Si `a + b` es una suma, se espera que `b + a` dé lo mismo, y que `a + b + c` no dependa de dónde se pongan los paréntesis. La suma de colores con saturación cumple las dos.

::::{div}
:class: afondo

### 6 · `explicit operator bool`

A veces un objeto tiene un «sí o no» natural: un color está encendido si alguna intensidad no es cero. Un operador de conversión permite escribir `if (color)`:

```cpp
struct Color {
    int rojo;
    int verde;
    int azul;

    explicit operator bool() const {
        return rojo != 0 || verde != 0 || azul != 0;
    }
};

Color apagado{0, 0, 0};
if (apagado) { … }     // compila: dentro de un if se convierte
bool b = apagado;      // error: la conversión es explicit
int n = apagado + 1;   // error: sin explicit, valdría 1
```

`explicit` hace lo mismo que en los constructores del capítulo 6: solo convierte cuando se pide o cuando el contexto es claramente un sí o no (`if`, `while`, `!`, `&&`). Sin `explicit`, un `Color` se convertiría en `bool`, y un `bool` en `int`, y `apagado + 1` daría 1 sin una queja.

### 7 · `operator()`: objetos que se llaman

El operador de llamada convierte un objeto en algo que se usa como una función:

```cpp
struct Atenuar {
    int por_ciento;

    Color operator()(const Color& c) const {
        return Color{c.rojo * por_ciento / 100, c.verde * por_ciento / 100, c.azul * por_ciento / 100};
    }
};

const Atenuar a_la_mitad{50};
const Color tenue = a_la_mitad(amarillo);   // {127, 127, 0}
```

`a_la_mitad` es un objeto con un dato, el porcentaje, y a la vez se llama como una función. Es justo lo que hará una **lambda** en el capítulo 16: el compilador escribirá esta clase por nosotros.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Sumar dos `Color` | Una función: `mezclar(a, b)` | `operator+` | `impl Add for Color` |
| Comparar campo a campo | A mano, campo a campo | `= default` en `==` y `<=>` | `#[derive(PartialEq, PartialOrd)]` |
| Escribirlo con `println` | `printf` de cada campo | `std::formatter<Color>` | `impl Display for Color` |
| Inventar operadores nuevos | No | No | No |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Física.** La suma de colores del capítulo es la **mezcla aditiva** de la luz: rojo, verde y azul suman blanco, y son los colores de los píxeles de cualquier pantalla. James Clerk Maxwell la usó en 1861 para proyectar la primera fotografía en color, una cinta de tela escocesa fotografiada tres veces, con filtro rojo, verde y azul. La pintura es otro operador: con pigmentos, la mezcla es **sustractiva**, y amarillo con azul da verde.
- **Matemáticas.** El `+` de los números, el de los vectores, el de las matrices y el de las funciones son operaciones distintas con el mismo símbolo, y se acepta porque todas cumplen las mismas propiedades: asociativa, conmutativa, un elemento neutro. Es la regla del apartado 5: reutilizar el símbolo es un contrato. La comparación de tres vías tiene también su historia: la propuso Herb Sutter en 2017, con el nombre de «comparación consistente», y entró en C++20.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/traits","texto":"En Rust, sumar es implementar el trait `Add`, y escribir con `println!` es implementar `Display`."},
{"libro":"python","ruta":"/capitulos/clases-a-fondo","texto":"En Python, `==` es `__eq__` y la forma de escribirse es `__repr__`: los métodos con doble guion bajo."}
]}
```

## La grieta

Hasta ahora, cuando algo puede faltar, se ha usado un valor especial: `nullptr` para el puntero que no señala nada, `-1` para «no encontrado», un `Color{0, 0, 0}` para «sin color»… Pero el negro es un color de verdad, y un `-1` se puede sumar sin que nadie se entere. ¿Hay una forma de decir «aquí puede no haber nada» que el compilador entienda y que obligue a mirar antes de usar?

## Ejercicios

1. **¿Qué se llama?** Traduce cada línea a la función que llama: (a) `rojo + verde` (b) `escena += azul` (c) `a == b` (d) `a != b` (e) `std::println("{}", a)`.

2. **Saturación.** ¿Qué dan `Color{200, 100, 0} + Color{100, 200, 0}` y `Color{0, 0, 0} + Color{0, 0, 0}`? ¿Cuál es el elemento neutro de la suma de colores?

3. **Conmutativa y asociativa.** ¿Da lo mismo `a + b` que `b + a`? ¿Y `(a + b) + c` que `a + (b + c)`? Razónalo con la saturación.

4. **El orden.** Con el `<=>` del apartado 2, ordena de menor a mayor: `{0, 255, 0}`, `{255, 0, 0}`, `{0, 0, 255}`, `{0, 255, 255}`.

5. **Restar luz.** Escribe `operator-` para dos colores, que no baje de 0. ¿Es conmutativa? ¿Debería existir?

6. **Un operador sorpresa.** Alguien define `operator*` entre dos colores como «el más brillante de los dos». ¿Qué problema tiene?

::::{div}
:class: afondo
7. **Sin `explicit`.** Si `operator bool` no fuera `explicit`, ¿qué daría `int n = Color{0, 0, 0} + 1;`? ¿Y `Color{0, 0, 0} == 0`?

8. **Un atenuador más.** Con el `Atenuar` del apartado 7, ¿qué da `Atenuar{50}(Atenuar{50}(Color{255, 255, 255}))`? ¿Es exactamente la cuarta parte de 255?
::::

## Solucionario

1. (a) `operator+(rojo, verde)`. (b) `escena.operator+=(azul)`. (c) `a.operator==(b)`, escrito por el compilador. (d) `!(a == b)`: el compilador lo reescribe. (e) `std::formatter<Color>::format`, llamada desde `println`.
2. `{255, 255, 0}` y `{0, 0, 0}`. El neutro es el negro, `{0, 0, 0}`: sumarlo no cambia nada.
3. Conmutativa, sí: `std::min(x + y, 255)` es igual que `std::min(y + x, 255)`. Asociativa, también, porque las intensidades nunca son negativas: las dos formas dan `std::min(x + y + z, 255)` para cada intensidad.
4. `{0, 0, 255}`, `{0, 255, 0}`, `{0, 255, 255}`, `{255, 0, 0}`: primero manda el rojo; con el rojo empatado a 0, el verde; y con el verde empatado, el azul.
5. `Color operator-(const Color& a, const Color& b)` con `std::max(a.rojo - b.rojo, 0)` en cada intensidad. No es conmutativa. Es discutible que deba existir: «quitar luz» tiene sentido con filtros, pero si su significado no es obvio, una función con nombre, como `filtrar`, se entiende mejor.
6. `*` promete una multiplicación, con sus propiedades (por ejemplo, que multiplicar por cero dé cero, o que se pueda repartir sobre `+`). «El más brillante» no cumple ninguna de las dos: una función `mas_brillante(a, b)` dice lo que hace.

::::{div}
:class: afondo
7. `Color{0, 0, 0}` se convertiría en `false`, y `false` en 0: `n` valdría 1, sin aviso. `Color{0, 0, 0} == 0` compararía `false == 0` y daría `true`. Por eso `explicit`.
8. `{63, 63, 63}`, y no es exacto. La primera atenuación da `255 * 50 / 100 = 127` (la división entera de C++ tira los decimales: 127,5 → 127) y la segunda, `127 * 50 / 100 = 63` (63,5 → 63). Con números reales serían 63,75: los dos redondeos hacia abajo se acumulan.
::::
