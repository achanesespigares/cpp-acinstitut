---
title: Nacer y morir
subtitle: El destructor
---

```{anywidget} ../widgets/rutas.mjs
{}
```

## Punto de partida

Cuando acaba la función, cada sala del teatro se cierra igual: se apagan los focos, se devuelve la llave del camerino, se guarda el atrezo en el almacén. Si un día alguien se olvida, el teatro amanece con las luces encendidas y un camerino sin llave.

En un buen teatro nadie tiene que acordarse. Cerrar es parte del oficio de cada sala, como abrir.

## La pregunta

En el capítulo 6, el constructor garantizaba que un objeto nace bien. ¿Hay algo que garantice que **muere** bien? ¿Y cuándo muere exactamente un objeto?

## La idea

El **destructor** es la última función de un objeto. Se escribe como el constructor, con una tilde delante: `~Sala()`. No recibe nada, no devuelve nada y **nadie lo llama**: se ejecuta solo, en el momento exacto en que el objeto sale de escena.

Y ese momento está escrito en el programa, a la vista:

- Una variable muere al cerrarse las `{ }` en las que nació.
- Varias variables de las mismas llaves mueren **al revés** de como nacieron: la última en entrar, la primera en salir.
- Un temporal, sin nombre, muere al acabar la línea.

Así, lo que se coge al nacer se devuelve al morir. Siempre.

## Construcción

### 1 · Encender y apagar

:::{tip} Predice
¿En qué orden se escriben las seis líneas?
:::

```cpp
#include <print>
#include <string>

class Sala {
public:
    explicit Sala(std::string nombre) : nombre_{nombre} {
        std::println("{}: enciendo las luces", nombre_);
    }

    ~Sala() {
        std::println("{}: apago las luces", nombre_);
    }

private:
    std::string nombre_;
};

int main() {
    Sala grande{"Grande"};
    {
        Sala estudio{"Estudio"};
        std::println("Función en el estudio");
    }
    std::println("Función en la grande");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-1.json","config":{"etiqueta":"destructor","idea":"Fíjate en la línea 23: al cerrarse esa llave, estudio sale de escena, y nadie ha escrito ninguna llamada.","titulo":"Dos salas","sso":true}}
```

`main` no llama a `~Sala` en ningún sitio, y se ejecuta dos veces. La primera, al llegar a la llave de la línea 23, que cierra la escena del estudio. La segunda, al terminar `main`, para la sala grande.

El estudio nace después y muere antes. Es la pila: lo último que entra es lo primero que sale. Y tiene sentido: algo que nace más tarde puede depender de lo de antes, así que tiene que irse primero.

### 2 · Un `vector` de salas

Cuando muere un `vector`, mueren todos sus elementos. ¿En qué orden?

```cpp
#include <print>
#include <string>
#include <vector>

class Sala {
public:
    explicit Sala(std::string nombre) : nombre_{nombre} {}

    ~Sala() {
        std::println("{}: apago las luces", nombre_);
    }

private:
    std::string nombre_;
};

int main() {
    std::vector<Sala> salas;
    salas.reserve(3);
    salas.emplace_back("A");
    salas.emplace_back("B");
    salas.emplace_back("C");
    std::println("Cierra el teatro");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-2.json","config":{"etiqueta":"vector","idea":"Al final de main, el vector se lleva por delante a las tres salas del montón.","titulo":"Tres salas en un vector"}}
```

`emplace_back("A")` construye la sala **directamente dentro** del `vector`, sin hacer una sala aparte y copiarla. El `reserve` del capítulo 5 evita mudanzas, que aquí moverían salas de un bloque a otro.

Al morir `salas`, su destructor llama al de cada `Sala` y después devuelve el bloque. Aquí mueren en orden: A, B y C. Ojo: eso lo decide la biblioteca, no el lenguaje. El estándar no promete en qué orden mueren los elementos de un `vector`, así que no escribas nada que dependa de ese orden.

### 3 · Un temporal

Un objeto sin nombre, creado para usarlo una vez:

```cpp
#include <print>
#include <string>

class Sala {
public:
    explicit Sala(std::string nombre) : nombre_{nombre} {}

    ~Sala() {
        std::println("{}: apago las luces", nombre_);
    }

    void ensayar() const {
        std::println("{}: ensayo", nombre_);
    }

private:
    std::string nombre_;
};

int main() {
    Sala{"Prueba"}.ensayar();
    std::println("Siguiente línea");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-3.json","config":{"etiqueta":"temporal","idea":"La sala de la línea 21 no tiene nombre. ¿Llega viva a la línea 22?","titulo":"Una sala de un rato"}}
```

