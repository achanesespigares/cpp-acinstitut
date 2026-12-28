---
title: "Herencia y virtual"
subtitle: El papel que cada actor interpreta a su manera
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

El director no dice «que se encienda el foco cenital de 30 grados». Dice «luces», y cada luz hace lo suyo: el foco abre un haz estrecho, el proyector lanza una imagen, la candileja ilumina desde el suelo. El director sabe qué es una luz; cada luz sabe qué clase de luz es.

Hasta ahora, cada clase del libro ha ido por su cuenta. Un `Foco` y un `Proyector` serían dos clases sin nada en común, y una función que quisiera encender las dos necesitaría dos versiones.

## La pregunta

¿Cómo se escribe una sola vez lo que tienen en común todas las luces? ¿Y cómo se escribe un programa que encienda «una luz» sin saber cuál es, y que cada una se encienda a su manera?

## La idea

Dos piezas que llegan juntas:

- **Herencia**: `class Foco : public Luz` dice que un foco **es** una luz. Lleva dentro todo lo de `Luz` y añade lo suyo. Donde se pide una `Luz&`, vale un `Foco`.
- **`virtual`**: una función marcada `virtual` en `Luz` se elige **al ejecutar**, según lo que el objeto sea de verdad, no según el nombre con que se le llama. Sin `virtual`, manda el cartel; con `virtual`, manda el actor.

## Construcción

### 1 · Lo que tienen en común

Toda luz tiene un nombre. El foco, además, unos grados de apertura:

:::{tip} Predice
`cenital` es un `Foco`. ¿Cuántos constructores se llaman al crearlo, y en qué orden? ¿Y los destructores?
:::

```cpp
#include <print>
#include <string>
#include <utility>

class Luz {
public:
    explicit Luz(std::string nombre) : nombre_{std::move(nombre)} {
        std::println("  nace la luz {}", nombre_);
    }

    ~Luz() {
        std::println("  muere la luz {}", nombre_);
    }

    const std::string& nombre() const {
        return nombre_;
    }

private:
    std::string nombre_;
};

class Foco : public Luz {
public:
    Foco(std::string nombre, int grados) : Luz{std::move(nombre)}, grados_{grados} {
        std::println("  nace el foco, abierto a {} grados", grados_);
    }

    ~Foco() {
        std::println("  muere el foco");
    }

    int grados() const {
        return grados_;
    }

private:
    int grados_;
};

int main() {
    Foco cenital{"cenital", 30};
    std::println("{}: {} grados", cenital.nombre(), cenital.grados());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/12-herencia-1.json","config":{"etiqueta":"herencia","idea":"Mira la memoria de cenital: dentro lleva el nombre_ de Luz y, detrás, los grados_ de Foco.","titulo":"Un foco es una luz","sso":true}}
```

Dos constructores y dos destructores, como un espejo:

- Nace primero **la parte de `Luz`**: la lista de inicialización de `Foco` empieza por `Luz{std::move(nombre)}`, que llama a su constructor. Después nacen los campos de `Foco` y se ejecuta su cuerpo.
- Mueren al revés: primero el cuerpo del destructor de `Foco`, después la parte de `Luz`. Es la regla de los campos del capítulo 7: lo primero que nace es lo último que muere.

En la memoria, `cenital` es un solo objeto: el `nombre_` de la luz y, detrás, los `grados_` del foco. `cenital.nombre()` funciona aunque `Foco` no la escriba: la **hereda**. Pero `nombre_` es `private` de `Luz`, y ni el propio `Foco` puede tocarlo; solo puede usar lo `public` de `Luz`. Existe un punto medio, `protected`, que deja pasar a las clases que heredan y a nadie más.

`std::move(nombre)` en la lista de inicialización es el capítulo 9: el parámetro `nombre` ya es una copia que nadie va a volver a usar, así que se entrega en vez de copiarse otra vez.

### 2 · Sin `virtual`, manda el cartel

