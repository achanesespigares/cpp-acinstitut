---
title: Copiar
subtitle: Un baúl de verdad
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

Toda obra seria tiene suplentes. La suplente de Ana se sabe el mismo papel, pero tiene **su propio guion**: si apunta algo en el margen, el de Ana sigue limpio.

Con el atrezo pasa lo mismo. Si la compañía de gira necesita un baúl igual que el del teatro, se encarga **otro baúl** y se meten dentro las mismas piezas. Lo que no sirve es fotocopiar la etiqueta con la dirección del almacén: habría dos etiquetas y un solo baúl.

En el capítulo 7, copiar un `Atrezo` hacía justo eso: copiar la etiqueta.

## La pregunta

¿Qué significa **copiar** un objeto? ¿Quién decide cómo se hace, y qué pasa si nadie lo decide?

## La idea

Copiar es hacer un objeto nuevo **igual** a otro e **independiente** de él: lo que le pase a uno no le pasa al otro.

Si no dices nada, C++ copia campo a campo. Eso funciona cuando cada campo sabe copiarse: un `int`, un `string`, un `vector`. Falla cuando un campo es un puntero que es dueño de algo: se copia la dirección, no lo que hay en ella.

Para esos casos se le enseña a la clase a copiarse con dos funciones:

- El **constructor de copia**, `Atrezo(const Atrezo& original)`: hace un objeto **nuevo** a partir de otro.
- La **asignación de copia**, `operator=`: convierte un objeto que **ya existe** en una copia de otro.

## Construcción

### 1 · La suplente

Si todos los campos saben copiarse, la copia sale bien sin escribir nada:

:::{tip} Predice
Después de cambiar la suplente, ¿qué escribe la línea de Ana?
:::

```cpp
#include <print>
#include <string>
#include <vector>

struct Actor {
    std::string nombre;
    std::vector<int> funciones;
};

int main() {
    Actor ana{"Ana", {12, 13}};
    Actor suplente{ana};
    suplente.nombre = "Ana, la suplente";
    suplente.funciones.push_back(14);
    std::println("{}: {}", ana.nombre, ana.funciones);
    std::println("{}: {}", suplente.nombre, suplente.funciones);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-1.json","config":{"etiqueta":"copia","idea":"Después de la línea 12, mira el montón: ¿cuántos bloques hay?","titulo":"La suplente","sso":true}}
```

`Actor suplente{ana}` hace una copia. El compilador ha escrito él solo un constructor de copia que copia `nombre` y `funciones`. Y como cada uno sabe copiarse, la suplente tiene **su propio** texto y **su propio** bloque en el montón. En la memoria hay dos bloques, uno por `vector`.

Cambiar la suplente no toca a Ana. Es una copia de verdad: igual al principio, independiente después.

### 2 · El constructor de copia

El `Atrezo` del capítulo 7 guardaba sus piezas en un bloque del montón, con un puntero. Ahora sabe copiarse:

```cpp
#include <algorithm>
#include <print>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{new int[n]{}} {}

    Atrezo(const Atrezo& original) : n_{original.n_}, piezas_{new int[original.n_]{}} {
        std::copy_n(original.piezas_, n_, piezas_);
    }

    ~Atrezo() {
        delete[] piezas_;
    }

    void poner(int i, int pieza) {
        piezas_[i] = pieza;
    }

    int ver(int i) const {
        return piezas_[i];
    }

private:
    int n_;
    int* piezas_;
};

int main() {
    Atrezo baul{3};
    baul.poner(0, 7);
    Atrezo gira{baul};
    gira.poner(0, 9);
    std::println("baul: {}", baul.ver(0));
    std::println("gira: {}", gira.ver(0));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-2.json","config":{"etiqueta":"constructor de copia","idea":"Al copiar, gira pide su propio bloque y copia las piezas. Luego cada uno va por su lado.","titulo":"Un baúl de verdad"}}
```

Lo nuevo es la línea 8. Se reconoce porque recibe un objeto de **su misma clase**, por `const &`:

1. `n_{original.n_}`: el mismo número de piezas.
2. `piezas_{new int[original.n_]{}}`: un bloque **nuevo**, solo suyo.
3. `std::copy_n(original.piezas_, n_, piezas_)`: copia `n_` piezas del bloque del original al suyo. Viene de `<algorithm>`.

Fíjate en que una función de la clase puede leer `original.piezas_`, aunque sea privado. `private` protege la clase de quien está fuera, no un objeto de otro de su misma clase.

