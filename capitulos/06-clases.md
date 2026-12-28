---
title: Clases
subtitle: Datos con guardián
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

En el capítulo anterior, cada actor del reparto tenía tres datos repartidos en tres listas: `nombres`, `edades` y `papeles`. El actor número 7 era la posición 7 de las tres. Bastaba con ordenar una para que Leo acabara con la edad de Ana.

En el teatro, cada actor tiene **su ficha**: una tarjeta con su nombre, su edad y su papel. Va siempre entera.

Y hay algo más. La taquilla tiene a alguien detrás del cristal. Nadie del público entra a cambiar el número de entradas vendidas: se las pide a la taquillera, que sabe cuántas butacas tiene la sala y no vende ni una más.

## La pregunta

¿Cómo se juntan varios datos en un solo tipo? Y lo más importante: ¿cómo se consigue que esos datos **no puedan estar nunca mal**, por mucho que alguien lo intente?

## La idea

Una **clase** es un tipo hecho por ti. Junta datos (sus **campos**) y las funciones que trabajan con ellos (sus **métodos**). A cada variable de ese tipo se le llama **objeto**.

Una clase puede ser solo una ficha, abierta a todos. Pero su gracia está en otra cosa: puede tener un **guardián**. Los datos se esconden (`private`), y solo se pueden tocar a través de los métodos de la propia clase. Los métodos vigilan una regla que tiene que cumplirse siempre: el **invariante**. La taquillera nunca vende más entradas que butacas.

## Construcción

### 1 · La ficha del actor

`struct` define un tipo nuevo con sus campos:

:::{tip} Predice
¿Qué pasa con la línea 13? ¿La aceptará el compilador?
:::

```cpp
#include <print>
#include <string>

struct Actor {
    std::string nombre;
    int edad;
    std::string papel;
};

int main() {
    Actor leo{"Leo", 34, "el galán"};
    std::println("{} ({} años) hace de {}", leo.nombre, leo.edad, leo.papel);
    leo.edad = -5;
    std::println("{} tiene {} años", leo.nombre, leo.edad);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-1.json","config":{"etiqueta":"struct","idea":"leo es un solo objeto con tres campos. Mira cómo se guardan juntos en la pila.","titulo":"La ficha de Leo","sso":true}}
```

Se lee así:

- `struct Actor { … };` crea un tipo nuevo, `Actor`. Lleva punto y coma al final, que se olvida a menudo.
- `Actor leo{"Leo", 34, "el galán"}` crea un objeto y rellena los campos **en orden**.
- `leo.edad` es el campo `edad` de `leo`. El punto se lee «de».

En la memoria, `leo` es **una** variable de la pila con sus tres campos juntos, uno detrás de otro.

Y la línea 13 compila, se ejecuta, y Leo tiene −5 años. Nadie lo impide. Esta ficha no tiene a nadie detrás del cristal.

Al final pasa algo que no has escrito: cuando `leo` sale de escena, se llama a un **destructor**, `Actor::~Actor`. Lo ha puesto el compilador, para que los dos `string` de la ficha devuelvan lo suyo. Es el tema del capítulo 7.

### 2 · El reparto, entero

Con un tipo `Actor`, el reparto es **un** `vector`, y cada actor va con sus datos:

```cpp
#include <print>
#include <string>
#include <vector>

struct Actor {
    std::string nombre;
    int edad;
    std::string papel;
};

int main() {
    const std::vector<Actor> reparto{{"Ana", 29, "la dama"}, {"Leo", 34, "el galán"}};
    for (const Actor& a : reparto) {
        std::println("{}, {} años: {}", a.nombre, a.edad, a.papel);
    }
}
```

En el montón, el bloque del `vector` guarda las dos fichas, una detrás de otra. Ordenar este `vector` mueve a cada actor **entero**: ya no hay forma de que una edad se separe de su nombre. Y el `for` recorre con `const Actor&`, la regla del capítulo 5: un `Actor` lleva dos textos dentro, así que se presta, no se fotocopia.

### 3 · La taquilla

Ahora, una sala de teatro con un guardián. La regla que tiene que cumplirse siempre: **las entradas vendidas nunca pasan del aforo**.

