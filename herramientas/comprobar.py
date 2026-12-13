#!/usr/bin/env python3
"""comprobar.py · ejecuta las comprobaciones de cada capítulo.

Cada dato que afirma el texto y que no sale en un visualizador (las soluciones de los ejercicios, lo
que dice el compilador en un apartado, la salida de un programa que solo se cita) tiene su programa
en comprobaciones/NN-nombre-x.cpp. Este script lo compila y lo ejecuta, como trazar.py, y escribe
en NN-nombre-x.txt:

    $ g++ …          y lo que dice el compilador
    $ ./programa       y lo que escribe el programa
    (código de salida, o la señal que lo para)

Si junto al programa hay un NN-nombre-x.entrada, va a su entrada estándar. Si hay un
NN-nombre-x.copia, cada línea es un archivo del repositorio (por ejemplo, textos/quijote.txt) que se
copia a la carpeta del programa antes de ejecutarlo. Si hay un NN-nombre-x.ordenes, cada línea es una
orden de la terminal que se ejecuta en la carpeta del programa después de compilarlo, y su salida
también se guarda; la variable LIBRO dice dónde está el repositorio.
Después, herramientas/coincide.py compara los .txt con los guardados en el repositorio.

Uso:  python3 herramientas/comprobar.py [comprobaciones/*.cpp]
"""
import pathlib
import shutil
import subprocess
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from trazar import RAIZ, RUTA, MUESTRA, ENTORNO, compila, ejecuta  # noqa: E402


def comprueba(ruta):
    ruta = pathlib.Path(ruta)
    entrada = ruta.with_suffix(".entrada")
    ok, mensajes, _ = compila(ruta)
    texto = "$ " + " ".join(MUESTRA) + "\n" + mensajes
    copia = ruta.with_suffix(".copia")
    if copia.exists():
        for linea in filter(None, (l.strip() for l in copia.read_text(encoding="utf-8").splitlines())):
            shutil.copy(RAIZ / linea, RUTA / pathlib.Path(linea).name)
    if ok:
        r = ejecuta(entrada if entrada.exists() else None)
        texto += "$ ./programa\n" + r["salida"]
        if not texto.endswith("\n"):
            texto += "⏎\n"   # el programa no termina su última línea
        texto += f"(señal {r['senal']})\n" if r.get("senal") else f"(código de salida {r['codigo_salida']})\n"
    else:
        texto += "(no compila)\n"
    ordenes = ruta.with_suffix(".ordenes")
    if ordenes.exists():
        for orden in filter(None, (l.strip() for l in ordenes.read_text(encoding="utf-8").splitlines())):
            r = subprocess.run(["sh", "-c", orden], cwd=RUTA, capture_output=True, text=True, env=dict(ENTORNO, LIBRO=str(RAIZ)))
            texto += "$ " + orden + "\n" + r.stdout + r.stderr
    ruta.with_suffix(".txt").write_text(texto, encoding="utf-8")
    print("Comprobación:", ruta.stem)


if __name__ == "__main__":
    archivos = sys.argv[1:] or sorted(str(p) for p in (RAIZ / "comprobaciones").glob("*.cpp"))
    for a in archivos:
        if not a.endswith(".cpp"):
            sys.exit(f"{a}: solo se comprueban programas .cpp")
        comprueba(a)
