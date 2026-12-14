"""Compara las paradas de la sonda (herramientas/sonda.h) con las trazas de gdb de todos los programas del libro.

    python3 herramientas/sonda_prueba.py [nombre…] [-v]

Cada programa se compila con la sonda añadida al final, como lo hará el laboratorio, y se ejecuta; de lo que
escribe la sonda (@@P) sale la lista de paradas (cuántos marcos, línea), que se compara con la de
datos/trazas/<nombre>.json. Con -v enseña las dos listas de los que no coinciden. Escribe también cuánto ocupa
lo que escribe la sonda (Compiler Explorer corta stdout y stderr juntos hacia los 32 KB).
"""
import json
import os
import pathlib
import subprocess
import sys
import tempfile

RAIZ = pathlib.Path(__file__).resolve().parent.parent
SONDA = RAIZ / "herramientas" / "sonda.h"
GXX = os.environ.get("GXX", "g++-15")
MARCA = "// ── "

# diferencias conocidas: rastro_gdb para de más al volver de una función que devuelve un std::string
# (AlVolver.stop lanza una excepción de Python y gdb se para), y los hilos todavía no se siguen
CONOCIDAS = {"17-plantillas-4": "rastro_gdb: parada de más al volver de quitar()"}


def partes(texto):
    """Los archivos de un programa de varios (marcadores // ── sala.h ──), con su desplazamiento de líneas."""
    lineas = texto.split("\n")
    out, actual = [], None
    for i, l in enumerate(lineas):
        if l.startswith(MARCA) and l.rstrip().endswith("──"):
            actual = [l[len(MARCA):].rstrip(" ─"), i + 1, []]
            out.append(actual)
        elif actual is not None:
            actual[2].append(l)
    for a in out:
        while a[2] and not a[2][-1].strip():
            a[2].pop()
    return out


def sonda(nombre, carpeta):
    src = (RAIZ / "programas" / (nombre + ".cpp")).read_text(encoding="utf-8")
    op = RAIZ / "programas" / (nombre + ".opciones")
    opciones = json.loads(op.read_text()) if op.exists() else {}
    if MARCA in src:
        ps = partes(src)
        archivos = ",".join(f"{a}:{d}" for a, d, _ in ps)
        cpps = []
        for a, d, ls in ps:
            texto = "\n".join(ls) + "\n"
            if "int main(" in texto:
                texto += f'#include "{SONDA}"\n'
            (carpeta / a).write_text(texto, encoding="utf-8")
            if a.endswith(".cpp"):
                cpps.append(a)
    else:
        archivos = "programa.cpp:0"
        (carpeta / "programa.cpp").write_text(src + f'\n#include "{SONDA}"\n', encoding="utf-8")
        cpps = ["programa.cpp"]
    defs = [f'-DSONDA_ARCHIVOS="{archivos}"']
    if opciones.get("sin_entrar"):
        defs.append(f'-DSONDA_SIN_ENTRAR="{",".join(opciones["sin_entrar"])}"')
    c = subprocess.run([GXX, "-std=c++23", "-g", "-O0"] + defs + cpps + ["-o", "programa"], cwd=carpeta, capture_output=True, text=True)
    if c.returncode:
        return None, c.stderr
    ent = RAIZ / "programas" / (nombre + ".entrada")
    with open(ent if ent.exists() else os.devnull, "rb") as e:
        r = subprocess.run(["./programa"], cwd=carpeta, stdin=e, capture_output=True, timeout=120)
    return r.stderr.decode("utf-8", "replace"), None


def paradas(texto, fuente):
    """(marcos, línea) de cada parada, con sin_rebotes de rastro_gdb aplicado (el laboratorio lo hace en JavaScript)."""
    out = []
    for l in texto.split("\n"):
        if l.startswith("@@P "):
            xs = l.split()
            out.append((len(xs) - 3, int(xs[1]), xs[3].split(":")[0] if len(xs) > 3 else ""))
    ls = fuente.split("\n")
    ini = next((i for i, l in enumerate(ls) if l.startswith("int main(")), None)
    if ini is not None:
        fin = next((j + 1 for j in range(ini + 1, len(ls)) if ls[j].rstrip() == "}"), None)
        principal = out[0][2] if out else None
        solo = lambda q: q is not None and q[0] == 1 and q[2] == principal
        res, quitado = [], False
        for i, p in enumerate(out):
            sig = out[i + 1] if i + 1 < len(out) else None
            ant = res[-1] if res else None
            if solo(p) and p[1] == fin and solo(sig) and sig[1] < fin and solo(ant):
                quitado = True
                continue
            if quitado and solo(ant) and solo(p) and ant[1] == p[1]:
                res[-1] = p
                continue
            quitado = False
            res.append(p)
        out = res
    return [(a, b) for a, b, _ in out]


def main():
    nombres = [a for a in sys.argv[1:] if not a.startswith("-")]
    ver = "-v" in sys.argv
    iguales, distintos, saltados, tams = [], [], [], []
    for tr in sorted((RAIZ / "datos" / "trazas").glob("*.json")):
        nombre = tr.stem
        if nombres and nombre not in nombres:
            continue
        d = json.loads(tr.read_text(encoding="utf-8"))
        if not d.get("pasos"):
            saltados.append(nombre + " (sin pasos)")
            continue
        if d.get("hilos"):
            saltados.append(nombre + " (hilos)")
            continue
        with tempfile.TemporaryDirectory() as t:
            salida, error = sonda(nombre, pathlib.Path(t))
        if salida is None:
            saltados.append(nombre + " (no compila con la sonda: " + error.strip().split("\n")[0][:120] + ")")
            continue
        tams.append((len(salida.encode()), nombre))
        mias = paradas(salida, (RAIZ / "programas" / (nombre + ".cpp")).read_text(encoding="utf-8"))
        suyas = [(len(p["pila"]), p["pila"][0]["linea"]) for p in d["pasos"]]
        if mias == suyas:
            iguales.append(nombre)
        else:
            i = next((k for k in range(min(len(mias), len(suyas))) if mias[k] != suyas[k]), min(len(mias), len(suyas)))
            distintos.append(nombre)
            print(f"{nombre}: {len(mias)} paradas frente a {len(suyas)}; la {i + 1}: {mias[i:i + 3]} frente a {suyas[i:i + 3]}"
                  + (f"  [{CONOCIDAS[nombre]}]" if nombre in CONOCIDAS else ""))
            if ver:
                for a, b in zip(mias, suyas):
                    print("   ", a, b, "" if a == b else "<<<")
    print(f"iguales {len(iguales)} · distintas {len(distintos)} · sin comparar {len(saltados)}")
    for s in saltados:
        print("  ", s)
    if tams:
        tams.sort()
        print("lo que escribe la sonda: mediana", tams[len(tams) // 2][0], "bytes; los mayores:", tams[-5:])


if __name__ == "__main__":
    main()
