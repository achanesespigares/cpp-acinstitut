---
title: Punteros con dueño
subtitle: El responsable del baúl
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

En una compañía seria, cada baúl tiene **un responsable**, con su nombre en la etiqueta. Cuando el responsable se va, devuelve el baúl. Si el baúl pasa a otro montaje, cambia el nombre de la etiqueta. Nadie más tiene que acordarse de nada.

En los capítulos 7, 8 y 9, el `Atrezo` hacía de responsable a mano: un destructor que devolvía el bloque, un constructor de movimiento que se llevaba la dirección y vaciaba el original, una asignación que devolvía lo suyo antes de quedarse con lo ajeno. Cinco funciones que se repiten en cada clase que guarda un bloque, y un `nullptr` olvidado basta para el `double free`.

## La pregunta

¿Se puede escribir **una sola vez** «ser el dueño de un bloque», y usarlo como campo, para que la clase vuelva a la regla del cero?

## La idea

Sí: es un **puntero con dueño**, un objeto pequeño que guarda una dirección y que, al morir, devuelve lo que señala. La biblioteca trae tres, en `<memory>`:

- `std::unique_ptr`: **un solo dueño**. No se copia; se mueve. Al morir, devuelve el bloque.
- `std::shared_ptr`: **varios dueños** y un contador. El último que se va devuelve el bloque.
- `std::weak_ptr`: una nota con la dirección de algo que es de un `shared_ptr`. **No cuenta** como dueño.

Y una regla para pedir el bloque: `std::make_unique` y `std::make_shared`, en vez de `new`.

## Construcción

### 1 · El responsable del baúl

El `Atrezo` cambia su `int*` por un `std::unique_ptr<int[]>`, y pierde el destructor:

:::{tip} Predice
La clase no tiene destructor. ¿Quién devuelve el bloque al final?
:::

```cpp
#include <memory>
#include <print>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{std::make_unique<int[]>(n)} {}

    void poner(int i, int pieza) {
        piezas_[i] = pieza;
    }

    int ver(int i) const {
        return piezas_[i];
    }

private:
    int n_;
    std::unique_ptr<int[]> piezas_;
};

int main() {
    Atrezo baul{3};
    baul.poner(0, 7);
    for (int i = 0; i < 3; ++i) {
        std::println("pieza {}: {}", i, baul.ver(i));
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/10-duenos-1.json","config":{"etiqueta":"unique_ptr","idea":"La clase no tiene destructor, y aun así el bloque se libera al final. Mira el último paso.","titulo":"El responsable"}}
```

El responsable es el campo `piezas_`. Cuando `baul` muere, el compilador destruye sus campos, y el destructor de `unique_ptr` hace el `delete[]`. Lo que en el capítulo 7 escribíamos a mano, ahora lo hace un campo.

Dos detalles del código:

- `std::make_unique<int[]>(n)` pide sitio para `n` enteros **a cero**, como el `new int[n]{}` del capítulo 8. Es de C++14; en C++11 se les olvidó.
- `piezas_[i]` se usa igual que con el puntero: un `unique_ptr<int[]>` sabe indexar.

Y no cuesta nada: un `std::unique_ptr<int>` ocupa 8 bytes, lo mismo que un `int*`. Es el mismo puntero, con un destructor.

### 2 · Se mueve, no se copia

Un `unique_ptr` no se puede copiar: dos copias serían dos dueños, el `double free` del capítulo 7. Se puede **mover**, y el original se queda vacío. Así que el `Atrezo`, sin escribir nada, se mueve bien y no se copia:

```cpp
#include <memory>
#include <print>
#include <utility>

class Atrezo {
public:
    explicit Atrezo(int n) : n_{n}, piezas_{std::make_unique<int[]>(n)} {}

    void poner(int i, int pieza) {
        piezas_[i] = pieza;
    }

    int ver(int i) const {
        return piezas_[i];
    }

    bool lleno() const {
        return piezas_ != nullptr;
    }

private:
    int n_;
    std::unique_ptr<int[]> piezas_;
};

int main() {
    Atrezo baul{3};
    baul.poner(0, 7);
    Atrezo gira{std::move(baul)};
    std::println("¿baul tiene baúl? {}", baul.lleno());
    std::println("gira: {}", gira.ver(0));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/10-duenos-2.json","config":{"etiqueta":"mover","idea":"El constructor de movimiento lo escribe el compilador: mueve cada campo. Mira qué le pasa a baul.piezas_.","titulo":"Cambia el nombre de la etiqueta"}}
```

