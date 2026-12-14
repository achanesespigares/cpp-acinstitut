"""Compara las paradas del trujamán con las trazas de gdb del libro: línea y pila (nombre corto y línea de cada marco)."""
import os
import json, sys, re, subprocess, pathlib, zlib, base64, os
R = pathlib.Path(__file__).resolve().parent.parent
# las trazas de gdb: las del libro, o las de $TRAZAS (las de lab/pruebas, que hace la integración continua)
T = pathlib.Path(os.environ.get('TRAZAS') or R / 'datos' / 'trazas')
sys.path.insert(0, str(R / 'herramientas'))
MARCA = re.compile(r"^// ── (\S+) ──")
def partes(texto):
    ls = texto.split("\n"); marcas = [(i, m.group(1)) for i, l in enumerate(ls) if (m := MARCA.match(l))]
    if not marcas: return None
    out = []
    for n, (i, nombre) in enumerate(marcas):
        j = marcas[n + 1][0] if n + 1 < len(marcas) else len(ls)
        cuerpo = ls[i + 1:j]
        while cuerpo and not cuerpo[-1].strip(): cuerpo.pop()
        out.append((nombre, i + 1, "\n".join(cuerpo) + "\n"))
    return out
def quita(t, p):
    # quita «, p<...>» de los argumentos de plantilla
    while True:
        i = t.find(', ' + p + '<')
        if i < 0: return t
        j = i + len(p) + 3; n = 1
        while n and j < len(t):
            n += {'<': 1, '>': -1}.get(t[j], 0); j += 1
        t = t[:i] + t[j:]
def limpio(t):
    t = t.replace("std::__cxx11::", "std::").replace("std::__1::", "std::")
    t = re.sub(r"std::basic_string<char, std::char_traits<char>, std::allocator<char> ?>", "std::string", t)
    t = re.sub(r"std::basic_string_view<char, std::char_traits<char> ?>", "std::string_view", t)
    for p in ("std::allocator", "std::default_delete", "std::less", "std::hash", "std::equal_to"): t = quita(t, p)
    return re.sub(r" \*( const)?$", "*", re.sub(r" &$", "&", re.sub(r"\s+>", ">", t).strip()))
def corto(n):
    n = re.sub(r"\[abi:\w+\]", "", n)
    if "lambda" in n or n.startswith("operator()"): return "la lambda"
    n = re.sub(r"std::formatter<(\w+), char>", r"std::formatter<\1>", n)
    if re.search(r"::operator\(\)", n): return limpio(re.sub(r"::operator\(\)(\(.*\))?( const)?$", "", n)) + "::operator()"
    return limpio(re.sub(r"\(.*\)( const)?$", "", n)) or n
def prepara(nombre, t, d):
    d.mkdir(parents=True, exist_ok=True)
    codigo = t['codigo']; tr = partes(codigo)
    if tr:
        arch = {n: desp for n, desp, _ in tr}
        for n, _, tx in tr: (d / n).write_text(tx)
    else:
        arch = {'programa.cpp': 0}; (d / 'programa.cpp').write_text(codigo)
    ls = codigo.split('\n')
    defecto = [str(i + 1) for i, l in enumerate(ls) if re.search(r"=\s*default", l)]
    clases = sorted(set(re.findall(r"\b(?:class|struct)\s+(\w+)", codigo)))
    op = R / 'programas' / (nombre + '.opciones')
    sin = json.loads(op.read_text()).get('sin_entrar', []) if op.exists() else []
    cfg = '#trujaman archivos=' + ';'.join(f'{k}:{v}' for k, v in arch.items())
    if sin: cfg += ' sin_entrar=' + ';'.join(sin)
    if defecto: cfg += ' default=' + ';'.join(defecto)
    if clases: cfg += ' clases=' + ';'.join(clases)
    return [k for k in arch if k.endswith('.cpp')], cfg
