---
title: Excepciones
subtitle: Un accidente en escena
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

En mitad de la segunda escena se cae un decorado. El actor que está en escena no sabe qué hacer: no es su trabajo decidir si la función sigue. Lo que hace es **dar el aviso**. El aviso sube: el regidor, la regidora general, hasta alguien que sí puede decidir. Mientras tanto, cada uno deja su puesto **en orden**: se apagan las luces que estaban encendidas, se cierra lo que estaba abierto. Nadie sale corriendo dejando el gas puesto.

El capítulo anterior acabó con dos funciones que hacen justo eso: `value()` sobre un `optional` vacío y `std::get` con el tipo equivocado **lanzan una excepción**. Y con una pregunta: si un fallo ocurre cinco llamadas más abajo, ¿hay que devolver un `optional` en cada una de las cinco para que el aviso llegue arriba?

## La pregunta

¿Cómo avisa una función de que no puede hacer su trabajo, de forma que el aviso salte por encima de todas las funciones que no saben qué hacer con él y llegue a la que sí? ¿Y qué pasa con las variables de las funciones que se quedan a medias?

## La idea

`throw` lanza una excepción: un objeto que describe lo que ha pasado. Desde ese momento, la función se abandona **a medias**, y la que la llamó también, y la de encima, hasta llegar a un `try` con un `catch` que sepa qué hacer con ese tipo de objeto. Ahí se recoge, y el programa sigue desde el `catch`.

Por el camino, cada función que se abandona **cierra sus variables**, en orden inverso, llamando a sus destructores. Es la idea del capítulo 7, el RAII, trabajando en una situación de emergencia: como cada objeto sabe recoger lo suyo, nadie deja el gas puesto.

## Construcción

### 1 · Lanzar y recoger

La taquilla vende entradas. Si piden más de las que quedan, `vender` no puede hacer su trabajo:

:::{tip} Predice
La segunda venta pide 8 entradas y solo quedan 6. ¿Se escribe el segundo «Quedan»?
:::

```cpp
#include <print>
#include <stdexcept>

int vender(int quedan, int pedidas) {
    if (pedidas > quedan) {
        throw std::runtime_error("no quedan tantas entradas");
    }
    return quedan - pedidas;
}

int main() {
    try {
        int quedan = vender(10, 4);
        std::println("Quedan {}", quedan);
        quedan = vender(quedan, 8);
        std::println("Quedan {}", quedan);
    } catch (const std::runtime_error& e) {
        std::println("No se puede: {}", e.what());
    }
    std::println("La taquilla sigue abierta");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/15-excepciones-1.json","config":{"etiqueta":"throw · catch","idea":"Mira la flecha tras el throw: no vuelve a la línea 15, salta al catch.","titulo":"Lanzar y recoger"}}
```

Las piezas:

- `throw std::runtime_error("…")` construye un objeto con un mensaje y lo **lanza**. `vender` se acaba ahí: no llega al `return`, y no devuelve nada.
- `try { … }` marca un trozo de programa vigilado. Si dentro se lanza algo, el resto del `try` **no se ejecuta**: el segundo «Quedan» no aparece.
- `catch (const std::runtime_error& e)` dice qué recoge y con qué nombre. Se recoge por `const &`, como todo lo grande que solo se lee (y por algo más, en el ejercicio 4). `e.what()` da el mensaje.
- Tras el `catch`, el programa sigue con normalidad: la taquilla sigue abierta.

En el visualizador, el mensaje aparece en un bloque del montón. La excepción no puede vivir en el marco de `vender`, porque ese marco va a desaparecer: tiene que sobrevivir a las funciones que deja atrás. Cuando el `catch` termina, la excepción muere y su bloque se libera.

### 2 · Todos salen en orden

Ahora el aviso tiene que subir dos funciones, y por el camino hay luces encendidas:

:::{tip} Predice
`funcion` enciende dos luces y llama a tres escenas; la segunda falla. ¿En qué orden se apagan las luces? ¿Se escribe «Fin de la función»?
:::

```cpp
#include <print>
#include <stdexcept>
#include <string>
#include <utility>

class Luces {
public:
    explicit Luces(std::string zona) : zona_{std::move(zona)} {
        std::println("Se encienden las luces: {}", zona_);
    }
    ~Luces() {
        std::println("Se apagan las luces: {}", zona_);
    }

private:
    std::string zona_;
};

void escena(int numero) {
    if (numero == 2) {
        throw std::runtime_error("se ha caído un decorado");
    }
    std::println("Escena {}: bien", numero);
}

void funcion() {
    const Luces sala{"la sala"};
    const Luces escenario{"el escenario"};
    for (int numero = 1; numero <= 3; ++numero) {
        escena(numero);
    }
    std::println("Fin de la función");
}

int main() {
    try {
        funcion();
    } catch (const std::runtime_error& e) {
        std::println("Accidente: {}", e.what());
    }
    std::println("El teatro sigue abierto");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/15-excepciones-2.json","config":{"etiqueta":"desenrollar","idea":"Tras el throw, la pila se vacía de arriba abajo, y cada marco que se va cierra sus variables.","titulo":"Todos salen en orden"}}
```