Ahora el foco se enciende a su manera, y una función `probar` enciende cualquier luz:

:::{tip} Predice
`probar` recibe una `const Luz&`, y se le pasa un `Foco`. ¿Qué frase escribe?
:::

```cpp
#include <print>

class Luz {
public:
    void encender() const {
        std::println("Se enciende una luz cualquiera");
    }
};

class Foco : public Luz {
public:
    void encender() const {
        std::println("Se enciende el foco, con haz estrecho");
    }
};

void probar(const Luz& luz) {
    luz.encender();
}

int main() {
    Foco cenital;
    cenital.encender();
    probar(cenital);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/12-herencia-2.json","config":{"etiqueta":"sin virtual","idea":"Las dos llamadas son sobre el mismo objeto. Mira qué función se ejecuta en cada una.","titulo":"El cartel manda"}}
```

«Una luz cualquiera». `probar` solo sabe que tiene una `Luz&`, y sin `virtual` el compilador decide **al compilar**, mirando el cartel: si el nombre es de tipo `Luz`, llama a `Luz::encender`. Que el objeto sea un foco no cuenta. La función de `Foco` no sustituye a la de `Luz`: la **tapa**, y solo se ve cuando se llama al objeto con su nombre de foco.

### 3 · Con `virtual`, manda el actor

Una palabra cambia el resultado. Y llega un segundo tipo de luz:

:::{tip} Predice
¿Qué escriben las dos llamadas a `probar`?
:::

```cpp
#include <print>

class Luz {
public:
    virtual void encender() const {
        std::println("Se enciende una luz cualquiera");
    }

    virtual ~Luz() = default;
};

class Foco : public Luz {
public:
    void encender() const override {
        std::println("Se enciende el foco, con haz estrecho");
    }
};

class Proyector : public Luz {
public:
    void encender() const override {
        std::println("Se enciende el proyector, y sale la imagen");
    }
};

void probar(const Luz& luz) {
    luz.encender();
}

int main() {
    Foco cenital;
    Proyector fondo;
    probar(cenital);
    probar(fondo);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/12-herencia-3.json","config":{"etiqueta":"virtual","idea":"La línea 27 es la misma en las dos llamadas. Mira a qué función salta cada vez.","titulo":"El actor manda"}}
```

La misma línea 27, `luz.encender()`, salta una vez a `Foco::encender` y otra a `Proyector::encender`. Con `virtual`, la elección se hace **al ejecutar**, mirando el objeto. `probar` no sabe qué luces existen; si mañana se escribe una `Candileja`, `probar` la encenderá a su manera sin cambiar una línea. Esa capacidad de una misma llamada de hacer cosas distintas según el objeto se llama **polimorfismo**.

Tres palabras nuevas:

- `virtual` en la clase base: «esta función la puede cambiar cada clase hija».
- `override` en la hija: «esta función cambia una de la base». Es opcional, pero vale oro: si la firma no coincide, el compilador avisa. Con `void encender() override` (sin el `const`), GCC dice *'void Foco::encender()' marked 'override', but does not override*. Sin `override`, sería otra función, que tapa a la de `Luz` en vez de sustituirla; `-Wall` al menos avisa de que la de `Luz` *was hidden*.
- `virtual ~Luz() = default;`: el destructor también es virtual. Se verá en el apartado 5 por qué es obligatorio.

¿Cuánto cuesta? `sizeof(Luz)` pasa de 1 byte a 8: cada objeto lleva escondido un puntero a la **tabla de funciones virtuales** de su clase, que es como sabe, al ejecutar, qué `encender` le toca.

### 4 · Una compañía de luces

Con punteros con dueño (capítulo 10) se puede tener una lista de luces de clases distintas:

