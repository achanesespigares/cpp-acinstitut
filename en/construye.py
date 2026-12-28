"""construye.py · monta el libro en inglés en en/_obra y, con --web, lo construye con MyST en /en.

    python3 en/construye.py                    capítulos, visualizadores, laboratorio y datos (sin web)
    python3 en/construye.py --web              además, la web en en/_obra/_build/html, lista para copiar a /en
    python3 en/construye.py --graba [14 15…]   vuelve a compilar, a ejecutar y a trazar con gdb los programas en inglés (los de los
                                               capítulos y los de comprobaciones/) y guarda lo que dicen: las trazas, en en/datos, y las
                                               comprobaciones, en en/checks. Además escribe en en/projects los dos proyectos, traducidos
    python3 en/construye.py --comprobar        lo mismo, sin guardar nada: se para si algo no coincide con lo guardado

Los programas en inglés son los del español con otros nombres (codigo.py). Los graban las mismas herramientas (herramientas/*.py),
con el archivo program.cpp en lugar de programa.cpp. La carpeta es /tmp/mirar-y-ver-c-en, una letra más larga, para que la ruta mida lo
mismo y las direcciones de la pila sean las del libro en español. Lo grabado se guarda en el repositorio: al publicar no hace falta GCC.
Para grabar hacen falta g++-15, gcc-15, gdb, cmake, ninja, Python 3 y Rust 1.97 (si no es el que hay, se busca en ~/.rustup), y red
para que cmake traiga Catch2.
"""
import json, os, re, shutil, subprocess, sys
from pathlib import Path

EN = Path(__file__).resolve().parent
sys.path.insert(0, str(EN))
import codigo  # noqa: E402

RAIZ, OBRA = EN.parent, EN / "_obra"
GRABA = OBRA / "graba"
WIDGETS = [f"widgets/{n}.mjs" for n in ("traza-cpp", "laboratorio", "trujaman", "hilo", "rutas")]
TITULO_A_FONDO = 'content:"A fondo"', 'content:"In depth"'

# lo que cambia en cada herramienta: el nombre del programa, la carpeta y las frases que quedan en las comprobaciones
PROGRAMA = [("programa.cpp", "program.cpp"), ("programa-junto.cpp", "program-junto.cpp"), ("programa-gdb", "program-gdb"), ('"programa"', '"program"'),
            ('"programa:"', '"program:"'), ("./programa", "./program"), ("(objeto)", "(object)")]
CARPETA = [("mirar-y-ver-cpp", "mirar-y-ver-c-en")]
CAMBIOS = {
    "trazar.py": PROGRAMA + CARPETA, "extraer.py": [], "coincide.py": [], "rastro_gdb.py": [('"la lambda"', '"the lambda"'), ('"valor": "vacío"', '"valor": "empty"'), ('"línea " + str', '"line " + str'), ('", en " + imp', '", in " + imp')], "vigia.cpp": [], "laboratorio.py": [],
    "comprobar.py": PROGRAMA + [("(código de salida", "(exit code"), ("(señal", "(signal"), ("(no compila)", "(does not compile)")],
}
# comprobaciones/13-operadores-a.cpp → en/checks/13-operators-a.cpp: el nombre del capítulo en inglés
CAPITULOS = {p.name[:2]: p.stem for p in (EN / "chapters").glob("[0-9]*.md")}
# proyectos/ → en/projects/
PROYECTOS = {
    "palabras/CMakeLists.txt": "words/CMakeLists.txt", "palabras/main.cpp": "words/main.cpp", "palabras/palabras.cpp": "words/words.cpp",
    "palabras/palabras.h": "words/words.h", "palabras/pruebas.cpp": "words/tests.cpp",
    "rayos/rayos.cpp": "rays/rays.cpp", "rayos/rapido.cpp": "rays/fast.cpp", "rayos/espejos.cpp": "rays/mirrors.cpp",
    "rayos/plano-variant.cpp": "rays/plane-variant.cpp", "rayos/plano-virtual.cpp": "rays/plane-virtual.cpp",
    "rayos/caja/choca.c": "rays/box/hit.c", "rayos/caja/choca.rs": "rays/box/hit.rs", "rayos/compara.py": "rays/compare.py",
}
IMAGENES = {"27-escena.png": "27-scene.png", "27-espejos.png": "27-mirrors.png", "27-plano.png": "27-plane.png"}


def corre(*a, **k):
    subprocess.run([str(x) for x in a], check=True, **k)


def traduce(archivos, tabla="{}.txt"):
    corre(sys.executable, EN / "traduce.py", *[x for f in archivos for x in (RAIZ / f, EN / "textos" / tabla.format(Path(f).name), OBRA / f)])


