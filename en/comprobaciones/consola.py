"""consola.py · lo que el texto inglés dice que escriben los programas y las herramientas, contra lo grabado.

    python3 en/comprobaciones/consola.py [NN…]

Busca cada línea de los bloques de texto y cada trozo de código del texto (`…`) en lo que se ha grabado en inglés: los programas, las
trazas, las sesiones de gdb, los informes, las comprobaciones y los avisos. Lo que no está solo se cuenta como problema si, en el mismo
párrafo del libro en español, hay menos trozos que no estén en lo grabado en español: así no salen las órdenes y las expresiones de
las que habla el texto sin ejecutarlas.
"""
import json
import re
import sys
from pathlib import Path

EN = Path(__file__).resolve().parent.parent
RAIZ = EN.parent
sys.path.insert(0, str(EN))
import codigo  # noqa: E402


# trozos sueltos que en español están por casualidad en lo grabado: desplazamientos, elementos y letras de los que habla el texto
SUELTOS = {"+24", "a[6]", "á", "í", "ó", "ú"}


def cadenas(x):
    if isinstance(x, str):
        yield x
    elif isinstance(x, dict):
        for v in x.values():
            yield from cadenas(v)
    elif isinstance(x, list):
        for v in x:
            yield from cadenas(v)


def limpia(s):
    s = re.sub(r"\x1b\[[0-9;]*m", "", s)
    return re.sub(r"\s+", " ", s).strip()


def corpus(datos, comprobaciones, capitulos):
    out = []
    for p in sorted(datos.rglob("*.json")):
        d = json.loads(p.read_text(encoding="utf-8"))
        d.pop("pasos", None) if p.parent.name == "trazas" else None
        out += cadenas(d)
    out += [p.read_text(encoding="utf-8") for p in sorted(comprobaciones.iterdir())]
    out += [m[4] for p in sorted(capitulos.glob("[0-9]*.md")) for m in codigo.BLOQUE.finditer(p.read_text(encoding="utf-8")) if m[3].strip() == "c"]
    return limpia("\n".join(out)), re.sub(r"\s", "", limpia("\n".join(out)))


def esta(c, corp):
    c = limpia(c)
    if c in corp[0] or re.sub(r"\s", "", c) in corp[1]:
        return True
    partes = [p.strip() for p in c.split("…") if p.strip()]                     # con puntos suspensivos: que estén los trozos
    return len(partes) > 1 and all(p in corp[0] for p in partes)


def parrafos(t):
    """(bloques de texto, párrafos) de un capítulo, con los trozos de código de cada párrafo."""
    texto = [l for m in codigo.BLOQUE.finditer(t) if m[3].strip() in ("text", "") for l in m[4].splitlines() if l.strip()]
    prosa = codigo.BLOQUE.sub("", t)
    return texto, [re.findall(r"(?<!`)(`{1,2})(?!`)(.+?)(?<!`)\1(?!`)", p) for p in re.split(r"\n\s*\n|\n(?=\d+\. |- |\| )", prosa)]


def main(solo):
    ce = corpus(RAIZ / "datos", RAIZ / "comprobaciones", RAIZ / "capitulos")
    ci = corpus(EN / "datos", EN / "checks", EN / "chapters")
    mal = n = 0
    for p in sorted((EN / "chapters").glob("[0-9]*.md")):
        if solo and p.name[:2] not in solo:
            continue
        es = next((RAIZ / "capitulos").glob(p.name[:2] + "-*.md"))
        (te, pe), (ti, pi) = parrafos(es.read_text(encoding="utf-8")), parrafos(p.read_text(encoding="utf-8"))
        fe, fi = [l for l in te if not esta(l, ce)], [l for l in ti if not esta(l, ci)]
        n += len(ti)
        if len(fi) > len(fe):
            mal += len(fi) - len(fe)
            print(f"✗ {p.name}: líneas que no salen en lo grabado: {fi}")
        if len(pe) != len(pi):
            print(f"· {p.name}: {len(pe)} párrafos en español y {len(pi)} en inglés; se comparan todos juntos")
            pe, pi = [sum(pe, [])], [sum(pi, [])]
        for a, b in zip(pe, pi):
            fa, fb = [x for _, x in a if not esta(x, ce)], [x for _, x in b if x not in SUELTOS and not esta(x, ci)]
            n += len(b)
            if len(fb) > len(fa):
                mal += len(fb) - len(fa)
                print(f"✗ {p.name}: no salen en lo grabado: {fb}   (en español: {fa})")
    print(f"{n} trozos de código y líneas de terminal, {mal} problemas")
    return mal


if __name__ == "__main__":
    sys.exit(1 if main(sys.argv[1:]) else 0)