El compilador escribe el constructor de movimiento, que mueve campo a campo, y el `unique_ptr` sabe moverse: `gira.piezas_` se lleva el bloque y `baul.piezas_` se queda en `nullptr`. Al final, un solo bloque y un solo `delete[]`.

¿Y copiar? `Atrezo otro{gira};` no compila, y GCC explica por qué en dos líneas: *use of deleted function 'Atrezo::Atrezo(const Atrezo&)'*, que *is implicitly deleted because the default definition would be ill-formed*. Es decir: el compilador no puede escribir la copia del `Atrezo` porque no sabe copiar su campo `piezas_`. El error llega al compilar, no al ejecutar.

Si un baúl tiene que poder copiarse, el `std::vector` del capítulo 8 sigue siendo mejor campo: copia y mueve. El `unique_ptr` es para lo que **no** debe copiarse.

### 3 · Entregar y prestar

Un `unique_ptr` también puede ser el dueño de **un objeto**. El `Foco` avisa al apagarse, para ver quién lo destruye:

:::{tip} Predice
¿En qué orden salen «Instalo el foco 5», «se apaga el foco 5» y «Fin de main»?
:::

```cpp
#include <memory>
#include <print>
#include <utility>

class Foco {
public:
    explicit Foco(int n) : n_{n} {}

    ~Foco() {
        std::println("  se apaga el foco {}", n_);
    }

    int numero() const {
        return n_;
    }

private:
    int n_;
};

void revisar(const Foco& f) {
    std::println("Reviso el foco {}", f.numero());
}

void instalar(std::unique_ptr<Foco> f) {
    std::println("Instalo el foco {}", f->numero());
}

int main() {
    auto foco = std::make_unique<Foco>(5);
    revisar(*foco);
    instalar(std::move(foco));
    std::println("¿Queda foco? {}", foco != nullptr);
    std::println("Fin de main");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/10-duenos-3.json","config":{"etiqueta":"entregar y prestar","idea":"revisar recibe el foco prestado; instalar se queda con él. Mira cuándo se apaga.","titulo":"El foco que cambia de dueño"}}
```

Dos maneras de pasar algo que tiene dueño:

- **Prestar**: `revisar(const Foco& f)`. La función mira el foco, pero el dueño sigue siendo `foco`. Se le pasa `*foco`, el objeto señalado. Prestar no dice nada de quién devuelve.
- **Entregar**: `instalar(std::unique_ptr<Foco> f)`. El parámetro es un `unique_ptr` por valor: un dueño nuevo. Para dárselo hay que mover, con permiso, como en el capítulo 9. Desde ese momento, el responsable es `f`, y cuando `instalar` termina y `f` muere, **el foco se apaga allí mismo**, en esa línea, antes de que `main` pase a la siguiente.

La firma de la función dice el trato: con `const Foco&` o `Foco*`, «te lo dejo»; con `std::unique_ptr<Foco>`, «te lo doy». Quien lee `instalar(std::move(foco))` sabe, sin abrir `instalar`, que `foco` se queda vacío.

`f->numero()` es lo mismo que `(*f).numero()`: la flecha llega al objeto señalado y usa su función, como en C.

### 4 · El baúl de la compañía

A veces un objeto no tiene un dueño natural. El foco principal lo usan dos montajes, y debe seguir encendido mientras quede alguno. Para eso está `std::shared_ptr`, con un **contador de dueños**:

:::{tip} Predice
¿Qué tres números escribe `use_count`? ¿Cuándo se apaga el foco?
:::

```cpp
#include <memory>
#include <print>

class Foco {
public:
    explicit Foco(int n) : n_{n} {}

    ~Foco() {
        std::println("  se apaga el foco {}", n_);
    }

private:
    int n_;
};

int main() {
    auto principal = std::make_shared<Foco>(1);
    std::println("dueños: {}", principal.use_count());
    {
        auto gira = principal;
        std::println("dueños: {}", principal.use_count());
    }
    std::println("dueños: {}", principal.use_count());
    std::println("Fin de main");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/10-duenos-4.json","config":{"etiqueta":"shared_ptr","idea":"Copiar un shared_ptr no copia el foco: suma un dueño. Mira el contador al entrar y al salir de las { }.","titulo":"Dos dueños, un foco"}}
```

Al nacer, `principal` es el único dueño: 1. `auto gira = principal;` **sí** copia, pero copia el puntero, no el foco, y el contador sube a 2. Al cerrarse las `{ }`, `gira` muere y el contador baja a 1. El foco no se apaga hasta que muere el último dueño, `principal`, al final de `main`: «Fin de main» sale antes que «se apaga el foco 1».