def sin_rebotes(ps, codigo):
    ls = codigo.split("\n")
    ini = next((i for i, l in enumerate(ls) if re.match(r"int main\(", l)), None)
    if ini is None: return ps
    fin = next((j + 1 for j in range(ini + 1, len(ls)) if ls[j].rstrip() == "}"), None)
    solo = lambda q: q is not None and len(q[1]) == 1 and q[1][0][0] == "main"
    out, quitado = [], False
    for i, p in enumerate(ps):
        sig = ps[i + 1] if i + 1 < len(ps) else None
        ant = out[-1] if out else None
        if solo(p) and p[0] == fin and solo(sig) and sig[0] < fin and solo(ant):
            quitado = True; continue
        if quitado and solo(ant) and solo(p) and ant[0] == p[0]:
            out[-1] = p; continue
        quitado = False
        out.append(p)
    return out
def corre(nombre):
    t = json.load(open(T / (nombre + '.json')))
    if not t['compilacion']['ok']: return None
    d = pathlib.Path(os.environ.get('TRUJAMAN_PRUEBAS', '/tmp/tj/p')) / nombre
    unis, cfg = prepara(nombre, t, d)
    r = subprocess.run(['g++-15', '-std=c++23', '-g', '-O0', '-fcf-protection=full', '-fstack-protector-strong', '-fstack-clash-protection', '-fPIE', '-pie'] + unis + [str(R / 'lab' / 'trujaman.cpp'), '-o', 'programa', '-pthread', '-Wl,--wrap=malloc,--wrap=free,--wrap=calloc,--wrap=realloc'], cwd=d, capture_output=True, text=True)
    if r.returncode: return 'no compila: ' + r.stderr[-500:]
    try:
        r = subprocess.run(['./programa'], cwd=d, input=(cfg + '\n' + (t.get('entrada') or '')).encode(), capture_output=True, timeout=120)
    except subprocess.TimeoutExpired:
        return 'tiempo'
    out = r.stdout.decode('utf-8', 'replace')
    i = out.find('#trujaman ')
    if i < 0: return f'sin salida rc={r.returncode} {out[-300:]!r} {r.stderr[-300:]!r}'
    j = json.loads(zlib.decompress(base64.b64decode(''.join(out[i:].split('\n', 1)[1].split())), -15))
    (d / 'tj.json').write_text(json.dumps(j))
    fn = {f['die']: corto(f['nombre']) for f in j['funciones']}
    # con hilos, también de quién es el paso, y dónde está y qué espera cada uno de los demás
    esp = lambda e: ((e or {}).get('tipo'), (e or {}).get('de'))
    mios = sin_rebotes([(p['linea'], [(fn.get(m['f'], '?'), m['linea']) for m in p['pila']],
                         (p.get('hilo', 1), esp(p.get('espera')), [(h['hilo'], [(fn.get(m['f'], '?'), m['linea']) for m in h['pila']], esp(h.get('espera')), bool(h.get('nuevo'))) for h in p.get('hilos', [])]))
                        for p in j['pasos']], t['codigo'])
    suyos = [(p['linea'], [(m['funcion'], m['linea']) for m in p['pila']],
              (p.get('hilo', 1), esp(p.get('espera')), [(h['hilo'], [(m['funcion'], m['linea']) for m in h['pila']], esp(h.get('espera')), bool(h.get('nuevo'))) for h in p.get('hilos', [])]))
             for p in t['pasos']]
    for k in range(max(len(mios), len(suyos))):
        a = mios[k] if k < len(mios) else None; b = suyos[k] if k < len(suyos) else None
        if a != b:
            return f'paso {k}/{len(suyos)} (yo {len(mios)}): yo {a} · gdb {b}' + (' · antes ' + str(suyos[k-1]) if k else '')
    if bool(j['fin'].get('interbloqueo')) != bool(t['fin'].get('interbloqueo')):
        return f"interbloqueo: yo {j['fin'].get('interbloqueo')} · gdb {t['fin'].get('interbloqueo')}"
    return 'igual'
if __name__ == '__main__':
    ns = sys.argv[1:] or sorted(p.stem for p in T.glob('*.json'))
    bien, malos = 0, []
    for n in ns:
        res = corre(n)
        if res is None: continue
        bien += res == 'igual'
        if res != 'igual': malos.append(n)
        print(n, res, flush=True)
    print('iguales', bien, '· distintos', len(malos), ' '.join(malos))
    sys.exit(1 if malos else 0)
