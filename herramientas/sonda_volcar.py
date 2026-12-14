import sys, json, pathlib, tempfile
sys.path.insert(0, "/home/claude/cpp-acinstitut/herramientas")
import sonda_prueba as sp
from concurrent.futures import ThreadPoolExecutor
noms = sys.argv[1:] or [p.stem for p in sorted((sp.RAIZ/"datos"/"trazas").glob("*.json"))]
def uno(n):
    d = json.loads((sp.RAIZ/"datos"/"trazas"/(n+".json")).read_text())
    if not d.get("pasos"): return n, "sin pasos"
    with tempfile.TemporaryDirectory() as t:
        s, e = sp.sonda(n, pathlib.Path(t))
    if s is None: return n, "error " + e[:200]
    pathlib.Path("/tmp/sonda_out/"+n+".txt").write_text(s)
    return n, len(s)
with ThreadPoolExecutor(2) as ex:
    for n, r in ex.map(uno, noms):
        if not isinstance(r, int): print(n, r)
