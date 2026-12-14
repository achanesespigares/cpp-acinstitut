"""rastro_gdb.py · se ejecuta DENTRO de gdb (gdb -batch -x rastro_gdb.py) y traza un programa de C++.

Antes de cada línea del programa guarda:
  - la línea que se va a ejecutar,
  - la pila: un marco por cada función del programa en marcha, y en cada marco sus variables, con su
    tipo, su dirección, sus bytes y su valor. Una variable no sale hasta que nace, y queda marcada
    como muerta cuando termina su destructor,
  - el montón: los bloques que ha pedido el programa con new, y quién los señala,
  - lo que ha pasado desde el paso anterior: objetos que nacen o mueren, bloques pedidos o liberados,
  - lo que ha escrito el programa.

Lo lee todo de la memoria del programa de verdad: no calcula nada.

Variables de entorno: RASTRO_FUENTE, RASTRO_JSON, RASTRO_SALIDA, RASTRO_ENTRADA (opcional),
RASTRO_MAX (pasos como mucho), RASTRO_SIN_ENTRAR (lista JSON de funciones en las que no se entra)
y RASTRO_VER (1: cuenta por la consola lo que va viendo).
"""
import json
import math
import os
import re
import struct
import subprocess

import gdb


FUENTE = os.path.realpath(os.environ["RASTRO_FUENTE"])
# un programa de varios archivos: cada archivo con su desplazamiento dentro del listado que ve el lector
# (las líneas «// ── nombre ──» separan los archivos); sin la variable, un solo archivo y desplazamiento 0
ARCHIVOS = {os.path.realpath(k): v for k, v in json.loads(os.environ.get("RASTRO_ARCHIVOS") or "{}").items()} or {FUENTE: 0}


def comb(symtab, linea):
    """La línea de un archivo del programa, contada en el listado entero que ve el lector."""
    if not linea or symtab is None:
        return linea
    return linea + ARCHIVOS.get(symtab.fullname(), 0)
SALIDA = os.environ["RASTRO_SALIDA"]
ENTRADA = os.environ.get("RASTRO_ENTRADA") or "/dev/null"
MAX = int(os.environ.get("RASTRO_MAX", "1500"))
VER = os.environ.get("RASTRO_VER")
# funciones en las que no se entra (ya vistas en otro visualizador): cada llamada es un solo paso
SIN_ENTRAR = set(json.loads(os.environ.get("RASTRO_SIN_ENTRAR") or "[]"))

for orden in ("set pagination off", "set confirm off", "set width 0", "set print pretty off", "set print asm-demangle on",
              "set disable-randomization on", "set debuginfod enabled off", "set auto-load no", "set breakpoint pending off",
              "set debug-file-directory /nonexistent/mirar-y-ver-cpp", "unset environment"):
    gdb.execute(orden)


def ver(*a):
    if VER:
        print("··", *a, flush=True)


def inferior():
    return gdb.selected_inferior()


def vivo():
    return inferior().pid != 0


def lee(d, n):
    return b"" if n <= 0 else inferior().read_memory(d, n).tobytes()


def palabra(d):
    return int.from_bytes(lee(d, 8), "little")


def registro(n):
    return int(gdb.parse_and_eval(f"(unsigned long) ${n}"))


def hilos_vivos():
    """Los hilos del programa, por orden de nacimiento: el 1 es el de main."""
    return sorted((t for t in inferior().threads() if t.is_valid()), key=lambda t: t.num) if vivo() else []


def hilo(n):
    return next((t for t in hilos_vivos() if t.num == n), None)


def hilo_de_lwp(tid):
    return next((t.num for t in hilos_vivos() if t.ptid[1] == tid), 0)


def hilo_de_pthread(p):
    for t in hilos_vivos():
        try:
            if int.from_bytes(t.handle(), "little") == p:
                return t.num
        except (gdb.error, RuntimeError):
            pass
    return 0


def del_programa(sal):
    return sal is not None and sal.symtab is not None and sal.symtab.fullname() in ARCHIVOS


_lineas_fuente = None


def comparacion_por_defecto(nombre, linea):
    """Un operator==, operator<=>… pedido con «= default»: lo escribe el compilador y no se entra en él."""
    global _lineas_fuente
    if not nombre or not re.search(r"operator(==|!=|<=>|<=|>=|<|>)", nombre) or not linea:
        return False
    if _lineas_fuente is None:
        with open(FUENTE, encoding="utf-8") as fu:
            _lineas_fuente = fu.read().split("\n")
    return 0 < linea <= len(_lineas_fuente) and re.search(r"=\s*default", _lineas_fuente[linea - 1]) is not None


def formatter_propio(nombre):
    """std::formatter<T> escrito en el programa para una clase suya."""
    global _lineas_fuente
    m = re.match(r"std::formatter<(\w+)", nombre or "")
    if not m:
        return False
    if _lineas_fuente is None:
        with open(FUENTE, encoding="utf-8") as fu:
            _lineas_fuente = fu.read().split("\n")
    return re.search(r"\b(class|struct)\s+" + m.group(1) + r"\b", "\n".join(_lineas_fuente)) is not None


def en_por_defecto(fr):
    try:
        fn = fr.function()
    except gdb.error:
        return False
    return fn is not None and comparacion_por_defecto(fn.name, comb(fn.symtab, fn.line))


# ── el montón ───────────────────────────────────────────────────────────────────────────────────────
monton = {}        # dirección → {"dir", "tam", "vivo"}, en orden de llegada
eventos = []       # lo que ha pasado desde el último paso


def de_un_hilo():
    """¿Pide memoria la maquinaria de std::thread / std::jthread (el estado con lo que ejecutará el hilo)?"""
    f, k = gdb.newest_frame(), 0
    while f is not None and k < 24:
        try:
            if del_programa(f.find_sal()):
                return False
        except gdb.error:
            pass
        if re.search(r"std::(j?thread)::|std::stop_source|std::__stop", f.name() or ""):
            return True
        f, k = f.older(), k + 1
    return False


en_main = [False]
antes_de_main = {}   # dirección → tamaño: los bloques pedidos antes de main que siguen vivos


def bloques_de_las_globales():
    """Los bloques pedidos antes de main que señalan las globales (o otros de esos bloques)."""
    vistos, cola = [], []
    for s, _ in globales_del_programa():
        try:
            d, n = int(s.value().address), s.type.sizeof
        except (gdb.error, gdb.MemoryError):
            continue
        cola.append((d, n))
    while cola:
        d, n = cola.pop(0)
        bs = lee(d, n) if n <= 65536 else b""
        for i in range(0, len(bs) - 7, 8):
            x = int.from_bytes(bs[i:i + 8], "little")
            if x in antes_de_main and x not in vistos:
                vistos.append(x)
                cola.append((x, antes_de_main[x]))
    return sorted(vistos)


class Vigia(gdb.Breakpoint):
    def __init__(self):
        super().__init__("rastro_evento", internal=True)

    def stop(self):
        tipo, d, tam = registro("rdi") & 0xFFFFFFFF, registro("rsi"), registro("rdx")
        if not en_main[0]:
            # antes de main: lo que piden los constructores de las globales (y la biblioteca, que no se enseña)
            if tipo == 1:
                antes_de_main[d] = tam
            else:
                antes_de_main.pop(d, None)
            return False
        if tipo == 1 and de_un_hilo():
            return False   # lo que guarda std::thread para arrancar el hilo es cosa de la biblioteca
        if tipo == 1:
            monton[d] = {"dir": d, "tam": tam, "vivo": True}
            eventos.append({"tipo": "pide", "dir": d, "tam": tam})
        elif d in monton:
            monton[d]["vivo"] = False
            eventos.append({"tipo": "libera", "dir": d})
        return False


# ── las excepciones: dónde se lanzan y dónde se recogen ─────────────────────────────────────────────
en_vuelo = []      # las excepciones lanzadas que nadie ha recogido todavía


def desenreda(n):
    try:
        return subprocess.run(["c++filt", "-t", n], capture_output=True, text=True, timeout=5).stdout.strip() or n
    except (OSError, subprocess.SubprocessError):
        return n


def cadena_c(d, maximo=200):
    try:
        b = lee(d, maximo)
    except (gdb.error, gdb.MemoryError):
        return None
    return b.split(b"\0")[0].decode("utf-8", "replace")