Eso tiene un precio:

- Un `std::shared_ptr<int>` ocupa **16 bytes**: la dirección del objeto y la del contador.
- El contador vive en el montón. `make_shared` pide **un solo bloque** para el contador y el objeto juntos; con `new` serían dos.
- Cada copia y cada muerte cambian el contador, con cuidado por si hay varios hilos (capítulo 23).

Por eso el orden de preferencia es: un objeto normal, si se puede; un `unique_ptr`, si hace falta el montón; un `shared_ptr`, solo si de verdad hay varios dueños.

::::{div}
:class: afondo

### 5 · Dos baúles con la llave dentro

El contador tiene un punto ciego. Estos dos nodos se señalan el uno al otro con `shared_ptr`:

```cpp
#include <memory>
#include <print>

struct Nodo {
    int n;
    std::shared_ptr<Nodo> otro;

    ~Nodo() {
        std::println("muere el nodo {}", n);
    }
};

int main() {
    auto a = std::make_shared<Nodo>(1);
    auto b = std::make_shared<Nodo>(2);
    a->otro = b;
    b->otro = a;
    std::println("Fin de main");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/10-duenos-5.json","config":{"etiqueta":"ciclo","idea":"Al final de main mueren a y b. ¿Llega algún contador a cero?","titulo":"Un ciclo"}}
```

Ningún nodo muere. Al acabar `main`, `a` y `b` desaparecen y cada contador baja de 2 a 1, pero no a 0: cada nodo sigue teniendo un dueño, **el otro nodo**. Son dos baúles cerrados, cada uno con la llave del otro dentro. Nadie puede abrirlos ni devolverlos. El último paso lo confirma: en el montón quedan 2 bloques sin liberar.

La salida es que uno de los dos no sea dueño. Si `otro` fuera un `std::weak_ptr<Nodo>`, la nota con la dirección no contaría, los contadores llegarían a 0 y los dos nodos morirían. Para usar un `weak_ptr` hay que pedirle un dueño de verdad con `.lock()`, que da un `shared_ptr` vacío si el objeto ya ha muerto.

### 6 · `get()`: mirar sin ser dueño

`p.get()` da la dirección que guarda un puntero con dueño, como un `Foco*` normal. Sirve para prestar a una función que pide un puntero de C. Pero es solo una dirección: si el dueño muere, la dirección sigue ahí y ya no señala nada vivo.

```cpp
Foco* prestado = nullptr;
{
    auto foco = std::make_unique<Foco>(5);
    prestado = foco.get();
}
// aquí, prestado señala un foco que ya se ha apagado
```

