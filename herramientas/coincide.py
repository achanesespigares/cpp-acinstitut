#!/usr/bin/env python3
"""coincide.py · ¿dan GCC y gdb lo mismo que lo guardado?

Compara lo que acaban de generar GCC y gdb (trazas y comprobaciones, en el árbol de trabajo) con
lo guardado en el repositorio (HEAD). Los números se comparan con una tolerancia relativa de 1e-6,
por si una función de coma flotante da otras últimas cifras en otra máquina. Todo lo demás
(textos, direcciones, bytes, lo que escribe el programa) tiene que coincidir exactamente.

Las líneas de las comprobaciones que empiezan por «~» son medidas que cambian en cada ejecución
(tiempos): se guardan como referencia, pero no se comparan.

Uso:  python3 herramientas/coincide.py        (sale con 1 si algo no coincide)
"""
import json
import pathlib
import re
import subprocess
import sys

RAIZ = pathlib.Path(__file__).resolve().parent.parent
CARPETAS = ["datos/trazas", "comprobaciones"]
NUMERO = re.compile(r"[-+]?(?:\d+\.\d*|\.\d+|\d+)(?:[eE][-+]?\d+)?")
REL, ABS = 1e-6, 1e-12


def guardado(ruta):
    """El archivo tal como está en HEAD (None si no estaba)."""
    r = subprocess.run(["git", "show", f"HEAD:{ruta}"], cwd=RAIZ, capture_output=True)
    return r.stdout if r.returncode == 0 else None


def cerca(a, b):
    x, y = float(a), float(b)
    if x == y:
        return True
    return abs(x - y) <= max(ABS, REL * max(abs(x), abs(y)))


def textos(a, b):
    """Dos textos iguales salvo, quizá, en las últimas cifras de sus números."""
    if a == b:
        return True
    pa, pb = NUMERO.split(a), NUMERO.split(b)
    na, nb = NUMERO.findall(a), NUMERO.findall(b)
    return pa == pb and len(na) == len(nb) and all(cerca(x, y) for x, y in zip(na, nb))


def sin_medidas(t):
    """El texto sin las líneas de medidas («~ …»), que cambian en cada ejecución."""
    return "".join(l for l in t.splitlines(keepends=True) if not l.startswith("~"))


def valores(a, b):
    if isinstance(a, dict) and isinstance(b, dict):
        return a.keys() == b.keys() and all(valores(a[k], b[k]) for k in a)
    if isinstance(a, list) and isinstance(b, list):
        return len(a) == len(b) and all(valores(x, y) for x, y in zip(a, b))
    if isinstance(a, str) and isinstance(b, str):
        return textos(a, b)
    if isinstance(a, (int, float)) and isinstance(b, (int, float)) and not isinstance(a, bool):
        return cerca(a, b)
    return a == b


def main():
    malos = []
    for carpeta in CARPETAS:
        # lo que hay ahora y lo que había guardado
        ahora = {p.relative_to(RAIZ).as_posix() for p in (RAIZ / carpeta).rglob("*") if p.is_file()}
        r = subprocess.run(["git", "ls-tree", "-r", "--name-only", "HEAD", carpeta], cwd=RAIZ, capture_output=True, text=True)
        antes = set(r.stdout.split())
        for ruta in sorted(ahora | antes):
            if ruta.endswith(".gitkeep"):
                continue
            nuevo = (RAIZ / ruta).read_bytes() if ruta in ahora else None
            viejo = guardado(ruta) if ruta in antes else None
            if nuevo is None or viejo is None:
                malos.append(ruta + (" (nuevo)" if viejo is None else " (ya no se genera)"))
                continue
            if nuevo == viejo:
                continue
            if ruta.endswith(".json"):
                ok = valores(json.loads(viejo), json.loads(nuevo))
            elif ruta.endswith(".txt"):
                ok = textos(sin_medidas(viejo.decode("utf-8")), sin_medidas(nuevo.decode("utf-8")))
            else:
                ok = False
            if not ok:
                malos.append(ruta)
            else:
                print(f"{ruta}: cambian solo las últimas cifras (dentro de la tolerancia)")
    if malos:
        print("No coincide con lo guardado:")
        for m in malos:
            print("  " + m)
        sys.exit(1)
    print("Todo coincide con lo guardado.")


if __name__ == "__main__":
    main()