class Lanza(gdb.Breakpoint):
    """__cxa_throw(objeto, type_info, destructor): alguien lanza una excepción."""
    def __init__(self):
        super().__init__("__cxa_throw", internal=True)

    def stop(self):
        obj, ti = registro("rdi"), registro("rsi")
        nombre = cadena_c(palabra(ti + 8)) or "?"
        clase = limpio(desenreda(nombre.lstrip("*")))
        ev = {"tipo": "lanza", "clase": clase, "dir": obj}
        # las de la biblioteca (runtime_error, logic_error…) guardan el mensaje en una cadena con su
        # cabecera delante: longitud, capacidad y cuenta, y después el texto
        m = palabra(obj + 8)
        b = next((x for x in monton.values() if x["vivo"] and x["dir"] <= m - 24 and m < x["dir"] + x["tam"]), None)
        if b is not None:
            k = palabra(m - 24)
            if 0 <= k < 4096 and lee(m + k, 1) == b"\0":
                ev["que"] = lee(m, k).decode("utf-8", "replace")
                b["excepcion"], b["mensaje"] = clase, ev["que"]
        f = gdb.newest_frame()
        while f is not None:
            try:
                sal = f.find_sal()
            except gdb.error:
                break
            if del_programa(sal) and f.function() is not None:
                ev["linea"], ev["funcion"] = comb(sal.symtab, sal.line), nombre_de(f)
                break
            f = f.older()
        # el objeto lanzado, si es de una clase del programa
        if not clase.startswith("std::"):
            try:
                tt = gdb.lookup_type(clase)
                if tt.strip_typedefs().code == gdb.TYPE_CODE_STRUCT:
                    ev["objeto"] = valor(gdb.Value(obj).cast(tt.pointer()).dereference(), 1)
            except (gdb.error, gdb.MemoryError):
                pass
        en_vuelo.append(ev)
        eventos.append(ev)
        return False


class Recoge(gdb.Breakpoint):
    """__cxa_begin_catch: un catch recoge la excepción. Aquí se para, para enseñar la llegada."""
    def __init__(self):
        super().__init__("__cxa_begin_catch", internal=True)

    def stop(self):
        if not en_vuelo:
            return False
        ev = en_vuelo.pop()
        eventos.append({"tipo": "recoge", "clase": ev["clase"], "dir": ev["dir"]})
        return True


# ── nacer y morir: las llamadas a constructores y destructores que hace el programa ─────────────────
muertos = set()    # (marco, dirección) de los objetos cuyo destructor ya ha terminado
pendiente = {}     # (dirección de vuelta, pila) → (qué, clase, dirección del objeto, marco)


class AntesDe(gdb.Breakpoint):
    """En la instrucción que llama: rdi es la dirección del objeto."""
    def __init__(self, donde, vuelta, que, clase, esp=None):
        super().__init__(f"*{donde}", internal=True)
        self.vuelta, self.que, self.clase, self.esp = vuelta, que, clase, esp

    def stop(self):
        pendiente.setdefault(self.vuelta, []).append((self.que, self.clase, registro("rdi"), registro("rbp"), registro("rsp"), self.esp, registro("rsi") if self.esp else None))
        return False


class DespuesDe(gdb.Breakpoint):
    def __init__(self, donde):
        super().__init__(f"*{donde}", internal=True)
        self.donde = donde

    def stop(self):
        xs = pendiente.get(self.donde, [])
        if xs and xs[-1][3] == registro("rbp"):
            que, clase, d, marco, _, esp, desde = xs.pop()
            if que == "muere":
                muertos.add((marco, d))
            else:
                muertos.discard((marco, d))
            ev = {"tipo": que, "clase": clase, "dir": d}
            if esp and que == "nace":
                ev.update(especial=esp, desde=desde)
            eventos.append(ev)
        return False


def partes_de(nombre):
    """«std::vector<int, A>::~vector()» → («std::vector<int, A>», «~vector»)."""
    n = re.sub(r"\(.*$", "", re.sub(r"\[abi:\w+\]", "", nombre)) if not nombre.startswith("(") else nombre
    nivel, corte = 0, -1
    for i, c in enumerate(n):
        nivel += c == "<"
        nivel -= c == ">"
        if nivel == 0 and n[i:i + 2] == "::":
            corte = i
    return (n[:corte], n[corte + 2:]) if corte >= 0 else ("", n)


def vigila_vidas(funciones):
    arq = gdb.selected_frame().architecture()
    puestos = set()
    for f in funciones:
        b = gdb.block_for_pc(int(f.value().address))
        while b is not None and b.function is None:
            b = b.superblock
        if b is None:
            continue
        ins = arq.disassemble(b.start, b.end - 1)
        for i, x in enumerate(ins[:-1]):
            m = re.match(r"call\s+(?:0x[0-9a-f]+\s+)?<(.+)>$", x["asm"])
            if not m:
                continue
            nombre = re.sub(r"@plt$", "", m.group(1))
            clase, metodo = partes_de(nombre)
            base_ = re.sub(r"<.*>", "", clase).split("::")[-1]
            que = "muere" if metodo.startswith("~") else "nace" if base_ and re.sub(r"<.*>", "", metodo) == base_ else None
            if not que or base_ in ("allocator", "new_allocator", "basic_format_string", "initializer_list"):
                continue
            v = ins[i + 1]["addr"]
            if x["addr"] not in puestos:
                puestos.add(x["addr"])
                AntesDe(x["addr"], v, que, limpio(clase), especial_de(nombre) if que == "nace" else None)
                DespuesDe(v)


# ── los tipos, como los escribiría una persona ──────────────────────────────────────────────────────
def quita(t, plantilla):
    """Quita el último argumento de una plantilla cuando es el de siempre: «vector<int, allocator<int> >»."""
    i = 0
    while True:
        m = re.compile(r",\s*" + plantilla + "<").search(t, i)
        if not m:
            return t
        nivel, j = 1, m.end()
        while j < len(t) and nivel:
            nivel += t[j] == "<"
            nivel -= t[j] == ">"
            j += 1
        while j < len(t) and t[j] in " *&":
            j += 1
        t = t[:m.start()] + t[j:]
        i = m.start()


def limpio(t):
    t = t.replace("std::__cxx11::", "std::").replace("std::__1::", "std::")
    t = re.sub(r"std::basic_string<char, std::char_traits<char>, std::allocator<char> ?>", "std::string", t)
    t = re.sub(r"std::basic_string_view<char, std::char_traits<char> ?>", "std::string_view", t)
    for p in ("std::allocator", "std::default_delete", "std::less", "std::hash", "std::equal_to"):
        t = quita(t, p)
    return re.sub(r" \*( const)?$", "*", re.sub(r" &$", "&", re.sub(r"\s+>", ">", t).strip()))


def base(tipo):
    return tipo.strip_typedefs().unqualified()


# ── los valores, leídos de la memoria ───────────────────────────────────────────────────────────────
def decimal(x, tam):
    if not math.isfinite(x):
        return repr(x)
    if tam == 4:
        objetivo = struct.pack("<f", x)
        for cifras in range(1, 18):
            y = float(f"{x:.{cifras}g}")
            if struct.pack("<f", y) == objetivo:
                return repr(y)
    return repr(x)


def entero(v):
    """El valor de un campo interno de la biblioteca, por su ruta."""
    return int(v.cast(gdb.lookup_type("unsigned long")))


PILA_SP = [None]   # el tope de la pila en el paso que se pinta


def vivo_en(d):
    """¿Es de alguien la dirección d? En la pila, si está por encima del tope; en el montón, si su bloque vive."""
    sp = PILA_SP[0]
    if sp is not None and abs(d - sp) < (8 << 20):
        return d >= sp
    for b in monton.values():
        if b["dir"] <= d < b["dir"] + max(b["tam"], 1):
            return b["vivo"]
    return True


