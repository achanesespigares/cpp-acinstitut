#!/usr/bin/env python3
"""laboratorio.py · la lista de ejemplos del laboratorio (datos/laboratorio.json).

Son los programas de los capítulos que tienen visualizador, en el orden del libro: el capítulo, el título
del visualizador y su traza (datos/trazas/NOMBRE.json, de herramientas/trazar.py con GCC y gdb). El
laboratorio saca el código de la traza, y si el lector lo ejecuta sin cambiar nada, dibuja esa traza.

Uso:  python3 herramientas/laboratorio.py
"""
import json
import pathlib
import re

RAIZ = pathlib.Path(__file__).resolve().parent.parent
BLOQUE = re.compile(r"```\{anywidget\} \.\./widgets/traza-cpp\.mjs\n(.*?)\n```", re.S)


def titulo(texto):
    m = re.search(r"^title:\s*(.+)$", texto, re.M)
    return m.group(1).strip().strip("\"'") if m else ""


def ejemplos():
    lista = []
    for md in sorted((RAIZ / "capitulos").glob("[0-9][0-9]-*.md")):
        texto = md.read_text(encoding="utf-8")
        cap = titulo(texto)
        numero = int(md.name[:2])
        for m in BLOQUE.finditer(texto):
            datos = json.loads(m.group(1))
            archivo = datos["archivo"]
            traza = json.loads((RAIZ / archivo).read_text(encoding="utf-8"))
            x = {"capitulo": (f"{numero} · " if numero else "") + cap, "titulo": datos.get("config", {}).get("titulo", ""), "archivo": archivo}
            if re.search(r"^// ── \S+ ──$", traza["codigo"], re.M):
                x["varios"] = True        # varios archivos: Compiler Explorer los compila de uno en uno
            if not traza["compilacion"]["ok"]:
                x["no_compila"] = True
            # las funciones en las que la traza del libro no entra: el trujamán tampoco, si se cambia el ejemplo
            op = RAIZ / "programas" / (pathlib.Path(archivo).stem + ".opciones")
            if op.exists() and json.loads(op.read_text(encoding="utf-8")).get("sin_entrar"):
                x["sin_entrar"] = json.loads(op.read_text(encoding="utf-8"))["sin_entrar"]
            lista.append(x)
    return lista


if __name__ == "__main__":
    lista = ejemplos()
    (RAIZ / "datos" / "laboratorio.json").write_text(json.dumps(lista, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
    print(len(lista), "ejemplos;", sum(1 for x in lista if x.get("no_compila")), "no compilan;", sum(1 for x in lista if x.get("varios")), "de varios archivos")
