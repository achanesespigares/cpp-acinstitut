"""codigo.py · traduce los programas del libro (los de los capítulos, las comprobaciones y los proyectos) con nombres.txt.

Solo cambia los nombres, los textos entre comillas y los comentarios: ni una instrucción ni una línea. Así cada programa inglés
es el español con otros nombres, y se puede comprobar (en/comprobaciones/bloques.py).

    python3 en/codigo.py ARCHIVO [CAPITULO]     escribe la traducción de un .cpp o de un .ordenes
    from codigo import traduce, ordenes         traduce(c, "07", avisa=lista)
"""
import re
import sys
from pathlib import Path

EN = Path(__file__).resolve().parent
TROZO = re.compile(r"(?P<com>//[^\n]*|/\*.*?\*/)|(?P<cad>\"(?:[^\"\\\n]|\\.)*\")|(?P<car>'(?:[^'\\\n]|\\.)+')"
                   r"|(?P<num>\.?\d(?:[\w.]|'(?=\d))*)|(?P<nom>[^\W\d]\w*)|(?P<otro>.)", re.S)
CONOCIDOS = {x for l in (EN / "comprobaciones" / "no-se-traducen.txt").read_text(encoding="utf-8").splitlines() for x in ([l] if l.startswith('"') and " " in l and l.count('"') == 2 else l.split())} if (EN / "comprobaciones" / "no-se-traducen.txt").exists() else set()


def lee():
    comunes, propios = {}, {}
    for n, l in enumerate((EN / "nombres.txt").read_text(encoding="utf-8").splitlines(), 1):
        if not l.strip() or l.startswith("# "):
            continue
        if l.count("⟹") != 1:
            raise SystemExit(f"nombres.txt:{n}: hace falta un «⟹» y solo uno")
        a, b = l.split("⟹")
        m = re.match(r"\[([\w-]+(?:,[\w-]+)*)\] (.*)", a, re.S)
        for c in m.group(1).split(",") if m else [None]:
            d = comunes if c is None else propios.setdefault(c, {})
            k = m.group(2) if m else a
            if k in d:
                raise SystemExit(f"nombres.txt:{n}: «{k}» está dos veces")
            d[k] = b
    return comunes, propios


COMUNES, PROPIOS = lee()


def tabla(capitulo):
    """capitulo: «08», o «08e» en una comprobación (08-cadenas-e.c): lo de su capítulo y, encima, lo suyo."""
    c = capitulo or ""
    return {**COMUNES, **PROPIOS.get(c[:2], {}), **PROPIOS.get(c, {})}


def ambito(ruta):
    """El capítulo de un programa: 08-cadenas-3 → 08-3; 08-cadenas-e → 08e; lab/avisos → AV."""
    r = Path(ruta)
    if r.parent.parent.name == "proyectos" or r.parent.parent.parent.name == "proyectos":
        return {"palabras": "26", "rayos": "27"}[next(x for x in r.parts if x in ("palabras", "rayos"))]
    if m := re.match(r"(\d\d)-.*-([a-z]\d*)$", r.stem):
        return m.group(1) + m.group(2)
    m = re.match(r"(\d\d)-.*-(\d+)$", r.stem)
    return f"{m.group(1)}-{m.group(2)}" if m else r.stem[:2] if r.stem[:2].isdigit() else None


BLOQUE = re.compile(r"^( *)(`{3,})([^\n]*)\n(.*?)^\1\2 *$", re.S | re.M)


def bloques(texto, capitulo):
    """Los bloques de C++ de un capítulo con su ámbito: «14-4» si es el programa de la traza 14-opcional-4 (el que va justo antes de
    su visualizador), y «14» si no."""
    out, previo = [], None
    for m in BLOQUE.finditer(texto):
        if m.group(3).strip() == "cpp":
            previo = [m, capitulo]
            out.append(previo)
        elif "anywidget" in m.group(3) and previo and (a := re.search(r'"archivo":"[^"]*?-(\d+)\.json"', m.group(4))):
            previo[1], previo = f"{capitulo}-{a.group(1)}", None
    return [tuple(x) for x in out]