Esto es **desenrollar la pila**:

1. `escena` lanza y se abandona: su marco desaparece sin llegar a la línea 23.
2. `funcion` no tiene `try`: no puede recoger nada, así que también se abandona. Pero antes de que su marco desaparezca, mueren sus variables, **en orden inverso** al de nacimiento: primero `escenario`, luego `sala`. Se apagan las luces.
3. `main` sí tiene un `try` con un `catch` para `std::runtime_error`: ahí llega el aviso.

«Fin de la función» no se escribe nunca, y la escena 3 no se hace. Pero ninguna luz se queda encendida. Si `Luces` guardara memoria del montón, un fichero abierto o un cerrojo, se devolverían igual: por eso el RAII del capítulo 7 es lo que hace seguras las excepciones. Un `new` sin su `delete` en una función que se abandona así sí se quedaría perdido, y es una razón más para no escribirlos a mano.

### 3 · Un constructor a medias

Un constructor no devuelve nada, así que no puede devolver un `optional` para decir «no he podido». Pero puede lanzar:

```cpp
#include <print>
#include <stdexcept>
#include <string>

class Entrada {
public:
    explicit Entrada(int butaca) : butaca_{butaca} {
        if (butaca < 1 || butaca > 200) {
            throw std::out_of_range("no existe la butaca " + std::to_string(butaca));
        }
        std::println("Entrada para la butaca {}", butaca_);
    }
    ~Entrada() {
        std::println("Se anula la butaca {}", butaca_);
    }

private:
    int butaca_;
};

int main() {
    try {
        const Entrada buena{12};
        const Entrada mala{500};
        std::println("Esto no se escribe");
    } catch (const std::out_of_range& e) {
        std::println("Error: {}", e.what());
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/15-excepciones-3.json","config":{"etiqueta":"constructor","idea":"mala no llega a existir: su destructor no se llama. buena sí existía, y muere por el camino.","titulo":"Un constructor a medias"}}
```

Si el constructor lanza, **el objeto no llega a existir**. No hay un `Entrada` a medio hacer con una butaca imposible: no hay ninguno, y por eso su destructor no se llama. `buena`, que sí existía, muere al salir del `try`, como cualquier variable de un bloque que se abandona.

Así un constructor protege su **invariante** (capítulo 6): si no puede cumplirla, el objeto no nace. Lo que sí estaba construido dentro, los campos que ya habían nacido, se destruye en orden inverso, igual que las variables de una función.

### 4 · La familia de las excepciones

Las excepciones de la biblioteca son una jerarquía de clases, con herencia del capítulo 12. Arriba de todo está `std::exception`, con su `what()` virtual:

| Clase | Para qué | Quién la lanza |
|---|---|---|
| `std::exception` | La base de todas | |
| `std::logic_error` | Un error del programa: un dato que no debía llegar | |
| `std::out_of_range` | Un índice o un valor fuera de su sitio | `.at()`, `std::stoi` |
| `std::runtime_error` | Algo que solo se ve al ejecutar | |
| `std::bad_alloc` | No queda memoria | `new` |
| `std::bad_optional_access` | `value()` sobre un `optional` vacío | |

Como un `catch` recoge su clase **y todas sus hijas**, un `catch (const std::exception& e)` recoge cualquiera:

```cpp
#include <print>
#include <stdexcept>
#include <string>
#include <vector>

int main() {
    const std::vector<std::string> reparto{"Ana", "Luis"};
    try {
        std::println("El quinto es {}", reparto.at(4));
    } catch (const std::exception& e) {
        std::println("Algo ha fallado: {}", e.what());
    }
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/15-excepciones-4.json","config":{"etiqueta":"std::exception","idea":"Lanza la biblioteca, dentro de at(); recoge main, con un catch de la clase base.","titulo":"La familia de las excepciones"}}
```

Es el `.at()` del capítulo 5, que comprueba el índice. Allí nadie la recogía; aquí sí. Si un `try` tiene varios `catch`, se prueban en orden y gana el primero que encaje: los de las clases hijas tienen que ir antes que los de la base. Al revés, GCC avisa con `-Wall`: *exception of type 'std::out_of_range' will be caught by earlier handler*.

