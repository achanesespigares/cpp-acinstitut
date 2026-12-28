---
title: Referencias que sobreviven
subtitle: Hablarle a un actor que ya se ha ido
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

Una compañía imprime el programa de mano con el reparto. A mitad de temporada, un actor se va. El programa sigue diciendo su nombre, y quien lo lea buscará en escena a alguien que ya no está. El papel no se ha equivocado: se ha quedado viejo.

Una referencia o un puntero es eso, un nombre o una dirección en un programa de mano. Si lo señalado muere antes, la referencia sigue ahí, con la misma dirección, señalando a nadie. Se dice que **cuelga** (en inglés, *dangling*).

En el capítulo 10, `get()` dio una dirección así: el `unique_ptr` murió y la dirección siguió viva.

## La pregunta

¿En qué situaciones una referencia sobrevive a lo que señala? ¿Cuáles detecta el compilador, cuáles detecta una herramienta al ejecutar, y cuáles no detecta nadie?

## La idea

Una sola regla lo resume: **lo prestado tiene que vivir más que quien lo toma prestado**. El compilador de C++ no la comprueba entera. Avisa en los casos fáciles de ver, calla en los demás, y el programa hace algo indefinido: a veces sale bien, a veces escribe basura, a veces se para.

Las tres formas típicas de romper la regla:

- Devolver una referencia o la dirección de una variable **local**: muere al terminar la función.
- Guardar una referencia a un elemento de un `vector` que luego **se muda**.
- Guardar en un **campo** una referencia a algo que muere antes que el objeto.

## Construcción

### 1 · El actor que ya se ha ido

Esta función devuelve la dirección de su variable `nota`:

:::{tip} Predice
`nota` vale 7. ¿Qué escribe la línea 10?
:::

```cpp
#include <print>

int* preparar() {
    int nota{7};
    return &nota;
}

int main() {
    int* p = preparar();
    std::println("{}", *p);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/11-referencias-1.json","config":{"etiqueta":"-Wreturn-local-addr","idea":"Lee el aviso del compilador. Luego mira qué vale p cuando preparar ya ha terminado.","titulo":"Una dirección de un marco que ya no existe","notas":{"7":"p no vale la dirección de nota: GCC devuelve nullptr a propósito, para que el error salte en cuanto se use."}}}
```

No escribe nada: el programa se para con `SIGSEGV`. Primero, el aviso: *address of local variable 'nota' returned* [-Wreturn-local-addr]. `nota` vive en el marco de `preparar`, y ese marco desaparece en el `return`. Su dirección ya no es de nadie.

Y luego una sorpresa: `p` no vale esa dirección, sino `nullptr`. GCC, al ver que se devuelve la dirección de una variable local, devuelve `nullptr` en su lugar, a propósito. Así el error no pasa desapercibido: leer `*p` para el programa en el acto, en vez de leer lo que haya quedado en la pila. Otro compilador podría devolver la dirección de verdad, y entonces `*p` daría 7, o cualquier otra cosa, según quién haya usado después ese trozo de pila.

Con una referencia es igual: `const std::string& saludo() { std::string s{"hola"}; return s; }` da *reference to local variable 's' returned*. Y desde C++23, el caso más simple ya ni compila: `int& f(int a) { return a; }` es un error, porque el `return` de una variable local la trata como algo que se va (capítulo 9), y una referencia normal no puede atarse a eso.

### 2 · La mudanza que deja la referencia en el aire

Una referencia a un elemento de un `vector` señala dentro de su bloque del montón. Si el `vector` se muda, el bloque viejo se devuelve:

```cpp
#include <print>
#include <vector>

int main() {
    std::vector<int> notas{7, 9};
    int& primera = notas[0];
    std::println("primera: {}", primera);
    notas.push_back(6);
    std::println("notas: {}", notas);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/11-referencias-2.json","config":{"etiqueta":"invalidar","idea":"Antes del push_back, primera es otro nombre para notas[0]. Mira adónde señala después.","titulo":"La mudanza"}}
```

