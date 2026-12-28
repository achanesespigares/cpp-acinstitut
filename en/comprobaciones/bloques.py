"""bloques.py · los programas y los visualizadores de los capítulos ingleses, contra los del español.

    python3 en/comprobaciones/bloques.py [NN…]

  · cada bloque de C++ inglés tiene que ser el español pasado por en/codigo.py: los mismos programas, con otros nombres;
  · cada visualizador tiene que llevar el mismo archivo y la misma configuración, salvo los textos;
  · en el texto, en las tablas y en las notas no puede quedar entre comillas de código un nombre del programa en español.
"""
import json
import re
import sys
from pathlib import Path

EN = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(EN))
import codigo  # noqa: E402

TEXTOS = {"etiqueta", "idea", "titulo", "notas", "nombre"}
# palabras de la tabla que también son inglesas, o que el libro deja como están
IGUALES = {"total", "x", "a", "b", "sin", "no", "real", "me", "note"}
# en el capítulo 26 se habla de palabras del Quijote: van en español, con su significado al lado
ESPANOL = {"26-words.md": {"que", "de", "y", "la", "a", "en", "el", "no", "los", "se", "con", "por", "lo", "las", "le", "su", "don", "del", "me", "como",
                           "él", "Él", "señor", "quijote", "sancho", "dulcinea", "rocinante"}}


def visualizadores(t):
    return [json.loads(m[1]) for m in re.finditer(r"```\{anywidget\} \.\./widgets/(?!rutas)[\w-]+\.mjs\n(.*?)\n\s*```", t, re.S)]


def textos(a, b, ruta=""):
    """Las diferencias entre las dos configuraciones que no están en un campo de texto."""
    if isinstance(a, dict) and isinstance(b, dict):
        if a.keys() != b.keys():
            return [f"{ruta}: claves {sorted(a.keys() ^ b.keys())}"]
        return [d for k in a for d in ([] if k in TEXTOS and isinstance(a[k], str) else textos(a[k], b[k], f"{ruta}.{k}"))]
    if isinstance(a, list) and isinstance(b, list) and len(a) == len(b):
        return [d for i, (x, y) in enumerate(zip(a, b)) for d in textos(x, y, f"{ruta}[{i}]")]
    return [] if a == b or ".notas" in ruta else [f"{ruta}: {a!r} · {b!r}"]


def main(solo):
    fallos = n_c = n_v = 0
    for en in sorted((EN / "chapters").glob("[0-9]*.md")):
        n = en.name[:2]
        if solo and n not in solo:
            continue
        es = next((EN.parent / "capitulos").glob(f"{n}-*.md"))
        te, ti, mal = es.read_text(encoding="utf-8"), en.read_text(encoding="utf-8"), []
        be, bi = codigo.bloques(te, n), codigo.bloques(ti, n)
        if len(be) != len(bi):
            mal.append(f"{len(be)} bloques de C++ en español y {len(bi)} en inglés")
        for (m, amb), (k, _) in zip(be, bi):
            if codigo.traduce(m[4], amb) != k[4]:
                mal.append(f"el bloque que empieza por «{k[4].strip().splitlines()[0]}» no es el español traducido")
        ve, vi = visualizadores(te), visualizadores(ti)
        if len(ve) != len(vi):
            mal.append(f"{len(ve)} visualizadores en español y {len(vi)} en inglés")
        for a, b in zip(ve, vi):
            amb = f"{n}-" + re.search(r"-(\d+)\.json", a.get("archivo", "-0.json"))[1]
            if "sin_entrar" in a:
                a["sin_entrar"] = [codigo.traduce(x, n) for x in a["sin_entrar"]]
            if "traduce" in a.get("config", {}):                     # los mensajes de GCC, con los nombres traducidos, y su explicación
                x, y = {codigo.traduce(k.replace("'", "ʹ"), amb).replace("ʹ", "'") for k in a["config"].pop("traduce")}, b["config"].pop("traduce", {})
                mal += [f"{a['archivo']}: traduce: {k!r}" for k in x ^ set(y)]
            for h, k in zip(a.get("hilos", []), b.get("hilos", [])):  # las rutas de los libros que ya están en inglés
                h["ruta"], h["texto"] = k["ruta"], k["texto"]
            for d in textos(a, b):
                if ".opciones" in d:                                # -DCRECE=0 → -DGROWS=0, palabras.c → words.c
                    x, y = re.findall(r"'([^']*)'", d)
                    if re.sub(r"[A-Za-z_]\w*", lambda m: codigo.tabla(n).get(m[0][1:], codigo.tabla(n).get(m[0], m[0])) if m[0][0] != "D"
                              else "D" + codigo.tabla(n).get(m[0][1:], m[0][1:]), x) == y:
                        continue
                mal.append(f"{a['archivo']}: {d}")
        # el código del texto: dentro de `…` y de <code>…</code>, sin los bloques
        tab = codigo.tabla(n)
        prosa = codigo.BLOQUE.sub(lambda m: m[4] if "anywidget" in m[3] else "", ti)
        dejadas = IGUALES | ESPANOL.get(en.name, set())
        ingles = {w for v in tab.values() for w in re.findall(r"\w+", v)}
        for c in re.findall(r"(?<!`)`([^`\n]+)`(?!`)", prosa) + re.findall(r"<code>(.*?)</code>", prosa):
            for w in re.findall(r"[^\W\d]\w*", re.sub(r'"[^"]*"', "", c)):
                if w in tab and tab[w] != w and w not in ingles and w not in dejadas:
                    mal.append(f"queda «{w}» ({tab[w]}) en `{c[:80]}`")
        n_c, n_v = n_c + len(bi), n_v + len(vi)
        for d in dict.fromkeys(mal):
            print(f"✗ {en.name}: {d}")
        fallos += len(mal)
    print(f"{n_c} bloques de C++ y {n_v} visualizadores, {fallos} problemas")
    return fallos


if __name__ == "__main__":
    sys.exit(1 if main(sys.argv[1:]) else 0)
