---
title: "Mover: std::move"
subtitle: Entregar el baúl
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

La gira termina y el baúl vuelve al teatro. Nadie encarga un baúl nuevo para copiar dentro las piezas y quemar después el viejo: se le **entrega** el baúl al teatro, con todo lo que lleva. Cambia la etiqueta del dueño y nada más.

En el capítulo 8, el `vector` de focos hacía justo lo absurdo. Copiaba los focos temporales, que morían al acabar su línea, y copiaba los focos del bloque viejo antes de tirarlos. De siete copias, cinco sobraban.

## La pregunta

Si un objeto no va a volver a usarse, ¿cómo se le **quita** lo que tiene, en vez de copiarlo? ¿Y cómo sabe C++ que no va a volver a usarse?

## La idea

**Mover** es hacer un objeto nuevo llevándose lo de otro: el bloque del montón cambia de dueño y no se copia ni una pieza. El original no muere en ese momento. Se queda **vacío**, y su destructor, cuando llegue, no tiene nada que devolver.

Hay dos casos en que mover es seguro:

- El original es un **temporal**, sin nombre: nadie podrá volver a usarlo.
- El original tiene nombre, pero quien escribe el programa da **permiso** con `std::move`.

Para eso hay un tipo nuevo de referencia, `Atrezo&&`, «una referencia a algo que se va», y dos funciones nuevas: el **constructor de movimiento** y la **asignación de movimiento**.

## Construcción

### 1 · El temporal que se va

Este `Atrezo` tiene un constructor que recibe `Atrezo&&`:

:::{tip} Predice
En el montón hay dos bloques: el del `vector` y el del baúl. Cuando el baúl temporal entra en el `vector`, ¿cuántos bloques nuevos se piden?
:::

```cpp
#include <print>
#include <vector>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{new int[n]{}} {}

    Atrezo(Atrezo&& original) noexcept : n_{original.n_}, piezas_{original.piezas_} {
        original.n_ = 0;
        original.piezas_ = nullptr;
    }

    ~Atrezo() {
        delete[] piezas_;
    }

    int tamano() const {
        return n_;
    }

private:
    int n_;
    int* piezas_;
};

int main() {
    std::vector<Atrezo> baules;
    baules.reserve(2);
    baules.push_back(Atrezo{3});
    std::println("{} piezas", baules[0].tamano());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-1.json","config":{"etiqueta":"constructor de movimiento","idea":"Sigue el bloque 2: primero es del baúl temporal y después del baúl del vector. Nadie pide un bloque nuevo.","titulo":"Entregar el baúl","notas":{"11":"delete[] de nullptr no hace nada: el temporal está vacío y no tiene nada que devolver."}}}
```

Ninguno. `Atrezo{3}` es un temporal: nace en la línea 29 y muere en el punto y coma. Como no tiene nombre, nadie puede volver a usarlo, y C++ elige para él el constructor que recibe `Atrezo&&`. Ese constructor:

1. `n_{original.n_}` y `piezas_{original.piezas_}`: se queda con el número de piezas y con **la dirección del bloque**. No pide nada al montón ni copia ninguna pieza.
2. `original.n_ = 0` y `original.piezas_ = nullptr`: deja al temporal **vacío**. Es la parte que no se puede olvidar: si el temporal siguiera señalando el bloque, al morir lo devolvería, y el baúl del `vector` se quedaría con un bloque ya devuelto.

Después muere el temporal, y su destructor hace `delete[] nullptr`, que no hace nada. Es legal y está pensado para esto.

Copiar un baúl de un millón de piezas pide un bloque y copia el millón. Moverlo copia un número y una dirección, tenga las piezas que tenga.

### 2 · `std::move`: dar permiso

Un objeto con nombre no se mueve solo, aunque no vaya a usarse más: C++ no lo adivina. Hay que darle permiso con `std::move`, de `<utility>`:

:::{tip} Predice
¿Cuántas piezas dice que tiene `baul` al final?
:::