def en_ingles(nombre):
    """El nombre de un archivo de una comprobación: 13-operadores-a.cpp → 13-operators-a.cpp."""
    m = re.match(r"(\d\d)-.*-([a-z]\d*\..+)$", nombre)
    return f"{CAPITULOS[m.group(1)]}-{m.group(2)}"


def monta():
    """El libro en inglés en en/_obra: capítulos, estilo, imágenes, visualizadores, laboratorio y datos."""
    shutil.copytree(EN / "chapters", OBRA / "chapters")
    for f in ("index.md", "myst.yml"):
        shutil.copy(EN / f, OBRA / f)
    shutil.copytree(EN / "datos", OBRA / "datos")
    shutil.copytree(RAIZ / "estilo", OBRA / "estilo")
    (OBRA / "images").mkdir()
    for a, b in IMAGENES.items():                                    # no llevan texto: son las mismas
        shutil.copy(RAIZ / "imagenes" / a, OBRA / "images" / b)
    css = OBRA / "estilo" / "ac-institut.css"
    texto = css.read_text(encoding="utf-8")
    if texto.count(TITULO_A_FONDO[0]) != 1:
        raise SystemExit("estilo/ac-institut.css: ya no está la cápsula «A fondo»")
    css.write_text(texto.replace(*TITULO_A_FONDO) + (EN / "estilo-en.css").read_text(encoding="utf-8"), encoding="utf-8")
    (OBRA / "node_modules").symlink_to(RAIZ / "node_modules")
    shutil.copy(RAIZ / "package.json", OBRA)
    traduce(WIDGETS)


def web():
    corre(RAIZ / "node_modules" / ".bin" / "myst", "build", "--html", cwd=OBRA, env={**os.environ, "BASE_URL": "/en"})
    html = OBRA / "_build" / "html"
    shutil.copytree(OBRA / "datos", html / "datos")
    # el laboratorio carga el visualizador, el trujamán y lo que convierte lo que ve en la traza desde /en/datos/ (como el español)
    for f in ("widgets/traza-cpp.mjs", "widgets/trujaman.mjs"):
        shutil.copy(OBRA / f, html / "datos")
    shutil.copy(RAIZ / "lab" / "trujaman.cpp", html / "datos")
    # todo lo que piden los visualizadores y el laboratorio tiene que estar en la web
    pide = {(c.name, a) for c in (EN / "chapters").glob("*.md") for a in re.findall(r'"archivo":"([^"]+)"', c.read_text(encoding="utf-8"))}
    pide |= {("lab.md", x["archivo"]) for x in json.loads((EN / "datos" / "laboratorio.json").read_text(encoding="utf-8"))}
    # y lo que enlazan los capítulos en el repositorio
    rutas = {(c.name, a) for c in (EN / "chapters").glob("*.md")
             for a in re.findall(r"github\.com/achanesespigares/cpp-acinstitut/(?:blob|tree)/main/([^)#]+)", c.read_text(encoding="utf-8"))}
    rotos = [f"{c}: {a}" for c, a in sorted(pide) if not (html / a).exists()] + [f"{c}: {a}" for c, a in sorted(rutas) if not (RAIZ / a).exists()]
    if rotos:
        raise SystemExit("archivos que no están: " + ", ".join(rotos))


def monta_graba(solo):
    """La misma estructura que el repositorio, con los programas en inglés, para que las herramientas la lean tal cual."""
    shutil.rmtree(GRABA, ignore_errors=True)
    for d in ("capitulos", "programas", "comprobaciones", "herramientas", "datos/trazas"):
        (GRABA / d).mkdir(parents=True)
    si = lambda n: not solo or n[:2] in solo  # noqa: E731
    for c in (EN / "chapters").glob("[0-9]*.md"):
        if si(c.name):
            shutil.copy(c, GRABA / "capitulos")
    for h, cambios in CAMBIOS.items():
        t = (RAIZ / "herramientas" / h).read_text(encoding="utf-8")
        for a, b in cambios:
            if a not in t and h != "comprobar.py":
                raise SystemExit(f"herramientas/{h}: ya no está {a!r}")
            t = t.replace(a, b)
        (GRABA / "herramientas" / h).write_text(t, encoding="utf-8")
    (GRABA / "textos").symlink_to(RAIZ / "textos")
    for a, b in PROYECTOS.items():
        t, q = (RAIZ / "proyectos" / a).read_text(encoding="utf-8"), GRABA / "projects" / b
        q.parent.mkdir(parents=True, exist_ok=True)
        q.write_text((codigo.traduce if Path(a).suffix in (".c", ".cpp", ".h", ".rs") else codigo.ordenes)(t, a[:1] == "p" and "26" or "27"), encoding="utf-8")
    for p in (RAIZ / "comprobaciones").iterdir():
        if not si(p.name) or p.suffix == ".txt":
            continue
        t, q = p.read_text(encoding="utf-8"), GRABA / "comprobaciones" / p.name
        q.write_text(codigo.traduce(t, codigo.ambito(p)) if p.suffix == ".cpp" else codigo.ordenes(t, codigo.ambito(p)) if p.suffix == ".ordenes" else t, encoding="utf-8")