:::{tip} Predice
Se venden 150 entradas y luego se intentan vender 80 más en una sala de 200. ¿Qué escribe?
:::

```cpp
#include <print>

class Sala {
public:
    Sala(int aforo) : aforo_{aforo}, vendidas_{0} {}

    bool vender(int n) {
        if (vendidas_ + n > aforo_) {
            return false;
        }
        vendidas_ += n;
        return true;
    }

    int libres() const {
        return aforo_ - vendidas_;
    }

private:
    int aforo_;
    int vendidas_;
};

int main() {
    Sala principal{200};
    principal.vender(150);
    const bool ok{principal.vender(80)};
    std::println("¿Vendidas 80 más? {}. Quedan {}", ok, principal.libres());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-2.json","config":{"etiqueta":"class","idea":"Cuando se llama a un método, mira this en su marco: es la sala sobre la que trabaja.","titulo":"La taquillera"}}
```

Hay mucho en pocas líneas. Por partes:

- **`private:`** esconde `aforo_` y `vendidas_`. Fuera de la clase nadie puede leerlos ni cambiarlos. El `_` final es una costumbre para distinguir los campos a simple vista.
- **`public:`** es lo que se ofrece al público: la ventanilla.
- **El constructor**, `Sala(int aforo)`, se llama como la clase y no devuelve nada. Se ejecuta al nacer el objeto. Lo que va tras los dos puntos, `: aforo_{aforo}, vendidas_{0}`, es la **lista de inicialización**: cada campo nace ya con su valor.
- **Los métodos**, `vender` y `libres`, son funciones de la clase. Se llaman con un punto, `principal.vender(150)`, y trabajan sobre ese objeto. En el visualizador lo verás en su marco: llevan una variable que no has escrito, **`this`**, que señala a la sala.
- **`const`** detrás de `libres()` es una promesa: este método solo mira, no cambia nada.

`vender(80)` devuelve `false`: con 150 vendidas, 80 más se pasarían de 200. La taquillera dice que no, y las vendidas siguen en 150. `println` escribe un `bool` como `false`. Quedan 50.

:::{important} El invariante
Ningún método deja la sala con más vendidas que aforo, y desde fuera no hay otra forma de tocarla. Así que **nunca** puede ocurrir. No hace falta comprobarlo en todo el programa: basta con comprobarlo en un sitio, dentro de la clase. En esta todavía queda un hueco pequeño: lo cerrarás en el ejercicio 3.
:::

### 4 · Saltarse la ventanilla

¿Y si alguien intenta cambiar las vendidas sin pasar por la taquilla?

```cpp
#include <print>

class Sala {
public:
    Sala(int aforo) : aforo_{aforo}, vendidas_{0} {}

    bool vender(int n) {
        if (vendidas_ + n > aforo_) {
            return false;
        }
        vendidas_ += n;
        return true;
    }

    int libres() const {
        return aforo_ - vendidas_;
    }

private:
    int aforo_;
    int vendidas_;
};

int main() {
    Sala principal{200};
    principal.vendidas_ = 500;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-3.json","config":{"etiqueta":"no compila","idea":"La línea 26 intenta entrar por detrás del cristal.","titulo":"Detrás del cristal"}}
```

No compila: `vendidas_` es privado en este contexto, y el compilador enseña dónde se declaró privado. Fíjate en **cuándo** se defiende la clase: en el ensayo. Un programa que se salta la ventanilla no llega a existir.

### 5 · Nadie nace sin aforo

Una sala sin aforo no tiene sentido. Con el constructor, no se puede crear:

```cpp
#include <print>

class Sala {
public:
    Sala(int aforo) : aforo_{aforo}, vendidas_{0} {}

    bool vender(int n) {
        if (vendidas_ + n > aforo_) {
            return false;
        }
        vendidas_ += n;
        return true;
    }

    int libres() const {
        return aforo_ - vendidas_;
    }

private:
    int aforo_;
    int vendidas_;
};

int main() {
    Sala principal;
    std::println("Quedan {}", principal.libres());
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-4.json","config":{"etiqueta":"no compila","idea":"Una sala sin decir cuántas butacas tiene.","titulo":"Una sala sin aforo"}}
```