def valor(v, hondo=0):
    """Un dato de la memoria: su tipo, dónde está, sus bytes y lo que vale."""
    t0 = v.type
    t = base(t0)
    n = limpio(str(t0.strip_typedefs()))
    # los enteros de tamaño fijo, con su nombre: std::uint8_t y no unsigned char
    alias = re.search(r"\b(u?int(?:8|16|32|64)_t|size_t)$", str(t0))
    if alias:
        n = "std::" + alias.group(1)
    dir_ = int(v.address) if v.address is not None else None
    out = {"tipo": n, "dir": dir_, "tam": t.sizeof}
    if t.code in (gdb.TYPE_CODE_REF, gdb.TYPE_CODE_RVALUE_REF) and "tuple_element<" in n:
        # un enlace estructurado sobre una pareja: «const std::string&», no «std::tuple_element<0, …>::type const&»
        dentro_ = t.target().strip_typedefs()
        out["tipo"] = n = ("const " if dentro_.const() == dentro_ or " const" in str(t.target()) else "") + limpio(str(dentro_.unqualified())) + "&"
    if t.code in (gdb.TYPE_CODE_REF, gdb.TYPE_CODE_RVALUE_REF):
        out.update(clase="ref", tam=8, ptr=int(v.referenced_value().address), dir=None)
        if not vivo_en(out["ptr"]):
            out["colgada"] = True   # lo que señala ya no es de nadie: leerlo daría basura distinta en cada máquina
        elif hondo < 2:
            out["vale"] = valor(v.referenced_value(), 2)
        return out
    sin_cv = t.strip_typedefs().unqualified()
    if str(sin_cv).startswith("__gnu_cxx::__normal_iterator<"):
        # un iterador de vector o de string es un puntero con otro nombre: se enseña como tal
        el, cont = sin_cv.template_argument(0).target(), limpio(str(sin_cv.template_argument(1)))
        out.update(clase="puntero", ptr=int(v["_M_current"]), iterador=True, bytes=lee(dir_, 8).hex() if dir_ is not None else "",
                   tipo=("const " if str(t0).startswith("const ") else "") + cont + ("::const_iterator" if el == el.const() else "::iterator"))
        return out
    if dir_ is not None and t.sizeof <= 4096:
        out["bytes"] = lee(dir_, t.sizeof).hex()
    nt = limpio(str(t))
    if t.code == gdb.TYPE_CODE_BOOL:
        out.update(clase="bool", valor="true" if int(v) else "false")
    elif t.code == gdb.TYPE_CODE_CHAR or (t.code == gdb.TYPE_CODE_INT and nt == "char"):
        c = int(v) & 0xFF
        out.update(clase="char", valor=chr(c) if 32 <= c < 127 else f"\\x{c:02x}")
    elif t.code in (gdb.TYPE_CODE_INT, gdb.TYPE_CODE_ENUM):
        out.update(clase="entero", valor=str(v) if t.code == gdb.TYPE_CODE_ENUM else str(int(v)))
    elif t.code == gdb.TYPE_CODE_FLT:
        out.update(clase="real", valor=decimal(float(v), t.sizeof))
    elif t.code == gdb.TYPE_CODE_PTR:
        out.update(clase="puntero", ptr=int(v))
        if t.target().code == gdb.TYPE_CODE_FUNC:
            s = gdb.block_for_pc(int(v)) if int(v) else None
            out.update(clase="funcion", valor=s.function.name if s and s.function else hex(int(v)))
        elif limpio(str(base(t.target()))) == "char" and int(v):
            try:
                out["cadena"] = v.string("utf-8", errors="replace", length=-1)[:80]
            except (gdb.error, gdb.MemoryError):
                pass
    elif t.code == gdb.TYPE_CODE_ARRAY:
        desde, hasta = t.range()
        xs = [valor(v[i], hondo + 1) for i in range(desde, min(hasta, desde + 63) + 1)]
        out.update(clase="array", elementos=xs)
        if limpio(str(base(t.target()))) == "char":
            out["texto"] = lee(dir_, t.sizeof).split(b"\0")[0].decode("utf-8", "replace")
    elif t.code in (gdb.TYPE_CODE_STRUCT, gdb.TYPE_CODE_UNION):
        hechos_bytes[0] = None
        hechos_bytes[1] = None
        out.update(de_clase(v, t, nt, dir_, hondo))
        if nt == "std::string" and hechos_bytes[0] is not None:
            out["bytes"] = hechos_bytes[0]
        if out.get("clase") in ("opcional", "variante") and hechos_bytes[1] is not None:
            out["bytes"] = hechos_bytes[1]
        # un objeto lleva dentro los bytes ya limpios de sus campos (sus string, por ejemplo)
        if out.get("bytes") and out.get("campos") and dir_ is not None:
            crudo = bytearray.fromhex(out["bytes"])
            # el relleno entre campos no es de nadie: basura que cambia entre máquinas; va a cero
            if all("desp" in c for c in out["campos"]):
                limpio_ = bytearray(len(crudo))
                for c in out["campos"]:
                    trozo = bytes.fromhex(c["bytes"]) if c.get("bytes") else (c["ptr"].to_bytes(8, "little") if c.get("clase") == "ref" else crudo[c["desp"]:c["desp"] + c.get("tam", 0)])
                    limpio_[c["desp"]:c["desp"] + len(trozo)] = trozo
                crudo = limpio_
            for c in out["campos"]:
                if c.get("bytes") and c.get("dir") is not None and 0 <= c["dir"] - dir_ < len(crudo):
                    trozo = bytes.fromhex(c["bytes"])
                    crudo[c["dir"] - dir_:c["dir"] - dir_ + len(trozo)] = trozo
            out["bytes"] = crudo.hex()
        out["tipo"] = n
        # un objeto por dentro de la biblioteca (el contexto de std::format…) se ve cerrado: sus bytes son
        # punteros y relleno que cambian entre máquinas
        if out.get("clase") == "objeto" and ("{...}" in n or "lambda" in n):
            # una lambda: el compilador escribe una clase sin nombre, con un campo por cada captura (__minimo)
            out["tipo"], out["lambda"] = "lambda", True
            for c in out["campos"]:
                c["nombre"] = re.sub(r"^__", "", c["nombre"])
        if out.get("clase") in ("opcional", "variante"):
            # el programa escribió std::size_t; gdb lo da ya traducido
            out["tipo"] = re.sub(r"\bunsigned long\b", "std::size_t", n)
        if out.get("clase") == "mapa":
            out.pop("bytes", None)
        if out.get("clase") in ("otro", "cerrojo", "hilo", "guarda") and n.startswith("std::"):
            out.pop("bytes", None)
    else:
        out.update(clase="otro", valor=str(v)[:60])
    return out


hechos_bytes = [None, None]   # de_clase deja aquí los bytes limpios de un string


EXCEPCIONES = re.compile(r"std::(runtime_error|logic_error|invalid_argument|out_of_range|length_error|domain_error|range_error|overflow_error|underflow_error)$")


