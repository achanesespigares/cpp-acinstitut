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
# malloc y los suyos, del programa, pasan por vigia.cpp
ENVUELVE = "-Wl,--wrap=malloc,--wrap=free,--wrap=calloc,--wrap=realloc"
ORDEN = [GXX, "-std=c++23", "-Wall", "-Wextra", "programa.cpp", "-o", "programa"]
MUESTRA = ["g++"] + ORDEN[1:]          # como se enseña en el libro
MARCA = re.compile(r"^// ── (\S+) ──$")   # separa los archivos de un programa de varios
DESPLAZA = {"programa.cpp": 0}            # cada archivo, con su desplazamiento en el listado del libro
ENTORNO = {"PATH": os.environ["PATH"], "HOME": os.environ.get("HOME", "/root"), "LC_ALL": "C"}


def region(sitio):
    """La línea y las columnas de un sitio del programa; None si es de la biblioteca."""
    f = sitio.get("physicalLocation", {})
    r = f.get("region", {})
    uri = f.get("artifactLocation", {}).get("uri")
    if uri not in DESPLAZA or "startColumn" not in r:
        return None
    return {"linea": r["startLine"] + DESPLAZA[uri], "col": r["startColumn"], "hasta": r.get("endColumn") if r.get("endLine", r["startLine"]) == r["startLine"] else None}


def sin_enlaces(t):
    """El mensaje sin los enlaces que añade SARIF, y con las llaves como salen en la terminal."""
    t = t.replace("{{", "{").replace("}}", "}")
    return re.sub(r"\[([^\]]+)\]\(https?:[^)]*\)", r"\1", t)


def partes(texto):
    """Un programa de varios archivos llega en un solo bloque, con una línea «// ── nombre ──» delante de
    cada archivo. Devuelve [(nombre, desplazamiento, texto)], o None si es de un solo archivo. La línea k
    de un archivo es la línea desplazamiento + k del bloque."""
    ls = texto.split("\n")
    marcas = [(i, m.group(1)) for i, l in enumerate(ls) if (m := MARCA.match(l))]
    if not marcas:
        return None
    out = []
    for n, (i, nombre) in enumerate(marcas):
        j = marcas[n + 1][0] if n + 1 < len(marcas) else len(ls)
        cuerpo = ls[i + 1:j]
        while cuerpo and not cuerpo[-1].strip():
            cuerpo.pop()
        out.append((nombre, i + 1, "\n".join(cuerpo) + "\n"))
    return out


def unidades():
    """Los .cpp que se compilan, en orden; con un solo archivo, programa.cpp."""
    return [n for n in DESPLAZA if n.endswith(".cpp")]


def del_enlazador(texto):
    """Los errores del enlazador no vienen en SARIF: se sacan del texto. Sin nombres de archivos temporales."""
    piezas = []
    for m in re.finditer(r"(?:(\S+?\.(?:cpp|o)):\(\.\w+[^)]*\): )?(undefined reference to `[^']+'|multiple definition of `[^']+')", texto):
        msg = m.group(2).replace("`", "'")
        if not any(p["mensaje"] == msg for p in piezas):
            piezas.append({"nivel": "error", "codigo": None, "mensaje": msg, "marcas": [], "enlazador": True,
                           "archivo": (m.group(1) or "").replace(".o", ".cpp") or None})
    return piezas


def compila(fuente):
    """(¿compila?, lo que dice GCC, sus avisos y errores en piezas)"""
    global DESPLAZA
    if RUTA.exists():
        shutil.rmtree(RUTA)
    RUTA.mkdir(parents=True)
    trozos = partes(pathlib.Path(fuente).read_text(encoding="utf-8"))
    if trozos:
        DESPLAZA = {}
        for nombre, desp, texto in trozos:
            (RUTA / nombre).write_text(texto, encoding="utf-8")
            DESPLAZA[nombre] = desp
        shutil.copy(fuente, RUTA / "programa-junto.cpp")
    else:
        DESPLAZA = {"programa.cpp": 0}
        shutil.copy(fuente, RUTA / "programa.cpp")
    orden = ORDEN[:4] + unidades() + ORDEN[-2:]
    r = subprocess.run(orden + ["-fdiagnostics-add-output=sarif:file=piezas.sarif"], cwd=RUTA, capture_output=True, text=True, env=ENTORNO)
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
    mensajes = re.sub(r"/tmp/cc\w+\.o", "(objeto)", r.stderr)
    if r.returncode and not any(p["nivel"] == "error" for p in piezas):
        piezas += del_enlazador(mensajes)
    return r.returncode == 0, mensajes, piezas


def ejecuta(entrada, programa="./programa"):
    import pty
    import signal
    maestro, esclavo = pty.openpty()
    with open(entrada or os.devnull, "rb") as e:
        p = subprocess.Popen([programa], cwd=RUTA, stdin=e, stdout=esclavo, stderr=esclavo, env={})
    os.close(esclavo)
    import select
    import time
    trozos, hasta, colgado = [], time.monotonic() + 20, False
    while True:
        listo, _, _ = select.select([maestro], [], [], max(0, hasta - time.monotonic()))
        if not listo:
            colgado = True   # un programa que no acaba (dos hilos que se esperan el uno al otro)
            p.kill()
            break
        try:
            b = os.read(maestro, 4096)
        except OSError:
            break
        if not b:
            break
        trozos.append(b)
    os.close(maestro)
    rc = p.wait(timeout=20)
    if colgado:
        return {"salida": b"".join(trozos).decode("utf-8", "replace").replace("\r\n", "\n"), "codigo_salida": None, "colgado": True}
    out = {"salida": b"".join(trozos).decode("utf-8", "replace").replace("\r\n", "\n"), "codigo_salida": rc}
    if rc < 0:
        out.update(senal=signal.Signals(-rc).name, codigo_salida=None)
    return out