```cpp
#include <memory>
#include <print>
#include <vector>

class Luz {
public:
    virtual void encender() const {
        std::println("Se enciende una luz cualquiera");
    }

    virtual ~Luz() = default;
};

class Foco : public Luz {
public:
    void encender() const override {
        std::println("Se enciende el foco, con haz estrecho");
    }
};

class Proyector : public Luz {
public:
    void encender() const override {
        std::println("Se enciende el proyector, y sale la imagen");
    }
};

int main() {
    std::vector<std::unique_ptr<Luz>> luces;
    luces.push_back(std::make_unique<Foco>());
    luces.push_back(std::make_unique<Proyector>());
    luces.push_back(std::make_unique<Foco>());
    for (const auto& luz : luces) {
        luz->encender();
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/12-herencia-4.json","config":{"etiqueta":"vector de luces","idea":"El vector solo guarda punteros a Luz. Mira qué función se ejecuta en cada vuelta del for.","titulo":"Que se enciendan las luces"}}
```

El `vector` no puede guardar luces de tamaños distintos una detrás de otra: guarda **punteros** a `Luz`, todos de 8 bytes, y cada luz vive en su bloque del montón. El `for` enciende cada una sin saber cuál es. Al final, el `vector` muere, cada `unique_ptr` destruye su luz, y como el destructor es virtual, se destruye entera, sea foco o proyector.

### 5 · El destructor virtual

¿Y si `Luz` no tuviera el destructor virtual? Con un `Foco` que avisa al morir:

```cpp
struct Luz {
    ~Luz() { std::println("muere una Luz"); }
};

struct Foco : Luz {
    ~Foco() { std::println("muere un Foco"); }
};

std::unique_ptr<Luz> luz = std::make_unique<Foco>();
```

Al morir `luz` solo sale «muere una Luz». El `unique_ptr<Luz>` destruye lo que cree que tiene, una `Luz`, y la parte de foco no se destruye nunca: si tuviera un `string` o un `vector`, su bloque se perdería. Para el estándar es comportamiento indefinido, y GCC no avisa en este caso. Avisa solo si la clase ya tiene alguna función virtual y se hace un `delete` a mano: *deleting object of polymorphic class type 'N' which has non-virtual destructor might cause undefined behavior* [-Wdelete-non-virtual-dtor].

La regla: **una clase pensada para heredar lleva el destructor virtual**. Con `virtual ~Luz() = default;` basta: el compilador lo escribe, solo cambia que se elige al ejecutar.

Una curiosidad: `std::shared_ptr<Luz> luz = std::make_shared<Foco>();` sí destruye el foco entero, aun sin destructor virtual, porque el `shared_ptr` recuerda al nacer qué creó. No conviene apoyarse en eso.

### 6 · La luz que no existe

`Luz::encender` escribe «una luz cualquiera», pero en el teatro no hay luces cualquiera. Se puede decir que una función **no tiene** versión en la base:

```cpp
class Luz {
public:
    virtual void encender() const = 0;
    virtual ~Luz() = default;
};
```

`= 0` la hace **virtual pura**, y `Luz` pasa a ser una clase **abstracta**: describe lo que tiene que saber hacer toda luz, pero no se pueden crear luces sin más. `Luz cualquiera;` no compila: *cannot declare variable 'cualquiera' to be of abstract type 'Luz'*, *because the following virtual functions are pure within 'Luz'*. Cada clase hija tiene que escribir su `encender`, o será abstracta también. Es un contrato: «para ser una luz, hay que saber encenderse».

::::{div}
:class: afondo

### 7 · El corte

¿Y si `probar` recibe la luz **por valor**, sin `&`?

```cpp
#include <print>

class Luz {
public:
    virtual void encender() const {
        std::println("Se enciende una luz cualquiera");
    }

    virtual ~Luz() = default;
};

class Foco : public Luz {
public:
    void encender() const override {
        std::println("Se enciende el foco, con haz estrecho");
    }
};

void probar(Luz luz) {
    luz.encender();
}

int main() {
    Foco cenital;
    probar(cenital);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/12-herencia-5.json","config":{"etiqueta":"corte","idea":"probar recibe una copia. Mira de qué clase es esa copia.","titulo":"La fotocopia de medio actor"}}
```