`notas` tenía sitio para 2. El `push_back` pide un bloque para 4, copia las notas, y devuelve el bloque viejo. `primera` sigue señalando el bloque viejo, **ya liberado**. El programa no la vuelve a leer, y por eso termina bien. Si después de la línea 8 escribiera `primera`, leería memoria devuelta: comportamiento indefinido, y GCC no avisa.

Por eso la documentación del `vector` habla de **invalidar**: `push_back` invalida todas las referencias, punteros e iteradores a sus elementos **si se muda**. `reserve` evita las mudanzas, pero la regla segura es más simple: no guardes una referencia a un elemento mientras el `vector` pueda crecer. Guarda el índice.

### 3 · Un cartel con un nombre prestado

En el capítulo 7, el `Camerino` guardaba en un campo una referencia a las llaves de `main`, que vivían más que él. Aquí es al revés:

```cpp
#include <print>
#include <string>

class Cartel {
public:
    explicit Cartel(const std::string& nombre) : nombre_{nombre} {}

private:
    const std::string& nombre_;
};

Cartel hacer_cartel() {
    std::string nombre{"Ana Martínez Ruiz"};
    Cartel cartel{nombre};
    return cartel;
}

int main() {
    Cartel cartel = hacer_cartel();
    std::println("El cartel está colgado");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/11-referencias-3.json","config":{"etiqueta":"campo referencia","idea":"Mira el campo nombre_ de cartel cuando hacer_cartel ya ha terminado.","titulo":"El programa de mano viejo","sso":true,"notas":{"9":"La flecha vuelve a la línea 15 porque GCC le da ese número de línea al código que sale de la función: el return no se repite."}}}
```

`cartel.nombre_` es otro nombre para el `nombre` de `hacer_cartel`, que muere en el `return`, y su bloque del montón con él. `cartel` sigue vivo en `main`, con un campo que señala a nadie. Y de eso GCC no avisa: su único aviso dice que `cartel` no se usa. GCC no sigue la referencia de un campo a lo largo de las funciones. Si `Cartel` tuviera una función que devolviera `nombre_` y `main` la usara, escribiría basura, o se pararía, o escribiría «Ana Martínez Ruiz» por casualidad.

**Una referencia en un campo es una promesa**: «lo que señalo vivirá más que yo». A veces se puede cumplir, como con las llaves del `Camerino`. Cuando no se sabe, el arreglo es dejar de prestar: el campo pasa a ser `std::string nombre_;`, una copia del nombre que es del cartel y muere con él.

### 4 · Quién avisa y quién no

GCC con `-Wall -Wextra` ve unos casos y no ve otros. Comprobado con GCC 15.2:

| Situación | GCC 15 |
|---|---|
| Devolver la dirección de una variable local | Aviso: *address of local variable returned* (y devuelve `nullptr`) |
| Devolver una referencia a una variable local | Aviso: *reference to local variable returned* |
| `int& f(int a) { return a; }` | Error, desde C++23 |
| Guardar la referencia que devuelve una función a la que se le pasa un temporal | Aviso: *possibly dangling reference to a temporary* [-Wdangling-reference] |
| Referencia a un elemento y luego `push_back` | Nada |
| Campo referencia a algo que muere antes | Nada |
| `std::string_view` de un `string` temporal | Nada |

La cuarta fila merece un ejemplo, porque es la más traicionera:

```cpp
const std::string& mas_largo(const std::string& a, const std::string& b) {
    return a.size() > b.size() ? a : b;
}

const std::string& ganador = mas_largo(std::string{"Ana Martínez Ruiz"}, "Luis");
```

`mas_largo` es correcta: devuelve uno de los dos que le han prestado. Pero los dos son temporales que mueren en el punto y coma, y `ganador` se queda colgando. GCC lo sospecha, y por eso dice *possibly*: no mira dentro de `mas_largo`, solo ve una referencia que sale de una llamada con temporales. Si se escribe `std::string ganador = …`, se copia el texto antes de que mueran, y el aviso desaparece.