Ninguna función encaja con `Sala()`, sin nada. El compilador enseña las tres formas que conoce de crear una `Sala`, y las tres piden un argumento. La primera es tu constructor. Las otras dos las ha escrito él solo, sin que se las pidas: hacer una sala **copiando** otra y hacerla **llevándose** lo de otra. Son el tema de los capítulos 8 y 9.

Esta es la otra mitad del guardián. `private` impide que un objeto se estropee **después**; el constructor impide que nazca estropeado. Entre los dos, el invariante se cumple durante toda la vida del objeto.

### 6 · Una sala de solo lectura

Un objeto `const` es una estatua, como en el capítulo 2. ¿Qué métodos se le pueden pedir?

```cpp
#include <print>

class Sala {
public:
    Sala(int aforo) : aforo_{aforo}, vendidas_{0} {}

    bool vender(int n) {
        if (vendidas_ + n > aforo_) {
            return false;
        }
        vendidas_ += n;
        return true;
    }

    int libres() const {
        return aforo_ - vendidas_;
    }

private:
    int aforo_;
    int vendidas_;
};

int main() {
    const Sala estudio{40};
    std::println("Quedan {}", estudio.libres());
    estudio.vender(10);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-5.json","config":{"etiqueta":"no compila","idea":"La línea 26 compila y la 27 no. ¿Qué tienen de distinto libres y vender?","titulo":"La taquilla cerrada"}}
```

`estudio.libres()` se puede, porque `libres` prometió con su `const` que no cambia nada. `estudio.vender(10)`, no: el objeto es `const` y `vender` no ha hecho esa promesa. Por eso conviene poner `const` a todos los métodos que solo miran. Sin él, `libres()` tampoco se podría usar con una sala `const`, ni con una recibida por `const &`.

`struct` y `class` son casi lo mismo. La única diferencia: en un `struct`, lo que no se marca es público; en una `class`, privado. La costumbre es usar `struct` para fichas sin reglas, como `Actor`, y `class` cuando hay un invariante que guardar.

::::{div}
:class: afondo
### 7 · Huecos en la ficha

¿Cuánto ocupa un objeto? En principio, la suma de sus campos. En principio.

```cpp
#include <print>

struct Butaca {
    char fila;
    int numero;
    char lado;
};

struct Ordenada {
    int numero;
    char fila;
    char lado;
};

int main() {
    Butaca b{'F', 12, 'I'};
    Ordenada o{12, 'F', 'I'};
    std::println("{} bytes y {} bytes", sizeof(b), sizeof(o));
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-6.json","config":{"etiqueta":"sizeof","idea":"Los mismos tres campos, en otro orden.","titulo":"Butacas"}}
```

Los dos tipos tienen los mismos campos: 1 + 4 + 1 = 6 bytes. Y ocupan 12 y 8.

En la memoria se ve dónde empieza cada campo: en `b`, `fila` en el byte +0, `numero` en el +4 y `lado` en el +8; en `o`, `numero` en el +0, `fila` en el +4 y `lado` en el +5, y luego 2 bytes de relleno hasta el 8.

El procesador lee un `int` más deprisa si empieza en una dirección **múltiplo de 4**, y el compilador lo coloca así, dejando **huecos** de relleno. En `Butaca`, detrás de `fila` hay 3 bytes vacíos para que `numero` empiece en el 4, y detrás de `lado`, otros 3, para que en un `vector` de butacas la siguiente también empiece bien. En `Ordenada`, los dos `char` aprovechan el sitio. Con miles de objetos, poner los campos de mayor a menor ahorra memoria.

### 8 · Una sala que se hace sola

Una función que anuncia cuántas butacas quedan en una sala. Y alguien la llama con un número:

```cpp
#include <print>

class Sala {
public:
    Sala(int aforo) : aforo_{aforo}, vendidas_{0} {}

    bool vender(int n) {
        if (vendidas_ + n > aforo_) {
            return false;
        }
        vendidas_ += n;
        return true;
    }

    int libres() const {
        return aforo_ - vendidas_;
    }

private:
    int aforo_;
    int vendidas_;
};

void anunciar(const Sala& s) {
    std::println("Quedan {} butacas", s.libres());
}

int main() {
    anunciar(200);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-7.json","config":{"etiqueta":"sorpresa","idea":"anunciar pide una Sala y recibe un 200. Mira qué nace antes de la llamada.","titulo":"Una sala que nadie ha pedido"}}
```