### 5 · Si nadie la recoge

Una excepción que sale de `main` sin que nadie la recoja para el programa. Se llama a `std::terminate`, que escribe lo que ha pasado y aborta:

```text
terminate called after throwing an instance of 'std::runtime_error'
  what():  nadie me recoge
```

Lo mismo ocurre si una excepción intenta salir de una función marcada `noexcept`, la promesa del capítulo 9 de no lanzar nunca. Y los **destructores** son `noexcept` sin que nadie lo escriba: un destructor que lanza para el programa, y GCC lo avisa al compilar: *'throw' will always call 'terminate'*. Tiene sentido: durante un desenrollado se están llamando destructores, y no se puede atender un segundo accidente en mitad del primero.

::::{div}
:class: afondo

### 6 · Excepciones propias y relanzar

Una excepción propia es una clase que hereda de una de la biblioteca. Hereda también `what()`:

```cpp
class SinEntradas : public std::runtime_error {
public:
    explicit SinEntradas(int quedan)
        : std::runtime_error{"solo quedan " + std::to_string(quedan)}, quedan_{quedan} {}
    int quedan() const {
        return quedan_;
    }

private:
    int quedan_;
};
```

Quien la recoja puede pedir el dato además del mensaje: `catch (const SinEntradas& e)` y `e.quedan()`. Y quien no la conozca la recoge igual como `std::runtime_error` o `std::exception`.

A veces un `catch` puede hacer algo (anotar el fallo, por ejemplo) pero no resolverlo. Entonces la vuelve a lanzar con `throw;`, a secas, y sigue subiendo **la misma** excepción. `throw e;` sería otra cosa: lanza una copia del tipo con el que se ha recogido. Si se recogió como `std::exception`, la copia es un `std::exception` cortado (el corte del capítulo 12), y el mensaje se pierde por el camino.

`catch (...)` recoge cualquier cosa, sin nombre: sirve para limpiar y relanzar, no para atender.

### 7 · ¿Excepción u `optional`?

Las dos cosas sirven para decir «no he podido». La pauta habitual:

- **Que falte es normal** (buscar a alguien que puede no estar): `optional`, o `expected` si hay que decir por qué. Quien llama lo mira justo después.
- **Es un fallo que quien llama no puede resolver** y que tiene que subir varios pisos (un fichero que no se abre en el fondo de una carga, un constructor que no puede cumplir su invariante): excepción.