def de_clase(v, t, nt, dir_, hondo):
    if nt == "std::string":
        p, k = int(v["_M_dataplus"]["_M_p"]), int(v["_M_string_length"])
        local = p == dir_ + 16
        # lo que queda en la reserva detrás del texto (o detrás de la capacidad) es basura de la pila: cambia de
        # una ejecución a otra, así que se enseña a cero
        if dir_ is not None and t.sizeof == 32:
            crudo = bytearray(lee(dir_, 32))
            desde = 16 + k + 1 if local and 0 <= k < 16 else 24
            crudo[desde:] = bytes(32 - desde)
            hechos_bytes[0] = crudo.hex()
        return {"clase": "string", "ptr": p, "len": k, "cap": 15 if local else int(v["_M_allocated_capacity"]), "local": local,
                "texto": lee(p, min(k, 400)).decode("utf-8", "replace") if 0 <= k < 10 ** 6 and (local or vivo_en(p)) else "",
                **({} if local or vivo_en(p) else {"liberado": True})}
    if nt == "std::string_view":
        p, k = int(v["_M_str"]), int(v["_M_len"])
        if not vivo_en(p):
            return {"clase": "vista", "ptr": p, "len": k, "texto": "", "liberado": True}
        return {"clase": "vista", "ptr": p, "len": k, "texto": lee(p, min(k, 400)).decode("utf-8", "replace")}
    if nt.startswith("std::vector<") and not nt.startswith("std::vector<bool"):
        i = v["_M_impl"]
        a, b, c = int(i["_M_start"]), int(i["_M_finish"]), int(i["_M_end_of_storage"])
        tt = t.template_argument(0)
        k = (b - a) // tt.sizeof
        xs = [valor(gdb.Value(a + j * tt.sizeof).cast(tt.pointer()).dereference(), hondo + 1) for j in range(min(k, 64))]
        return {"clase": "vector", "ptr": a, "len": k, "cap": (c - a) // tt.sizeof, "elementos": xs, "tam_el": tt.sizeof}
    if nt.startswith("std::unique_ptr<"):
        return {"clase": "dueno", "ptr": palabra(dir_)}
    if nt.startswith("std::shared_ptr<"):
        pi = int(v["_M_refcount"]["_M_pi"])
        return {"clase": "compartido", "ptr": int(v["_M_ptr"]), "cuenta": int(v["_M_refcount"]["_M_pi"]["_M_use_count"]) if pi else 0, "control": pi}
    if nt.startswith("std::weak_ptr<"):
        # mira sin ser dueño: cuenta es la de los dueños (0: el objeto ya no existe, ha caducado)
        pi = int(v["_M_refcount"]["_M_pi"])
        return {"clase": "debil", "ptr": int(v["_M_ptr"]), "cuenta": int(v["_M_refcount"]["_M_pi"]["_M_use_count"]) if pi else 0, "control": pi}
    if nt.startswith("std::array<"):
        xs = valor(v["_M_elems"], hondo + 1) if t.sizeof > 1 else {"elementos": []}
        return {"clase": "array", "elementos": xs["elementos"]}
    if re.match(r"std::(unordered_)?(map|set|multimap|multiset)<", nt):
        return mapa(v, t, nt, dir_, hondo)
    if nt.startswith("std::optional<"):
        return opcional(v, t, dir_, hondo)
    if nt.startswith("std::variant<"):
        return variante(v, t, dir_, hondo)
    if nt == "std::source_location":
        # un puntero a lo que el compilador apuntó al llamar: archivo, función, línea y columna
        imp = v["_M_impl"]
        if int(imp) == 0:
            return {"clase": "otro", "valor": "vacío"}
        imp = imp.dereference()
        return {"clase": "otro", "valor": "línea " + str(int(imp["_M_line"])) + ", en " + imp["_M_function_name"].string()}
    if nt == "std::mutex":
        # un pthread_mutex_t: __lock (0: libre) en +0 y __owner (el número del hilo del sistema) en +8
        cerrado, dueno = int.from_bytes(lee(dir_, 4), "little"), int.from_bytes(lee(dir_ + 8, 4), "little")
        return {"clase": "cerrojo", "cogido": cerrado != 0, "de": hilo_de_lwp(dueno) if cerrado else 0}
    if re.match(r"std::(j?thread)$", nt):
        p = int(v["_M_thread"]["_M_id"]["_M_thread"]) if nt == "std::jthread" else int(v["_M_id"]["_M_thread"])
        return {"clase": "hilo", "hilo": hilo_de_pthread(p) if p else 0, "unido": p == 0}
    if re.match(r"std::(lock_guard|scoped_lock|unique_lock)<std::mutex>$", nt):
        try:
            return {"clase": "guarda", "ptr": int(v["_M_device"]) if v["_M_device"].type.code == gdb.TYPE_CODE_PTR else int(v["_M_device"].address)}
        except gdb.error:
            pass
    if re.match(r"std::atomic<(int|long|unsigned int|unsigned long|bool)>$", nt):
        x = valor(v["_M_i"] if "bool" not in nt else v["_M_base"]["_M_i"], hondo + 1)
        return {"clase": x["clase"], "valor": x["valor"], "atomico": True}
    if EXCEPCIONES.match(nt) and dir_ is not None:
        # las excepciones de la biblioteca guardan el mensaje en el montón, con una cabecera delante
        # (longitud, capacidad y cuenta): ptr es el principio del bloque
        m = palabra(dir_ + 8)
        k = palabra(m - 24) if m > 24 else -1
        if 0 <= k < 4096 and vivo_en(m - 24):
            # (sin la definición de la clase en el programa, gdb le da tamaño 0: son dos punteros, el vptr y el mensaje)
            out = {"clase": "excepcion", "ptr": m - 24, "mensaje": lee(m, k).decode("utf-8", "replace")}
            if not t.sizeof:
                out.update(tam=16, bytes=lee(dir_, 16).hex())
            return out
    if nt.startswith("std::"):
        return {"clase": "otro", "valor": "…"}
    campos = []
    for f in t.fields():
        if f.name is None or not hasattr(f, "bitpos") or f.artificial:
            continue
        if f.is_base_class:
            for c in valor(v[f], hondo + 1).get("campos", []):
                campos.append(c)
            continue
        try:
            x = valor(v[f], hondo + 1)
        except TypeError:
            # una lambda es una clase sin nombre: gdb no acepta el campo, pero sí su nombre
            x = valor(v[f.name], hondo + 1)
        x["nombre"], x["desp"] = f.name, f.bitpos // 8
        campos.append(x)
    return {"clase": "objeto", "campos": campos}


def mapa(v, t, nt, dir_, hondo):
    """map y set son un árbol (rojo-negro) de nodos en el montón; unordered_map y unordered_set, una lista
    de nodos más un array de cubetas. Cada nodo: su dirección (la de su bloque) y lo que guarda."""
    desordenado = nt.startswith("std::unordered_")
    clase_m = re.match(r"std::((?:unordered_)?(?:multi)?(?:map|set))<", nt).group(1)
    es_set = clase_m.endswith("set")
    dentro = v["_M_h"] if desordenado else v["_M_t"]
    vt = dentro.type.strip_typedefs().template_argument(1)
    nodos = []

    def nodo(d, desp):
        x = gdb.Value(d + desp).cast(vt.pointer()).dereference()
        if es_set:
            return {"dir": d, "clave": valor(x, hondo + 1)}
        return {"dir": d, "clave": valor(x["first"], hondo + 1), "valor": valor(x["second"], hondo + 1)}

    out = {"clase": "mapa", "de": clase_m}
    if not desordenado:
        cab = dentro["_M_impl"]["_M_header"]
        n = int(dentro["_M_impl"]["_M_node_count"])

        def en_orden(d, k=0):
            if not d or k > 64 or len(nodos) >= 64:
                return
            izq, der = palabra(d + 16), palabra(d + 24)
            en_orden(izq, k + 1)
            x = nodo(d, 32)
            x["izq"], x["der"] = izq, der
            x["rojo"] = int.from_bytes(lee(d, 4), "little") == 0
            nodos.append(x)
            en_orden(der, k + 1)

        raiz = int(cab["_M_parent"])
        en_orden(raiz)
        out.update(len=n, raiz=raiz)
    else:
        n = int(dentro["_M_element_count"])
        cub, nc = int(dentro["_M_buckets"]), int(dentro["_M_bucket_count"])
        # la cubeta i guarda la dirección del nodo de ANTES del primero de la cubeta: se recorre la lista
        # y cada nodo es de la última cubeta que empezó
        primero = {}
        for i in range(min(nc, 512)):
            pre = palabra(cub + 8 * i)
            if pre:
                primero[palabra(pre)] = i
        d, i = palabra(int(dentro["_M_before_begin"].address)), None
        while d and len(nodos) < 64:
            i = primero.get(d, i)
            x = nodo(d, 8)
            x["cubeta"], x["sig"] = i, palabra(d)
            nodos.append(x)
            d = palabra(d)
        out.update(len=n, cubetas=nc, ptr=cub if cub != int(dentro["_M_single_bucket"].address) else 0)
    out["nodos"] = nodos
    return out


def opcional(v, t, dir_, hondo):
    """std::optional<T>: o vacío o con un T dentro. Si está vacío, los bytes del T son basura: van a cero."""
    p = v["_M_payload"]
    tiene = bool(int(p["_M_engaged"]))
    out = {"clase": "opcional", "tiene": tiene, "dentro": None}
    crudo = bytearray(t.sizeof)
    tt = t.template_argument(0)
    if tiene:
        x = valor(p["_M_payload"]["_M_value"], hondo + 1)
        out["dentro"] = x
        if x.get("bytes"):
            b = bytes.fromhex(x["bytes"])
            crudo[0:len(b)] = b
    if dir_ is not None:
        de = int(p["_M_engaged"].address) - dir_
        if 0 <= de < len(crudo):
            crudo[de] = 1 if tiene else 0
        out["desp_marca"] = de
    out["tam_dentro"] = tt.sizeof
    hechos_bytes[1] = crudo.hex()
    return out


def variante(v, t, dir_, hondo):
    """std::variant<A, B…>: uno solo de los tipos vive dentro; el índice dice cuál."""
    i = int(v["_M_index"])
    n = 0
    while True:
        try:
            t.template_argument(n)
            n += 1
        except (RuntimeError, gdb.error):
            break
    tipos = [limpio(str(t.template_argument(k))) for k in range(n)]
    out = {"clase": "variante", "indice": i, "tipos": tipos, "dentro": None}
    crudo = bytearray(t.sizeof)
    if 0 <= i < n and dir_ is not None:
        tt = t.template_argument(i)
        x = valor(gdb.Value(dir_).cast(tt.pointer()).dereference(), hondo + 1)
        out["dentro"] = x
        if x.get("bytes"):
            b = bytes.fromhex(x["bytes"])
            crudo[0:len(b)] = b
    if dir_ is not None:
        de = int(v["_M_index"].address) - dir_
        if 0 <= de < len(crudo):
            crudo[de] = i & 0xff
        out["desp_marca"] = de
    hechos_bytes[1] = crudo.hex()
    return out


# ── las funciones del programa y sus marcos ─────────────────────────────────────────────────────────
def unidades():
    """Las tablas de símbolos de cada .cpp del programa (con varios archivos, una por unidad)."""
    out = [gdb.selected_frame().find_sal().symtab]
    for ruta in ARCHIVOS:
        if not ruta.endswith(".cpp") or ruta == out[0].fullname():
            continue
        for n in range(1, 500):
            try:
                sals = gdb.decode_line(f"{ruta}:{n}")[1]
            except gdb.error:
                continue
            if sals and sals[0].symtab is not None:
                out.append(sals[0].symtab)
                break
    return out


def funciones_del_programa():
    out, vistas = [], set()
    for st in unidades():
        for b in (st.global_block(), st.static_block()):
            for s in b:
                if s.is_function and s.symtab is not None and s.symtab.fullname() in ARCHIVOS and (not re.match(r"(std|__gnu_cxx)::", s.name) or formatter_propio(s.name)) and (s.name, s.line) not in vistas and not comparacion_por_defecto(s.name, comb(s.symtab, s.line)):
                    vistas.add((s.name, s.line))
                    out.append(s)
        # las lambdas no están en esos bloques: se buscan por las líneas del programa
        try:
            for x in st.linetable():
                b = gdb.block_for_pc(x.pc)
                while b is not None and b.function is None:
                    b = b.superblock
                s = b.function if b is not None else None
                # gdb da a las lambdas la línea 0: dos lambdas distintas se distinguen por dónde empieza su código
                if s is not None and (s.name or "").startswith("operator()") and s.symtab is not None and s.symtab.fullname() in ARCHIVOS and (s.name, b.start) not in vistas:
                    vistas.add((s.name, b.start))
                    out.append(s)
        except (RuntimeError, gdb.error):
            pass
    return out


_globales = []


def globales_del_programa():
    """Las variables globales del programa y las static de sus funciones: (símbolo, función o None)."""
    if _globales:
        return _globales[0]
    out, vistas = [], set()
    for st in unidades():
        for b in (st.global_block(), st.static_block()):
            for s in b:
                if s.is_variable and s.addr_class == gdb.SYMBOL_LOC_STATIC and s.symtab is not None and s.symtab.fullname() in ARCHIVOS and not s.name.startswith("_") and "__" not in s.name and s.name not in vistas:
                    vistas.add(s.name)
                    out.append((s, None))
        # las static de las funciones, dentro de sus bloques: se buscan por las líneas del programa
        try:
            for x in st.linetable():
                b = gdb.block_for_pc(x.pc)
                while b is not None and b.function is None:
                    for s in b:
                        if s.is_variable and s.addr_class == gdb.SYMBOL_LOC_STATIC and (s.name, s.line) not in vistas and not s.name.startswith("_"):
                            vistas.add((s.name, s.line))
                            out.append((s, None))
                    b = b.superblock
                if b is not None:
                    for s in b:
                        if s.is_variable and s.addr_class == gdb.SYMBOL_LOC_STATIC and (s.name, s.line) not in vistas and not s.name.startswith("_"):
                            vistas.add((s.name, s.line))
                            out.append((s, nombre_funcion(b.function)))
        except (RuntimeError, gdb.error):
            pass
    out.sort(key=lambda x: (x[1] is not None, comb(x[0].symtab, x[0].line)))
    _globales.append(out)
    return out


def nombre_funcion(f):
    n = re.sub(r"\[abi:\w+\]", "", f.name or "")
    return re.sub(r"\(.*$", "", n)


def globales():
    out = []
    for s, de in globales_del_programa():
        try:
            v = valor(s.value())
        except (gdb.error, gdb.MemoryError):
            continue
        v.update(nombre=s.name, linea=comb(s.symtab, s.line), argumento=False)
        if de:
            v["de"] = de
        out.append(v)
    return out


llamadas = {}      # marco → cuántas llamadas han empezado en él: dos llamadas seguidas en el mismo sitio son dos


class Entrada(gdb.Breakpoint):
    """Una parada en cada función del programa, también en las que llama la biblioteca."""
    def __init__(self, f):
        super().__init__(f"*{self.sitio(f)}", internal=True)

    @staticmethod
    def sitio(f):
        # donde empieza la primera línea, después de preparar el marco: ahí los argumentos ya están en su sitio
        d = int(f.value().address)
        arq = gdb.selected_frame().architecture()
        fin = gdb.find_pc_line(d).last
        return (fin + 1) if fin else d

    def stop(self):
        # una llamada nueva: sus variables vuelven a estar sin nacer, aunque el marco caiga en la misma dirección
        try:
            marco = int(gdb.newest_frame().read_register("rbp"))
            llamadas[marco] = llamadas.get(marco, 0) + 1
            for k in [k for k in nacidas if k[0] == marco]:
                del nacidas[k]
            visitadas.pop(marco, None)
        except (gdb.error, RuntimeError):
            pass
        return True


devuelto = []


class AlVolver(gdb.FinishBreakpoint):
    def __init__(self, marco, nombre):
        super().__init__(marco, internal=True)
        self.nombre = nombre

    def stop(self):
        r = {"funcion": self.nombre}
        try:
            if self.return_value is not None:
                x = valor(self.return_value)
                if x["clase"] in ("entero", "real", "bool", "char"):
                    r["valor"] = x
        except (gdb.error, gdb.MemoryError):
            pass
        devuelto.append(r)
        return False

    def out_of_scope(self):
        pass


ultimo_valor = {}  # (marco, dir, nombre) → su último valor en vida
nacidas = {}       # (marco, nombre, línea) → True: ya se ha pasado por su declaración
visitadas = {}     # marco → líneas en las que se ha parado esta llamada


def llave_final(b):
    """La última línea de la función del bloque b: la de su llave final."""
    try:
        sal = gdb.find_pc_line(b.end - 1)
        return comb(sal.symtab, sal.line)
    except (AttributeError, RuntimeError, gdb.error):
        return None


def con_codigo(s):
    """Si la línea de la declaración tiene código: si no lo tiene (int x;), la flecha nunca se para en ella."""
    try:
        return s.symtab.linetable().has_line(s.line)
    except (AttributeError, RuntimeError, gdb.error):
        return False


def sin_restricciones(n):
    """El c++filt de binutils 2.42 no entiende los parámetros con concepto (C++20, «Tk» en el nombre
    decorado): se quita cada «Tk<concepto>» y se desdecora lo que queda."""
    if not n.startswith("_Z") or "Tk" not in n:
        return n
    s, i = "", 0
    while i < len(n):
        m = re.match(r"Tk(St)?(\d+)", n[i:])
        if m:
            i += m.end() + int(m.group(2))
            continue
        s += n[i]
        i += 1
    try:
        d = subprocess.run(["c++filt", s], capture_output=True, text=True).stdout.strip()
    except OSError:
        return n
    if not d or d == s:
        return n
    # gdb nombra «mayor<int>(int const&, …)», sin el tipo de retorno que añade c++filt delante
    return re.sub(r"^(?:[\w:<>,* &]+? )(?=[\w:]+<)", "", d)


def nombre_de(f):
    n = sin_restricciones(f.name() or "?")
    n = re.sub(r"\[abi:\w+\]", "", n)
    if "lambda" in n or n.startswith("operator()"):
        return "la lambda"
    n = re.sub(r"std::formatter<(\w+), char>", r"std::formatter<\1>", n)
    if re.search(r"::operator\(\)", n):
        return limpio(re.sub(r"::operator\(\)(\(.*\))?( const)?$", "", n)) + "::operator()"
    return limpio(re.sub(r"\(.*\)( const)?$", "", n)) or n


def especial(f):
    """«copia» o «movimiento» si el marco es un constructor o una asignación que recibe un objeto de su clase
    (también los que escribe el compilador, que no tienen nombre de parámetro)."""
    try:
        n = f.function().print_name if f.function() else ""
    except gdb.error:
        n = ""
    return especial_de(n)


def especial_de(n):
    n = re.sub(r"\[abi:\w+\]", "", n or "")
    m = re.match(r"^(?:.*::)?(\w+)::(\w+|operator=)\((.*)\)$", n)
    if not m or (m.group(2) != m.group(1) and m.group(2) != "operator="):
        return None
    clase, arg = m.group(1), m.group(3).replace(" ", "")
    if re.fullmatch(r"(?:.*::)?" + clase + r"&&", arg):
        return "movimiento"
    if re.fullmatch(r"(?:.*::)?" + clase + r"const&|const(?:.*::)?" + clase + r"&", arg):
        return "copia"
    return None


def marcos():
    out, f = [], gdb.newest_frame()
    biblioteca = False
    while f is not None:
        try:
            sal = f.find_sal()
        except gdb.error:
            break
        if del_programa(sal) and f.function() is not None:
            out.append((f, comb(sal.symtab, sal.line)))
            if f.name() == "main":
                break
        f = f.older()
    return out


def variables(f, linea):
    out, vistos = [], set()
    try:
        b = f.block()
    except RuntimeError:
        return out
    marco = int(f.read_register("rbp"))
    capas = []
    while b is not None:
        capas.append([s for s in b if (s.is_variable or s.is_argument) and s.addr_class != gdb.SYMBOL_LOC_STATIC])
        if b.function is not None:
            break
        b = b.superblock
    # (en main no: GCC lleva a su llave final la limpieza de una lista de inicialización, y sin_rebotes quita ese paso)
    fin = llave_final(b) if nombre_de(f) != "main" else None
    for capa in capas:
        for s in capa:
            if s.name.startswith("__") or s.name.startswith("<"):
                continue
            sl = comb(s.symtab, s.line)
            k = (marco, s.name, sl)
            if not s.is_argument and s.name != "this":
                # nace al pasar por su declaración; un return que salta a la llave final no pasa por ella
                if linea != sl and linea > sl and not (linea == fin and sl not in visitadas.get(marco, ()) and con_codigo(s)):
                    nacidas[k] = True
                if k not in nacidas:
                    continue
            try:
                v = valor(s.value(f))
            except (gdb.error, gdb.MemoryError) as e:
                ver("sin valor", s.name, e)
                continue
            if v["clase"] == "ref":
                v["bytes"] = v["ptr"].to_bytes(8, "little").hex()
            v.update(nombre=s.name, linea=sl, argumento=s.is_argument)
            # dentro de una lambda, gdb enseña sus capturas como variables declaradas antes de la lambda
            if nombre_de(f) == "la lambda" and not s.is_argument and (s.line == 0 or sl < comb(f.function().symtab, f.function().line)):
                v["captura"] = True
            # el objeto del método: en un constructor, sus campos no existen hasta pasar la primera línea
            if s.name == "this" and linea != comb(f.function().symtab, f.function().line):
                try:
                    v["objeto"] = valor(s.value(f).dereference())
                except (gdb.error, gdb.MemoryError):
                    pass
            if s.name in vistos:
                v["tapada"] = True
            vistos.add(s.name)
            if (marco, v["dir"]) in muertos and v["clase"] not in ("ref", "puntero"):
                # muerta: su memoria ya no es suya (puede estar liberada); se guarda como era al morir
                v = dict(ultimo_valor.get((marco, v["dir"], s.name), v), muerta=True, tapada=v.get("tapada", False))
                if not v["tapada"]:
                    v.pop("tapada")
            elif v["clase"] not in ("ref", "puntero"):
                ultimo_valor[(marco, v["dir"], s.name)] = v
            out.append(v)
    out.sort(key=lambda v: (not v["argumento"], v["linea"]))
    # las que ya no están a la vista (se ha cerrado su bloque) tendrán que volver a nacer
    visitadas.setdefault(marco, set()).add(linea)
    a_la_vista = {(marco, s.name, comb(s.symtab, s.line)) for capa in capas for s in capa}
    for k in [k for k in nacidas if k[0] == marco and k not in a_la_vista]:
        del nacidas[k]
    return out


def pila():
    out = []
    PILA_SP[0] = int(gdb.newest_frame().read_register("rsp"))
    for i, (f, linea) in enumerate(marcos()):
        f.select()
        m = {"funcion": nombre_de(f), "linea": linea, "marco": int(f.read_register("rbp")), "variables": variables(f, linea)}
        if llamadas.get(m["marco"], 0) > 1:
            m["llamada"] = llamadas[m["marco"]]
        e = especial(f)
        if e:
            m["especial"] = e
        out.append(m)
    gdb.newest_frame().select()
    return out


def punteros(v):
    """Los bloques que señala un dato: (dirección, tipo de lo que hay allí, clase)."""
    out = []
    if v["clase"] == "vector" and v["ptr"]:
        out.append((v["ptr"], "vector", v))
    if v["clase"] in ("dueno", "puntero", "ref") and v.get("ptr"):
        out.append((v["ptr"], "uno", v))
    if v["clase"] == "compartido" and v.get("ptr"):
        out.append((v["ptr"], "dentro", v))   # con make_shared, el objeto va detrás del contador
    if v["clase"] == "excepcion":
        out.append((v["ptr"], "mensaje", v))
    if v["clase"] == "string" and not v["local"]:
        out.append((v["ptr"], "texto", v))
    if v["clase"] == "mapa":
        for x in v["nodos"]:
            out.append((x["dir"], "nodo", x))
            out += punteros(x["clave"]) + (punteros(x["valor"]) if "valor" in x else [])
        if v.get("ptr"):
            out.append((v["ptr"], "cubetas", v))
    for c in v.get("campos", []) + (v.get("elementos") or []) + ([v["dentro"]] if v.get("dentro") else []) + ((v.get("objeto") or {}).get("campos") or []):
        out += punteros(c)
    return out


def tipo_apuntado(v):
    t = v["tipo"]
    m = re.match(r"std::(?:unique|shared)_ptr<(.+)>$", t)
    if m:
        return re.sub(r"\s*\[\]$", "", m.group(1))
    return re.sub(r"\s*\[\]$", "", re.sub(r"\s*(\*|&+)\s*(const)?$", "", re.sub(r"^const ", "", t)))


def con_vptr(t, hondo=0):
    t = t.strip_typedefs()
    if t.code != gdb.TYPE_CODE_STRUCT or hondo > 8:
        return False
    return any(f.name and f.name.startswith("_vptr") or (f.is_base_class and con_vptr(f.type, hondo + 1)) for f in t.fields())


def pinta_monton(marcos_):
    bloques = [dict(b) for b in monton.values() if not b.get("olvidado")]
    por_dir = {b["dir"]: b for b in bloques if b["vivo"]}
    for b in por_dir.values():
        if b["tam"] <= 4096:
            b["bytes"] = lee(b["dir"], b["tam"]).hex()
    cola = [p for m in marcos_ for v in m["variables"] if not v.get("muerta") for p in punteros(v)]
    while cola:
        d, que, v = cola.pop(0)
        b, inicio = por_dir.get(d), 0
        if b is None and que == "dentro":
            # make_shared: el objeto vive dentro del bloque, detrás del contador
            b = next((x for x in por_dir.values() if x["dir"] < d < x["dir"] + x["tam"]), None)
            inicio = d - b["dir"] if b else 0
        if b is None or b.get("visto"):
            continue
        b["visto"] = True
        if que == "texto":
            b["texto"] = v["texto"]
        elif que == "mensaje":
            b["texto"], b["mensaje_de"] = v["mensaje"], True
        elif que == "nodo":
            b["nodo"] = {k: v[k] for k in ("clave", "valor", "izq", "der", "rojo", "cubeta", "sig") if k in v}
            b.pop("bytes", None)
        elif que == "cubetas":
            b["cubetas"] = [next((x["dir"] for x in v["nodos"] if x.get("cubeta") == i), 0) for i in range(min(v["cubetas"], 64))]
            b.pop("bytes", None)
        elif que == "vector":
            b["elementos"], b["len"] = v["elementos"], v["len"]
            b["tam_el"] = v["tam_el"]
            cola += [p for e in v["elementos"] for p in punteros(e)]
        else:
            nombre = tipo_apuntado(v)
            try:
                tt = gdb.lookup_type(nombre)
            except gdb.error:
                try:
                    tt = gdb.parse_and_eval(f"({nombre} *) 0").type.target()
                except gdb.error:
                    continue
            if not tt.sizeof or tt.sizeof > b["tam"] - inicio:
                continue
            # una clase con métodos virtuales: lo que hay en el bloque es de su tipo de verdad (el de su vptr), y
            # es uno solo (mientras nace, la parte de la base todavía no llena el bloque)
            poli = con_vptr(tt)
            if poli:
                try:
                    dt = gdb.Value(d).cast(tt.pointer()).dereference().dynamic_type
                    if dt.strip_typedefs().code == gdb.TYPE_CODE_STRUCT and str(dt) != str(tt) and dt.sizeof <= b["tam"] - inicio:
                        tt = dt
                except (gdb.error, gdb.MemoryError):
                    pass
            k = 1 if poli else (b["tam"] - inicio) // tt.sizeof
            if inicio:
                b["inicio"], k = inicio, 1
            xs = [valor(gdb.Value(d + j * tt.sizeof).cast(tt.pointer()).dereference(), 1) for j in range(min(k, 64))]
            b["elementos"], b["len"], b["tam_el"], b["uno"] = xs, k, tt.sizeof, k == 1
            cola += [p for e in xs for p in punteros(e)]
    for b in bloques:
        b.pop("visto", None)
        if b.get("excepcion") and b["vivo"] and "texto" not in b and "elementos" not in b:
            b["texto"] = b["mensaje"]
    return bloques


leido = 0


def lo_escrito():
    global leido
    with open(SALIDA, "rb") as f:
        f.seek(leido)
        b = f.read()
    leido += len(b)
    return b.decode("utf-8", "replace")


pasos = []

# ── la entrada estándar: cuánto queda por leer ───────────────────────────────────────────────────────
# Lo que el programa aún no ha leído de lo tecleado: lo que queda en el archivo (su tamaño menos la posición
# del descriptor 0) más lo que stdio ya ha traído a su búfer y nadie ha usado (_IO_read_end - _IO_read_ptr del
# FILE de stdin; std::cin, sincronizado con stdio, lee de ahí). Solo si hay entrada.
TOTAL_ENTRADA = os.path.getsize(ENTRADA) if ENTRADA != "/dev/null" else 0
_stdin = []


def quedan():
    if not TOTAL_ENTRADA:
        return None
    try:
        inf = gdb.selected_inferior()
        with open(f"/proc/{inf.pid}/fdinfo/0") as f:
            pos = int(next(l for l in f if l.startswith("pos:")).split()[1])
        if not _stdin:
            _stdin.append(int(gdb.parse_and_eval("(long)&_IO_2_1_stdin_")))
        ptr, fin_ = struct.unpack("<QQ", bytes(inf.read_memory(_stdin[0] + 8, 16)))
        return max(0, TOTAL_ENTRADA - pos) + (fin_ - ptr if fin_ >= ptr else 0)
    except (OSError, StopIteration, gdb.error, ValueError):
        return None


def limpia_eventos():
    """Los bloques que nacen y mueren en el mismo paso son cosa de la biblioteca: no se enseñan."""
    nacen = {e["dir"] for e in eventos if e["tipo"] == "pide"}
    for d in nacen:
        if d in monton and not monton[d]["vivo"]:
            monton[d]["olvidado"] = True
    out = [e for e in eventos if not (e["tipo"] in ("pide", "libera") and e["dir"] in nacen and monton[e["dir"]].get("olvidado"))]
    eventos.clear()
    return out


def nota_hilos():
    for t in hilos_vivos():
        if t.num not in conocidos:
            conocidos.add(t.num)
            nuevos.add(t.num)
            varios[0] = True


conocidos = {1}


def guarda(actual=1):
    nota_hilos()
    ev = limpia_eventos()
    p = pila()
    if not p:
        return
    otros = pilas(actual) if varios[0] else []
    g = globales()
    paso = {"linea": p[0]["linea"], "pila": p, "monton": pinta_monton(p + [m for h in otros for m in h["pila"]] + ([{"variables": g}] if g else [])), "escribe": lo_escrito()}
    if g:
        paso["globales"] = g
    q = quedan()
    if q is not None:
        paso["quedan"] = q
    if varios[0]:
        paso["hilo"] = actual
        paso["hilos"] = otros
        if actual in esperas:
            paso["espera"] = que_espera(actual)
    if ev:
        paso["eventos"] = ev
    if devuelto:
        paso["vuelve"] = devuelto[-1]
        devuelto.clear()
    pasos.append(paso)
    ver("paso", len(pasos), [(m["funcion"], m["linea"]) for m in p], ev)


# ── en marcha ───────────────────────────────────────────────────────────────────────────────────────
fin = {}


def al_salir(e):
    fin["codigo"] = getattr(e, "exit_code", None)


gdb.events.exited.connect(al_salir)
recibidas = []     # las señales: lo que dice gdb al pararse no se captura con to_string


def al_parar(e):
    if isinstance(e, gdb.SignalEvent):
        recibidas.append(e.stop_signal)


gdb.events.stop.connect(al_parar)
gdb.execute("break main", to_string=True)
Vigia()
gdb.execute(f"run < {ENTRADA} > {SALIDA} 2>&1", to_string=True)
fs = funciones_del_programa()
ver("funciones", [f.name for f in fs])
Lanza()
Recoge()
vigila_vidas(fs)
monton.clear()
eventos.clear()
en_main[0] = True
# los bloques que ya tienen las globales al llegar a main: se pidieron antes, en sus constructores
for d in bloques_de_las_globales():
    monton[d] = {"dir": d, "tam": antes_de_main[d], "vivo": True}
    eventos.append({"tipo": "pide", "dir": d, "tam": antes_de_main[d], "antes": True})
entradas = []
for f in fs:
    if f.name.split("(")[0] != "main" and f.name.split("(")[0] not in SIN_ENTRAR:
        entradas.append(Entrada(f))

senal = None


def al_llegar():
    """Si acaba de entrar en una función, se apunta para saber qué devuelve."""
    fr = gdb.newest_frame()
    if fr.name() != "main" and any(int(e.location[1:]) == fr.pc() for e in entradas):
        try:
            AlVolver(fr, nombre_de(fr))
        except (ValueError, gdb.error, RuntimeError):
            pass


# ── los hilos: turnos fijos ──────────────────────────────────────────────────────────────────────────
# Con varios hilos, gdb para a todos y deja avanzar solo al que le toca (scheduler-locking). Los turnos son
# fijos, una línea cada uno por orden de nacimiento, para que la traza sea la misma en cada máquina. Un hilo
# que se pone a esperar (un cerrojo cogido, un join) cae en una de estas paradas: se apunta qué espera y le
# toca a otro; vuelve a tener turno cuando la palabra de memoria que espera ha cambiado.
esperas = {}       # hilo → (clase, dirección, valor que espera que cambie)


def al_esperar(e):
    """La parada en la entrada de una espera (futex, FUTEX_WAIT): se apunta qué palabra espera el hilo."""
    if isinstance(e, gdb.BreakpointEvent) and ESPERA[0] is not None and ESPERA[0] in e.breakpoints:
        t = gdb.selected_thread().num
        esperas[t] = (registro("rdi"), registro("rdx") & 0xFFFFFFFF)
        ver("espera", t, esperas[t])


ESPERA = [None]
gdb.events.stop.connect(al_esperar)


def puede(n):
    e = esperas.get(n)
    if e is None:
        return True
    d, x = e
    return int.from_bytes(lee(d, 4), "little") != x


def que_espera(n):
    """Lo que espera un hilo parado, dicho para el lector: un cerrojo (y quién lo tiene) o que acabe otro hilo."""
    d, x = esperas[n]
    for t in hilos_vivos():
        try:
            h = int.from_bytes(t.handle(), "little")
        except (gdb.error, RuntimeError):
            continue
        if t.num != n and 0 <= d - h < 4096:
            return {"tipo": "hilo", "de": t.num}
    # un cerrojo (pthread_mutex_t): __owner, el hilo del sistema que lo tiene, en +8
    return {"tipo": "cerrojo", "dir": d, "de": hilo_de_lwp(int.from_bytes(lee(d + 8, 4), "little"))}


varios = [False]   # ¿ha habido alguna vez más de un hilo? (si no, la traza es como siempre)
nuevos = set()     # hilos que han nacido pero aún no han llegado al programa


def pilas(actual):
    out = []
    for t in hilos_vivos():
        if t.num == actual:
            continue
        t.switch()
        h = {"hilo": t.num, "pila": [] if t.num in nuevos else pila()}
        if t.num in esperas:
            h["espera"] = que_espera(t.num)
        if t.num in nuevos:
            h["nuevo"] = True
        out.append(h)
    hilo(actual).switch()
    return out


# una espera de verdad: la llamada al sistema futex, a la entrada ($rax = -ENOSYS) y con FUTEX_WAIT (0) o
# FUTEX_WAIT_BITSET (9); las demás (despertar a otros) siguen sin parar
gdb.execute("catch syscall futex", to_string=True)
ESPERA[0] = gdb.breakpoints()[-1]
ESPERA[0].condition = "(long) $rax == -38 && (($rsi & 127) == 0 || ($rsi & 127) == 9)"
ESPERA[0].silent = True
gdb.execute("set scheduler-locking on", to_string=True)


def un_paso(modo):
    """Una línea del hilo elegido: next («next»), seguir tras una espera («sigue») o llegar al programa («empieza»)."""
    t = gdb.selected_thread().num
    if modo == "empieza":
        gdb.execute("continue", to_string=True)
    elif modo == "next":
        texto = gdb.execute("next", to_string=True)
        ver("next →", texto.strip()[:200], gdb.newest_frame().name() if vivo() and hilo(t) else "")
    vueltas = 0
    while vivo() and hilo(t) and t not in esperas and (not del_programa(gdb.newest_frame().find_sal()) or en_por_defecto(gdb.newest_frame())):
        if recibidas:
            break
        # fuera del programa: se sale de la biblioteca hasta volver a él (o hasta otra función suya)
        if not marcos():
            ver("sin marcos del programa", t)
            texto = gdb.execute("continue", to_string=True)   # main acaba el programa; otro hilo, termina
            break
        texto = gdb.execute("finish", to_string=True)
        ver("finish →", texto.strip()[:80], gdb.newest_frame().name() if vivo() and hilo(t) else "-")
        vueltas += 1
        if vivo() and hilo(t) and t not in esperas and del_programa(gdb.newest_frame().find_sal()):
            if any(int(e.location[1:]) == gdb.newest_frame().pc() for e in entradas):
                break
            # la vuelta cae justo al principio de otra línea: esa línea aún no se ha ejecutado
            if gdb.newest_frame().pc() == gdb.newest_frame().find_sal().pc:
                break
            texto = gdb.execute("next", to_string=True)
            ver("next tras finish →", gdb.newest_frame().name() if vivo() and hilo(t) else "-")
        if vueltas > 200:
            break


guarda(1)
cortado = False
interbloqueo = False
actual = 1
while vivo():
    if len(pasos) >= MAX:
        cortado = True
        break
    nota_hilos()
    hs = [t.num for t in hilos_vivos()]
    # el turno: el siguiente hilo, por orden de nacimiento, que pueda avanzar (el mismo si es el único)
    orden = [n for n in hs if n > actual] + [n for n in hs if n <= actual]
    elegido = next((n for n in orden if puede(n)), None)
    if elegido is None:
        interbloqueo = True   # todos esperan algo que nadie va a hacer
        break
    hilo(elegido).switch()
    modo = "empieza" if elegido in nuevos else ("sigue" if elegido in esperas else "next")
    esperas.pop(elegido, None)
    nuevos.discard(elegido)
    actual = elegido
    try:
        un_paso(modo)
    except gdb.error as e:
        ver("error", e)
        break
    if not vivo():
        break
    if recibidas:
        senal = recibidas[0]
        # si la señal llega dentro de una función que aún no se ha enseñado, se enseña ese momento
        ms = marcos()
        if pasos and ms and [nombre_de(m[0]) for m in ms] != [m["funcion"] for m in pasos[-1]["pila"]]:
            guarda(actual)
        break
    if not hilo(actual):
        continue          # el hilo ha terminado: no hay línea que enseñar; lo cuenta el paso siguiente
    if actual not in esperas:
        al_llegar()
    guarda(actual)

ult = pasos[-1]["linea"] if pasos else None
termina = {"linea": ult, "eventos": []}
if senal:
    ms = marcos()
    if ms:
        termina["linea"] = ms[0][1]
    termina["senal"] = senal
    termina["eventos"] = [e for e in limpia_eventos() if e["tipo"] == "lanza"]
    try:
        gdb.execute("kill", to_string=True)
    except gdb.error:
        pass
elif interbloqueo:
    termina["interbloqueo"] = True
    termina["eventos"] = limpia_eventos()
    try:
        gdb.execute("kill", to_string=True)
    except gdb.error:
        pass
else:
    termina["eventos"] = limpia_eventos()
def sin_rebotes(ps):
    """GCC atribuye a la llave final de main la limpieza de una lista de inicialización: la flecha bajaba a la
    última línea y volvía, a veces varias veces. Esos pasos se quitan; lo que escribieran pasa al siguiente."""
    with open(FUENTE, encoding="utf-8") as fu:
        ls = fu.read().split("\n")
    ini = next((i for i, l in enumerate(ls) if re.match(r"int main\(", l)), None)
    if ini is None:
        return ps
    fin = next((j + 1 for j in range(ini + 1, len(ls)) if ls[j].rstrip() == "}"), None)
    solo_main = lambda q: q is not None and len(q["pila"]) == 1 and q["pila"][0]["funcion"] == "main"

    def junta(de, a):
        if de.get("escribe"):
            a["escribe"] = de["escribe"] + (a.get("escribe") or "")
        if de.get("eventos"):
            a["eventos"] = de["eventos"] + a.get("eventos", [])

    out, quitado = [], False
    for i, p in enumerate(ps):
        sig = ps[i + 1] if i + 1 < len(ps) else None
        ant = out[-1] if out else None
        if solo_main(p) and p["linea"] == fin and solo_main(sig) and sig["linea"] < fin and solo_main(ant):
            junta(p, sig)
            quitado = True
            continue
        if quitado and solo_main(ant) and solo_main(p) and ant["linea"] == p["linea"]:
            junta(ant, p)
            out[-1] = p
            continue
        quitado = False
        out.append(p)
    return out


pasos = sin_rebotes(pasos)
if varios[0]:
    for p in pasos:
        p.setdefault("hilo", 1)
        p.setdefault("hilos", [])
resto = lo_escrito() if os.path.exists(SALIDA) else ""
with open(SALIDA, "rb") as f:
    todo = f.read().decode("utf-8", "replace")
with open(os.environ["RASTRO_JSON"], "w", encoding="utf-8") as f:
    json.dump({"hilos": varios[0], "pasos": pasos, "fin": termina, "cortado": cortado, "salida": todo, "codigo_salida": None if senal else fin.get("codigo")}, f, ensure_ascii=False)
