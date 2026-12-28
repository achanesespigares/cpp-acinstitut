"""compara.py · ¿falta algo en la traducción? Compara cada capítulo en inglés con el suyo en español.

    python3 en/compara.py            (los capítulos se emparejan por el número o por en/parejas.txt)

Tienen que coincidir: títulos por nivel, celdas y bloques de código, visualizadores, avisos, filas de tabla,
elementos de lista, párrafos, imágenes y las cifras del texto. Sale con error si algo no cuadra. Una diferencia hecha
a propósito (un ejemplo adaptado) se apunta en en/diferencias.txt: «archivo inglés | qué | por qué».
"""
import re
import sys
from collections import Counter
from pathlib import Path

EN = Path(__file__).resolve().parent
RAIZ = EN.parent


def huella(t):
    t = re.sub(r"\A---\n.*?\n---\n", "", t, flags=re.S)
    r = {"visualizadores": len(re.findall(r"^(?:`{3,}|:{3,})\{anywidget\}", t, re.M)),
         "celdas": len(re.findall(r"^\s*(?:`{3,})\{code-cell\}", t, re.M)),
         "avisos": len(re.findall(r"^\s*:{3,}\{", t, re.M)),
         "imágenes": len(re.findall(r"!\[|\{figure\}|\{image\}", t))}
    t = re.sub(r"^(`{3,}|:{3,})\{anywidget\}.*?^\1\s*$", "", t, flags=re.S | re.M)
    r["bloques de código"] = len(re.findall(r"^\s*```", t, re.M)) // 2
    prosa = re.sub(r"^(\s*)(`{3,}).*?^\s*\2\s*$", "", t, flags=re.S | re.M)
    for n in (2, 3, 4):
        r[f"títulos de nivel {n}"] = len(re.findall(rf"^{'#' * n} ", prosa, re.M))
    r["filas de tabla"] = len(re.findall(r"^\s*\|", prosa, re.M))
    trozos = re.split(r"\n\s*\n", re.sub(r"^\s*(?::{3,}|`{3,}).*$", "\n", prosa, flags=re.M))
    r["párrafos"] = sum(bool(x.strip()) and not re.match(r"\s*(?:\||#|[-*+] |\d+\. |%|<|:\w+:)", x) for x in trozos)
    r["elementos de lista"] = len(re.findall(r"^\s*(?:[-*]|\d+\.) ", prosa, re.M))
    sin = re.sub(r"\]\([^)]*\)|https?://\S+", " ", prosa)
    sin = re.sub(r"\bg?(?=[0-9a-f]*[a-f])(?=[0-9a-f]*\d)[0-9a-f]{7,40}\b|(?<=git show )\d{7}\b", " ", sin)     # identificadores de Git: cambian con el texto
    sin = re.sub(r"(?<=\d)[\u00a0\u202f\u2009 ](?=\d{3}(?!\d))", ".", sin)        # 10 000 en español = 10,000 en inglés
    cifras = Counter(x.replace(",", ".").rstrip(".") for x in re.findall(r"\d+(?:[.,]\d+)*", sin))
    return r, cifras


def main():
    parejas = {}
    f = EN / "parejas.txt"
    if f.exists():
        parejas = dict(l.split("|") for l in f.read_text(encoding="utf-8").split() if "|" in l)
    f = EN / "diferencias.txt"
    permitidas = {tuple(x.strip() for x in l.split("|")[:2]) for l in f.read_text(encoding="utf-8").split("\n") if l.count("|") >= 2} if f.exists() else set()
    es = {p.name: p for p in (RAIZ / "capitulos").glob("*.md")}
    vistos, mal = set(), 0
    for p in sorted((EN / "chapters").glob("*.md")):
        n = re.match(r"\d+", p.name)
        q = es.get(parejas.get(p.name, "")) or next((x for k, x in es.items() if n and k.startswith(n.group() + "-")), None)
        if not q:
            print(f"✗ {p.name}: no sé cuál es su capítulo en español (apúntalo en en/parejas.txt)"); mal += 1; continue
        vistos.add(q.name)
        (a, ca), (b, cb) = huella(q.read_text(encoding="utf-8")), huella(p.read_text(encoding="utf-8"))
        dif = [f"{k}: {a[k]} en español, {b[k]} en inglés" for k in a if a[k] != b[k] and (p.name, k) not in permitidas]
        if ca != cb and (p.name, "cifras") not in permitidas:
            dif.append(f"cifras: solo en español {dict(ca - cb)}, solo en inglés {dict(cb - ca)}")
        print(("✗ " if dif else "✓ ") + f"{q.name} → {p.name}" + "".join("\n    " + d for d in dif)); mal += bool(dif)
    faltan = sorted(set(es) - vistos)
    print(f"{len(vistos)} de {len(es)} capítulos traducidos" + (f"; faltan {', '.join(faltan)}" if faltan else ""))
    if "--completo" in sys.argv and faltan:
        mal += 1
    raise SystemExit(1 if mal else 0)


main()