«Una luz cualquiera», aunque `encender` sea virtual. El parámetro `luz` es una `Luz` de verdad, de su tamaño, y para hacerla se copia **solo la parte de `Luz`** de `cenital`. La parte de foco se queda fuera: se corta (en inglés, *slicing*). El objeto copiado ya no es un foco, y `virtual` no tiene nada que elegir.

GCC no avisa. Por eso los objetos de una jerarquía se pasan por referencia o por puntero, nunca por valor. Hacer la base abstracta (apartado 6) lo impide del todo: un parámetro `Luz` por valor ya no compila.

### 8 · Cómo elige `virtual`

Cada clase con funciones virtuales tiene una **tabla** con la dirección de su versión de cada una: la de `Foco` apunta a `Foco::encender`; la de `Proyector`, a `Proyector::encender`. Cada objeto lleva, en sus primeros 8 bytes, un puntero escondido a la tabla de su clase, que pone el constructor. `luz.encender()` se traduce a: leer ese puntero, buscar en la tabla la casilla de `encender` y saltar a esa dirección.

Son dos lecturas de memoria más que una llamada normal, y, si el compilador no logra averiguar de qué clase es el objeto, ya no puede meter el cuerpo de la función dentro de quien la llama. Casi siempre da igual; en un bucle de millones de vueltas, puede notarse (capítulo 25). Es el mismo truco que se haría a mano en C con un `struct` de punteros a función, pero escrito y comprobado por el compilador.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Lo común | Un `struct` dentro de otro | Herencia: `class Foco : public Luz` | Sin herencia: un `trait` que cada tipo implementa |
| Elegir al ejecutar | Punteros a función, a mano | `virtual` | `dyn Trait` |
| Elegir al compilar | La función que se escribe | Sin `virtual` (o plantillas, cap. 17) | Genéricos |
| Lista de cosas distintas | Punteros a `void` y disciplina | `std::vector<std::unique_ptr<Luz>>` | `Vec<Box<dyn Luz>>` |
| Olvidar el destructor virtual | — | Destrucción a medias, sin aviso | No existe: `Box<dyn …>` sabe destruir |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Biología.** La taxonomía es una herencia: un lobo es un cánido, un cánido es un mamífero, y todo mamífero respira y amamanta, cada uno a su manera. La comparación tiene un límite útil: en biología se clasifica lo que ya existe; en un programa, una jerarquía se diseña, y casi siempre conviene que sea corta.
- **Historia.** Las clases, las subclases y las funciones **virtuales** nacieron en Noruega, en Simula 67, de Ole-Johan Dahl y Kristen Nygaard, en el Centro de Cálculo de Oslo. Stroustrup había programado en Simula en Cambridge, y «C con clases» fue su intento de tener las clases de Simula con la velocidad de C. Hasta la palabra `virtual` viene de allí.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"rust","ruta":"/capitulos/traits","texto":"Rust no tiene herencia: cada tipo implementa un `trait`, y `dyn` elige al ejecutar, como `virtual`."},
{"libro":"python","ruta":"/capitulos/clases-a-fondo","texto":"En Python todo es virtual: la función que se ejecuta es siempre la del objeto. Y `super()` sigue el MRO."}
]}
```

## La grieta

Un `Foco` sabe encenderse, pero no sabe sumarse ni compararse. ¿Por qué `a + b` funciona con dos `int` y con dos `std::string`, y no con dos `Color` de una luz? ¿Puede una clase propia hablar el mismo idioma que los tipos del lenguaje, con `+`, `==` o `<<`?

## Ejercicios

1. **El orden.** En el apartado 1, ¿qué escribe el programa entero? ¿Qué cambia si `cenital` se crea dentro de unas `{ }` antes de la última línea?

2. **¿Qué se ejecuta?** Con las clases del apartado 3, ¿qué escribe cada línea? (a) `Foco f; f.encender();` (b) `Luz& l = f; l.encender();` (c) `Luz* p = &f; p->encender();` (d) `Luz copia = f; copia.encender();`

3. **Sin `override`.** En el apartado 3, quita el `const` del `encender` de `Proyector` y también el `override`. ¿Compila? ¿Qué escribe `probar(fondo)`?

4. **Una candileja.** Añade una `Candileja` al apartado 4, que escriba «Se enciende la candileja, desde el suelo». ¿Cuántas líneas cambian en `main`? ¿Y en `Luz`?

5. **Abstracta.** Con la `Luz` abstracta del apartado 6, ¿compilan? (a) `Foco f;` (b) `Luz l;` (c) `std::unique_ptr<Luz> p = std::make_unique<Foco>();` (d) `void probar(Luz luz) { luz.encender(); }`

6. **¿Es un?** Antes de heredar, se pregunta «¿un B **es** un A?». ¿Tiene sentido heredar en estos casos? (a) `Foco` de `Luz`. (b) `Teatro` de `Sala`. (c) `Cuadrado` de `Rectangulo`, si un rectángulo puede cambiar de ancho sin cambiar de alto.

::::{div}
:class: afondo
7. **El tamaño.** ¿Qué dan `sizeof(Luz)` y `sizeof(Foco)` en el apartado 2? ¿Y en el apartado 3? ¿Por qué un `Foco` del apartado 1 ocupa más que su `Luz`?

8. **Destrucción a medias.** En el apartado 5, ¿qué saldría si `Foco` tuviera un campo `std::vector<int> grados_{30, 45};`? ¿Qué diría AddressSanitizer al terminar (capítulo 11)?
::::

## Solucionario

1. `  nace la luz cenital`, `  nace el foco, abierto a 30 grados`, `cenital: 30 grados`, `  muere el foco`, `  muere la luz cenital`. Dentro de unas `{ }`, las dos muertes saldrían al cerrarlas, antes de la línea de después.
2. (a) el foco. (b) el foco: `virtual` mira el objeto. (c) el foco: con un puntero es igual. (d) «una luz cualquiera»: `copia` es una `Luz` cortada (apartado 7).
3. Compila, pero `-Wall` avisa: *'virtual void Luz::encender() const' was hidden* [-Woverloaded-virtual=]. Sin `const`, es otra función que tapa a la de `Luz` sin sustituirla, y `probar(fondo)` escribe «Se enciende una luz cualquiera». Con `override`, sería un error, no un aviso.
4. Una clase nueva y una línea en `main`: `luces.push_back(std::make_unique<Candileja>());`. En `Luz`, ninguna; en el `for`, ninguna.
5. (a) sí, porque `Foco` escribe `encender`. (b) no: clase abstracta. (c) sí: el objeto es un `Foco`, solo el puntero es de `Luz`. (d) no: *cannot declare parameter 'luz' to be of abstract type 'Luz'*; un parámetro por valor tendría que crear una `Luz`.
6. (a) sí. (b) no: un teatro **tiene** salas, no **es** una sala; se usa un campo (capítulo 7). (c) Es la trampa clásica: si a un rectángulo se le puede cambiar el ancho solo, un cuadrado no puede cumplirlo sin dejar de ser cuadrado, así que no **es** un rectángulo de esos. Mejor no heredar.

::::{div}
:class: afondo
7. Apartado 2: 1 y 1 (una clase sin campos ocupa 1 byte, para que dos objetos no tengan la misma dirección). Apartado 3: 8 y 8, el puntero a la tabla. En el apartado 1, un `Foco` es su `Luz` (32 bytes del `string`) más su `int` y el relleno: 40.
8. Solo «muere una Luz»: el destructor de `Foco` no se llama y su `vector` no devuelve el bloque. AddressSanitizer se para antes, en el propio `delete`: *new-delete-type-mismatch*, porque se devuelve con el tamaño de una `Luz` un bloque que se pidió del tamaño de un `Foco`.
::::
