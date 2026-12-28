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

- **Si no compila**, ves lo que ha visto GCC con el visualizador de los capítulos: cada error marcado sobre su línea, con su traducción. Pulsa **Paso ▶** para ir de uno a otro. Si el error sale dentro de una plantilla, antes ves de dónde viene: la línea que la pide (*required from here*) y la plantilla que el compilador estaba escribiendo (*In instantiation of*). En la terminal está el mensaje entero, letra a letra, como en la tuya.
- **Si compila**, ves los avisos de GCC, lo que escribe el programa y cómo acaba: con un código de salida o con una señal del sistema, como una violación de segmento o un `assert` que falla.
- **Si el programa lee del teclado** (con `std::cin`, `std::getline` o `scanf`), aparece el cuadro **Entrada**. Lo que escribas en él es lo que teclearía quien usa el programa. En el dibujo paso a paso, cada línea tecleada sale en la terminal, en otro color, cuando el programa la pide, como si la escribieras en ese momento; debajo, en **Lo tecleado**, se tacha lo que el programa ya ha leído, y la narración dice qué ha leído cada línea («`std::cin` lee `3` de lo que has tecleado»).
- **Con Ejecutar con vigilantes**, GCC lo compila además con `-fsanitize=address,undefined`, los vigilantes del [capítulo de las pruebas](24-pruebas.md): AddressSanitizer y UBSan. Si ven usar un bloque ya liberado, salirse de un bloque o de un array, una referencia que cuelga, liberar dos veces, una fuga de memoria o desbordar un `int`, paran el programa, y su informe se recorre como un error de GCC: con **Paso ▶**, marca a marca sobre las líneas y en el orden en que pasó (dónde se pidió el bloque, dónde se liberó, dónde se usó). En la terminal está el informe, sin las líneas que son de la biblioteca. Si no ven nada, solo quiere decir que en esa ejecución no ha pasado: no miran los caminos por los que no pasa el programa.

Lo que escribes se guarda en este navegador. Si cierras la página, al volver sigue ahí.

### El dibujo paso a paso

Si ejecutas un ejemplo del libro **sin cambiar nada**, ves su visualizador del capítulo. Lo ha hecho gdb siguiendo el programa compilado con GCC 15.2, línea a línea: la pila, el montón, cada objeto que nace y muere.

Si lo cambias, o si escribes uno nuevo, el dibujo lo hace el **trujamán**. Un trujamán era quien hacía de intérprete entre dos personas que no hablaban la misma lengua, y este hace de intérprete entre tu programa y el visualizador. En el navegador no hay gdb, así que tu programa vuelve a Compiler Explorer acompañado: el trujamán es un programa pequeño de C++ que se compila junto al tuyo. Al arrancar, se queda con el mando y deja que tu programa avance paso a paso, como gdb. Se para donde se pararía gdb y apunta lo que hay en cada momento: las funciones que esperan en la pila, sus variables, los bloques del montón y los objetos que nacen y mueren. Todo eso vuelve comprimido, y la página lo dibuja con el mismo visualizador de los capítulos.

Antes de dibujar, el laboratorio comprueba que tu programa ha escrito lo mismo con el trujamán que sin él. Si no es así, o si no se puede seguir, ves lo que dice GCC y lo que escribe el programa, y una frase que explica por qué no hay dibujo. Pasa en estos casos:

- **Programas que dejan mucho que contar.** Lo que ha visto el trujamán ha de caber en lo que devuelve Compiler Explorer: unos 32 KB, ya comprimido.
- **Programas que tardan demasiado.** Ir paso a paso es mucho más lento que ejecutar de un tirón, y Compiler Explorer corta los programas que no acaban en unos segundos.

Como en el libro, el dibujo se queda en los primeros 1500 pasos.

Si tu programa crea **hilos**, el trujamán hace lo mismo que gdb en [el capítulo de los hilos](23-hilos.md): los para a todos y les da turnos fijos, una línea a cada uno, por orden de nacimiento. Un hilo que espera, porque otro tiene el cerrojo que quiere o porque espera a que otro termine, cede su turno hasta que cambia lo que espera. Así el dibujo sale igual cada vez, aunque suelto el programa pueda escribir en otro orden. Por eso, con hilos, el laboratorio no compara lo que escribe con lo de la terminal: enseña lo que escribió por turnos. Y si todos los hilos se quedan esperando algo que tiene otro, el trujamán ve el interbloqueo y para el programa.

### Comprobado con los programas del libro

Compiler Explorer no usa Ubuntu, como el libro, y guarda la biblioteca de C++ en otra carpeta. Por eso el laboratorio le pide lo que el GCC de Ubuntu hace sin que se lo pidas: proteger la pila y los saltos, avisar de los formatos peligrosos y dejar resueltas, antes de empezar, las funciones de la biblioteca que usa el programa. Así el código máquina y los mensajes salen iguales. También le pide que, como en una terminal, lo que escribe `printf` salga línea a línea: si el programa se rompe, no se pierde lo que ya había escrito.

Para comprobarlo, cada programa del libro se ha ejecutado por este mismo camino y se ha comparado con lo que guardó el libro: si compila, cada error y cada aviso con su línea y sus columnas, el mensaje entero de GCC, lo que escribe el programa y cómo acaba. Coinciden los 155. En los programas con hilos, la salida puede cambiar de una ejecución a otra, porque cada vez se reparten los turnos de otra manera. En ellos se ha comparado solo la compilación.

El trujamán se ha comprobado igual. Cada programa del libro que compila, 129 en total, se ha dibujado por este mismo camino y se ha comparado su traza con la de gdb, paso a paso y dato a dato: la línea de cada paso, cada función de la pila con sus variables, cada bloque del montón, cada objeto que nace o muere y lo que escribe el programa. En los 5 que tienen hilos, también de quién es cada turno, dónde está cada hilo y qué espera. Coinciden en 119. En los otros 10, lo único distinto es lo que el programa encuentra en memoria que no ha iniciado. Eso que había allí depende de la máquina, de su biblioteca de C y hasta de cuánto ocupa la lista de variables de entorno, y cambia de un ordenador a otro. El dibujo enseña lo que de verdad encontró tu programa al ejecutarse en Compiler Explorer.

Los hilos del libro son pocos, y en el laboratorio puedes escribir otros. Por eso al trujamán se le pasan además 11 programas de prueba que no están en el libro: una variable de condición que espera con un predicado, `std::async`, `std::latch`, `std::barrier`, un semáforo, `atomic::wait`, un hilo que se para con `stop_token`, una promesa, dos cerrojos a la vez con `scoped_lock`, cuatro hilos que comparten un cerrojo y una función recursiva dentro de un hilo. En los 11 su traza coincide con la de gdb.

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