`gira` es el baúl para la gira: en el montón hay dos bloques. `gira.poner(0, 9)` cambia el suyo, y `baul` sigue con su 7. Al terminar, cada uno devuelve su bloque: ya no hay `double free`.

### 3 · La asignación olvidada

Copiar no es lo único que hace copias. Mira la línea 32:

```cpp
#include <algorithm>
#include <print>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{new int[n]{}} {}

    Atrezo(const Atrezo& original) : n_{original.n_}, piezas_{new int[original.n_]{}} {
        std::copy_n(original.piezas_, n_, piezas_);
    }

    ~Atrezo() {
        delete[] piezas_;
    }

    void poner(int i, int pieza) {
        piezas_[i] = pieza;
    }

    int ver(int i) const {
        return piezas_[i];
    }

private:
    int n_;
    int* piezas_;
};

int main() {
    Atrezo baul{3};
    Atrezo gira{2};
    gira = baul;
    std::println("Asignado");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-3.json","config":{"etiqueta":"avisa y se para","idea":"La copia está bien hecha. Pero la línea 32 no es una copia: es una asignación.","titulo":"La asignación olvidada","notas":{"7":"gira ya existía, así que no se ha llamado al constructor de copia. La asignación que escribe el compilador ha copiado el puntero: el bloque 2 se ha quedado sin dueño y el bloque 1 tiene dos."}}}
```

`gira = baul` no crea a `gira`: `gira` ya existía, con su bloque de 2 piezas. Esto es una **asignación**, y para asignar no se usa el constructor de copia sino `operator=`. Como no lo hemos escrito, lo ha escrito el compilador: copia campo a campo, el puntero también. Vuelven los dos males del capítulo 7: el bloque de `gira` se queda sin dueño, y el de `baul` se devuelve dos veces.

Esta vez, GCC avisa, gracias a `-Wextra`: *implicitly-declared 'constexpr Atrezo& Atrezo::operator=(const Atrezo&)' is deprecated*, porque la clase tiene un constructor de copia propio. El compilador sospecha que, si escribiste uno, te falta el otro.

### 4 · Asignar bien

Una asignación tiene que hacer tres cosas: devolver lo que el objeto tenía, copiar lo del otro y devolverse a sí misma.

```cpp
#include <algorithm>
#include <print>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{new int[n]{}} {}

    Atrezo(const Atrezo& original) : n_{original.n_}, piezas_{new int[original.n_]{}} {
        std::copy_n(original.piezas_, n_, piezas_);
    }

    Atrezo& operator=(const Atrezo& original) {
        if (this == &original) {
            return *this;
        }
        delete[] piezas_;
        n_ = original.n_;
        piezas_ = new int[n_]{};
        std::copy_n(original.piezas_, n_, piezas_);
        return *this;
    }

    ~Atrezo() {
        delete[] piezas_;
    }

    void poner(int i, int pieza) {
        piezas_[i] = pieza;
    }

    int ver(int i) const {
        return piezas_[i];
    }

private:
    int n_;
    int* piezas_;
};

int main() {
    Atrezo baul{3};
    baul.poner(0, 7);
    Atrezo gira{2};
    gira = baul;
    std::println("gira: {}", gira.ver(0));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-4.json","config":{"etiqueta":"operator=","idea":"La asignación devuelve el baúl viejo antes de hacer el nuevo.","titulo":"Asignar bien"}}
```

Por partes:

- `if (this == &original)`: ¿me están asignando a mí mismo? `&original` es la dirección del original, y `this`, la mía. Si son iguales, no hay nada que hacer. Lo verás en el apartado 9.
- `delete[] piezas_;`: devuelvo mi baúl viejo, el de 2 piezas.
- `n_ = original.n_;`, `piezas_ = new int[n_]{};` y `copy_n`: pido uno nuevo y copio, como en el constructor de copia.
- `return *this;`: devuelvo el propio objeto, por referencia. Así se puede encadenar, como con los números: `a = b = c`.

:::{important} La regla de tres
Si una clase necesita escribir **una** de estas tres funciones, casi seguro que necesita las **tres**: el destructor, el constructor de copia y la asignación de copia. Las tres existen por la misma razón: la clase es dueña de algo que no sabe copiarse solo.
:::

### 5 · Copias que no se ven

Hasta aquí, cada copia estaba escrita. Pero muchas no se escriben. Este `Foco` avisa cada vez que lo copian:

:::{tip} Predice
¿Cuántas veces se escribe «copia»?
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
{"archivo":"datos/trazas/08-copiar-5.json","config":{"etiqueta":"copias escondidas","idea":"Cuenta las líneas «copia» de la terminal. Ninguna línea de main pide copiar nada.","titulo":"Siete copias"}}
```

Siete copias, y `main` no ha escrito ninguna:

- `revisar(primero)`: el parámetro es por **valor**, una fotocopia. Una.
- `push_back(primero)`: el `vector` guarda **su propia copia** del foco. Una.
- `push_back(Foco{2})`: el foco temporal se copia dentro del `vector`. Y además el `vector` se muda, de sitio para 1 a sitio para 2, y **copia** el foco 1 en el bloque nuevo. Dos.
- `push_back(Foco{3})`: el temporal, más la mudanza, que copia los focos 1 y 2. Tres.

Con un `int`, copiar no cuesta nada. Con un baúl de un millón de piezas, cada copia pide un bloque y copia el millón. Por eso existen el `const &` y el `reserve` del capítulo 5. Y por eso existe el capítulo 9: la copia del temporal y las de las mudanzas sobran. Nadie vuelve a usar el foco 2 temporal ni los focos del bloque viejo. ¿Para qué copiarlos, si se podrían **llevar**?

### 6 · La regla del cero

La mejor forma de escribir las tres funciones es no escribir ninguna. Si en vez de un puntero el baúl guarda un `vector`, todo sale bien solo:

```cpp
#include <print>
#include <vector>

class Atrezo {
public:
    explicit Atrezo(int n) : piezas_(n) {}

    void poner(int i, int pieza) {
        piezas_[i] = pieza;
    }

    int ver(int i) const {
        return piezas_[i];
    }

private:
    std::vector<int> piezas_;
};