def para_gdb():
    for orden in ([GXX, "-std=c++23", "-O1", "-c", str(RAIZ / "herramientas" / "vigia.cpp"), "-o", "vigia.o"],
                  [GXX, "-std=c++23", "-g", "-O0"] + unidades() + ["vigia.o", "-o", "programa-gdb", ENVUELVE]):
        r = subprocess.run(orden, cwd=RUTA, capture_output=True, text=True, env=ENTORNO)
        if r.returncode:
            sys.exit("No compila para gdb:\n" + r.stderr)


def traza(ruta):
    ruta = pathlib.Path(ruta)
    entrada = ruta.with_suffix(".entrada")
    entrada = entrada if entrada.exists() else None
    ok, mensajes, piezas = compila(ruta)
    t = {"codigo": ruta.read_text(encoding="utf-8"),
         "compilacion": {"orden": " ".join(["g++"] + ORDEN[1:4] + unidades() + ORDEN[-2:]), "mensajes": mensajes, "piezas": piezas, "ok": ok}}
    if entrada:
        t["entrada"] = entrada.read_text(encoding="utf-8")
    if ok:
        t["ejecucion"] = ejecuta(entrada)
        para_gdb()
        junto = RUTA / ("programa-junto.cpp" if (RUTA / "programa-junto.cpp").exists() else "programa.cpp")
        env = {"PATH": os.environ["PATH"], "RASTRO_FUENTE": str(junto),
               "RASTRO_ARCHIVOS": json.dumps({str(RUTA / n): d for n, d in DESPLAZA.items()}) if junto.name != "programa.cpp" else "",
               "RASTRO_SALIDA": str(RUTA / "salida.txt"), "RASTRO_JSON": str(RUTA / "traza.json"), "RASTRO_VER": os.environ.get("RASTRO_VER", "")}
        if entrada:
            env["RASTRO_ENTRADA"] = str(entrada.resolve())
        opciones = ruta.with_suffix(".opciones")
        if opciones.exists():
            # funciones que ya se han visto en otro visualizador: cada llamada es un solo paso
            env["RASTRO_SIN_ENTRAR"] = json.dumps(json.loads(opciones.read_text(encoding="utf-8")).get("sin_entrar", []))
        r = subprocess.run(["gdb", "-q", "-nx", "-batch", "-x", str(RAIZ / "herramientas" / "rastro_gdb.py"), "./programa-gdb"],
                           cwd=RUTA, capture_output=True, text=True, env=env, timeout=600)
        if os.environ.get("RASTRO_VER"):
            print(r.stdout, r.stderr[-3000:])
        if not (RUTA / "traza.json").exists():
            sys.exit(f"{ruta.name}: gdb no ha escrito la traza\n{r.stdout[-3000:]}\n{r.stderr[-3000:]}")
        dentro = json.loads((RUTA / "traza.json").read_text(encoding="utf-8"))
        # el ejecutable de gdb se llama programa-gdb, y assert escribe su nombre en el mensaje
        dentro["salida"] = (dentro["salida"] or "").replace("programa-gdb:", "programa:")
        for p in dentro["pasos"]:
            if p.get("escribe"):
                p["escribe"] = p["escribe"].replace("programa-gdb:", "programa:")
        t.update({k: dentro[k] for k in ("pasos", "fin", "cortado")})
        if dentro.get("hilos"):
            # con varios hilos, cada ejecución de verdad reparte los turnos a su manera: lo que se enseña es la
            # ejecución de la traza, con sus turnos fijos (una línea cada hilo)
            t["ejecucion"] = {"salida": dentro["salida"], "codigo_salida": dentro["codigo_salida"], "turnos": True}
            if dentro["fin"].get("interbloqueo"):
                t["ejecucion"]["colgado"] = True
        elif dentro["salida"] != t["ejecucion"]["salida"] or dentro["codigo_salida"] != t["ejecucion"]["codigo_salida"]:
            sys.exit(f"{ruta.name}: dentro de gdb hace otra cosa:\n{dentro['salida']!r} {dentro['codigo_salida']}\n{t['ejecucion']}\n{r.stdout[-1500:]}\n{r.stderr[-1500:]}")
    destino = RAIZ / "datos" / "trazas" / (ruta.stem + ".json")
    destino.parent.mkdir(parents=True, exist_ok=True)
    destino.write_text(json.dumps(t, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
    print("Traza:", ruta.stem, "" if ok else "(no compila)")
    return t


if __name__ == "__main__":
    for r in sys.argv[1:] or sorted(str(p) for p in (RAIZ / "programas").glob("*.cpp")):
        traza(r)