Hay también una cuestión de coste. En la máquina donde se ha hecho este libro, con `-O2`, lanzar y recoger una excepción cuesta casi un microsegundo, y devolver un `optional` vacío, alrededor de un nanosegundo: unas mil veces menos. Un `try` por el que no pasa ninguna excepción no cuesta nada medible. Las excepciones son baratas mientras sean **excepcionales**, que es justo lo que dice su nombre.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Avisar de un fallo | Devolver un código (`-1`, `NULL`) y `errno` | `throw`, o `optional`/`expected` | `Result<T, E>` |
| Que el aviso suba | A mano, en cada función | Solo, hasta el `catch` | Con `?`, en cada función, escrito |
| Limpiar al salir | A mano, a menudo con `goto` | Los destructores, solos | `Drop`, solo |
| Un fallo sin arreglo | `abort()` | `std::terminate` | `panic!` |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Historia.** La idea es de los años setenta. John Goodenough publicó en 1975 el artículo que fijó cómo debía funcionar el manejo de excepciones, y la mayoría de los sistemas posteriores siguen su planteamiento. Barbara Liskov y Alan Snyder las llevaron a su lenguaje CLU en 1979, y de ahí salió sobre todo el modelo de C++. Andrew Koenig y Bjarne Stroustrup propusieron las de C++ en 1989 y las presentaron al comité de estandarización en 1990. Partían de un principio: las excepciones son raras comparadas con las llamadas a funciones, y no deben sustituir a las estructuras de control normales.
- **Ingeniería.** El cuadro eléctrico de una casa funciona igual. Un fallo en un enchufe de la cocina no lo resuelve el enchufe ni la lámpara: salta el diferencial, en un sitio pensado para eso, y la casa queda en un estado seguro. El diferencial no arregla el fallo: lo detiene donde se puede decidir qué hacer.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"python","ruta":"/capitulos/excepciones","texto":"En Python, `raise` y `try`/`except`: las excepciones son la forma normal de avisar, mucho más que en C++."},
{"libro":"rust","ruta":"/capitulos/option","texto":"Rust no tiene excepciones: un fallo es un `Result`, y el operador `?` lo hace subir, escrito en cada llamada."},
{"libro":"go","ruta":"/capitulos/errores","texto":"En Go, el error se devuelve y se mira después de cada llamada; `panic` queda para lo que no tiene arreglo."}
]}
```

## La grieta

`Anunciar` tenía un `operator()` por caso y había que escribir una clase entera para usarla una vez. Lo mismo pasaba con `numero` en el `transform` del capítulo anterior: una función con nombre propio para una sola línea. ¿Se puede escribir una función pequeña justo donde se usa, sin nombre, y que además recuerde algún dato del sitio donde nació?

## Ejercicios

1. **¿Qué escribe?** Dentro de un `try`: `std::println("A");`, una llamada que lanza un `std::runtime_error`, y `std::println("B");`. En el `catch`: `std::println("C");`. Después del `catch`: `std::println("D");`.

2. **Tres objetos.** Una función crea `Luces a{"a"}`, `Luces b{"b"}` y `Luces c{"c"}`, y luego lanza. ¿En qué orden se escriben los «Se apagan»?

3. **El orden de los `catch`.** Un `try` tiene primero `catch (const std::exception&)` y después `catch (const std::out_of_range&)`, y dentro se lanza un `std::out_of_range`. ¿Cuál lo recoge? ¿Qué dice GCC?

4. **Por valor.** `catch (std::exception e)`, sin `&`, recoge un `std::out_of_range("fuera")`. ¿Qué devuelve `e.what()`? ¿Por qué?

5. **Taquilla sin excepciones.** Reescribe `vender` para que devuelva un `std::optional<int>`. ¿Qué cambia en `main`? ¿Cuál de las dos versiones te parece mejor aquí, y por qué?

6. **Un decorado a medias.** Una clase `Decorado` tiene dos campos `Pieza`, `fondo_` y `puerta_`, que escriben al nacer y al morir. El cuerpo del constructor de `Decorado` lanza. ¿Qué se escribe? ¿Se llama al destructor de `Decorado`?

::::{div}
:class: afondo
7. **`throw;` frente a `throw e;`.** Un `catch (const std::exception& e)` recoge un `std::out_of_range` y lo vuelve a lanzar. Fuera hay un `catch (const std::out_of_range&)` y después un `catch (const std::exception&)`. ¿Cuál recoge con `throw;`? ¿Y con `throw e;`?

8. **Un destructor que lanza.** ¿Qué pasa al compilar y al ejecutar `struct Mala { ~Mala() { throw std::runtime_error("x"); } };` si se crea un `Mala` dentro de un `try` con `catch (...)`?
::::

## Solucionario

1. `A`, `C` y `D`. `B` no se escribe: tras el `throw`, el resto del `try` se salta.
2. `c`, `b` y `a`: en orden inverso al de nacimiento, como al salir de cualquier bloque.
3. El primero, el de `std::exception`, porque encaja (un `out_of_range` **es un** `exception`) y es el primero. GCC avisa: *exception of type 'std::out_of_range' will be caught by earlier handler* [-Wexceptions]. El segundo `catch` no se usará nunca.
4. `std::exception`, no «fuera». Por valor se copia solo la parte de `std::exception`: el corte del capítulo 12. GCC avisa: *catching polymorphic type 'class std::exception' by value* [-Wcatch-value=]. Por eso se recoge siempre por referencia.
5. `if (pedidas > quedan) { return std::nullopt; } return quedan - pedidas;`, y en `main`, un `if` después de cada venta, o `value_or`. Aquí el `optional` encaja mejor: quedarse sin entradas es normal en una taquilla, y quien vende lo mira justo después.
6. «nace fondo», «nace puerta», lo que escriba el cuerpo, y después «muere puerta» y «muere fondo». El destructor de `Decorado` **no** se llama: el objeto no llegó a existir. Sus campos, que sí existían, mueren en orden inverso.

::::{div}
:class: afondo
7. Con `throw;` sigue subiendo el mismo `std::out_of_range`, y lo recoge el `catch` de `std::out_of_range`. Con `throw e;` se lanza una copia de tipo `std::exception`, la recoge el segundo `catch`, y su `what()` dice `std::exception`: el mensaje se ha perdido.
8. Compila con un aviso: *'throw' will always call 'terminate'* [-Wterminate]. Al ejecutar, el `catch (...)` no llega a recoger nada: el destructor es `noexcept`, así que se llama a `std::terminate` y el programa aborta con *terminate called after throwing an instance of 'std::runtime_error'*.
::::
