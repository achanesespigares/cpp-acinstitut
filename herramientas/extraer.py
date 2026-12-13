#!/usr/bin/env python3
"""extraer.py · saca de los capítulos los programas que llevan visualizador.

Cada visualizador del libro es un bloque

    ```{anywidget} ../widgets/traza-cpp.mjs
    {"archivo":"datos/trazas/01-compilar-1.json", ...}
    ```

y su programa es el bloque de código C++ que tiene justo encima. Este script escribe ese programa en
programas/01-compilar-1.cpp, con el mismo nombre que la traza. Después, herramientas/trazar.py lo
compila con GCC, lo traza con gdb y escribe la traza. Si el visualizador es el de ensamblador
(widgets/ensamblador.mjs), deja además un .opciones con las funciones que se comparan, para
herramientas/ensamblar.py.

Uso:  python3 herramientas/extraer.py [capitulos/*.md]
"""
import json
import pathlib
import re
import sys

RAIZ = pathlib.Path(__file__).resolve().parent.parent
BLOQUE = re.compile(r"^(`{3,})\s*(cpp|\{anywidget\}\s*\S*(?:traza-cpp|ensamblador)\.mjs)\s*$")
EXTENSION = {"cpp": ".cpp"}


def bloques(texto):
    """Los bloques de código del capítulo, en orden: (clase, contenido)."""
    lineas, i, out = texto.split("\n"), 0, []
    while i < len(lineas):
        m = BLOQUE.match(lineas[i].strip())
        if not m:
            i += 1
            continue
        valla, clase, j = m.group(1), m.group(2), i + 1
        while j < len(lineas) and lineas[j].strip() != valla:
            j += 1
        out.append(("widget" if "anywidget" in clase else clase, "\n".join(lineas[i + 1:j])))
        i = j + 1
    return out


def main(archivos):
    destino = RAIZ / "programas"
    destino.mkdir(exist_ok=True)
    escritos = []
    for ruta in archivos:
        previo = None
        for clase, contenido in bloques(pathlib.Path(ruta).read_text(encoding="utf-8")):
            if clase != "widget":
                previo, lengua = contenido, clase
                continue
            datos = json.loads(contenido or "{}")
            if "archivo" not in datos:
                continue                      # el laboratorio no tiene programa
            if previo is None:
                sys.exit(f"{ruta}: el visualizador {datos['archivo']} no tiene un programa encima")
            nombre = pathlib.Path(datos["archivo"]).stem
            (destino / f"{nombre}{EXTENSION[lengua]}").write_text(previo.rstrip("\n") + "\n", encoding="utf-8")
            opciones = {}
            fichas = datos.get("config", {}).get("fichas")
            if fichas:                        # el de ensamblador: qué funciones, y con qué nivel
                opciones["ensamblador"] = [[f["fn"], f.get("nivel", "O")] for f in fichas]
            hilos = datos.get("config", {}).get("hilos")
            if hilos:                         # un programa con hilos: el orden en que se siguen
                opciones["hilos"] = hilos
            if datos.get("sin_entrar"):       # funciones ya vistas: el rastreador pasa por encima de sus llamadas
                opciones["sin_entrar"] = datos["sin_entrar"]
            ruta_op = destino / f"{nombre}.opciones"
            if opciones:
                ruta_op.write_text(json.dumps(opciones) + "\n", encoding="utf-8")
            elif ruta_op.exists():
                ruta_op.unlink()
            escritos.append(nombre)
            previo = None
    print("Programas:", ", ".join(escritos) if escritos else "ninguno")


if __name__ == "__main__":
    main(sys.argv[1:] or sorted(str(p) for p in (RAIZ / "capitulos").glob("*.md")))