Compila y escribe `Quedan 200 butacas`. `anunciar` pedía una `Sala`, le han dado un `int`, y el compilador ha encontrado la forma de convertir: el constructor `Sala(int)`. Así que **crea una sala** temporal de 200 butacas, se la pasa, y la sala muere al acabar la línea.

Un constructor con un solo parámetro sirve, sin decirlo, para convertir. A veces es lo que se quiere. Aquí no: un 200 no es una sala.

### 9 · `explicit`

Una palabra delante del constructor lo prohíbe:

```cpp
#include <print>

class Sala {
public:
    explicit Sala(int aforo) : aforo_{aforo}, vendidas_{0} {}

    bool vender(int n) {
        if (vendidas_ + n > aforo_) {
            return false;
        }
        vendidas_ += n;
        return true;
    }

    int libres() const {
        return aforo_ - vendidas_;
    }

private:
    int aforo_;
    int vendidas_;
};

void anunciar(const Sala& s) {
    std::println("Quedan {} butacas", s.libres());
}

int main() {
    anunciar(200);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/06-clases-8.json","config":{"etiqueta":"no compila","idea":"La misma llamada, con explicit en la línea 5.","titulo":"Solo si lo pides"}}
```

Con `explicit`, el constructor solo se usa cuando lo escribes: `anunciar(Sala{200})` compila, `anunciar(200)` no. La recomendación habitual es marcar `explicit` todos los constructores de un parámetro, salvo que la conversión sea justo lo que quieres.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Juntar datos | `struct` | `struct` o `class` | `struct` |
| Esconderlos | No se puede: todo es visible | `private`, y lo comprueba el compilador | Privados por defecto fuera del módulo; `pub` los abre |
| Funciones del tipo | Funciones sueltas que reciben un puntero | Métodos, con `this` | Métodos en un `impl`, con `self` |
| Nacer siempre bien | Nada lo obliga | El constructor | Una función `new`, por costumbre |
| Huecos de relleno | Sí | Sí | El compilador puede reordenar los campos |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Matemáticas.** Un invariante es una idea de matemático. Una `Sala` no es cualquier par de números (aforo, vendidas): es un par con 0 ≤ vendidas ≤ aforo. Una fracción no es cualquier par (p, q): q ≠ 0, y si se quiere una sola forma de escribir cada número, p y q sin divisores comunes. Una clase con guardián es la forma de que el programa solo pueda construir los elementos de ese **subconjunto**. Lo tienes en el ejercicio 8.
- **Historia.** C++ empezó así. En 1979, Bjarne Stroustrup, recién llegado a los Laboratorios Bell, se puso a añadir a C las clases del lenguaje Simula, y lo llamó *C con clases*. El nombre C++, que se lee «C, uno más», lo propuso un compañero suyo, Rick Mascitti, y se usó por primera vez en diciembre de 1983.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/capitulos/struct","texto":"`struct` sin guardián: todos los campos a la vista y funciones sueltas que reciben un puntero."},
{"libro":"rust","ruta":"/capitulos/struct","texto":"`struct` con métodos en un `impl`, y campos privados fuera de su módulo."},
{"libro":"python","ruta":"/capitulos/clases","texto":"Clases sin `private`: un `_` delante es solo una petición, no una puerta cerrada."},
{"libro":"haskell","ruta":"/capitulos/tipos","texto":"Tipos propios que, además, no se pueden cambiar nunca."}
]}
```

## La grieta

La sala, al cerrar, tiene que apagar las luces y devolver las llaves. Si cada vez que una `Sala` muere alguien tiene que acordarse de llamar a `cerrar()`, tarde o temprano alguien se olvidará. El `vector` y el `string` devuelven su bloque al montón sin que nadie se lo pida. ¿Cómo lo hacen? ¿Puede una clase nuestra tener una última función que se ejecute **sola**, justo cuando el objeto muere?

## Ejercicios

1. **La ficha.** Define un `struct Funcion` con el título de la obra, el día (un `int` del 1 al 31) y el precio. Crea una y escribe sus datos.

2. **¿Dónde está el error?** Con la `Sala` del apartado 3, ¿cuáles de estas líneas no compilan, y por qué? (a) `Sala s{100};` (b) `s.libres();` (c) `s.aforo_;` (d) `Sala t;` (e) `const Sala u{50}; u.vender(1);`

3. **Devolver entradas.** Añade a `Sala` un método `bool devolver(int n)` que devuelva entradas sin romper el invariante. ¿Qué tiene que comprobar? ¿Y qué se le ha olvidado comprobar a `vender`?

4. **¿Lleno?** Añade un método `bool llena() const`. ¿Por qué lleva `const`?

5. **Un aforo imposible.** ¿Qué pasa con `Sala rara{-10}`? ¿Se cumple el invariante? Arréglalo en el constructor, de forma que una sala nunca tenga un aforo negativo. (Con lo que sabes, basta con poner 0; en el capítulo 15 aprenderás a negarte a construirla.)

6. **Ordenar la ficha.** ¿Cuánto ocupa `struct S { char a; double b; char c; };`? ¿Y si pones el `double` primero? Pista: un `double` quiere empezar en múltiplo de 8.

::::{div}
:class: afondo
7. **Conversiones.** Con la `Sala` sin `explicit`, ¿compila `Sala s = 300;`? ¿Y con `explicit`? ¿Y `Sala s{300};` en los dos casos?

8. **Fracciones con guardián.** Escribe una clase `Fraccion` con un constructor `Fraccion(int p, int q)` que guarde la fracción simplificada y con el denominador positivo, de modo que 6/−8 quede como −3/4. Usa `std::gcd`, de `<numeric>`. Añade un método `void escribir() const`.
::::

## Solucionario

1. Una forma:

   ```text
   struct Funcion {
       std::string obra;
       int dia;
       double precio;
   };

   const Funcion f{"Fuenteovejuna", 14, 18.5};
   std::println("{}, día {}: {} euros", f.obra, f.dia, f.precio);
   ```

2. (a) y (b) compilan. (c) no: `aforo_` es privado. (d) no: no hay constructor sin argumentos. (e) no: `u` es `const` y `vender` no lo es.
3. Tiene que comprobar que no se devuelven más entradas de las vendidas, para que `vendidas_` no baje de 0, y que `n` no es negativo. Eso último se le ha olvidado a `vender`: con `vender(-5)` quedarían más butacas libres que aforo. Se arregla igual, con `n < 0 ||`:

   ```text
   bool devolver(int n) {
       if (n < 0 || n > vendidas_) {
           return false;
       }
       vendidas_ -= n;
       return true;
   }
   ```

4. `bool llena() const { return vendidas_ == aforo_; }`. Lleva `const` porque solo mira; así se puede usar con salas `const` y con las recibidas por `const &`.
5. Compila y nace una sala con aforo −10: `libres()` devuelve −10 y `vender(1)` ya falla siempre. El invariante 0 ≤ vendidas ≤ aforo no se cumple, porque 0 ≤ −10 es falso. Arreglo: `Sala(int aforo) : aforo_{aforo < 0 ? 0 : aforo}, vendidas_{0} {}`.
6. 24 bytes en ese orden: 1 + 7 de hueco + 8 + 1 + 7 de hueco. Con el `double` primero, 16: 8 + 1 + 1 + 6 de hueco al final.

::::{div}
:class: afondo
7. Sin `explicit`, `Sala s = 300;` compila: convierte el 300 con el constructor. Con `explicit`, no compila: *conversion from 'int' to non-scalar type 'Sala' requested*. `Sala s{300};` compila en los dos casos, porque ahí el constructor se llama a la vista.
8. Una forma:

   ```text
   class Fraccion {
   public:
       Fraccion(int p, int q) {
           const int d{std::gcd(p, q)};
           const int signo{q < 0 ? -1 : 1};
           p_ = signo * p / d;
           q_ = signo * q / d;
       }
       void escribir() const {
           std::println("{}/{}", p_, q_);
       }
   private:
       int p_;
       int q_;
   };
   ```

   `Fraccion{6, -8}.escribir()` escribe `-3/4`. (Falta un guardián más: ¿qué pasa si `q` es 0?)
::::