```cpp
#include <print>
#include <utility>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{new int[n]{}} {}

    Atrezo(Atrezo&& original) noexcept : n_{original.n_}, piezas_{original.piezas_} {
        original.n_ = 0;
        original.piezas_ = nullptr;
    }

    ~Atrezo() {
        delete[] piezas_;
    }

    int tamano() const {
        return n_;
    }

private:
    int n_;
    int* piezas_;
};

int main() {
    Atrezo baul{3};
    Atrezo gira{std::move(baul)};
    std::println("baul: {} piezas", baul.tamano());
    std::println("gira: {} piezas", gira.tamano());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-2.json","config":{"etiqueta":"std::move","idea":"Después de la línea 28, baul sigue en la pila, pero ya no señala ningún bloque.","titulo":"El baúl vacío","notas":{"19":"baul está vacío: delete[] de nullptr no hace nada."}}}
```

Cero. `gira` se ha llevado el bloque, y `baul` se ha quedado en el escenario, vivo y vacío.

El nombre engaña: **`std::move` no mueve nada**. Solo convierte `baul` en algo que se puede tratar como si se fuera, y así C++ elige el constructor de movimiento. Quien mueve es ese constructor. Si la clase no lo tuviera, la misma línea haría una copia.

Y tiene un precio: después de `std::move(baul)`, el programa promete no contar con lo que había en `baul`. Puede asignarle otra cosa o dejarlo morir. Lo que valga mientras tanto depende de la clase: el nuestro dice 0 porque así lo escribimos en el constructor de movimiento.

:::{note} El constructor de copia ha desaparecido
Al escribir un constructor de movimiento, el compilador deja de escribir el de copia. Con esta clase, `Atrezo gira{baul};` no compila: *use of deleted function 'constexpr Atrezo::Atrezo(const Atrezo&)'*, y añade la razón: *'Atrezo' declares a move constructor or move assignment operator*. Si quieres las dos cosas, escribe las dos.
:::

### 3 · La asignación de movimiento

Igual que en el capítulo 8, nacer no es lo único. `gira = std::move(baul)` convierte un objeto que **ya existe** en el dueño del baúl de otro:

```cpp
#include <print>
#include <utility>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{new int[n]{}} {}

    Atrezo& operator=(Atrezo&& original) noexcept {
        if (this == &original) {
            return *this;
        }
        delete[] piezas_;
        n_ = original.n_;
        piezas_ = original.piezas_;
        original.n_ = 0;
        original.piezas_ = nullptr;
        return *this;
    }

    ~Atrezo() {
        delete[] piezas_;
    }

    int tamano() const {
        return n_;
    }

private:
    int n_;
    int* piezas_;
};

int main() {
    Atrezo baul{3};
    Atrezo gira{2};
    gira = std::move(baul);
    std::println("baul: {} piezas", baul.tamano());
    std::println("gira: {} piezas", gira.tamano());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-3.json","config":{"etiqueta":"operator= de movimiento","idea":"gira tenía su propio baúl. Mira qué hace con él antes de quedarse con el de baul.","titulo":"Cambiar de baúl","notas":{"25":"baul está vacío: delete[] de nullptr no hace nada."}}}
```

Son los pasos de la asignación de copia, con una diferencia en el medio:

- La pregunta de la línea 9, por si alguien escribe `baul = std::move(baul)`.
- `delete[] piezas_`: `gira` devuelve **su** baúl, el de 2 piezas. Si no, se perdería.
- Se queda con el número y la dirección del baúl de `baul`, **sin pedir ni copiar nada**.
- Deja a `baul` vacío.

Al final, en el montón queda un solo bloque, el de 3 piezas, y es de `gira`.

### 4 · Las siete copias, otra vez

El `Foco` del capítulo 8 aprende a moverse, y avisa también cuando lo hace:

:::{tip} Predice
En el capítulo 8 salían siete copias. ¿Cuántas quedan ahora, y cuántos movimientos?
:::

```cpp
#include <print>
#include <vector>

class Foco {
public:
    explicit Foco(int n) : n_{n} {}

    Foco(const Foco& original) : n_{original.n_} {
        std::println("  copia del foco {}", n_);
    }

    Foco(Foco&& original) noexcept : n_{original.n_} {
        std::println("  se lleva el foco {}", n_);
    }

    int numero() const {
        return n_;
    }

private:
    int n_;
};

void revisar(Foco f) {
    std::println("Reviso el foco {}", f.numero());
}

int main() {
    const Foco primero{1};
    revisar(primero);
    std::vector<Foco> focos;
    focos.push_back(primero);
    focos.push_back(Foco{2});
    focos.push_back(Foco{3});
    std::println("{} focos", focos.size());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-4.json","config":{"etiqueta":"copias y movimientos","idea":"Cuenta en la terminal las líneas «copia» y las líneas «se lleva».","titulo":"Dos copias"}}
```