`Sala{"Prueba"}` crea una sala que no se guarda en ninguna variable. Vive lo justo para que se le llame a `ensayar`, y muere **al acabar la línea**, en el punto y coma. Cuando llega «Siguiente línea», ya ha apagado las luces.

Era lo que pasaba en el capítulo 6 con `anunciar(200)`: la sala temporal moría nada más volver de `anunciar`.

### 4 · Un teatro con salas dentro

Un objeto puede tener objetos como campos. ¿Quién nace antes, el teatro o sus salas? ¿Y quién muere antes?

:::{tip} Predice
Escribe en un papel las seis líneas en el orden que crees.
:::

```cpp
#include <print>
#include <string>

class Sala {
public:
    explicit Sala(std::string nombre) : nombre_{nombre} {
        std::println("{}: enciendo las luces", nombre_);
    }

    ~Sala() {
        std::println("{}: apago las luces", nombre_);
    }

private:
    std::string nombre_;
};

class Teatro {
public:
    Teatro() : grande_{"Grande"}, estudio_{"Estudio"} {
        std::println("Abre el teatro");
    }

    ~Teatro() {
        std::println("Cierra el teatro");
    }

private:
    Sala grande_;
    Sala estudio_;
};

int main() {
    Teatro liceo;
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-4.json","config":{"etiqueta":"campos","idea":"Sigue los constructores y los destructores: son un espejo.","titulo":"El teatro y sus salas","sso":true}}
```

Al nacer, primero los campos, en el orden en que están **declarados**, y después el cuerpo del constructor. Cuando el teatro abre, sus salas ya existen.

Al morir, exactamente al revés: primero el cuerpo del destructor, con las salas aún vivas, y después los campos, del último al primero. Cuando el teatro dice que cierra, todavía puede usar sus salas.

El orden de la lista de inicialización no cuenta: manda el de la declaración. Si los escribes en otro orden, GCC avisa con `-Wall`: lo verás en el ejercicio 6.

### 5 · La llave del camerino

Esta es la idea más importante del capítulo. Un camerino que coge una llave al nacer y la devuelve al morir:

```cpp
#include <print>

class Camerino {
public:
    explicit Camerino(int& llaves) : llaves_{llaves} {
        llaves_ -= 1;
    }

    ~Camerino() {
        llaves_ += 1;
    }

private:
    int& llaves_;
};

void actuar(int& llaves, bool cancelada) {
    Camerino mio{llaves};
    if (cancelada) {
        return;
    }
    std::println("Quedan {} llaves", llaves);
}

int main() {
    int llaves{3};
    actuar(llaves, false);
    actuar(llaves, true);
    std::println("Al final, {} llaves", llaves);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-5.json","config":{"etiqueta":"RAII","idea":"La segunda función sale antes de tiempo por el return. Mira si la llave vuelve.","titulo":"Llaves"}}
```

`llaves_` es una referencia: el camerino no guarda una copia del número de llaves, sino otro nombre para la variable de `main`. Al nacer, coge una; al morir, la devuelve.

Lo importante está en la segunda llamada. `actuar` sale por la mitad, con el `return` de la línea 20, y **la llave vuelve igual**. Da igual por dónde se salga de las llaves: por el final, por un `return` o, en el capítulo 15, por una excepción. El destructor siempre se ejecuta.

Esta forma de trabajar tiene nombre: **RAII**, *resource acquisition is initialization*, «conseguir un recurso es inicializar». El recurso puede ser una llave, un bloque del montón, un archivo abierto o una conexión: se coge en el constructor y se suelta en el destructor. Es lo que hacen el `vector` y el `string` con su bloque. Es, probablemente, la idea más importante de C++.

::::{div}
:class: afondo
### 6 · Un baúl que nadie devuelve

`new` pide al montón un bloque a mano; `delete` lo devuelve. `new int[n]{}` pide sitio para `n` enteros, a cero. Esta clase pide un baúl para el atrezo… y no tiene destructor:

```cpp
#include <print>

class Atrezo {
public:
    explicit Atrezo(int n) : piezas_{new int[n]{}} {}

private:
    int* piezas_;
};

int main() {
    Atrezo baul{4};
    std::println("El baúl tiene sitio para 4 piezas");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-6.json","config":{"etiqueta":"fuga","idea":"Compila sin avisos. Mira el montón cuando main termina.","titulo":"Un baúl olvidado"}}
```