def graba(solo):
    monta_graba(solo)
    env = dict(os.environ)
    if rust := sorted(Path.home().glob(".rustup/toolchains/1.97.0-*/bin")):
        env["PATH"] = f"{rust[0]}:{env['PATH']}"
    corre(sys.executable, "herramientas/extraer.py", cwd=GRABA, env=env)
    for h in ("trazar", "comprobar"):
        r = subprocess.run([sys.executable, f"herramientas/{h}.py"], cwd=GRABA, env=env, capture_output=True, text=True)
        if r.returncode:
            raise SystemExit(f"{h}.py: {r.stdout[-1500:]}\n{r.stderr[-3000:]}")
        print(f"{h}: {len(r.stdout.splitlines())}", flush=True)
    del_original()
    if not solo:
        corre(sys.executable, "herramientas/laboratorio.py", cwd=GRABA, env=env)


def grabado(solo):
    """Dónde se guarda cada cosa que se acaba de grabar: {archivo de en/: archivo recién hecho}."""
    out = {EN / "datos" / "trazas" / p.name: p for p in sorted((GRABA / "datos" / "trazas").glob("*.json"))}
    out |= {EN / "checks" / en_ingles(p.name): p for p in sorted((GRABA / "comprobaciones").iterdir())}
    out |= {EN / "projects" / b: GRABA / "projects" / b for b in PROYECTOS.values()}
    return out if solo else out | {EN / "datos" / "laboratorio.json": GRABA / "datos" / "laboratorio.json"}


def del_original():
    """Aquí no hace falta tomar nada de la grabación en español. Grabado en español en este mismo contenedor, solo cambian ocho
    trazas (14-4, 20-4, 22-4, 23-2, 23-4, 23-5, 27-2 y 27-3), y solo en restos de memoria sin inicializar o en si una variable
    que aún no ha nacido se enseña ya en un paso. Ningún texto habla de esos valores."""


def coinciden(viejo, nuevo):
    """¿Dicen lo mismo, con las tolerancias de herramientas/coincide.py (tiempos y últimas cifras)?"""
    sys.path.insert(0, str(RAIZ / "herramientas"))
    import coincide as c
    a, b = viejo.read_bytes(), nuevo.read_bytes()
    if a == b:
        return True
    if viejo.suffix == ".json":
        return c.valores(json.loads(a), json.loads(b))
    return viejo.suffix == ".txt" and c.textos(*(c.sin_medidas(x.decode("utf-8")) for x in (a, b)))


if __name__ == "__main__":
    shutil.rmtree(OBRA, ignore_errors=True)
    OBRA.mkdir()
    if "--graba" in sys.argv or "--comprobar" in sys.argv:
        solo = [a for a in sys.argv[1:] if a[0] != "-"]
        graba(solo)
        nuevos = grabado(solo)
        cambian = [d for d, o in nuevos.items() if not d.exists() or not coinciden(d, o)]
        fijos = {EN / "datos" / "coleccion.json"}                          # lo que no se graba
        sobran = [] if solo else [p for d in ("datos", "checks", "projects") for p in (EN / d).rglob("*") if p.is_file() and p not in nuevos and p not in fijos]
        if "--graba" in sys.argv:
            for d in cambian:                                       # lo que no ha cambiado no se toca
                d.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy(nuevos[d], d)
            for p in sobran:
                p.unlink()
            print(f"{len(nuevos)} archivos grabados, {len(cambian)} nuevos o cambiados, {len(sobran)} quitados")
        elif cambian or sobran:
            raise SystemExit("no coincide con lo guardado: " + ", ".join(p.relative_to(EN).as_posix() for p in cambian + sobran))
        else:
            print(f"{len(nuevos)} archivos, iguales que los guardados")
        if solo:
            raise SystemExit
    if "--comprobar" not in sys.argv:
        monta()
    if "--web" in sys.argv:
        web()