Dos copias y cinco movimientos:

- `revisar(primero)` y `push_back(primero)` siguen copiando. `primero` tiene nombre y nadie ha dado permiso; además es `const`, y de un `const` no se puede quitar nada.
- El foco temporal de cada `push_back` se **mueve** dentro del `vector`: los focos 2 y 3.
- En las dos mudanzas, el `vector` **mueve** los focos del bloque viejo al nuevo: el 1, y luego el 1 y el 2. Nadie los va a usar en el bloque viejo, así que el `vector` se los lleva.

Aquí mover y copiar cuestan lo mismo, porque un `Foco` es un `int`. Pero si cada foco tuviera un `vector` de un millón de valores, cinco de las siete veces ya no se copiaría el millón.

### 5 · La palabra `noexcept`

Los dos constructores de movimiento llevan `noexcept`. Es una promesa: **esta función no lanzará ninguna excepción**, la forma de avisar de un error que llega en el capítulo 15. Parece un detalle, pero sin ella, el programa del apartado 4 escribe esto:

```text
  copia del foco 1
Reviso el foco 1
  copia del foco 1
  se lleva el foco 2
  copia del foco 1
  se lleva el foco 3
  copia del foco 1
  copia del foco 2
3 focos
```

Los temporales se siguen moviendo, pero **las mudanzas vuelven a copiar**. El `vector` tiene un motivo. Si a mitad de mudanza falla una copia, el bloque viejo sigue intacto y el `vector` puede dejarlo todo como estaba. Si falla un movimiento, los focos ya movidos están vacíos en el bloque viejo, y no hay vuelta atrás. Así que el `vector` solo mueve si le prometes que mover no falla. Si no, y si el objeto sabe copiarse, copia, por si acaso.

La regla es sencilla: **un constructor de movimiento lleva `noexcept`**. Coger un número y una dirección no puede fallar.

### 6 · La regla del cero, otra vez

El `Actor` del capítulo 8 tenía un `string` y un `vector`, y se copiaba bien sin escribir nada. También se mueve bien sin escribir nada: el compilador escribe un constructor de movimiento que mueve cada campo.

```cpp
#include <print>
#include <string>
#include <utility>
#include <vector>

struct Actor {
    std::string nombre;
    std::vector<int> funciones;
};

int main() {
    Actor ana{"Ana Martínez Ruiz", {12, 13}};
    Actor gira{std::move(ana)};
    std::println("ana: [{}] {}", ana.nombre, ana.funciones);
    std::println("gira: [{}] {}", gira.nombre, gira.funciones);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-5.json","config":{"etiqueta":"regla del cero","idea":"El nombre es largo, así que vive en el montón. Mira de quién son los dos bloques antes y después de la línea 13.","titulo":"La gira se lo lleva todo","sso":true}}
```

En el montón hay dos bloques, el del nombre y el de las funciones. Después de la línea 13 son los mismos dos bloques, ahora de `gira`. A `ana` le quedan un texto vacío y un `vector` vacío.

En general, con los tipos de la biblioteca, el estándar solo promete que el original queda **válido pero sin especificar**: se puede usar, pero no sabes qué vale. Con GCC, un `string` o un `vector` movido se queda vacío, como aquí. No te fíes de eso: después de mover, asigna o deja morir.

Con las dos funciones nuevas, la regla de tres del capítulo 8 se convierte en la **regla de cinco**: destructor, constructor de copia, asignación de copia, constructor de movimiento y asignación de movimiento. Si escribes una, piensa en las cinco. Pero la **regla del cero** sigue ganando: si los campos son `vector`, `string` y compañía, no escribas ninguna. El `Actor` se copia, se mueve y se destruye bien sin una línea más.

::::{div}
:class: afondo

### 7 · `return std::move`, el movimiento que estorba

Parece buena idea mover al devolver: «este objeto se va a acabar, que se lo lleven». Pero GCC avisa:

```cpp
#include <print>
#include <utility>

class Foco {
public:
    explicit Foco(int n) : n_{n} {}

    Foco(const Foco& original) : n_{original.n_} {
        std::println("  copia del foco {}", n_);
    }

    Foco(Foco&& original) noexcept : n_{original.n_} {
        std::println("  se lleva el foco {}", n_);
    }

    int numero() const {
        return n_;
    }

private:
    int n_;
};

Foco preparar() {
    Foco f{9};
    return std::move(f);
}

int main() {
    Foco h{preparar()};
    std::println("foco {}", h.numero());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-6.json","config":{"etiqueta":"-Wpessimizing-move","idea":"Lee el aviso. Luego mira cuántos focos nacen: f y h son dos objetos distintos.","titulo":"Mover de más"}}
```

*Moving a local object in a return statement prevents copy elision*: mover un objeto local en un `return` impide la elisión. En el capítulo 8 viste que al devolver un objeto, GCC lo construye directamente donde va a vivir: `f` y `h` serían **el mismo** objeto, sin copia ni movimiento. Con `std::move(f)`, la expresión ya no es «el objeto `f`» sino «permiso para llevarse `f`», y GCC tiene que hacer dos objetos y mover uno al otro.

Sin el `std::move`, el programa no escribe ninguna línea «se lleva». Y aunque no pudiera evitarse el objeto, C++ ya trata como un temporal la variable local que se devuelve: la movería solo. **En un `return`, nunca `std::move`.**

### 8 · Mover un `const`

¿Y si se da permiso para mover algo que es `const`?

```cpp
#include <print>
#include <utility>

class Foco {
public:
    explicit Foco(int n) : n_{n} {}

    Foco(const Foco& original) : n_{original.n_} {
        std::println("  copia del foco {}", n_);
    }

    Foco(Foco&& original) noexcept : n_{original.n_} {
        std::println("  se lleva el foco {}", n_);
    }

    int numero() const {
        return n_;
    }

private:
    int n_;
};

int main() {
    const Foco primero{1};
    Foco otro{std::move(primero)};
    std::println("foco {}", otro.numero());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/09-mover-7.json","config":{"etiqueta":"const","idea":"Hay std::move, pero mira qué constructor se llama.","titulo":"La estatua no se deja vaciar"}}
```

Se llama al constructor de **copia**, sin ningún aviso. Mover vacía el original, y un `const` no se puede cambiar: es la estatua del capítulo 2. `std::move(primero)` da un `const Foco&&`, que no encaja con `Foco&&` pero sí con `const Foco&`, así que C++ copia.

