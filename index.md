---
title: Mirar y ver · C++
subtitle: cómo piensa tu código
---

Un libro para aprender C++ viendo cómo piensa cada programa: línea a línea, con la memoria a la vista y **viendo nacer y morir cada objeto**. Es parte de una colección, con los libros de Python, R, Julia, SageMath, Lean 4, MATLAB, SQL, C, Rust, Haskell y Go, y está hecho con el mismo método. Cada idea parte de una situación cotidiana, se construye con código y se comprueba visualizando la ejecución.

En una obra de teatro, cada personaje entra en escena cuando le toca y sale cuando acaba su parte. Nadie tiene que acordarse de echarlo: cae el telón y el escenario queda limpio. En C++ pasa lo mismo con los datos. Un **objeto** nace en una línea y muere en otra, siempre la misma, y al morir **recoge lo suyo**: libera la memoria, cierra el archivo, suelta lo que tenía cogido. No lo hace un recogedor que pasa de vez en cuando, como en Python, ni tienes que hacerlo tú a mano, como en C.

Esa idea, la **vida de los objetos**, es el corazón de C++, y es la que más cuesta a quien empieza, porque no se ve: el compilador escribe por ti las llamadas. En este libro se ve.

Todo el libro usa **C++23** con **GCC 15**. No hace falta saber C: lo que C++ toma de él se explica aquí.

## Un libro, dos rutas

Como los programas del IB con su nivel medio y su nivel superior, este libro tiene **dos rutas** que conviven en las mismas páginas.

- La **ruta base** es la que sigue todo el mundo: la idea con un ejemplo hecho, el programa visualizado línea a línea y los ejercicios. Sirve para clase y para aprender solo.
- Los apartados **A fondo** llevan una cápsula negra. Cuentan qué hace el compilador por dentro y cómo se trabaja con C++ como profesional. Se pueden saltar sin perder el hilo.

Elige aquí tu ruta. La elección se recuerda en todo el libro, y puedes cambiarla cuando quieras desde cualquier capítulo.

```{anywidget} ./widgets/rutas.mjs
{}
```

## Lo que hay ahora

El libro está completo. Puedes leer [Cómo leer este libro](capitulos/00-como-leer.md), probar tus programas en el [laboratorio](capitulos/laboratorio.md) y la parte I entera: [Compilar y ejecutar](capitulos/01-compilar.md), [Variables: `auto` y `const`](capitulos/02-variables.md), [Decidir y repetir](capitulos/03-decidir.md), [Funciones y referencias](capitulos/04-funciones.md) y [`vector` y `string`](capitulos/05-contenedores.md), y la parte II entera: [Clases](capitulos/06-clases.md), [Nacer y morir](capitulos/07-destructor.md), [Copiar](capitulos/08-copiar.md), [Mover](capitulos/09-mover.md), [Punteros con dueño](capitulos/10-duenos.md) y [Referencias que sobreviven](capitulos/11-referencias.md), la parte III entera: [Herencia y `virtual`](capitulos/12-herencia.md), [Operadores propios](capitulos/13-operadores.md), [Lo que puede faltar](capitulos/14-opcional.md), [Excepciones](capitulos/15-excepciones.md) y [Lambdas](capitulos/16-lambdas.md), y la parte IV entera: [Plantillas](capitulos/17-plantillas.md), [Conceptos](capitulos/18-conceptos.md), [Contenedores](capitulos/19-asociativos.md), [Algoritmos y rangos](capitulos/20-algoritmos.md) y [Calcular al compilar](capitulos/21-constexpr.md); y la parte V entera: [Cabeceras, módulos y CMake](capitulos/22-cabeceras.md), [Hilos](capitulos/23-hilos.md), [Pruebas y sanitizers](capitulos/24-pruebas.md) y [Rendimiento](capitulos/25-rendimiento.md); y los dos proyectos: [Contar palabras, de C a C++](capitulos/26-palabras.md) y [Un trazador de rayos](capitulos/27-rayos.md). El plan completo (en negrita, lo que ya está escrito):

| Parte | Capítulos |
|---|---|
| I · Primeros pasos | **Compilar y ejecutar** · **Variables: `auto` y `const`** · **Decidir y repetir** · **Funciones y referencias `&`** · **`vector` y `string`** |
| II · La vida de los objetos | **Clases: datos con guardián** · **Nacer y morir: el destructor** · **Copiar** · **Mover: `std::move`** · **Punteros con dueño** · **Referencias que sobreviven** |
| III · Dar forma al programa | **Herencia y `virtual`** · **Operadores propios** · **Lo que puede faltar: `optional` y `variant`** · **Excepciones** · **Lambdas** |
| IV · Un código, muchos tipos | **Plantillas** · **Conceptos** · **Contenedores** · **Algoritmos y rangos** · **Calcular al compilar: `constexpr`** |
| V · Trabajar como profesional | **Cabeceras, módulos y CMake** · **Hilos** · **Pruebas y sanitizers** · **Rendimiento: abstraer sin pagar** |
| Proyectos | **Contar palabras, de C a C++** · **Un trazador de rayos** |

:::{note} Cómo citar este libro
Chanes Espigares, A. (2026). *Mirar y ver · C++ · cómo piensa tu código* (versión 0.1.0). AC Institut. [https://doi.org/10.5281/zenodo.25641608](https://zenodo.org/records/25641608)

Esa versión está guardada en Zenodo y no cambia. Para recomendar el libro, usa [https://doi.org/10.5281/zenodo.25641607](https://zenodo.org/records/25641607), que lleva siempre a la última.
:::

:::{note} Licencia
Texto, diagramas y diseño: [CC BY-NC-ND 4.0](https://creativecommons.org/licenses/by-nc-nd/4.0/deed.es) © Antonio Chanes Espigares. Además, los programas de ejemplo del libro pueden copiarse, modificarse y compartirse libremente para aprender o enseñar.
:::