def traduce(t, capitulo=None, avisa=None):
    tab = tabla(capitulo)

    def cambia(m):
        s, g = m.group(), m.lastgroup
        if g in ("cad", "com", "car", "nom"):
            if s in tab:
                return tab[s]
            if g == "cad" and re.fullmatch(r'"\w+\.h"', s) and s[1:-3] in tab:       # #include "punto.h"
                return f'"{tab[s[1:-3]]}.h"'
            if g == "nom" and s[-1] == "_" and s[:-1] in tab:                      # aforo_: el campo aforo de una clase
                return tab[s[:-1]] + "_"
            if g == "com" and (a := re.fullmatch(r"// ── (\w+)\.(\w+) ──", s)):     # la marca de cada archivo de un programa de varios
                return f"// ── {tab.get(a.group(1), a.group(1))}.{a.group(2)} ──"
            if avisa is not None and s not in CONOCIDOS and s.removesuffix("_") not in CONOCIDOS and (g != "car" or re.search(r"[^\x00-\x7f]", s)):
                if g != "cad" or re.search(r"[^\W\d_]{2,}", re.sub(r"\{[^{}]*\}|\\.", " ", s)):
                    avisa.append((g, s))
        return s
    return alinea(t, TROZO.sub(cambia, t))


def alinea(es, en):
    """Con otros nombres, las columnas se mueven: los parámetros que siguen en otra línea vuelven a empezar bajo su paréntesis,
    y los comentarios que iban en columna vuelven a ir en columna."""
    a, b = es.split("\n"), en.split("\n")
    if len(a) != len(b):
        return en
    for i in range(1, len(a)):
        k = len(a[i]) - len(a[i].lstrip())
        if a[i].strip() and 0 < k < len(a[i - 1]) and a[i - 1][k - 1] == "(" and a[i - 1].count("(") == b[i - 1].count("("):
            n, c = a[i - 1][:k].count("("), -1
            for _ in range(n):
                c = b[i - 1].index("(", c + 1)
            b[i] = " " * (c + 1) + b[i].lstrip()
    col = [m.start(1) if (m := re.match(r"[^\n]*?\S *  (//[^\"]*)$", x)) else None for x in a]
    i = 0
    while i < len(a):
        j = i + 1
        while col[i] is not None and j < len(a) and col[j] == col[i]:
            j += 1
        if j - i > 1:
            partes = [(b[x][:(c := b[x].rindex("  //") + 2)].rstrip(), b[x][c:]) for x in range(i, j)]
            hueco = min(col[x] - len(a[x][:col[x]].rstrip()) for x in range(i, j))
            fin = max(len(p) for p, _ in partes) + hueco
            for x, (p, c) in zip(range(i, j), partes):
                b[x] = p.ljust(fin) + c
        i = j
    return "\n".join(b)


def ordenes(t, capitulo=None, avisa=None):
    """Las órdenes de la terminal de una comprobación: las frases de la tabla que empiezan por «$» y, después, los nombres."""
    tab = tabla(capitulo)
    marcas = []
    frases = {k[1:]: v for k, v in tab.items() if k.startswith("$")}
    for k, v in tab.items():                                        # "mar" y, dentro de otras comillas, \"mar\"
        if k.startswith('"') and "\\" not in k:
            v = v.replace("'", "'\\''")                             # van dentro de printf '…'
            frases |= {k: v, k.replace('"', '\\"'): v.replace('"', '\\"')}
    for k in sorted(frases, key=len, reverse=True):
        if k in t:
            marcas.append(frases[k])
            t = t.replace(k, f"\x00{len(marcas) - 1}\x01")

    def cambia(m):
        s = m.group()
        if s[-1] == "_" and s not in tab and s[:-1] in tab:              # aforo_: el campo de una clase
            return tab[s[:-1]] + "_"
        if s[0] in "\\\x00" or s not in tab:
            if avisa is not None and s[0] not in "\\\x00" and s not in CONOCIDOS:
                avisa.append(("orden", s))
            return s
        return tab[s]
    t = re.sub(r"\\+[ntr\"0]|\x00\d+\x01|[^\W\d]\w*", cambia, t)
    return re.sub(r"\x00(\d+)\x01", lambda m: marcas[int(m.group(1))], t)


if __name__ == "__main__":
    f, avisos = Path(sys.argv[1]), []
    cap = sys.argv[2] if len(sys.argv) > 2 else ambito(f)
    sys.stdout.write((ordenes if f.suffix == ".ordenes" else traduce)(f.read_text(encoding="utf-8"), cap, avisos))
    for a in dict.fromkeys(avisos):
        print("·", *a, file=sys.stderr)