int main() {
    Atrezo baul{3};
    baul.poner(0, 7);
    Atrezo gira{baul};
    gira.poner(0, 9);
    std::println("baul: {}", baul.ver(0));
    std::println("gira: {}", gira.ver(0));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-6.json","config":{"etiqueta":"regla del cero","idea":"El mismo programa que el apartado 2. La clase no tiene ni constructor de copia ni destructor.","titulo":"Un baúl con un vector"}}
```

No hay destructor, ni constructor de copia, ni `operator=`. El compilador escribe los tres, campo a campo, y el campo es un `vector`, que ya sabe devolver su bloque y copiarse. La clase es más corta, y no hay nada que se pueda olvidar.

Es la **regla del cero**: que tus clases no tengan que escribir ninguna de las tres. Que de los recursos se encarguen clases hechas para eso, como `vector`, `string` o, en el capítulo 10, `unique_ptr`. La regla de tres queda para esas clases pequeñas y escasas que de verdad son dueñas de algo a mano.

Un detalle: `piezas_(n)`, con **paréntesis**. Es la excepción a la costumbre de las llaves. `std::vector<int> v(3)` es un `vector` de **tres** ceros; `std::vector<int> v{3}` es un `vector` con **un** 3. Las llaves, en un `vector`, son la lista de lo que lleva dentro.

### 7 · Prohibido copiar

Hay cosas que no deben copiarse nunca: una conexión, un archivo abierto, la llave de un camerino. Se dice con `= delete`:

```cpp
#include <print>

class Atrezo {
public:
    explicit Atrezo(int n) : piezas_{new int[n]{}} {}
    Atrezo(const Atrezo&) = delete;
    Atrezo& operator=(const Atrezo&) = delete;

    ~Atrezo() {
        delete[] piezas_;
    }

private:
    int* piezas_;
};

int main() {
    Atrezo baul{4};
    Atrezo gira{baul};
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-7.json","config":{"etiqueta":"no compila","idea":"Copiar está prohibido. ¿Dónde salta el error ahora?","titulo":"Prohibido copiar"}}
```

Ahora el error sale en el **ensayo**, en la línea que intenta copiar, y no al final de la función con un `double free`. Prohibir la copia es una forma honrada de cumplir la regla de tres: en vez de escribir dos funciones, dices que no existen.

::::{div}
:class: afondo
### 8 · Devolver sin copiar

Una función que fabrica un foco y lo devuelve. ¿Se copia al salir?

```cpp
#include <print>

class Foco {
public:
    explicit Foco(int n) : n_{n} {
        std::println("  nace el foco {}", n_);
    }

    Foco(const Foco& original) : n_{original.n_} {
        std::println("  copia del foco {}", n_);
    }

private:
    int n_;
};

Foco encender(int n) {
    return Foco{n};
}

int main() {
    const Foco cenital{encender(5)};
    std::println("Listo");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-8.json","config":{"etiqueta":"sin copias","idea":"encender crea un foco y lo devuelve. ¿Cuántos focos nacen? ¿Cuántas copias?","titulo":"Devolver sin copiar"}}
```

Nace un solo foco y no hay ninguna copia. Desde C++17, cuando una función devuelve un objeto recién creado, `return Foco{n};`, ese objeto se construye **directamente** en su destino, la variable `cenital`. Se llama **elisión de copia**, y está garantizada.

Si la función hace `Foco f{n};` y luego `return f;`, el lenguaje no lo garantiza, pero los compiladores lo hacen casi siempre. Así que devolver objetos por valor es barato, y es la forma natural de hacerlo en C++. No hace falta devolver punteros ni rellenar parámetros por referencia.

### 9 · Asignarse a sí mismo

¿Quién escribe `baul = baul`? Nadie, así escrito. Pero `a[i] = a[j]` con `i` igual a `j`, o dos referencias que resultan ser el mismo objeto, sí pasan.

```cpp
#include <algorithm>
#include <print>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{new int[n]{}} {}

    Atrezo(const Atrezo& original) : n_{original.n_}, piezas_{new int[original.n_]{}} {
        std::copy_n(original.piezas_, n_, piezas_);
    }

    Atrezo& operator=(const Atrezo& original) {
        if (this == &original) {
            return *this;
        }
        delete[] piezas_;
        n_ = original.n_;
        piezas_ = new int[n_]{};
        std::copy_n(original.piezas_, n_, piezas_);
        return *this;
    }

    ~Atrezo() {
        delete[] piezas_;
    }

    void poner(int i, int pieza) {
        piezas_[i] = pieza;
    }

    int ver(int i) const {
        return piezas_[i];
    }

private:
    int n_;
    int* piezas_;
};

int main() {
    Atrezo baul{3};
    baul.poner(0, 7);
    baul = baul;
    std::println("baul: {}", baul.ver(0));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/08-copiar-9.json","config":{"etiqueta":"a = a","idea":"Un baúl asignado a sí mismo. Mira por dónde sale operator=.","titulo":"Asignarse a sí mismo"}}
```

La pregunta de la línea 13 se cumple, y `operator=` sale sin tocar nada. Sin ella, la línea 16 devolvería el bloque de `baul`, con el 7 dentro, y la 18 pediría otro, lleno de ceros. Y como `original` **es** `baul`, la 19 copiaría ese bloque nuevo sobre sí mismo. El programa escribiría `baul: 0`: las piezas se perderían, sin un error ni un aviso. La pregunta `this == &original` cuesta una comparación y lo evita.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| `b = a` con un bloque dentro | Copia el puntero: dos dueños | Lo que diga `operator=` (sin él, copia el puntero) | **Mueve**: `a` deja de poder usarse |
| Copiar de verdad | Una función a mano | Constructor de copia | `a.clone()`, si el tipo es `Clone` |
| Si no se ha dicho cómo | — | Copia campo a campo, en silencio | No compila (E0599, sin `clone`) |
| Prohibir copiar | No se puede | `= delete` | Es lo normal: no poner `Clone` |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Biología.** La vida resolvió el problema de copiar hace mucho. Al dividirse una célula, se copia el ADN entero y cada célula hija se queda con el suyo: una copia profunda, igual al principio e independiente después. Si las dos compartieran una sola molécula, cualquier daño en una sería daño en la otra: el problema de los dos dueños del baúl.
- **Historia.** La regla de tres tiene autor y fecha: Marshall Cline la bautizó en 1991. Con C++11, en 2011, llegaron dos funciones más, las del capítulo 9, y pasó a ser la regla de cinco. La regla del cero se hizo popular en 2012, con un artículo de R. Martinho Fernandes que defendía no escribir ninguna.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/propiedad","texto":"Asignar mueve, y copiar de verdad se pide con `clone()`: nada se copia a escondidas."},
{"libro":"c","ruta":"/capitulos/struct","texto":"Copiar un `struct` copia sus bytes, punteros incluidos. Sin constructores que lo arreglen."},
{"libro":"python","ruta":"/capitulos/listas-a-fondo","texto":"Dos nombres para la misma lista, y `copy` frente a `deepcopy`."}
]}
```

## La grieta

En el apartado 5 hubo siete copias, y cinco no servían para nada: los focos temporales, que mueren al acabar su línea, y los focos del bloque viejo, que se tiran después de la mudanza. Copiar un baúl de un millón de piezas para tirar el original un instante después es absurdo. Si el original no va a volver a usarse, ¿no se le podría **quitar** el baúl, en vez de copiarlo?

## Ejercicios

1. **Independientes.** Con el `Actor` del apartado 1, ¿qué escriben estas líneas? `Actor a{"Ana", {1}}; Actor b{a}; b.funciones[0] = 5; std::println("{} {}", a.funciones[0], b.funciones[0]);`

2. **¿Copia o asignación?** ¿Cuál de estas líneas llama al constructor de copia y cuál a `operator=`? (a) `Atrezo b{a};` (b) `Atrezo c = a;` (c) `c = b;` (d) `revisar(a);`, con `revisar` por valor.

3. **Menos copias.** En el programa del apartado 5, añade `focos.reserve(3);` antes de los `push_back`. ¿Cuántas copias quedan? ¿Y si además `revisar` recibe `const Foco&`?

4. **¿Qué falta?** Una clase tiene destructor y constructor de copia, pero no `operator=`. ¿Qué avisa GCC con `-Wall -Wextra` en cuanto se asigna? ¿Qué pasa al ejecutarlo?

5. **A cero.** Esta clase guarda nombres a mano: `class Reparto { std::string* nombres_; int n_; … };`. Reescríbela con la regla del cero. ¿Qué funciones desaparecen?

6. **Paréntesis o llaves.** ¿Cuántos elementos tiene cada uno, y cuáles son? (a) `std::vector<int> a(3);` (b) `std::vector<int> b{3};` (c) `std::vector<int> c(3, 7);` (d) `std::vector<int> d{3, 7};`

::::{div}
:class: afondo
7. **Sin la pregunta.** Explica, paso a paso, qué pasaría en `baul = baul` si `operator=` no tuviera el `if (this == &original)`. ¿Por qué no basta con probarlo una vez para saber si está bien?

8. **Copiar e intercambiar.** Hay otra forma de escribir la asignación, que no necesita la pregunta: recibir el original **por valor** (una copia, hecha por el constructor de copia) e intercambiar con ella los campos: `Atrezo& operator=(Atrezo copia) { std::swap(n_, copia.n_); std::swap(piezas_, copia.piezas_); return *this; }`. ¿Por qué funciona? ¿Quién devuelve el baúl viejo? ¿Funciona con `baul = baul`?
::::

## Solucionario

1. `1 5`. `b` tiene su propio `vector`, con su propio bloque.
2. (a) y (b): el constructor de copia; (b) también, aunque lleve `=`, porque `c` nace en esa línea. (c): `operator=`, porque `c` ya existe. (d): el constructor de copia, para hacer el parámetro.
3. Con `reserve(3)` no hay mudanzas: quedan 4 (el parámetro, `primero`, y los temporales 2 y 3). Con `const Foco&` en `revisar`, 3.
4. `implicitly-declared … operator=(const …&) is deprecated` [-Wdeprecated-copy], y al ejecutarlo, `double free` y `SIGABRT` (más una fuga): es el apartado 3.
5. `class Reparto { std::vector<std::string> nombres_; };`. Desaparecen el destructor, el constructor de copia y `operator=`, y también `n_`: el tamaño lo sabe el `vector`.
6. (a) tres ceros; (b) un 3; (c) tres sietes; (d) dos elementos, 3 y 7.

::::{div}
:class: afondo
7. `delete[] piezas_` devuelve el bloque de `baul`, con sus piezas; `new int[n_]{}` pide otro, lleno de ceros, y `piezas_` pasa a señalarlo. Y como `original` **es** `baul`, `original.piezas_` también lo señala: `copy_n` copia los ceros sobre sí mismos. Las piezas se pierden, sin un error ni un aviso. Con probarlo una vez no basta: si pruebas `gira = baul`, funciona, y un baúl lleno de ceros queda igual antes y después.
8. El parámetro `copia` ya es una copia completa, con su propio bloque. Al intercambiar, el objeto se queda con el bloque nuevo y `copia`, con el viejo. Cuando `operator=` termina, `copia` muere, y **su destructor devuelve el baúl viejo**. Con `baul = baul` funciona: la copia es otro baúl, distinto aunque igual. Cuesta una copia de más en ese caso raro, y a cambio no hay nada que olvidar.
::::