`piezas_` es un **puntero**: guarda la dirección del bloque. Cuando `baul` muere, muere el puntero, pero no lo que señala. El bloque se queda en el montón sin que nadie pueda devolverlo, porque ya nadie sabe dónde está. Es una **fuga de memoria**. Aquí no pasa nada, porque el programa termina y el sistema lo recoge todo; en un programa que funciona días, una fuga en un bucle se come la memoria poco a poco.

### 7 · El baúl, con su destructor

```cpp
#include <print>

class Atrezo {
public:
    explicit Atrezo(int n) : piezas_{new int[n]{}} {}

    ~Atrezo() {
        delete[] piezas_;
    }

private:
    int* piezas_;
};

int main() {
    Atrezo baul{4};
    std::println("El baúl tiene sitio para 4 piezas");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-7.json","config":{"etiqueta":"new y delete","idea":"La misma clase, con unas líneas más.","titulo":"Un baúl que vuelve al almacén"}}
```

Con `delete[]` en el destructor, el bloque vuelve al almacén cuando `baul` sale de escena. Es RAII otra vez, hecho a mano. Y casi nunca hace falta: un `std::vector<int>` hace exactamente esto, y mejor. En el capítulo 10 verás la forma moderna de tener un objeto del montón con un dueño que lo devuelve solo.

### 8 · Dos dueños para un baúl

Y ahora, un problema que este capítulo no sabe resolver. ¿Qué pasa al copiar un `Atrezo`?

```cpp
#include <print>

class Atrezo {
public:
    explicit Atrezo(int n) : piezas_{new int[n]{}} {}

    ~Atrezo() {
        delete[] piezas_;
    }

private:
    int* piezas_;
};

int main() {
    Atrezo baul{4};
    Atrezo otro{baul};
    std::println("Dos baúles");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/07-destructor-8.json","config":{"etiqueta":"se para","idea":"¿Cuántos bloques hay en el montón después de la línea 17? ¿Cuántos debería haber?","titulo":"Dos baúles, un bloque","notas":{"5":"Fíjate: otro no tiene un baúl propio. Su piezas_ señala el mismo bloque 1 que el de baul.","10":"baul intenta devolver el bloque 1, que otro ya había devuelto: es un double free."}}}
```

Compila sin avisos, y al terminar se para: `free(): double free detected`, se ha devuelto **dos veces** el mismo bloque.

Copiar un objeto, si no dices otra cosa, copia sus campos uno a uno. `piezas_` es una dirección, así que `otro` recibe **la misma dirección**: hay un solo baúl y dos objetos que creen que es suyo. Al terminar `main`, muere `otro` y devuelve el bloque; después muere `baul` y lo devuelve otra vez. La biblioteca lo detecta y aborta. Otras veces no lo detecta, y el desastre llega más tarde y en otro sitio.
::::

:::{admonition} La misma idea en tres lenguajes
:class: seealso
| | C | C++ | Rust |
|---|---|---|---|
| Recoger al terminar | Tú, con `free`, en cada salida | El destructor, solo | `Drop`, solo |
| ¿Cuándo? | Cuando lo escribas | Al cerrarse las `{ }`, al revés | Al cerrarse las `{ }`, al revés |
| Salir antes con `return` | Hay que recoger antes de cada `return` | Recoge igual | Recoge igual |
| Copiar algo con un bloque | Copias la dirección: dos dueños | Copias la dirección: dos dueños (cap. 8) | No compila sin decir cómo copiar (`Clone`) |
| Liberar dos veces | `double free` | `double free` | No se puede escribir |

Comprobado con GCC 15.2 y Rust 1.97.
:::

## Conexiones

- **Física.** Un camerino que coge una llave y la devuelve es una **ley de conservación**: el número total de llaves, las del conserje más las que tienen los camerinos, no cambia nunca. El constructor y el destructor son la entrada y la salida de un sistema cerrado. Si las dos están bien hechas, la cuenta cuadra, se salga por donde se salga, igual que la energía de un sistema aislado. Una fuga de memoria es, literalmente, una fuga: algo que sale del sistema y no vuelve.
- **Historia.** La técnica nació entre 1984 y 1989, sobre todo de la mano de Bjarne Stroustrup y Andrew Koenig, mientras se diseñaban las excepciones de C++: hacía falta que los recursos se devolvieran aunque un error saltara por en medio de una función. El nombre, RAII, es de Stroustrup. Hoy la usan también otros lenguajes, como Ada y Rust.