### 5 · El detector: `-fsanitize=address`

Para los casos que el compilador no ve hay una herramienta que mira **al ejecutar**: AddressSanitizer, que viene con GCC. Se compila con `-fsanitize=address`, y el programa vigila cada lectura y cada escritura. En cuanto una toca memoria que ya no es de nadie, se para y lo dice. Con los programas de los apartados 2 y 3, añadiendo la lectura que faltaba:

- Leer `primera` después del `push_back`: *ERROR: AddressSanitizer: heap-use-after-free*, uso del montón después de liberarlo.
- Leer el nombre del cartel: *ERROR: AddressSanitizer: stack-use-after-return*, uso de la pila de una función que ya ha vuelto.

Cuesta: el programa va unas dos veces más lento y gasta más memoria. Por eso se usa al probar, no en el programa que se entrega. El capítulo 24 lo usa a fondo.

::::{div}
:class: afondo

### 6 · Alargar la vida de un temporal

Hay un caso en que una referencia a un temporal **sí** es segura:

```cpp
std::string titulo() {
    return "Hamlet";
}

const std::string& t = titulo();
std::println("{}", t);
```

Escribe `Hamlet`. Cuando una referencia `const&` local se ata **directamente** a un temporal, C++ alarga la vida del temporal hasta que muere la referencia. Pero solo directamente: si el temporal pasa por una función que devuelve una referencia, como `mas_largo`, la regla no llega hasta él, y muere en el punto y coma. Lo seguro sigue siendo lo simple: `std::string t = titulo();`, que con la elisión del capítulo 8 no copia nada.

### 7 · `string_view`, una referencia con otro nombre

`std::string_view` es una vista de un texto: una dirección y una longitud, sin texto propio. Es muy útil para pasar texto a funciones sin copiarlo. Pero es un préstamo, igual que `const std::string&`, y nada en su nombre lo dice:

```cpp
std::string_view vista = std::string{"un texto bastante largo"};
std::println("{}", vista);
```

