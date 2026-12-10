# Mirar y ver · C++ · cómo piensa tu código

Libro interactivo para aprender C++ viendo cómo piensa cada programa: línea a línea, con la memoria a la vista y viendo nacer y morir cada objeto. De Antonio Chanes Espigares, con la marca AC Institut. Se lee en **https://cpp.antonychanes.com**.

Es parte de la colección «Mirar y ver», con los libros de Python, R, Julia, SageMath, Lean 4, MATLAB, SQL, C, Rust, Haskell y Go. Hecho con Jupyter Book 2 (MyST).

## Comprobado con C++ de verdad

Cada visualizador lleva justo encima su programa, en un bloque ```` ```cpp ````. En cada push, GitHub instala **GCC 15.2** y **gdb** (`.github/workflows/cpp.yml`):

1. `herramientas/extraer.py` saca los programas de los capítulos a `programas/`.
2. `herramientas/trazar.py` compila cada programa y guarda lo que dice el compilador, también en piezas. Si compila, lo ejecuta dos veces: solo, para guardar lo que escribe, y dentro de gdb con `herramientas/rastro_gdb.py`, que copia la pila y el montón en cada línea y apunta cuándo nace y cuándo muere cada objeto. Las dos ejecuciones tienen que hacer lo mismo. Todo queda en `datos/trazas/`.
3. `herramientas/comprobar.py` ejecuta las comprobaciones de cada capítulo (`comprobaciones/*.cpp`): cada dato que afirma el texto y no sale en un visualizador.
4. `herramientas/coincide.py` falla si algo no coincide con lo guardado.

## Trabajar con el libro

Requisitos: Node 18 o superior y, para las trazas, GCC 15 (en Ubuntu 24.04, `g++-15` del PPA `ubuntu-toolchain-r/test`), gdb y Python 3 (Linux x86-64).

```bash
npm ci                                 # instala MyST en la versión fijada
npx myst start                         # vista previa local
python3 herramientas/extraer.py        # programas de los capítulos
python3 herramientas/trazar.py         # trazas
python3 herramientas/comprobar.py      # comprobaciones
python3 herramientas/coincide.py       # ¿coincide con lo guardado?
```

## Licencia

Texto, diagramas y diseño: [CC BY-NC-ND 4.0](https://creativecommons.org/licenses/by-nc-nd/4.0/deed.es) © Antonio Chanes Espigares. Además, los programas de ejemplo del libro pueden copiarse, modificarse y compartirse libremente para aprender o enseñar.
