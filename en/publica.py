"""publica.py · deja la edición en inglés en _build/html/en sin parar nunca la web en español por ir atrasada.

    python3 en/publica.py            (lo llama el workflow, después de construir la web en español)

1. compara.py: si un capítulo no cuadra con el español, sale un aviso en GitHub y se sigue.
2. construye.py --web: si el inglés no se puede construir (por ejemplo, un visualizador tiene una frase nueva
   sin traducir), sale un aviso y se publica el inglés del último commit con el que sí se construye.
Solo se para si no hay ninguno: publicar entonces borraría /en de la web.
"""
import re, shutil, subprocess, sys, tempfile
from pathlib import Path

EN = Path(__file__).resolve().parent
RAIZ = EN.parent
SALIDA = RAIZ / "_build" / "html" / "en"


def git(*a, **k):
    return subprocess.run(["git", *a], cwd=RAIZ, capture_output=True, text=True, **k)


def aviso(titulo, texto):
    texto = texto.strip().replace("%", "%25").replace("\r", "").replace("\n", "%0A")
    print(f"::warning title={titulo}::{texto}", flush=True)


def construye(raiz):
    r = subprocess.run([sys.executable, raiz / "en" / "construye.py", "--web"], stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True)
    print(r.stdout, flush=True)
    web = raiz / "en" / "_obra" / "_build" / "html"
    if r.returncode or not (web / "index.html").exists():
        lineas = [l for l in r.stdout.split("Traceback")[0].strip().split("\n") if l.strip()]
        return "\n".join(lineas[-6:]) or "sin mensaje"
    # MyST apunta el lápiz «editar esta página» a en/_obra/, que no está en el repositorio: el capítulo está en en/
    for f in (x for x in web.rglob("*") if x.suffix in (".html", ".json")):
        texto = f.read_text(encoding="utf-8")
        nuevo = re.sub(r"(github\.com/[\w.-]+/[\w.-]+/(?:edit|blob)/[^/\"\\\\]+/en/)_obra/", r"\1", texto)
        if nuevo != texto:
            f.write_text(nuevo, encoding="utf-8")
    shutil.rmtree(SALIDA, ignore_errors=True)
    shutil.copytree(web, SALIDA)
    return None


r = subprocess.run([sys.executable, EN / "compara.py", "--completo"], capture_output=True, text=True)
print(r.stdout, r.stderr, flush=True)
if r.returncode:
    lineas = r.stdout.strip().split("\n")
    mal = [l for l in lineas if not l.startswith("✓")]
    aviso("El inglés va atrasado", "\n".join(mal) or r.stderr)

fallo = construye(RAIZ)
if fallo:
    aviso("El inglés no se construye con lo último", fallo + "\nSe publica el inglés de la última versión que sí se construye.")
    if git("rev-parse", "--is-shallow-repository").stdout.strip() == "true":
        git("fetch", "--unshallow", "--quiet", "origin", check=True)         # el workflow solo trae el último commit
    for c in git("rev-list", "--first-parent", "HEAD~1", "--", check=True).stdout.split():
        if git("cat-file", "-e", f"{c}:en/construye.py").returncode:
            continue
        with tempfile.TemporaryDirectory() as d:
            copia = Path(d) / "libro"
            git("worktree", "add", "--detach", str(copia), c, check=True)
            (copia / "node_modules").symlink_to(RAIZ / "node_modules")
            error = construye(copia)
            git("worktree", "remove", "--force", str(copia))
        if not error:
            aviso("Inglés publicado de una versión anterior", git("log", "-1", "--format=%h · %cs · %s", c).stdout)
            break
    else:
        raise SystemExit("No hay ninguna versión del inglés que se construya: se para para no borrar /en de la web.")
