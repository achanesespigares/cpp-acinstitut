#!/usr/bin/env python3
"""trazar.py · compila cada programa del libro con GCC y lo traza con gdb, paso a paso.

Para cada programas/NN-nombre-k.cpp:
  1. lo copia a una carpeta fija (RUTA) y lo compila como lo harías tú (MUESTRA). Lo que diga el
     compilador se guarda tal cual y también en piezas (los datos SARIF de GCC: cada error con su
     línea, sus columnas y su mensaje). Si no compila, la traza se queda ahí.
  2. lo ejecuta en una pseudoterminal: lo que escribe y cómo termina.
  3. lo compila otra vez para gdb (-g y vigia.cpp, que avisa de cada bloque del montón) y lo traza
     con herramientas/rastro_gdb.py. Las dos ejecuciones tienen que hacer lo mismo.

Uso:  python3 herramientas/trazar.py [programas/NOMBRE.cpp ...]
"""
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys

RAIZ = pathlib.Path(__file__).resolve().parent.parent
RUTA = pathlib.Path("/tmp/mirar-y-ver-cpp")
GXX = os.environ.get("GXX", "g++-15")
ORDEN = [GXX, "-std=c++23", "-Wall", "-Wextra", "programa.cpp", "-o", "programa"]
MUESTRA = ["g++"] + ORDEN[1:]          # como se enseña en el libro
ENTORNO = {"PATH": os.environ["PATH"], "HOME": os.environ.get("HOME", "/root"), "LC_ALL": "C"}


def region(sitio):
    """La línea y las columnas de un sitio del programa; None si es de la biblioteca."""
    f = sitio.get("physicalLocation", {})
    r = f.get("region", {})
    if f.get("artifactLocation", {}).get("uri") != "programa.cpp" or "startColumn" not in r:
        return None
    return {"linea": r["startLine"], "col": r["startColumn"], "hasta": r.get("endColumn") if r.get("endLine", r["startLine"]) == r["startLine"] else None}


def sin_enlaces(t):
    """El mensaje sin los enlaces que añade SARIF, y con las llaves como salen en la terminal."""
    t = t.replace("{{", "{").replace("}}", "}")
    return re.sub(r"\[([^\]]+)\]\(https?:[^)]*\)", r"\1", t)


def compila(fuente):
    """(¿compila?, lo que dice GCC, sus avisos y errores en piezas)"""
    if RUTA.exists():
        shutil.rmtree(RUTA)
    RUTA.mkdir(parents=True)
    shutil.copy(fuente, RUTA / "programa.cpp")
    r = subprocess.run(ORDEN + ["-fdiagnostics-add-output=sarif:file=piezas.sarif"], cwd=RUTA, capture_output=True, text=True, env=ENTORNO)
    piezas = []
    sarif = RUTA / "piezas.sarif"
    if sarif.exists():
        for d in json.loads(sarif.read_text(encoding="utf-8"))["runs"][0].get("results", []):
            sitios = [x for x in (region(s) for s in d.get("locations", [])) if x]
            if d.get("level") not in ("error", "warning") or not sitios:
                continue
            marcas = [dict(sitios[0], principal=True, etiqueta=sin_enlaces(d["message"]["text"]))]
            for s in d.get("relatedLocations", []):
                x = region(s)
                if x and s.get("message", {}).get("text"):
                    marcas.append(dict(x, principal=False, etiqueta=sin_enlaces(s["message"]["text"])))
            piezas.append({"nivel": d["level"], "codigo": d["ruleId"] if d["ruleId"].startswith("-W") else None,
                           "mensaje": sin_enlaces(d["message"]["text"]), "marcas": marcas})
        sarif.unlink()
    return r.returncode == 0, r.stderr, piezas


def ejecuta(entrada, programa="./programa"):
    import pty
    import signal
    maestro, esclavo = pty.openpty()
    with open(entrada or os.devnull, "rb") as e:
        p = subprocess.Popen([programa], cwd=RUTA, stdin=e, stdout=esclavo, stderr=esclavo, env={})
    os.close(esclavo)
    trozos = []
    while True:
        try:
            b = os.read(maestro, 4096)
        except OSError:
            break
        if not b:
            break
        trozos.append(b)
    os.close(maestro)
    rc = p.wait(timeout=20)
    out = {"salida": b"".join(trozos).decode("utf-8", "replace").replace("\r\n", "\n"), "codigo_salida": rc}
    if rc < 0:
        out.update(senal=signal.Signals(-rc).name, codigo_salida=None)
    return out


def para_gdb():
    for orden in ([GXX, "-std=c++23", "-O1", "-c", str(RAIZ / "herramientas" / "vigia.cpp"), "-o", "vigia.o"],
                  [GXX, "-std=c++23", "-g", "-O0", "programa.cpp", "vigia.o", "-o", "programa-gdb"]):
        r = subprocess.run(orden, cwd=RUTA, capture_output=True, text=True, env=ENTORNO)
        if r.returncode:
            sys.exit("No compila para gdb:\n" + r.stderr)


def traza(ruta):
    ruta = pathlib.Path(ruta)
    entrada = ruta.with_suffix(".entrada")
    entrada = entrada if entrada.exists() else None
    ok, mensajes, piezas = compila(ruta)
    t = {"codigo": ruta.read_text(encoding="utf-8"),
         "compilacion": {"orden": " ".join(MUESTRA), "mensajes": mensajes, "piezas": piezas, "ok": ok}}
    if entrada:
        t["entrada"] = entrada.read_text(encoding="utf-8")
    if ok:
        t["ejecucion"] = ejecuta(entrada)
        para_gdb()
        env = {"PATH": os.environ["PATH"], "RASTRO_FUENTE": str(RUTA / "programa.cpp"),
               "RASTRO_SALIDA": str(RUTA / "salida.txt"), "RASTRO_JSON": str(RUTA / "traza.json"), "RASTRO_VER": os.environ.get("RASTRO_VER", "")}
        if entrada:
            env["RASTRO_ENTRADA"] = str(entrada.resolve())
        r = subprocess.run(["gdb", "-q", "-nx", "-batch", "-x", str(RAIZ / "herramientas" / "rastro_gdb.py"), "./programa-gdb"],
                           cwd=RUTA, capture_output=True, text=True, env=env, timeout=600)
        if os.environ.get("RASTRO_VER"):
            print(r.stdout, r.stderr[-3000:])
        if not (RUTA / "traza.json").exists():
            sys.exit(f"{ruta.name}: gdb no ha escrito la traza\n{r.stdout[-3000:]}\n{r.stderr[-3000:]}")
        dentro = json.loads((RUTA / "traza.json").read_text(encoding="utf-8"))
        t.update({k: dentro[k] for k in ("pasos", "fin", "cortado")})
        if dentro["salida"] != t["ejecucion"]["salida"] or dentro["codigo_salida"] != t["ejecucion"]["codigo_salida"]:
            sys.exit(f"{ruta.name}: dentro de gdb hace otra cosa:\n{dentro['salida']!r} {dentro['codigo_salida']}\n{t['ejecucion']}\n{r.stdout[-1500:]}\n{r.stderr[-1500:]}")
    destino = RAIZ / "datos" / "trazas" / (ruta.stem + ".json")
    destino.parent.mkdir(parents=True, exist_ok=True)
    destino.write_text(json.dumps(t, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
    print("Traza:", ruta.stem, "" if ok else "(no compila)")
    return t


if __name__ == "__main__":
    for r in sys.argv[1:] or sorted(str(p) for p in (RAIZ / "programas").glob("*.cpp")):
        traza(r)