Ya lo pedían en 2002 quienes propusieron el movimiento: mover desde un `const` tenía que estar prohibido. Si un `std::move` no parece hacer efecto, mira si el original es `const`.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Entregar un bloque a otro | Copiar el puntero y poner `NULL` en el viejo, a mano | Constructor de movimiento; `std::move` da permiso | Asignar: `let gira = baul;` |
| El original, después | Lo que dejes tú | Vivo: vacío, o «válido sin especificar» | No se puede usar: no compila (E0382) |
| Si se olvida vaciar el original | Dos dueños, `double free` | Dos dueños, `double free` | No se puede olvidar: lo hace el lenguaje |
| Si el tipo no sabe moverse | — | Se copia, en silencio | Todo tipo sabe moverse |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Derecho.** Vender una casa no es construir otra igual para el comprador. La casa no se mueve de sitio: cambia el nombre del dueño en el registro de la propiedad, y el vendedor sigue existiendo, pero ya sin casa. Es el constructor de movimiento: un bloque que no se toca y una etiqueta que cambia de mano.
- **Historia.** El movimiento llegó tarde a C++. Lo propusieron Howard Hinnant, Peter Dimov y Dave Abrahams el 10 de septiembre de 2002, en el documento N1377, que ya inventaba la referencia `&&`. Entró en el lenguaje con C++11, en 2011, casi diez años después. Antes, los programas de C++ copiaban los temporales sin remedio.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/propiedad","texto":"En Rust, asignar **siempre** mueve, y el compilador no deja volver a usar el original."},
{"libro":"c","ruta":"/capitulos/malloc","texto":"Una función devuelve la dirección de un bloque y quien la llama pasa a ser su dueño: en C, entregar es pasar la dirección y fiarse."}
]}
```

## La grieta

Mover a mano funciona, pero cada clase que guarda un bloque repite lo mismo: el destructor que devuelve, el constructor de movimiento que se lleva la dirección y vacía el original, la asignación que devuelve lo suyo antes de quedarse con lo ajeno. Y basta con olvidar un `nullptr` para volver al `double free`. ¿No habría una pieza que hiciera solo eso, ser **el dueño** de un bloque, y que la clase pudiera usar como campo para quedarse en la regla del cero?

## Ejercicios

1. **Lo que queda.** ¿Qué escriben estas líneas con GCC? `std::string a{"Ana"}; std::string b{std::move(a)}; std::println("[{}] [{}]", a, b);`. ¿Lo promete el estándar?

2. **¿Copia, movimiento o nada?** Con un `Atrezo` que tiene constructor de copia y de movimiento, ¿qué constructor se llama en cada línea? (a) `Atrezo b{a};` (b) `Atrezo c{std::move(a)};` (c) `Atrezo d{Atrezo{4}};` (d) `v.push_back(Atrezo{4});`

3. **Con `reserve`.** En el programa del apartado 4, añade `focos.reserve(3);` antes de los `push_back`. ¿Cuántas copias y cuántos movimientos quedan?

4. **El olvido.** Un constructor de movimiento se queda con la dirección, pero no pone `original.piezas_ = nullptr`. ¿Qué pasa al terminar `Atrezo gira{std::move(baul)};`? ¿Avisa el compilador?

5. **Sin escribir nada.** ¿Se puede mover el `Actor` del apartado 6? ¿Quién escribe la función que lo hace? ¿Qué le pasa a un `Actor` con un nombre de 3 letras?

6. **¿Dónde sobra?** ¿En cuál de estas líneas sobra el `std::move`, y por qué? (a) `focos.push_back(std::move(f));` y `f` no se vuelve a usar (b) `return std::move(f);` con `f` local (c) `Foco g{std::move(primero)};` con `primero` `const`.

::::{div}
:class: afondo
7. **Un nombre que se va.** Dentro del constructor de movimiento, `original` es un `Atrezo&&`. Si ese constructor llamara a otra función con `original`, ¿le pasaría algo que se va, o algo con nombre? ¿Por qué C++ lo decide así?

8. **Mover e intercambiar.** La asignación de movimiento también se puede escribir intercambiando: `Atrezo& operator=(Atrezo&& original) noexcept { std::swap(n_, original.n_); std::swap(piezas_, original.piezas_); return *this; }`. Tras `gira = std::move(baul);`, con `baul` de 3 piezas y `gira` de 2, ¿cuántas piezas dice tener `baul`? ¿Quién devuelve el baúl viejo de `gira`, y cuándo?
::::

## Solucionario

1. `[] [Ana]`. El estándar no lo promete: un `string` movido queda válido, pero sin un valor fijado. Que GCC lo deje vacío es cosa de GCC.
2. (a) copia. (b) movimiento. (c) **ninguno**: el temporal se construye directamente en `d`, la elisión del capítulo 8. (d) movimiento: el temporal no tiene nombre.
3. Dos copias (`revisar` y `push_back(primero)`) y dos movimientos (los temporales 2 y 3). Sin mudanzas, sobran los otros tres.
4. Los dos objetos señalan el mismo bloque. Al morir, cada uno lo devuelve: `free(): double free detected in tcache 2` y `SIGABRT`. El compilador no avisa: para él, el constructor es correcto.
5. Sí. Lo escribe el compilador, que mueve el `string` y el `vector` campo a campo. Un nombre de 3 letras cabe dentro del propio `string` (capítulo 5): no hay bloque que entregar, así que se copian esas letras, y el original queda vacío igualmente.
6. (b): impide la elisión y GCC avisa con `-Wpessimizing-move`. (c): no sobra, pero no sirve, porque de un `const` no se puede mover y se copia. (a) es el uso bueno: da permiso a quien no lo tenía.

::::{div}
:class: afondo
7. Algo con nombre. Un `&&` con nombre se trata como un objeto normal, porque podría usarse en la línea siguiente. Si dentro del constructor se moviera sin querer, el resto del constructor encontraría `original` vacío. Para pasarlo como algo que se va, hay que volver a dar permiso: `std::move(original)`.
8. `baul` dice 2: se ha quedado con el baúl viejo de `gira`. Lo devuelve el destructor de `baul`, cuando `baul` muera al final de su escena, no en la asignación. Funciona y es corto, pero el bloque viejo vive más de lo necesario. Con baúles pequeños da igual; con un baúl que cierra un archivo o una conexión, puede importar.
::::
