---
title: Cómo leer este libro
---

Cada capítulo sigue el mismo recorrido, el del método genético-constructivo:

1. Un **punto de partida** cotidiano.
2. La **pregunta** que lo generaliza.
3. La **idea** mínima que lo sostiene.
4. La **construcción** con código.
5. Las **conexiones** con otros temas.
6. Una **grieta**: algo que el capítulo deja abierto y que lleva al siguiente.

## Las dos rutas

Lo que no es imprescindible va en apartados marcados **A fondo**, con su cápsula negra y un filete a la izquierda. Si sigues la ruta base, puedes ocultarlos con el interruptor que hay al principio de cada capítulo. Así lo que lees nunca da un salto.

```{anywidget} ../widgets/rutas.mjs
{}
```

:::{div}
:class: afondo
Esto es un apartado «A fondo». Si eliges la ruta base, desaparece de la página.
:::

## Los visualizadores

Debajo de los programas clave hay un visualizador. Así se usa:

- **Paso ▶** avanza una línea; **◀** vuelve atrás; **Reproducir** avanza solo.
- En el **programa**, la flecha marca la línea que se va a ejecutar. Todavía no se ha ejecutado: lo que ves en la memoria es lo que hay justo antes.
- La **memoria** tiene dos partes. La **pila** tiene un **marco** por cada función que está en marcha, con sus variables. El de arriba es el de la función que se está ejecutando; los de debajo esperan. El **montón** tiene los bloques de memoria que el programa ha pedido, y cada bloque dice quién es su **dueño**.
- Cada variable lleva su **tipo**, su **valor**, su **dirección** y sus **bytes**. Aparece cuando nace y desaparece cuando muere. Eso es lo propio de C++, y la parte II entera trata de ello.
- La **terminal** enseña lo que verás en tu ordenador: la orden que compila el programa, lo que dice el compilador y lo que escribe el programa.
- Debajo de la memoria, una frase cuenta lo que ha cambiado en cada paso.

Aquí está en marcha. No hace falta que entiendas el programa: es del capítulo 7. Mira cuándo entra y cuándo sale cada actor, y busca en el programa quién le ha pedido que salga.

```cpp
#include <print>
#include <string>

struct Actor {
    std::string nombre;

    Actor(std::string n) : nombre{n} {
        std::println("entra {}", nombre);
    }

    ~Actor() {
        std::println("sale {}", nombre);
    }
};

int main() {
    Actor ana{"Ana"};
    {
        Actor leo{"Leo"};
        std::println("escena con los dos");
    }
    std::println("escena con Ana");
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/00-como-leer-1.json","config":{"etiqueta":"prueba","idea":"Avanza con el botón Paso y mira la memoria. Cada actor entra en una línea y sale en otra.","titulo":"Entrar y salir de escena"}}
```

Nadie se lo ha pedido. Leo sale al cerrarse la llave de la escena en la que estaba, y Ana, al acabar `main`.

### Cuando el programa no compila

El compilador rechaza muchos programas, y leer sus razones es parte del oficio. Por eso, cuando un programa no compila, el visualizador cambia: cada paso enseña una de las cosas que ha visto el compilador, sobre la línea en la que la ha visto.

```cpp
#include <print>

int main() {
    const int butacas = 200;
    butacas = 201;
    std::println("{}", butacas);
}
```

```{anywidget} ../widgets/traza-cpp.mjs
{"archivo":"datos/trazas/00-como-leer-2.json","config":{"etiqueta":"no compila","idea":"Una constante a la que se le quiere dar otro valor. El compilador no lo deja pasar.","titulo":"Lo que ve el compilador"}}
```

## Probar tu propio código

Tienes tres formas, y las tres usan el compilador de verdad:

- **En el [laboratorio](laboratorio.md) del libro**, sin instalar nada. Escribes tu programa, o cambias uno de los ejemplos, y lo compila GCC 15.2 en [Compiler Explorer](https://godbolt.org), con las opciones del libro. Si no compila, ves cada error sobre su línea, como en los visualizadores.
- **En Compiler Explorer**, directamente: elige C++, el compilador «x86-64 gcc 15.2», escribe `-std=c++23 -Wall -Wextra` en la casilla de las opciones y abre una ventana de ejecución (*Execution Only*). El laboratorio tiene un botón que lo hace por ti.
- **En tu ordenador**: hace falta GCC 15, o uno más moderno. Cómo instalarlo está en el laboratorio, y la orden que compila, en el capítulo 1.

## Comprobado con el compilador

Todo el código del libro se ha compilado con **GCC 15.2** (`-std=c++23`) en Linux, en un procesador x86-64, y se ha ejecutado de verdad. Cada vez que el libro cambia, GitHub vuelve a hacerlo todo. gdb, el depurador de GNU, para cada programa en cada línea y copia la pila, el montón y lo que ha escrito. Los visualizadores no calculan nada: solo cuentan lo que han visto gdb y el compilador. Las direcciones y los bytes son los de esa ejecución. En tu ordenador serán otros, pero la historia es la misma.

:::{div}
:class: afondo
Un detalle técnico. Para saber qué bloques pide el programa al montón, los visualizadores cambian `operator new` y `operator delete`, las dos funciones con las que C++ pide y devuelve memoria, por otras que hacen lo mismo y además avisan. El lenguaje lo permite. Los bloques que la biblioteca pide y devuelve en la misma línea, por su cuenta, no se enseñan.
:::

## La misma idea en tres lenguajes

En algunos capítulos hay un recuadro con el mismo problema resuelto en C, en C++ y en Rust. Los tres dejan la memoria a la vista, y cada uno responde de otra manera a la misma pregunta: ¿quién recoge? En C, tú. En C++, el propio objeto, al morir. En Rust, también el objeto, y además el compilador comprueba que nadie lo use después.

## El mismo hilo en otros libros

Este libro es parte de una colección, y muchas ideas pasan de un lenguaje a otro. Al final de cada capítulo, unas fichas te llevan al mismo hilo en otro libro. Las que salen con borde discontinuo son de libros o capítulos en preparación.