Usar `prestado` después de la `}` es comportamiento indefinido: hablarle a un actor que ya se ha ido. Es el tema entero del capítulo 11.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Un solo dueño del bloque | Un puntero y disciplina | `std::unique_ptr` | `Box` |
| Copiar al único dueño | Copia el puntero: dos dueños | No compila (*use of deleted function*) | Se mueve (si se usa el original, E0382) |
| Varios dueños, con contador | A mano | `std::shared_ptr` | `Rc` (y `Arc` entre hilos) |
| Una nota que no cuenta | — | `std::weak_ptr` | `Weak` |
| Ciclo de dueños | — | Fuga | Fuga |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Economía.** Una cooperativa con varios socios no se disuelve porque se vaya uno: se disuelve cuando se va el último. Es el contador del `shared_ptr`. Y si dos sociedades son dueñas cada una de la otra, sin nadie más fuera, ninguna se cierra nunca sola: el ciclo de los nodos.
- **Historia.** El primer puntero con dueño de C++, `auto_ptr`, era de 1998, cuando aún no existía mover. Para «entregar», **copiar** un `auto_ptr` vaciaba el original, a escondidas, y eso lo hacía inservible dentro de un `vector`. C++11 lo marcó como obsoleto y trajo `unique_ptr`, que mueve de verdad; C++17 lo quitó. `make_unique` llegó en 2014, para tapar un olvido: `make_shared` ya existía y su pareja no.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/box","texto":"`Box` es el dueño único del montón, y `Rc`, el de varios dueños con un contador en la puerta."},
{"libro":"c","ruta":"/capitulos/malloc","texto":"Sin punteros con dueño: cada `malloc` espera su `free`, y nadie lo vigila."}
]}
```

## La grieta

El apartado 6 dejó un hilo suelto: una dirección prestada que sobrevive a su dueño. Con `get()`, con un `Foco*`, con una referencia `Foco&` guardada en un campo, con una referencia a una variable local devuelta por una función… El compilador acepta todas, y todas pueden acabar señalando a un actor que ya se ha ido. ¿Cómo se reconocen esas referencias que sobreviven? ¿Y qué hace el compilador para avisar, cuando puede?

## Ejercicios

1. **¿Quién devuelve?** En el apartado 1, ¿en qué paso y por qué función se libera el bloque? ¿Qué habría que escribir si `piezas_` fuera un `int*`?

2. **Ceros.** ¿Qué escribe el programa del apartado 1? ¿Y si se cambiara `std::make_unique<int[]>(n)` por `std::unique_ptr<int[]>{new int[n]}`?

3. **¿Compila?** ¿Cuáles de estas líneas compilan? (a) `auto p = std::make_unique<int>(7); auto q = p;` (b) `auto q = std::move(p);` (c) `auto s = std::make_shared<int>(7); auto t = s;` (d) `std::unique_ptr<int> u = s;`

4. **El orden.** Escribe la salida completa del apartado 3. ¿Cambia algo si `instalar` recibe `const Foco&` y se le pasa `*foco`?

5. **Contar dueños.** `auto a = std::make_shared<int>(1); auto b = a; auto c = b; b.reset();` ¿Cuánto vale `a.use_count()`? (`reset()` suelta el objeto: el puntero se queda vacío.)

6. **¿Cuál?** Elige `std::unique_ptr`, `std::shared_ptr` o ningún puntero: (a) las piezas de un baúl que no se copia; (b) una lista de notas de un examen; (c) una textura que comparten diez personajes de un juego y que debe borrarse cuando no quede ninguno.

::::{div}
:class: afondo
7. **El baúl que dice 3.** En el apartado 2, añade `int tamano() const { return n_; }` y escribe `baul.tamano()` después de moverlo. GCC escribe 3, aunque `baul` ya no tiene piezas. ¿Por qué? ¿Cómo lo arreglarías sin abandonar la regla del cero?

8. **Romper el ciclo.** Cambia en el apartado 5 `std::shared_ptr<Nodo> otro` por `std::weak_ptr<Nodo> otro`. ¿Qué escribe ahora? ¿Y qué daría `a->otro.lock()` después de que muera `b`?
::::

## Solucionario

1. Al final de `main`, `baul` muere; el compilador llama al destructor de `Atrezo`, que escribe él mismo, y este al de `piezas_`, que hace el `delete[]`. Con un `int*` harían falta las cinco funciones de la regla de cinco, o al menos el destructor y prohibir la copia.
2. `pieza 0: 7`, `pieza 1: 0` y `pieza 2: 0`. Con `new int[n]` sin llaves, las piezas 1 y 2 no se ponen a cero: leerlas es comportamiento indefinido. `make_unique` evita también ese olvido.
3. (a) no: *use of deleted function 'std::unique_ptr<…>::unique_ptr(const std::unique_ptr<…>&)'*. (b) sí, y `p` se queda vacío. (c) sí: dos dueños, contador 2. (d) no: *conversion from 'std::shared_ptr<int>' to non-scalar type 'std::unique_ptr<int>' requested*. Un `shared_ptr` no puede convertirse en dueño único: podría haber más dueños.
4. `Reviso el foco 5`, `Instalo el foco 5`, `  se apaga el foco 5`, `¿Queda foco? false`, `Fin de main`. Con `const Foco&`, `instalar` solo lo tomaría prestado: no haría falta `std::move`, el foco no se apagaría al salir de `instalar` y quedaría foco: se apagaría al final de `main`, después de «Fin de main».
5. 2: `a` y `c`.
6. (a) `std::unique_ptr` (o, si alguna vez hay que copiarlo, `std::vector`). (b) Ninguno: un `std::vector<double>`. (c) `std::shared_ptr`: varios dueños y nadie sabe quién será el último.

::::{div}
:class: afondo
7. El movimiento que escribe el compilador mueve cada campo, y **mover un `int` es copiarlo**: `n_` sigue valiendo 3. El objeto movido es válido, pero no coherente. Arreglos sin escribir funciones especiales: quitar `n_` y guardar las piezas en un `std::vector<int>`, que sabe su tamaño y se vacía al moverse; o calcular el tamaño de otro modo. La otra salida es escribir el constructor de movimiento y dejar `n_` a 0, como en el capítulo 9, y entonces ya no es la regla del cero.
8. `Fin de main`, y después `muere el nodo 2` y `muere el nodo 1`: los contadores llegan a 0 en el orden en que mueren `b` y `a`. `lock()` sobre un `weak_ptr` cuyo objeto ha muerto da un `shared_ptr` vacío.
::::
