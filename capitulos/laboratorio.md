---
title: Laboratorio
---

Aquí escribes tus propios programas y los ejecutas con el mismo compilador que el libro. Hay tres sitios donde hacerlo, de más cómodo a más completo. Empieza por el primero.

## 1 · Aquí mismo

Elige un ejemplo del libro o escribe el tuyo, y pulsa **Ejecutar**. No se instala nada.

```{anywidget} ../widgets/laboratorio.mjs
{}
```

Tu programa viaja a [Compiler Explorer](https://godbolt.org), una web que compila en sus servidores. Allí lo compila **GCC 15.2**, el mismo compilador del libro, con las mismas opciones: `-std=c++23 -Wall -Wextra`. Si lo ejecutas tal cual, lo que ves es lo que haría GCC en tu ordenador.

- **Si no compila**, ves lo que ha visto GCC con el visualizador de los capítulos: cada error marcado sobre su línea, con su traducción. Pulsa **Paso ▶** para ir de uno a otro. En la terminal está el mensaje entero, letra a letra, como en la tuya.
- **Si compila**, ves los avisos de GCC, lo que escribe el programa y cómo acaba: con un código de salida o con una señal del sistema, como una violación de segmento o un `assert` que falla.
- **Si el programa lee del teclado** (con `std::cin`, `std::getline` o `scanf`), aparece el cuadro **Entrada**. Lo que escribas en él es lo que teclearía quien usa el programa.

Lo que escribes se guarda en este navegador. Si cierras la página, al volver sigue ahí.

### El dibujo paso a paso

Si ejecutas un ejemplo del libro **sin cambiar nada**, ves su visualizador del capítulo. Lo ha hecho gdb siguiendo el programa compilado con GCC 15.2, línea a línea: la pila, el montón, cada objeto que nace y muere.

Si lo cambias, de momento ves lo que dice GCC y lo que escribe el programa, pero todavía no el dibujo paso a paso. En el navegador no hay gdb, y para seguir un programa de C++ cualquiera hace falta. Es lo próximo que va a tener el laboratorio.

### Comprobado con los programas del libro

Compiler Explorer no usa Ubuntu, como el libro, y guarda la biblioteca de C++ en otra carpeta. Por eso el laboratorio le pide lo que el GCC de Ubuntu hace sin que se lo pidas: proteger la pila y los saltos, y avisar de los formatos peligrosos. Así el código máquina y los mensajes salen iguales. También le pide que, como en una terminal, lo que escribe `printf` salga línea a línea: si el programa se rompe, no se pierde lo que ya había escrito.

Para comprobarlo, cada programa del libro se ha ejecutado por este mismo camino y se ha comparado con lo que guardó el libro: si compila, cada error y cada aviso con su línea y sus columnas, el mensaje entero de GCC, lo que escribe el programa y cómo acaba. Coinciden los 155. En los programas con hilos, la salida puede cambiar de una ejecución a otra, porque cada vez se reparten los turnos de otra manera. En ellos se ha comparado solo la compilación.

## 2 · En Compiler Explorer

El botón **Abrir en Compiler Explorer** lleva tu programa a su página, con GCC 15.2 y las opciones del libro. Allí ves además el código máquina que sale de cada línea, y puedes probar otros compiladores (Clang, MSVC, versiones anteriores de GCC) para comparar. Un programa de varios archivos llega como un proyecto, con un archivo en cada pestaña. Allí, el que tiene `main` se llama `example.cpp`, porque es el nombre que Compiler Explorer da siempre al archivo principal.

## 3 · En tu ordenador

Para trabajar como en el libro, con gdb y los sanitizers, instala GCC 15 en tu ordenador.

- **Ubuntu 26.04**: `sudo apt install g++-15 gdb`.
- **Ubuntu 24.04**: GCC 15 está en el PPA de las herramientas de Ubuntu, el mismo que usa la comprobación del libro. Escribe `sudo add-apt-repository ppa:ubuntu-toolchain-r/test`, luego `sudo apt update` y por último `sudo apt install g++-15 gdb`.
- **macOS**: con [Homebrew](https://brew.sh), `brew install gcc@15`. La orden es `g++-15`, porque `g++` a secas, en un Mac, es otro compilador.
- **Windows**: instala WSL, Linux dentro de Windows. Escribe `wsl --install` en PowerShell, abierto como administrador, y luego sigue los pasos de Ubuntu dentro de WSL.

Después, compila y ejecuta como en los visualizadores:

```bash
g++-15 -std=c++23 -Wall -Wextra programa.cpp -o programa
./programa
```