```{anywidget} ../widgets/hilo.mjs
{"hilos":[
{"libro":"c","ruta":"/capitulos/malloc","texto":"Sin destructores: cada `malloc` pide su `free`, en cada salida. Y el mismo `double free`."},
{"libro":"rust","ruta":"/capitulos/propiedad","texto":"Cada valor tiene un dueño, y al cerrarse las llaves se suelta solo. Copiar no es gratis: hay que pedirlo."},
{"libro":"c","ruta":"/capitulos/sanitizers","texto":"Cómo cazar las fugas y los `double free` que no se ven a simple vista."}
]}
```

## La grieta

Copiar un `Atrezo` copia la dirección del baúl, no el baúl. Pero copiar un `std::vector` hace un bloque nuevo con todo lo de dentro: lo viste en el capítulo 5, con el `string` que se pasaba por valor. El `vector` sabe copiarse de verdad. ¿Cómo se le enseña a una clase nuestra qué significa **copiarse**?

## Ejercicios

1. **El orden.** ¿Qué escribe este programa, con la `Sala` del apartado 1?

   ```text
   int main() {
       Sala a{"A"};
       Sala b{"B"};
       {
           Sala c{"C"};
       }
       Sala d{"D"};
   }
   ```

2. **Una función.** Escribe una función `void funcion()` que cree una `Sala` llamada «Función». Llámala dos veces desde `main`. ¿Cuántas veces se encienden y se apagan las luces?

3. **Focos en un bucle.** Escribe una clase `Foco` que escriba `enciende n` al nacer y `apaga n` al morir. ¿Qué escribe `for (int i{1}; i <= 3; ++i) { Foco f{i}; }`?

4. **¿Pila o vector?** Tres salas A, B y C, creadas en ese orden, como variables de `main`, mueren en un orden. Las mismas tres dentro de un `vector`, en otro. ¿En cuáles?

5. **La llave olvidada.** Con el `Camerino` del apartado 5, alguien escribe `Camerino{llaves};` en vez de `Camerino mio{llaves};`. ¿Cuántas llaves quedan justo después? ¿Por qué es un error tan traicionero?

6. **Desordenado.** En el `Teatro` del apartado 4, escribe la lista de inicialización al revés: `: estudio_{"Estudio"}, grande_{"Grande"}`. ¿Cambia el orden en que nacen? ¿Qué dice GCC?

::::{div}
:class: afondo
7. **Asignar.** Con el `Atrezo` del apartado 7, ¿qué pasa con `Atrezo a{4}; Atrezo b{2}; b = a;`? Hay dos problemas, no uno.

8. **Prohibido copiar.** Añade al `Atrezo` la línea `Atrezo(const Atrezo&) = delete;` y compila el programa del apartado 8. ¿Qué dice GCC? ¿Por qué es mejor que el `double free`?
::::

## Solucionario

1. `A`, `B` y `C` encienden; `C` apaga al cerrarse sus llaves; `D` enciende; y al terminar `main`, apagan `D`, `B` y `A`, al revés de como nacieron.
2. Dos veces cada cosa, alternadas: enciende, apaga, enciende, apaga. Cada llamada crea su sala y la destruye al volver.
3. `enciende 1`, `apaga 1`, `enciende 2`, `apaga 2`, `enciende 3`, `apaga 3`. Las llaves del `for` se cierran en cada vuelta, así que cada foco muere antes de que nazca el siguiente.
4. Como variables de `main`: C, B, A. En el `vector`, con GCC: A, B, C (y el lenguaje no lo promete).
5. Quedan 3. `Camerino{llaves}` es un temporal: coge la llave y la devuelve en el mismo punto y coma. Es traicionero porque compila sin avisos y parece correcto: el camerino que debía durar toda la función dura una línea. El mismo error con los cerrojos de los hilos (capítulo 23) deja una puerta abierta.
6. No cambia: nacen `grande_` y después `estudio_`, en el orden de la declaración. GCC avisa: `'Teatro::estudio_' will be initialized after 'Sala Teatro::grande_'` [-Wreorder].

::::{div}
:class: afondo
7. `b = a` copia el puntero: `b` pasa a señalar el bloque de `a`. El bloque de 2 que tenía `b` se pierde, una fuga, y al terminar `main` el bloque de 4 se libera dos veces: `double free` y `SIGABRT`.
8. `error: use of deleted function 'Atrezo::Atrezo(const Atrezo&)'`. Es mejor porque el error sale **en el ensayo**, en la línea de la copia, y no en la función, al final y lejos de donde se cometió. Es el mismo mensaje que da copiar un `unique_ptr`: ya lo verás en el capítulo 10.
::::