El `string` temporal muere en el punto y coma de la primera línea, y con él su bloque del montón. `vista` señala un bloque devuelto, sin un solo aviso de GCC. Con GCC escribe basura; con AddressSanitizer, *heap-use-after-free*. Un `string_view` es buen parámetro y mal campo: dentro de una función, el texto prestado vive mientras dura la llamada; guardado, nadie sabe cuánto.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Devolver la dirección de una local | Aviso (y GCC devuelve `NULL`) | Aviso; error en el caso simple desde C++23 | No compila (E0106, E0515) |
| Referencia a un elemento y luego crecer | Puntero colgado, sin aviso | Referencia colgada, sin aviso | No compila (E0502) |
| Lo prestado muere antes | Sin aviso | Sin aviso, salvo algún caso | No compila (E0597) |
| Quién comprueba la regla | Nadie (ASan al ejecutar) | Nadie del todo (avisos, ASan) | El compilador: el verificador de préstamos |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Seguridad.** Esto no es un detalle de examen. Microsoft contó en 2019 que cerca del 70 % de las vulnerabilidades a las que asigna un CVE cada año son errores de memoria. El proyecto Chromium, que hace Chrome, da la misma cifra para sus fallos de seguridad graves, y precisa que la mitad son usos de memoria ya liberada: referencias que sobreviven.
- **Bibliotecas.** Una ficha de préstamo apunta a un libro de la estantería. Si el libro se expurga y su sitio lo ocupa otro, la ficha sigue diciendo «estantería 12, balda 3», y quien vaya encontrará un libro, pero no el suyo. Es el uso después de liberar: la dirección es buena, lo que hay en ella ya no.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/vidas","texto":"Las vidas de las referencias, comprobadas por el compilador: lo prestado tiene que vivir más."},
{"libro":"c","ruta":"/capitulos/sanitizers","texto":"AddressSanitizer en C: el mismo `heap-use-after-free`, con `malloc` y `free`."}
]}
```

## La grieta

La parte II ha seguido la vida de un objeto de principio a fin: nace, copia, se mueve, tiene dueño y presta. Pero todos los objetos de una clase han sido iguales. Una compañía tiene focos, cañones de luz y proyectores: todos se encienden y se apagan, cada uno a su manera. ¿Se puede escribir un programa que encienda «una luz» sin saber cuál es, y que cada una haga lo suyo?

## Ejercicios

1. **¿Cuelga?** ¿En cuáles de estas funciones queda colgando lo que se devuelve? (a) `int& primero(std::vector<int>& v) { return v[0]; }` (b) `int& doble(int x) { x *= 2; return x; }` (c) `const std::string& nombre(const Actor& a) { return a.nombre; }`

2. **Sin mudanza.** En el programa del apartado 2, ¿qué línea añadirías antes de `int& primera` para que `primera` siga siendo válida después del `push_back`? ¿Por qué es una solución frágil?

3. **El índice.** Reescribe el apartado 2 guardando el índice en vez de la referencia. ¿Qué escribe `notas[i]` después del `push_back`?

4. **Arreglar el cartel.** Cambia el campo del apartado 3 para que el cartel tenga su propio nombre. ¿Qué cambia en el montón, en el último paso?

5. **¿Avisa?** Para cada caso, di si GCC avisa: (a) `int* p = &v[0]; v.push_back(1);` (b) `std::string_view s = std::string{"hola"};` (c) `const int& r = std::max(1, 2);`

6. **El nombre artístico.** En el capítulo 4, una referencia era un nombre artístico. ¿Por qué una referencia de **parámetro**, como `const Foco& f`, casi nunca cuelga, y una de **campo** sí?

::::{div}
:class: afondo
7. **Hamlet otra vez.** ¿Es seguro este código, y cuánto vale `t`? `const std::string& t = std::string{"Hamlet"}.substr(0, 3);` ¿Y este? `const std::string& t = mas_largo(titulo(), "Rey Lear");`

8. **Una vista que dura.** ¿Por qué `void saludar(std::string_view nombre) { std::println("Hola, {}", nombre); }` es segura aunque se llame con `saludar(std::string{"Ana"})`?
::::

## Solucionario

1. (a) No: `v` es del que llama y sigue vivo. (b) Sí: `x` es local; con GCC 15 y C++23 ni compila. (c) No, si el `Actor` que se pasa vive más que la referencia devuelta; si se llama con un `Actor` temporal, sí cuelga.
2. `notas.reserve(3);` (o más): sin mudanza, el bloque no cambia. Es frágil porque basta con que alguien añada otro `push_back` para que vuelva a mudarse, y nada avisa.
3. `std::size_t i{0};` y luego `notas[i]`: escribe 7. Un índice no señala un bloque, sino un sitio dentro del `vector`, sea cual sea su bloque.
4. `std::string nombre_;`. El cartel tiene su propio texto y su propio bloque del montón, que vive mientras viva `cartel`. Al final de `main` se libera junto con él.
5. (a) No. (b) No. (c) Sí: *possibly dangling reference to a temporary*, porque `std::max` devuelve una referencia a uno de los dos temporales.
6. Un parámetro vive solo mientras dura la llamada, y lo que se presta es del que llama, que sigue vivo hasta que la función vuelve. Un campo vive lo que viva el objeto, que puede ser mucho más que lo prestado.

::::{div}
:class: afondo
7. El primero es seguro: `substr` devuelve un `string` nuevo (por valor), y la referencia se ata directamente a ese temporal, que vive con ella: si escribes `t`, sale `Ham`. El segundo, no: los dos temporales, el de `titulo()` y el que se hace con `"Rey Lear"`, pasan por `mas_largo`, que devuelve una referencia, y los dos mueren en el punto y coma; GCC avisa con -Wdangling-reference.
8. El temporal `std::string{"Ana"}` muere al final de la línea que llama, es decir, **después** de que `saludar` termine. La vista solo se usa dentro de la llamada. Un parámetro `string_view` es el uso pensado: prestar mientras dura la llamada.
::::
