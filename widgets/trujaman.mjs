// trujaman.mjs · lo que cuenta el trujamán (lab/trujaman.cpp), convertido en la traza que dibuja el libro.
//
// El trujamán viaja dentro del programa del lector y escribe, al acabar, un JSON comprimido: las paradas
// (como las de gdb), la memoria que ha cambiado en cada una, lo que ha pasado (bloques pedidos y liberados,
// objetos que nacen y mueren, excepciones) y la información de depuración (DWARF) del programa. Este módulo
// hace con eso lo mismo que hace herramientas/rastro_gdb.py con gdb: lee las variables de cada marco con
// sus tipos, el montón y quién lo señala, y deja los pasos en el formato de datos/trazas/*.json.
//
// Funciona en el navegador y en Node (DecompressionStream está en los dos).

// ── la salida del trujamán ──────────────────────────────────────────────────────────────────────────────
export function trozo(texto) {
    const i = texto.indexOf("#trujaman ");
    if (i < 0) return null;
    const resto = texto.slice(i).split("\n");
    return { previo: texto.slice(0, i), b64: resto.slice(1).join("").trim() };
}

export async function descomprime(b64) {
    const bin = typeof atob === "function" ? Uint8Array.from(atob(b64), c => c.charCodeAt(0)) : Uint8Array.from(Buffer.from(b64, "base64"));
    const flujo = new Blob([bin]).stream().pipeThrough(new DecompressionStream("deflate-raw"));
    return await new Response(flujo).text();   // el texto del JSON (quien lo pide comprueba que está entero)
}

// ── constantes de DWARF ─────────────────────────────────────────────────────────────────────────────────
const T = {
    array: 0x01, clase: 0x02, enumeracion: 0x04, parametro: 0x05, bloque: 0x0b, miembro: 0x0d, puntero: 0x0f,
    ref: 0x10, unidad: 0x11, estructura: 0x13, subrutina: 0x15, typedef: 0x16, union: 0x17, herencia: 0x1c,
    subrango: 0x21, base: 0x24, const: 0x26, enumerador: 0x28, subprograma: 0x2e, param_tipo: 0x2f, param_valor: 0x30,
    variable: 0x34, volatil: 0x35, espacio: 0x39, sin_tipo: 0x3b, rref: 0x42, paquete: 0x4107,
};
const A = {
    nombre: 3, ubicacion: 2, tam: 11, valor_const: 28, cota: 47, artificial: 52, cuenta: 55, desp: 56,
    declaracion: 60, codificacion: 62, especificacion: 71, tipo: 73, enlace: 110,
};
const EXCEPCIONES = /^std::(runtime_error|logic_error|invalid_argument|out_of_range|length_error|domain_error|range_error|overflow_error|underflow_error)$/;
const SENALES = { 1: "SIGHUP", 2: "SIGINT", 3: "SIGQUIT", 4: "SIGILL", 5: "SIGTRAP", 6: "SIGABRT", 7: "SIGBUS", 8: "SIGFPE",
    9: "SIGKILL", 11: "SIGSEGV", 13: "SIGPIPE", 14: "SIGALRM", 15: "SIGTERM" };

// ── los nombres de tipos, como los escribe gdb (y como los limpia rastro_gdb.py) ─────────────────────────
function quita(t, plantilla) {
    // quita el último argumento de una plantilla cuando es el de siempre: «vector<int, allocator<int> >»
    let i = 0;
    for (;;) {
        const re = new RegExp(",\\s*" + plantilla.replace(/[.*+?^${}()|[\]\\]/g, "\\$&") + "<", "g");
        re.lastIndex = i;
        const m = re.exec(t);
        if (!m) return t;
        let nivel = 1, j = m.index + m[0].length;
        while (j < t.length && nivel) { nivel += t[j] === "<"; nivel -= t[j] === ">"; j++; }
        while (j < t.length && " *&".includes(t[j])) j++;
        t = t.slice(0, m.index) + t.slice(j);
        i = m.index;
    }
}
export function limpio(t) {
    t = t.replaceAll("std::__cxx11::", "std::").replaceAll("std::__1::", "std::");
    t = t.replace(/std::basic_string<char, std::char_traits<char>, std::allocator<char> ?>/g, "std::string");
    t = t.replace(/std::basic_string_view<char, std::char_traits<char> ?>/g, "std::string_view");
    for (const p of ["std::allocator", "std::default_delete", "std::less", "std::hash", "std::equal_to"]) t = quita(t, p);
    return t.replace(/\s+>/g, ">").trim().replace(/ &$/, "&").replace(/ \*( const)?$/, "*");
}
// los tipos básicos, con el nombre que les da gdb (cp_canonicalize_string)
const CANON = {
    "long int": "long", "long unsigned int": "unsigned long", "short int": "short", "short unsigned int": "unsigned short",
    "long long int": "long long", "long long unsigned int": "unsigned long long", "__int128 unsigned": "unsigned __int128",
};
const canon = n => CANON[n] ?? n;

// ── los números como los escribe Python ─────────────────────────────────────────────────────────────────
function repr(x) {
    if (Number.isNaN(x)) return "nan";
    if (!Number.isFinite(x)) return x > 0 ? "inf" : "-inf";
    if (x === 0) return Object.is(x, -0) ? "-0.0" : "0.0";
    // los dígitos más cortos que vuelven al mismo número (los de JavaScript) y el exponente de Python
    const [man, exp] = x.toExponential().split("e");
    const e = Number(exp);
    const signo = man.startsWith("-") ? "-" : "";
    const digitos = man.replace("-", "").replace(".", "");
    if (e < -4 || e >= 16) {
        const m = digitos.length > 1 ? digitos[0] + "." + digitos.slice(1) : digitos;
        return signo + m + "e" + (e < 0 ? "-" : "+") + String(Math.abs(e)).padStart(2, "0");
    }
    let s;
    if (e >= 0) {
        s = digitos.length <= e + 1 ? digitos + "0".repeat(e + 1 - digitos.length) + ".0" : digitos.slice(0, e + 1) + "." + digitos.slice(e + 1);
    } else s = "0." + "0".repeat(-e - 1) + digitos;
    return signo + s;
}
function decimal(x, tam) {
    if (!Number.isFinite(x)) return repr(x);
    if (tam === 4) {
        const objetivo = Math.fround(x);
        for (let cifras = 1; cifras < 18; cifras++) {
            const y = Number(x.toPrecision(cifras));
            if (Math.fround(y) === objetivo) return repr(y);
        }
    }
    return repr(x);
}

// ── la memoria del programa en cada paso ────────────────────────────────────────────────────────────────
class Memoria {
    // mapeado(d, n): ¿podría leerlo gdb? Si no, la lectura falla como fallaría allí (gdb.MemoryError)
    constructor(mapeado = null) { this.paginas = new Map(); this.mapeado = mapeado; }
    escribe(dir, hex) {
        for (let i = 0; i < hex.length / 2; i++) {
            const d = dir + i, p = Math.floor(d / 4096);
            let pg = this.paginas.get(p);
            if (!pg) { pg = new Uint8Array(4096); this.paginas.set(p, pg); }
            pg[d % 4096] = parseInt(hex.substr(2 * i, 2), 16);
        }
    }
    lee(dir, n) {
        if (this.mapeado && n > 0 && !this.mapeado(dir, n)) throw new ErrorDeMemoria(dir);
        const out = new Uint8Array(Math.max(0, n));
        for (let i = 0; i < n; i++) {
            const d = dir + i, pg = this.paginas.get(Math.floor(d / 4096));
            out[i] = pg ? pg[d % 4096] : 0;
        }
        return out;
    }
}
class ErrorDeMemoria extends Error {
    constructor(d) { super("no se puede leer la memoria en 0x" + d.toString(16)); }
}
const hex = b => Array.from(b, x => x.toString(16).padStart(2, "0")).join("");
const desdeHex = h => Uint8Array.from(h.match(/../g) || [], x => parseInt(x, 16));
function entero(b, conSigno) {
    let v = 0n;
    for (let i = b.length - 1; i >= 0; i--) v = (v << 8n) | BigInt(b[i]);
    if (conSigno && b.length && b[b.length - 1] & 0x80) v -= 1n << BigInt(8 * b.length);
    return v;
}
const num = b => Number(entero(b, false));
const utf8 = b => new TextDecoder("utf-8").decode(b);

// ── el traductor ────────────────────────────────────────────────────────────────────────────────────────
export function rehaz(tj, { codigo = "", sinEntrar = [] } = {}) {
    const D = tj.dies;
    const die = off => (off == null ? null : D[String(off)] || null);
    const at = (d, a) => (d ? d[String(a)] : undefined);
    const ref = (d, a) => { const v = at(d, a); return v && typeof v === "object" && "r" in v ? v.r : null; };
    const nombreDe = d => { const v = at(d, A.nombre); return typeof v === "string" ? v : null; };
    const origenDe = d => { const r = at(d, 0x31); return r && typeof r === "object" ? D[String(r.r)] || null : null; };
    // un atributo, o el de su origen abstracto (los parámetros de un constructor C1/C2, por ejemplo)
    const atO = (d, a) => { const v = at(d, a); if (v !== undefined) return v; const o = origenDe(d); return o ? at(o, a) : undefined; };
    const hijos = {};
    for (const [k, d] of Object.entries(D)) if (d.p != null) (hijos[d.p] ||= []).push(Number(k));
    for (const k in hijos) hijos[k].sort((a, b) => a - b);
    const hijosDe = off => hijos[off] || [];
    const sesgo = tj.sesgo;
    // lo que tiene memoria en el programa: la pila, el montón, el ejecutable y las bibliotecas
    const bloquesTodos = [...(tj.ocultos || [])];   // también los de la maquinaria de los hilos
    for (const p of tj.pasos) for (const e of p.eventos) if (e.tipo === "pide") bloquesTodos.push([e.dir, e.tam]);
    for (const e of tj.fin.eventos) if (e.tipo === "pide") bloquesTodos.push([e.dir, e.tam]);
    const montonDe = bloquesTodos.length ? Math.min(...bloquesTodos.map(b => b[0])) - (1 << 20) : 0;
    const montonA = bloquesTodos.length ? Math.max(...bloquesTodos.map(b => b[0] + b[1])) + (1 << 20) : 0;
    const pilaA = tj.pasos.length ? Math.max(...tj.pasos[0].pila.map(m => m.rbp)) + (1 << 20) : 0;
    const pilaDe = tj.pasos.length ? Math.min(...tj.pasos.map(p => p.rsp)) - (8 << 20) : 0;
    const mapeado = (d, n) => {
        const f = d + n;
        if (d >= sesgo && f <= sesgo + (tj.imagen || 0)) return true;
        if (d >= montonDe && f <= montonA) return true;
        if (d >= pilaDe && f <= pilaA) return true;
        if (d >= 0x7ff000000000 && f <= 0x800000000000) return true;
        return false;
    };
    const mem = new Memoria(mapeado);
    for (const [d, h] of tj.rodata || []) mem.escribe(d, h);
    const lee = (d, n) => mem.lee(d, n);
    const palabra = d => num(lee(d, 8));

    // ── tipos ──
    const sinTypedef = off => {   // strip_typedefs: solo los de arriba (conserva const)
        let constante = false, volatil = false;
        for (let k = 0; k < 32; k++) {
            const d = die(off);
            if (!d) return { off, constante, volatil };
            if (d.t === T.typedef) { off = ref(d, A.tipo); continue; }
            if (d.t === T.const) { constante = true; off = ref(d, A.tipo); continue; }
            if (d.t === T.volatil) { volatil = true; off = ref(d, A.tipo); continue; }
            return { off, constante, volatil };
        }
        return { off, constante, volatil };
    };
    const base = off => sinTypedef(off).off;   // tipo.strip_typedefs().unqualified()
    const tam = off => {
        for (let k = 0; k < 32; k++) {
            const d = die(off);
            if (!d) return 0;
            if (at(d, A.tam) != null) return at(d, A.tam);
            if (d.t === T.puntero || d.t === T.ref || d.t === T.rref) return 8;
            if (d.t === T.array) {
                let n = 1;
                for (const h of hijosDe(off)) { const c = die(h); if (c.t === T.subrango) n *= at(c, A.cuenta) != null ? at(c, A.cuenta) : at(c, A.cota) != null ? at(c, A.cota) + 1 : 0; }
                return n * tam(ref(d, A.tipo));
            }
            off = ref(d, A.tipo);
        }
        return 0;
    };
    const cualificado = off => {
        const d = die(off);
        let n = [T.estructura, T.clase, T.union].includes(d.t) ? nombreClase(off) : nombreDe(d);
        let p = d && d.p;
        const partes = [];
        while (p != null) {
            const x = die(p);
            if (!x || x.t === T.unidad) break;
            if ([T.espacio, T.estructura, T.clase, T.union].includes(x.t)) {
                const pn = x.t === T.espacio ? (nombreDe(x) ?? "(anonymous namespace)") : nombreClase(p);
                partes.unshift(pn);
            } else if (x.t === T.subprograma) break;
            p = x.p;
        }
        return [...partes, n].join("::");
    };
    const argumentos = off => {
        const out = [];
        for (const h of hijosDe(off)) {
            const c = die(h);
            if (c.t === T.param_tipo) out.push(nombreTipo(ref(c, A.tipo)));
            else if (c.t === T.param_valor) out.push(valorConstante(c));
            else if (c.t === T.paquete) for (const hh of hijosDe(h)) { const cc = die(hh); if (cc.t === T.param_tipo) out.push(nombreTipo(ref(cc, A.tipo))); else if (cc.t === T.param_valor) out.push(valorConstante(cc)); }
        }
        return out;
    };
    const valorConstante = c => {
        const v = at(c, A.valor_const);
        if (typeof v === "number") return String(v);
        if (v && typeof v === "object" && "b" in v) return String(num(desdeHex(v.b)));
        return "?";
    };
    const nombreClase = off => {
        const d = die(off);
        const n = nombreDe(d);
        if (n == null) return "{...}";
        const args = argumentos(off);
        if (!args.length || !n.includes("<")) return n.replace(/(long unsigned int|long int|short unsigned int|short int|long long unsigned int|long long int)/g, x => CANON[x] || x);
        const s = args.join(", ");
        return n.slice(0, n.indexOf("<")) + "<" + s + (s.endsWith(">") ? " >" : ">");
    };
    const nombreTipo = off => {   // str(tipo) de gdb
        const d = die(off);
        if (!d) return "void";
        switch (d.t) {
            case T.base: return canon(nombreDe(d));
            case T.sin_tipo: return nombreDe(d) === "decltype(nullptr)" ? "std::nullptr_t" : nombreDe(d) || "void";
            case T.typedef: case T.estructura: case T.clase: case T.union: case T.enumeracion: return cualificado(off);
            case T.puntero: {
                const o = ref(d, A.tipo);
                if (o == null) return "void *";
                const x = die(o);
                if (x && x.t === T.subrutina) return funcionApuntada(o, "(*)");
                const n = nombreTipo(o);
                return n.endsWith("*") ? n + "*" : n + " *";
            }
            case T.ref: return nombreTipo(ref(d, A.tipo)) + " &";
            case T.rref: return nombreTipo(ref(d, A.tipo)) + " &&";
            case T.const: case T.volatil: {
                const q = d.t === T.const ? "const" : "volatile";
                const o = ref(d, A.tipo), x = die(o);
                if (x && (x.t === T.puntero || x.t === T.ref || x.t === T.rref)) return nombreTipo(o) + " " + q;
                return q + " " + nombreTipo(o);
            }
            case T.array: {
                let dims = "", o = off;
                for (const h of hijosDe(o)) { const c = die(h); if (c.t === T.subrango) dims += "[" + (at(c, A.cuenta) != null ? at(c, A.cuenta) : at(c, A.cota) != null ? at(c, A.cota) + 1 : "") + "]"; }
                return nombreTipo(ref(d, A.tipo)) + " " + dims;
            }
            case T.subrutina: return funcionApuntada(off, "");
            default: return "?";
        }
    };
    const funcionApuntada = (off, medio) => {
        const d = die(off);
        const args = hijosDe(off).map(die).filter(c => c.t === T.parametro).map(c => nombreTipo(ref(c, A.tipo)));
        return nombreTipo(ref(d, A.tipo)) + " " + medio + "(" + (args.length ? args.join(", ") : "void") + ")";
    };
    const codigoDe = off => {   // la clase de tipo de gdb, ya sin typedef
        const d = die(base(off));
        if (!d) return "otro";
        if (d.t === T.base) {
            const e = at(d, A.codificacion);
            return e === 2 ? "bool" : e === 4 ? "real" : e === 0x10 ? "char" : "int";
        }
        return { [T.puntero]: "ptr", [T.ref]: "ref", [T.rref]: "ref", [T.array]: "array", [T.estructura]: "struct", [T.clase]: "struct",
            [T.union]: "struct", [T.enumeracion]: "enum" }[d.t] || "otro";
    };
    const conSigno = off => { const d = die(base(off)); const e = at(d, A.codificacion); return e === 5 || e === 6 || (d && d.t === T.enumeracion); };
    const destino = off => ref(die(base(off)), A.tipo);   // lo que señala un puntero o una referencia
    // los campos de una clase: (nombre, tipo, desplazamiento, ¿base?, ¿artificial?)
    const campos = off => {
        const out = [];
        const b = base(off), esUnion = die(b)?.t === T.union;
        for (const h of hijosDe(b)) {
            const c = die(h);
            const desp = typeof at(c, A.desp) === "number" ? at(c, A.desp) : esUnion ? 0 : null;
            if (c.t === T.herencia) out.push({ nombre: nombreClase(base(ref(c, A.tipo))), tipo: ref(c, A.tipo), desp: desp || 0, base: true });
            else if (c.t === T.miembro && at(c, A.declaracion) == null && desp != null)
                out.push({ nombre: nombreDe(c), tipo: ref(c, A.tipo), desp, artificial: !!at(c, A.artificial) });
        }
        return out;
    };
    // v["campo"] de gdb: busca también en las bases y en las uniones sin nombre
    const campo = (off, dir, nombre) => {
        for (const c of campos(off)) {
            if (c.nombre === nombre && !c.base) return { tipo: c.tipo, dir: dir + c.desp };
        }
        for (const c of campos(off)) {
            if (c.base || c.nombre == null) {
                const x = campo(c.tipo, dir + c.desp, nombre);
                if (x) return x;
            }
        }
        return null;
    };
    const argPlantilla = (off, i) => {
        const tipos = [];
        for (const h of hijosDe(base(off))) {
            const c = die(h);
            if (c.t === T.param_tipo || c.t === T.param_valor) tipos.push(c);
            else if (c.t === T.paquete) for (const hh of hijosDe(h)) tipos.push(die(hh));
        }
        if (tipos.length) {
            const c = tipos[i];
            return c && c.t === T.param_tipo ? ref(c, A.tipo) : null;
        }
        // GCC no siempre escribe los parámetros de la plantilla: gdb los saca entonces del nombre
        const a = argsDelNombre(nombreDe(die(base(off))) || "")[i];
        return a == null ? null : buscaTipo(a);
    };
    const argsDelNombre = n => {
        const i = n.indexOf("<");
        if (i < 0) return [];
        const out = [];
        let nivel = 0, ini = i + 1;
        for (let j = i + 1; j < n.length; j++) {
            const c = n[j];
            if (c === "<" || c === "(") nivel++;
            else if (c === ")") nivel--;
            else if (c === ">") { if (nivel === 0) { out.push(n.slice(ini, j).trim()); break; } nivel--; }
            else if (c === "," && nivel === 0) { out.push(n.slice(ini, j).trim()); ini = j + 1; }
        }
        return out;
    };
    const nArgsPlantilla = off => {
        let n = 0;
        for (const h of hijosDe(base(off))) { const c = die(h); if (c.t === T.param_tipo) n++; else if (c.t === T.paquete) n += hijosDe(h).length; }
        return n || argsDelNombre(nombreDe(die(base(off))) || "").length;
    };
    // los tipos por su nombre (gdb.lookup_type)
    let porNombre = null;
    const buscaTipo = nombre => {
        if (!porNombre) {
            porNombre = new Map();
            for (const [k, d] of Object.entries(D)) {
                const conNombre = [T.base, T.estructura, T.clase, T.union, T.enumeracion, T.typedef].includes(d.t) && nombreDe(d);
                const derivado = [T.puntero, T.const, T.ref, T.rref].includes(d.t);
                if ((conNombre && at(d, A.declaracion) == null) || derivado) {
                    const n = limpio(nombreTipo(Number(k)));
                    if (!porNombre.has(n)) porNombre.set(n, Number(k));
                }
            }
        }
        const n = limpio(nombre.replace(/(long unsigned int|long int|short unsigned int|short int|long long unsigned int|long long int)/g, x => CANON[x] || x));
        return porNombre.get(n) ?? null;
    };

    // ── el estado de cada paso ──
    let pilaSP = null;
    let vivos = [];   // los hilos vivos del paso: [número, número del sistema, pthread_t]
    const hiloDeLwp = tid => (vivos.find(v => v[1] === tid) || [0])[0];
    const hiloDePthread = p => (vivos.find(v => v[2] === p) || [0])[0];
    const monton = new Map();   // dirección → {dir, tam, vivo, …}
    const vivoEn = d => {
        if (pilaSP != null && Math.abs(d - pilaSP) < (8 << 20)) return d >= pilaSP;
        for (const b of monton.values()) if (b.dir <= d && d < b.dir + Math.max(b.tam, 1)) return b.vivo;
        return true;
    };
    const cadenaC = (d, maximo = 200) => { const b = lee(d, maximo); const k = b.indexOf(0); return utf8(k >= 0 ? b.slice(0, k) : b); };

    // ── los valores (valor, de_clase, mapa, opcional, variante de rastro_gdb.py) ──
    // v: {tipo, dir} (dir null: un valor sin dirección, que trae sus bytes en v.bytes)
    const valor = (v, hondo = 0) => {
        const t0 = v.tipo;
        const t = base(t0);
        let n = limpio(nombreSinTypedef(t0));
        const alias = nombreTipo(t0).match(/\b(u?int(?:8|16|32|64)_t|size_t)$/);
        if (alias) n = "std::" + alias[1];
        const dir_ = v.dir ?? null;
        const sz = tam(t);
        const out = { tipo: n, dir: dir_, tam: sz };
        const cod = codigoDe(t);
        const bytesDe = () => (v.bytes ? v.bytes : dir_ != null ? lee(dir_, sz) : new Uint8Array(sz));
        if (cod === "ref" && n.includes("tuple_element<")) {
            // un enlace estructurado sobre una pareja: «const std::string&», no «std::tuple_element<0, …>::type const&»
            const st = sinTypedef(destino(t));
            out.tipo = n = (st.constante || nombreTipo(destino(t)).includes(" const") ? "const " : "") + limpio(nombreTipo(st.off)) + "&";
        }
        if (cod === "ref") {
            const p = dir_ != null ? palabra(dir_) : num(v.bytes || new Uint8Array(8));
            Object.assign(out, { clase: "ref", tam: 8, ptr: p, dir: null });
            if (!vivoEn(p)) out.colgada = true;
            else if (hondo < 2) out.vale = valor({ tipo: destino(t), dir: p }, 2);
            return out;
        }
        const nSinCv = limpio(nombreTipo(t));
        if (nSinCv.startsWith("__gnu_cxx::__normal_iterator<")) {
            const el = argPlantilla(t, 0), cont = limpio(nombreTipo(argPlantilla(t, 1)));
            const elConst = sinTypedef(destino(el)).constante;
            Object.assign(out, { clase: "puntero", ptr: num(bytesDe().slice(0, 8)), iterador: true, bytes: dir_ != null ? hex(lee(dir_, 8)) : "",
                tipo: (nombreTipo(t0).startsWith("const ") ? "const " : "") + cont + (elConst ? "::const_iterator" : "::iterator") });
            return out;
        }
        if (dir_ != null && sz <= 4096) out.bytes = hex(lee(dir_, sz));
        const b = bytesDe();
        if (cod === "bool") Object.assign(out, { clase: "bool", valor: num(b) ? "true" : "false" });
        else if (cod === "char" || (cod === "int" && nSinCv === "char")) {
            const c = b[0] & 0xff;
            Object.assign(out, { clase: "char", valor: c >= 32 && c < 127 ? String.fromCharCode(c) : "\\x" + c.toString(16).padStart(2, "0") });
        } else if (cod === "int") Object.assign(out, { clase: "entero", valor: String(entero(b, conSigno(t))) });
        else if (cod === "enum") {
            const x = entero(b, conSigno(t));
            const e = hijosDe(t).map(die).find(c => c.t === T.enumerador && BigInt(at(c, A.valor_const) ?? -1) === x);
            Object.assign(out, { clase: "entero", valor: e ? nombreDe(e) : String(x) });
        } else if (cod === "real") {
            const dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
            const x = sz === 4 ? dv.getFloat32(0, true) : sz === 8 ? dv.getFloat64(0, true) : NaN;
            Object.assign(out, { clase: "real", valor: decimal(x, sz) });
        } else if (cod === "ptr") {
            const p = num(b.slice(0, 8));
            Object.assign(out, { clase: "puntero", ptr: p });
            const o = destino(t), x = die(o);
            if (x && x.t === T.subrutina) {
                const f = funciones.find(f => f.desde + sesgo <= p && p < f.hasta + sesgo);
                Object.assign(out, { clase: "funcion", valor: f ? f.nombre : "0x" + p.toString(16) });
            } else if (limpio(nombreTipo(base(o))) === "char" && p) out.cadena = cadenaC(p).slice(0, 80);
        } else if (cod === "array") {
            const el = ref(die(t), A.tipo), tel = tam(el);
            const k = tel ? Math.floor(sz / tel) : 0;
            const xs = [];
            for (let i = 0; i < Math.min(k, 64); i++) xs.push(valor({ tipo: el, dir: dir_ != null ? dir_ + i * tel : null, bytes: dir_ == null ? b.slice(i * tel, (i + 1) * tel) : null }, hondo + 1));
            Object.assign(out, { clase: "array", elementos: xs });
            if (limpio(nombreTipo(base(el))) === "char") { const k0 = b.indexOf(0); out.texto = utf8(k0 >= 0 ? b.slice(0, k0) : b); }
        } else if (cod === "struct") {
            if (dir_ == null) throw new TypeError("sin dirección");
            const r = deClase(v, t, nSinCv, dir_, hondo);
            Object.assign(out, r.out);
            if (nSinCv === "std::string" && r.hechos0 != null) out.bytes = r.hechos0;
            if ((out.clase === "opcional" || out.clase === "variante") && r.hechos1 != null) out.bytes = r.hechos1;
            if (out.bytes && out.campos && out.campos.length && dir_ != null) {
                let crudo = desdeHex(out.bytes);
                if (out.campos.every(c => "desp" in c)) {
                    const limpio_ = new Uint8Array(crudo.length);
                    for (const c of out.campos) {
                        const trozo_ = c.bytes ? desdeHex(c.bytes) : c.clase === "ref" ? le64(c.ptr) : crudo.slice(c.desp, c.desp + (c.tam || 0));
                        limpio_.set(trozo_.slice(0, Math.max(0, limpio_.length - c.desp)), c.desp);
                    }
                    crudo = limpio_;
                }
                for (const c of out.campos) {
                    if (c.bytes && c.dir != null && c.dir - dir_ >= 0 && c.dir - dir_ < crudo.length) {
                        const tr = desdeHex(c.bytes);
                        crudo.set(tr.slice(0, Math.max(0, crudo.length - (c.dir - dir_))), c.dir - dir_);
                    }
                }
                out.bytes = hex(crudo);
            }
            out.tipo = n;
            if (out.clase === "objeto" && (n.includes("{...}") || n.includes("lambda"))) {
                out.tipo = "lambda"; out.lambda = true;
                for (const c of out.campos) c.nombre = c.nombre.replace(/^__/, "");
            }
            if (out.clase === "opcional" || out.clase === "variante") out.tipo = n.replace(/\bunsigned long\b/g, "std::size_t");
            if (out.clase === "mapa") delete out.bytes;
            if (["otro", "cerrojo", "hilo", "guarda"].includes(out.clase) && n.startsWith("std::")) delete out.bytes;
        } else Object.assign(out, { clase: "otro", valor: "?" });
        return out;
    };
    // str(tipo.strip_typedefs()) de gdb: sin los typedef de arriba, con su const
    const nombreSinTypedef = t0 => {
        const { off, constante, volatil } = sinTypedef(t0);
        let n = nombreTipo(off);
        const d = die(off);
        const indirecto = d && (d.t === T.puntero || d.t === T.ref || d.t === T.rref);
        if (volatil) n = indirecto ? n + " volatile" : "volatile " + n;
        if (constante) n = indirecto ? n + " const" : "const " + n;
        return n;
    };
    const le64 = x => { const b = new Uint8Array(8); let v = BigInt(x); for (let i = 0; i < 8; i++) { b[i] = Number(v & 0xffn); v >>= 8n; } return b; };

    const deClase = (v, t, nt, dir_, hondo) => {
        const out = {};
        let hechos0 = null, hechos1 = null;
        const F = nombre => campo(t, dir_, nombre);
        if (nt === "std::string") {
            const p = palabra(F("_M_dataplus") ? campo(F("_M_dataplus").tipo, F("_M_dataplus").dir, "_M_p").dir : dir_);
            const k = num(lee(F("_M_string_length").dir, 8));
            const local = p === dir_ + 16;
            if (tam(t) === 32) {
                const crudo = lee(dir_, 32).slice();
                const desde = local && k >= 0 && k < 16 ? 16 + k + 1 : 24;
                crudo.fill(0, desde);
                hechos0 = hex(crudo);
            }
            const vivo = local || vivoEn(p);
            Object.assign(out, { clase: "string", ptr: p, len: k, cap: local ? 15 : num(lee(F("_M_allocated_capacity").dir, 8)), local,
                texto: k >= 0 && k < 1e6 && vivo ? utf8(lee(p, Math.min(k, 400))) : "" });
            if (!vivo) out.liberado = true;
            return { out, hechos0, hechos1 };
        }
        if (nt === "std::string_view") {
            const p = palabra(F("_M_str").dir), k = num(lee(F("_M_len").dir, 8));
            if (!vivoEn(p)) return { out: { clase: "vista", ptr: p, len: k, texto: "", liberado: true } };
            return { out: { clase: "vista", ptr: p, len: k, texto: utf8(lee(p, Math.min(k, 400))) } };
        }
        if (nt.startsWith("std::vector<") && !nt.startsWith("std::vector<bool")) {
            const imp = F("_M_impl");
            const a = palabra(campo(imp.tipo, imp.dir, "_M_start").dir), bb = palabra(campo(imp.tipo, imp.dir, "_M_finish").dir), c = palabra(campo(imp.tipo, imp.dir, "_M_end_of_storage").dir);
            const tt = argPlantilla(t, 0), ts = tam(tt);
            const k = ts ? Math.floor((bb - a) / ts) : 0;
            const xs = [];
            for (let j = 0; j < Math.min(k, 64); j++) xs.push(valor({ tipo: tt, dir: a + j * ts }, hondo + 1));
            return { out: { clase: "vector", ptr: a, len: k, cap: ts ? Math.floor((c - a) / ts) : 0, elementos: xs, tam_el: ts } };
        }
        if (nt.startsWith("std::unique_ptr<")) return { out: { clase: "dueno", ptr: palabra(dir_) } };
        if (nt.startsWith("std::shared_ptr<")) {
            const rc = F("_M_refcount"), pi = palabra(campo(rc.tipo, rc.dir, "_M_pi").dir);
            return { out: { clase: "compartido", ptr: palabra(F("_M_ptr").dir), cuenta: pi ? num(lee(pi + 8, 4)) : 0, control: pi } };
        }
        if (nt.startsWith("std::weak_ptr<")) {
            const rc = F("_M_refcount"), pi = palabra(campo(rc.tipo, rc.dir, "_M_pi").dir);
            return { out: { clase: "debil", ptr: palabra(F("_M_ptr").dir), cuenta: pi ? num(lee(pi + 8, 4)) : 0, control: pi } };
        }
        if (nt.startsWith("std::array<")) {
            const e = F("_M_elems");
            const xs = tam(t) > 1 && e ? valor({ tipo: e.tipo, dir: e.dir }, hondo + 1) : { elementos: [] };
            return { out: { clase: "array", elementos: xs.elementos } };
        }
        if (/^std::(unordered_)?(map|set|multimap|multiset)</.test(nt)) return { out: mapa(t, nt, dir_, hondo) };
        if (nt.startsWith("std::optional<")) {
            const p = F("_M_payload");
            const eng = campo(p.tipo, p.dir, "_M_engaged");
            const tiene = !!lee(eng.dir, 1)[0];
            const o = { clase: "opcional", tiene, dentro: null };
            const crudo = new Uint8Array(tam(t));
            const tt = argPlantilla(t, 0);
            if (tiene) {
                const pp = campo(p.tipo, p.dir, "_M_payload");
                const x = valor({ tipo: tt, dir: campo(pp.tipo, pp.dir, "_M_value").dir }, hondo + 1);
                o.dentro = x;
                if (x.bytes) { const bb = desdeHex(x.bytes); crudo.set(bb.slice(0, crudo.length), 0); }
            }
            const de = eng.dir - dir_;
            if (de >= 0 && de < crudo.length) crudo[de] = tiene ? 1 : 0;
            o.desp_marca = de;
            o.tam_dentro = tam(tt);
            return { out: o, hechos1: hex(crudo) };
        }
        if (nt.startsWith("std::variant<")) {
            const ix = F("_M_index");
            const i = num(lee(ix.dir, tam(ix.tipo)));
            const n = nArgsPlantilla(t);
            const tipos = [];
            for (let k = 0; k < n; k++) tipos.push(limpio(nombreTipo(argPlantilla(t, k))));
            const o = { clase: "variante", indice: i, tipos, dentro: null };
            const crudo = new Uint8Array(tam(t));
            if (i >= 0 && i < n) {
                const x = valor({ tipo: argPlantilla(t, i), dir: dir_ }, hondo + 1);
                o.dentro = x;
                if (x.bytes) { const bb = desdeHex(x.bytes); crudo.set(bb.slice(0, crudo.length), 0); }
            }
            const de = ix.dir - dir_;
            if (de >= 0 && de < crudo.length) crudo[de] = i & 0xff;
            o.desp_marca = de;
            return { out: o, hechos1: hex(crudo) };
        }
        if (nt === "std::source_location") {
            const imp = palabra(F("_M_impl").dir);
            if (!imp) return { out: { clase: "otro", valor: "vacío" } };
            const tImp = destino(F("_M_impl").tipo);
            const linea = num(lee(campo(tImp, imp, "_M_line").dir, 4));
            const fn = cadenaC(palabra(campo(tImp, imp, "_M_function_name").dir));
            return { out: { clase: "otro", valor: "línea " + linea + ", en " + fn } };
        }
        if (nt === "std::mutex") {
            // un pthread_mutex_t: __lock (0: libre) en +0 y __owner (el número del hilo del sistema) en +8
            const cerrado = num(lee(dir_, 4)), dueno = num(lee(dir_ + 8, 4));
            return { out: { clase: "cerrojo", cogido: cerrado !== 0, de: cerrado ? hiloDeLwp(dueno) : 0 } };
        }
        if (/^std::(j?thread)$/.test(nt)) {
            const th = nt === "std::jthread" ? F("_M_thread") : { tipo: t, dir: dir_ };
            const id = campo(th.tipo, th.dir, "_M_id");
            const p = palabra(campo(id.tipo, id.dir, "_M_thread").dir);
            return { out: { clase: "hilo", hilo: p ? hiloDePthread(p) : 0, unido: p === 0 } };
        }
        if (/^std::(lock_guard|scoped_lock|unique_lock)<std::mutex>$/.test(nt)) {
            const dv = F("_M_device");
            if (dv) return { out: { clase: "guarda", ptr: codigoDe(dv.tipo) === "ptr" ? palabra(dv.dir) : codigoDe(dv.tipo) === "ref" ? palabra(dv.dir) : dv.dir } };
        }
        if (/^std::atomic<(int|long|unsigned int|unsigned long|bool)>$/.test(nt)) {
            const c = nt.includes("bool") ? (() => { const b0 = F("_M_base"); return campo(b0.tipo, b0.dir, "_M_i"); })() : F("_M_i");
            const x = valor({ tipo: c.tipo, dir: c.dir }, hondo + 1);
            return { out: { clase: x.clase, valor: x.valor, atomico: true } };
        }
        if (EXCEPCIONES.test(nt) && dir_ != null) {
            // las excepciones de la biblioteca guardan el mensaje en el montón, con una cabecera delante
            // (longitud, capacidad y cuenta): ptr es el principio del bloque
            const m = palabra(dir_ + 8), k = m > 24 ? palabra(m - 24) : -1;
            // (sin la definición de la clase en el programa, su tamaño es 0: son dos punteros, el vptr y el mensaje)
            if (k >= 0 && k < 4096 && vivoEn(m - 24)) return { out: { clase: "excepcion", ptr: m - 24, mensaje: utf8(lee(m, k)), ...(tam(t) ? {} : { tam: 16, bytes: hex(lee(dir_, 16)) }) } };
        }
        if (nt.startsWith("std::")) return { out: { clase: "otro", valor: "…" } };
        const cs = [];
        for (const f of campos(t)) {
            if (f.nombre == null || f.artificial) continue;
            if (f.base) {
                for (const c of valor({ tipo: f.tipo, dir: dir_ + f.desp }, hondo + 1).campos || []) cs.push(c);
                continue;
            }
            const x = valor({ tipo: f.tipo, dir: dir_ + f.desp }, hondo + 1);
            x.nombre = f.nombre; x.desp = f.desp;
            cs.push(x);
        }
        return { out: { clase: "objeto", campos: cs } };
    };
    const mapa = (t, nt, dir_, hondo) => {
        const desordenado = nt.startsWith("std::unordered_");
        const claseM = nt.match(/^std::((?:unordered_)?(?:multi)?(?:map|set))</)[1];
        const esSet = claseM.endsWith("set");
        const dentro = campo(t, dir_, desordenado ? "_M_h" : "_M_t");
        const vt = argPlantilla(dentro.tipo, 1);
        const nodos = [];
        const nodo = (d, desp) => {
            if (esSet) return { dir: d, clave: valor({ tipo: vt, dir: d + desp }, hondo + 1) };
            const pr = d + desp;
            const f1 = campo(vt, pr, "first"), f2 = campo(vt, pr, "second");
            return { dir: d, clave: valor({ tipo: f1.tipo, dir: f1.dir }, hondo + 1), valor: valor({ tipo: f2.tipo, dir: f2.dir }, hondo + 1) };
        };
        const out = { clase: "mapa", de: claseM };
        if (!desordenado) {
            const imp = campo(dentro.tipo, dentro.dir, "_M_impl");
            const cab = campo(imp.tipo, imp.dir, "_M_header");
            const n = num(lee(campo(imp.tipo, imp.dir, "_M_node_count").dir, 8));
            const enOrden = (d, k = 0) => {
                if (!d || k > 64 || nodos.length >= 64) return;
                const izq = palabra(d + 16), der = palabra(d + 24);
                enOrden(izq, k + 1);
                const x = nodo(d, 32);
                x.izq = izq; x.der = der;
                x.rojo = num(lee(d, 4)) === 0;
                nodos.push(x);
                enOrden(der, k + 1);
            };
            const raiz = palabra(campo(cab.tipo, cab.dir, "_M_parent").dir);
            enOrden(raiz);
            Object.assign(out, { len: n, raiz });
        } else {
            const n = num(lee(campo(dentro.tipo, dentro.dir, "_M_element_count").dir, 8));
            const cub = palabra(campo(dentro.tipo, dentro.dir, "_M_buckets").dir), nc = num(lee(campo(dentro.tipo, dentro.dir, "_M_bucket_count").dir, 8));
            const primero = new Map();
            for (let i = 0; i < Math.min(nc, 512); i++) { const pre = palabra(cub + 8 * i); if (pre) primero.set(palabra(pre), i); }
            let d = palabra(campo(dentro.tipo, dentro.dir, "_M_before_begin").dir), i = null;
            while (d && nodos.length < 64) {
                if (primero.has(d)) i = primero.get(d);
                const x = nodo(d, 8);
                x.cubeta = i; x.sig = palabra(d);
                nodos.push(x);
                d = palabra(d);
            }
            Object.assign(out, { len: n, cubetas: nc, ptr: cub !== campo(dentro.tipo, dentro.dir, "_M_single_bucket").dir ? cub : 0 });
        }
        out.nodos = nodos;
        return out;
    };

    // ── las funciones y sus bloques ──
    const funciones = tj.funciones;
    const porDie = new Map(funciones.map(f => [f.die, f]));
    // con_codigo() de rastro_gdb.py: la línea 0 (una captura de lambda, sin línea) la tiene, porque la tabla de
    // líneas de gdb marca con ella el final de cada secuencia
    const lineasConCodigo = new Set(tj.lineas);
    const filas = tj.filas;   // [dirección, línea del listado], ordenadas
    const lineaDe = pc => {   // find_pc_line en las filas del programa
        let lo = 0, hi = filas.length - 1, r = null;
        while (lo <= hi) { const m = (lo + hi) >> 1; if (filas[m][0] <= pc) { r = filas[m]; lo = m + 1; } else hi = m - 1; }
        return r ? r[1] : 0;
    };
    const nombreCorto = n => {   // nombre_de()
        n = n.replace(/\[abi:\w+\]/g, "");
        if (n.includes("lambda") || n.startsWith("operator()")) return "la lambda";
        n = n.replace(/std::formatter<(\w+), char>/g, "std::formatter<$1>");
        if (/::operator\(\)/.test(n)) return limpio(n.replace(/::operator\(\)(\(.*\))?( const)?$/, "")) + "::operator()";
        return limpio(n.replace(/\(.*\)( const)?$/, "")) || n;
    };
    const especialDe = n => {
        n = (n || "").replace(/\[abi:\w+\]/g, "");
        const m = n.match(/^(?:.*::)?(\w+)::(\w+|operator=)\((.*)\)$/);
        if (!m || (m[2] !== m[1] && m[2] !== "operator=")) return null;
        const clase = m[1], arg = m[3].replace(/ /g, "");
        if (new RegExp("^(?:.*::)?" + clase + "&&$").test(arg)) return "movimiento";
        if (new RegExp("^(?:(?:.*::)?" + clase + "const&|const(?:.*::)?" + clase + "&)$").test(arg)) return "copia";
        return null;
    };
    const rangos = d => d.rg || [];
    const dentroDe = (d, pc) => rangos(d).some(([a, b]) => a <= pc && pc < b);
    // el bloque más de dentro que contiene pc (sin sesgo), y la cadena hasta la función
    const capasDe = (fdie, pc) => {
        const cadena = [fdie];
        let actual = fdie;
        for (;;) {
            const sig = hijosDe(actual).find(h => { const c = die(h); return c.t === T.bloque && dentroDe(c, pc); });
            if (sig == null) break;
            cadena.push(sig);
            actual = sig;
        }
        return cadena.reverse();   // de dentro afuera
    };
    const simbolos = off => hijosDe(off).filter(h => {
        const c = die(h);
        if (c.t !== T.variable && c.t !== T.parametro) return false;
        if (at(c, A.declaracion) != null || typeof atO(c, A.nombre) !== "string") return false;
        const u = at(c, A.ubicacion);
        if (u && u.b && u.b.startsWith("03")) return false;   // estática (DW_OP_addr)
        return true;
    });
    // la dirección de un símbolo en un marco (cfa = rbp + 16)
    const ubicacion = (c, cfa, rbp) => {
        const u = at(c, A.ubicacion);
        if (!u || !u.b) return null;
        const b = desdeHex(u.b);
        const pila = [];
        let i = 0;
        const uleb = () => { let r = 0, s = 0, x; do { x = b[i++]; r += (x & 0x7f) * 2 ** s; s += 7; } while (x & 0x80); return r; };
        const sleb = () => { let r = 0, s = 0, x; do { x = b[i++]; r += (x & 0x7f) * 2 ** s; s += 7; } while (x & 0x80); if (x & 0x40) r -= 2 ** s; return r; };
        while (i < b.length) {
            const op = b[i++];
            if (op === 0x91) pila.push(cfa + sleb());                 // fbreg
            else if (op === 0x76) pila.push(rbp + sleb());            // breg6 (rbp)
            else if (op === 0x06) pila.push(palabra(pila.pop()));     // deref
            else if (op === 0x23) pila.push(pila.pop() + uleb());     // plus_uconst
            else if (op === 0x9c) pila.push(cfa);                     // call_frame_cfa
            else return null;
        }
        return pila.length ? pila[pila.length - 1] : null;
    };
    const valorDeSimbolo = (c, cfa, rbp) => {
        const tipo = (atO(c, A.tipo) || {}).r;
        const k = at(c, A.valor_const);
        if (k != null) {
            const bs = typeof k === "number" ? le64(k).slice(0, Math.max(1, tam(tipo))) : desdeHex(k.b);
            return valor({ tipo, dir: null, bytes: bs });
        }
        const d = ubicacion(c, cfa, rbp);
        if (d == null) throw new Error("sin ubicación");
        return valor({ tipo, dir: d });
    };

    // ── las variables globales y las static de las funciones (como globales() de rastro_gdb.py) ──
    let deGlobales = null;
    const globalesDelPrograma = () => {
        if (deGlobales) return deGlobales;
        const out = [], vistas = new Set();
        const porDieF = new Map(funciones.map(f => [f.die, f]));
        for (const [k, c] of Object.entries(D)) {
            if (c.t !== T.variable || at(c, A.declaracion) != null) continue;
            const u = at(c, A.ubicacion);
            if (!u || !u.b || !u.b.startsWith("03") || u.b.length !== 18) continue;   // DW_OP_addr
            const esp = die(ref(c, A.especificacion));
            const n0 = at(c, A.nombre) ?? at(esp, A.nombre);
            if (typeof n0 !== "string" || n0.startsWith("_") || n0.includes("__")) continue;
            // dentro de una función (quizá en un bloque): una static suya
            let p = c.p, fn = null, fuera = true;
            while (p != null && die(p)) { const dp = die(p); if (dp.t === T.subprograma) { fn = p; break; } if (dp.t !== T.espacio) fuera = false; p = dp.p; }
            const linea = at(c, "L") ?? at(esp, "L") ?? 0;
            let nombre = n0, de = null;
            if (fn != null) {
                const f = porDieF.get(fn) || funciones.find(f => origenDe(die(f.die)) === die(fn));
                if (!f) continue;
                de = nombreCorto(f.nombre);
                if (vistas.has(n0 + "|" + linea)) continue;
                vistas.add(n0 + "|" + linea);
            } else {
                if (!fuera && !esp) continue;
                // con su espacio de nombres o su clase delante, como gdb
                const pref = [];
                for (let q = (esp || c).p; q != null && die(q); q = die(q).p) { const dq = die(q); if ([T.espacio, T.clase, T.estructura, T.union].includes(dq.t)) pref.unshift(at(dq, A.nombre) ?? "(anonymous namespace)"); }
                nombre = [...pref, n0].join("::");
                if (vistas.has(nombre)) continue;
                vistas.add(nombre);
            }
            const dir = num(desdeHex(u.b.slice(2))) + sesgo;
            out.push({ c, esp, nombre, linea, de, dir });
        }
        const orden = out.map((x, i) => [x, i]);
        orden.sort((a, b) => (Number(a[0].de != null) - Number(b[0].de != null)) || (a[0].linea - b[0].linea) || (a[1] - b[1]));
        return (deGlobales = orden.map(x => x[0]));
    };
    const globales = () => {
        const out = [];
        for (const x of globalesDelPrograma()) {
            let v;
            try { v = valor({ tipo: (atO(x.c, A.tipo) || atO(x.esp, A.tipo) || {}).r, dir: x.dir }); } catch { continue; }
            Object.assign(v, { nombre: x.nombre, linea: x.linea, argumento: false });
            if (x.de) v.de = x.de;
            out.push(v);
        }
        return out;
    };

    // ── la vida de las variables (como en rastro_gdb.py) ──
    const nacidas = new Set(), visitadas = new Map(), llamadas = new Map(), muertos = new Set(), ultimoValor = new Map();
    const clave = (...xs) => xs.join("|");
    const variables = (m, linea, pcBloque) => {
        const f = m.funcion;
        const out = [], vistos = new Set();
        const capas = capasDe(f.die, pcBloque).map(b => simbolos(b));
        const fin = nombreCorto(f.nombre) !== "main" ? lineaDe(f.hasta - 1) : null;
        const fLinea = f.linea;
        const marco = m.rbp;
        for (const capa of capas) {
            for (const h of capa) {
                const s = die(h);
                const nombre = atO(s, A.nombre);
                if (nombre.startsWith("__") || nombre.startsWith("<")) continue;
                const sl = atO(s, "L") || 0;
                const k = clave(marco, nombre, sl);
                const argumento = s.t === T.parametro;
                if (!argumento && nombre !== "this") {
                    if (linea !== sl && linea > sl && !(linea === fin && !(visitadas.get(marco) || new Set()).has(sl) && (sl === 0 || lineasConCodigo.has(sl)))) nacidas.add(k);
                    if (!nacidas.has(k)) continue;
                }
                let v;
                try { v = valorDeSimbolo(s, marco + 16, marco); } catch { continue; }
                if (v.clase === "ref") v.bytes = hex(le64(v.ptr));
                Object.assign(v, { nombre, linea: sl, argumento });
                if (nombreCorto(f.nombre) === "la lambda" && !argumento && (sl === 0 || sl < fLinea)) v.captura = true;
                if (nombre === "this" && linea !== fLinea) {
                    try { v.objeto = valor({ tipo: destino((atO(s, A.tipo) || {}).r), dir: v.ptr }); } catch { /* nada */ }
                }
                if (vistos.has(nombre)) v.tapada = true;
                vistos.add(nombre);
                const km = clave(marco, v.dir);
                if (muertos.has(km) && v.clase !== "ref" && v.clase !== "puntero") {
                    const tapada = v.tapada || false;
                    v = { ...(ultimoValor.get(clave(marco, v.dir, nombre)) || v), muerta: true, tapada };
                    if (!v.tapada) delete v.tapada;
                } else if (v.clase !== "ref" && v.clase !== "puntero") ultimoValor.set(clave(marco, v.dir, nombre), v);
                out.push(v);
            }
        }
        const orden = out.map((v, i) => [v, i]);
        orden.sort((a, b) => (Number(!a[0].argumento) - Number(!b[0].argumento)) || (a[0].linea - b[0].linea) || (a[1] - b[1]));
        if (!visitadas.has(marco)) visitadas.set(marco, new Set());
        visitadas.get(marco).add(linea);
        const aLaVista = new Set(capas.flat().map(h => clave(marco, atO(die(h), A.nombre), atO(die(h), "L") || 0)));
        for (const k of [...nacidas]) if (k.startsWith(marco + "|") && !aLaVista.has(k)) nacidas.delete(k);
        return orden.map(x => x[0]);
    };

    // ── el montón ──
    const punteros = v => {
        const out = [];
        if (v.clase === "vector" && v.ptr) out.push([v.ptr, "vector", v]);
        if (["dueno", "puntero", "ref"].includes(v.clase) && v.ptr) out.push([v.ptr, "uno", v]);
        if (v.clase === "compartido" && v.ptr) out.push([v.ptr, "dentro", v]);
        if (v.clase === "excepcion") out.push([v.ptr, "mensaje", v]);
        if (v.clase === "string" && !v.local) out.push([v.ptr, "texto", v]);
        if (v.clase === "mapa") {
            for (const x of v.nodos) { out.push([x.dir, "nodo", x]); out.push(...punteros(x.clave), ...("valor" in x ? punteros(x.valor) : [])); }
            if (v.ptr) out.push([v.ptr, "cubetas", v]);
        }
        for (const c of [...(v.campos || []), ...(v.elementos || []), ...(v.dentro ? [v.dentro] : []), ...((v.objeto || {}).campos || [])]) out.push(...punteros(c));
        return out;
    };
    const tipoApuntado = v => {
        const t = v.tipo;
        const m = t.match(/^std::(?:unique|shared)_ptr<(.+)>$/);
        if (m) return m[1].replace(/\s*\[\]$/, "");
        return t.replace(/^const /, "").replace(/\s*(\*|&+)\s*(const)?$/, "").replace(/\s*\[\]$/, "");
    };
    const vtablas = new Map((tj.vtablas || []).map(([d, c]) => [d, c]));
    const conVptr = (off, hondo = 0) => {
        const d = die(base(off));
        if (!d || ![T.estructura, T.clase].includes(d.t) || hondo > 8) return false;
        return campos(off).some(c => (c.nombre || "").startsWith("_vptr") || (c.base && conVptr(c.tipo, hondo + 1)));
    };
    // el tipo al que apunta un dato, desde su propio tipo (más seguro que buscarlo por el nombre)
    const pintaMonton = marcos_ => {
        const bloques = [...monton.values()].filter(b => !b.olvidado).map(b => ({ ...b }));
        const porDir = new Map(bloques.filter(b => b.vivo).map(b => [b.dir, b]));
        for (const b of porDir.values()) if (b.tam <= 4096) b.bytes = hex(lee(b.dir, b.tam));
        const cola = [];
        for (const m of marcos_) for (const v of m.variables) if (!v.muerta) cola.push(...punteros(v));
        while (cola.length) {
            const [d, que, v] = cola.shift();
            let b = porDir.get(d), inicio = 0;
            if (!b && que === "dentro") {
                b = [...porDir.values()].find(x => x.dir < d && d < x.dir + x.tam) || null;
                inicio = b ? d - b.dir : 0;
            }
            if (!b || b.visto) continue;
            b.visto = true;
            if (que === "texto") b.texto = v.texto;
            else if (que === "mensaje") { b.texto = v.mensaje; b.mensaje_de = true; }
            else if (que === "nodo") {
                b.nodo = {};
                for (const k of ["clave", "valor", "izq", "der", "rojo", "cubeta", "sig"]) if (k in v) b.nodo[k] = v[k];
                delete b.bytes;
            } else if (que === "cubetas") {
                b.cubetas = [];
                for (let i = 0; i < Math.min(v.cubetas, 64); i++) { const x = v.nodos.find(x => x.cubeta === i); b.cubetas.push(x ? x.dir : 0); }
                delete b.bytes;
            } else if (que === "vector") {
                b.elementos = v.elementos; b.len = v.len; b.tam_el = v.tam_el;
                for (const e of v.elementos) cola.push(...punteros(e));
            } else {
                let tt = buscaTipo(tipoApuntado(v));
                if (tt == null) continue;
                let ts = tam(tt);
                if (!ts || ts > b.tam - inicio) continue;
                // una clase con métodos virtuales: lo que hay en el bloque es de su tipo de verdad (el de su vptr),
                // y es uno solo (mientras nace, la parte de la base todavía no llena el bloque)
                const poli = conVptr(tt);
                if (poli) {
                    const clase = vtablas.get(palabra(d) - sesgo);
                    const dt = clase != null ? buscaTipo(clase) : null;
                    if (dt != null && dt !== tt && tam(dt) && tam(dt) <= b.tam - inicio) { tt = dt; ts = tam(dt); }
                }
                let k = poli ? 1 : Math.floor((b.tam - inicio) / ts);
                if (inicio) { b.inicio = inicio; k = 1; }
                const xs = [];
                for (let j = 0; j < Math.min(k, 64); j++) xs.push(valor({ tipo: tt, dir: d + j * ts }, 1));
                Object.assign(b, { elementos: xs, len: k, tam_el: ts, uno: k === 1 });
                for (const e of xs) cola.push(...punteros(e));
            }
        }
        for (const b of bloques) {
            delete b.visto;
            if (b.excepcion && b.vivo && !("texto" in b) && !("elementos" in b)) b.texto = b.mensaje;
        }
        return bloques;
    };

    // ── los pasos ──
    const sinEntrarSet = new Set(sinEntrar);
    const pasos = [];
    let pendientes = [];   // los eventos aún sin paso
    const limpiaEventos = () => {
        const nacen = new Set(pendientes.filter(e => e.tipo === "pide").map(e => e.dir));
        for (const d of nacen) if (monton.has(d) && !monton.get(d).vivo) monton.get(d).olvidado = true;
        const out = pendientes.filter(e => !(["pide", "libera"].includes(e.tipo) && nacen.has(e.dir) && monton.get(e.dir)?.olvidado));
        pendientes = [];
        return out;
    };
    const aplicaEventos = evs => {
        for (const e of evs) {
            if (e.tipo === "pide") { monton.set(e.dir, { dir: e.dir, tam: e.tam, vivo: true }); pendientes.push(e.antes ? { tipo: "pide", dir: e.dir, tam: e.tam, antes: true } : { tipo: "pide", dir: e.dir, tam: e.tam }); }
            else if (e.tipo === "libera") { if (monton.has(e.dir)) { monton.get(e.dir).vivo = false; pendientes.push({ tipo: "libera", dir: e.dir }); } }
            else if (e.tipo === "nace" || e.tipo === "muere") {
                const k = clave(e.marco, e.dir);
                if (e.tipo === "muere") muertos.add(k); else muertos.delete(k);
                const ev = { tipo: e.tipo, clase: limpio(e.clase), dir: e.dir };
                if (e.especial && e.tipo === "nace") Object.assign(ev, { especial: e.especial, desde: e.desde });
                pendientes.push(ev);
            } else if (e.tipo === "lanza") {
                const ev = { tipo: "lanza", clase: limpio(e.clase), dir: e.dir };
                if (e.que != null) {
                    ev.que = e.que;
                    const b = monton.get(e.bloque);
                    if (b) { b.excepcion = ev.clase; b.mensaje = e.que; }
                }
                if (e.f != null && porDie.has(e.f)) { ev.linea = e.linea; ev.funcion = nombreCorto(porDie.get(e.f).nombre); }
                // el objeto lanzado: su memoria (fuera de los bloques que se siguen) se pone donde está, y se lee
                // como cualquier otra; si es de una clase del programa, va en el evento (como en rastro_gdb.py)
                if (e.bytes) {
                    mem.escribe(e.dir, e.bytes);
                    const tt = ev.clase.startsWith("std::") ? null : buscaTipo(ev.clase);
                    if (tt != null && tam(tt) && tam(tt) <= e.bytes.length / 2 && [T.estructura, T.clase].includes(die(base(tt))?.t)) {
                        try { ev.objeto = valor({ tipo: tt, dir: e.dir }, 1); } catch { /* nada */ }
                    }
                }
                pendientes.push(ev);
            } else if (e.tipo === "recoge") pendientes.push({ tipo: "recoge", clase: limpio(e.clase), dir: e.dir });
        }
    };
    for (const p of tj.pasos) {
        for (const [d, h] of p.memoria) mem.escribe(d, h);
        // las paradas de entrada: una llamada nueva en ese marco
        for (const rbp of p.entradas) {
            llamadas.set(rbp, (llamadas.get(rbp) || 0) + 1);
            for (const k of [...nacidas]) if (k.startsWith(rbp + "|")) nacidas.delete(k);
            visitadas.delete(rbp);
        }
        aplicaEventos(p.eventos);
        const ev = limpiaEventos();
        vivos = p.vivos || [];
        // la pila de un hilo (el que avanza, y luego cada uno de los demás, como pila() en rastro_gdb.py)
        const pilaDe = (marcos, rsp) => {
            pilaSP = rsp;
            return marcos.map((m, i) => {
                const f = porDie.get(m.f);
                const marco = { funcion: f, rbp: m.rbp };
                const pc = i === 0 ? m.pc : m.pc - 1;
                const x = { funcion: nombreCorto(f.nombre), linea: m.linea, marco: m.rbp, variables: variables(marco, m.linea, pc) };
                if ((llamadas.get(m.rbp) || 0) > 1) x.llamada = llamadas.get(m.rbp);
                const e = especialDe(f.nombre);
                if (e) x.especial = e;
                return x;
            });
        };
        const pila = pilaDe(p.pila, p.rsp);
        // los demás hilos, por orden de nacimiento: el que acaba de nacer aún no tiene pila del programa
        const otros = (p.hilos || []).map(h => {
            const o = { hilo: h.hilo, pila: h.nuevo ? [] : pilaDe(h.pila, h.rsp) };
            if (h.espera) o.espera = h.espera;
            if (h.nuevo) o.nuevo = true;
            return o;
        });
        const g = globales();
        const paso = { linea: pila[0].linea, pila, monton: pintaMonton([...pila, ...otros.flatMap(h => h.pila), ...(g.length ? [{ variables: g }] : [])]), escribe: p.escribe };
        if (g.length) paso.globales = g;
        if (p.quedan != null) paso.quedan = p.quedan;
        if (p.hilo != null) {
            paso.hilo = p.hilo;
            paso.hilos = otros;
            if (p.espera) paso.espera = p.espera;
        }
        if (ev.length) paso.eventos = ev;
        if (p.vuelve) {
            const f = porDie.get(p.vuelve.f);
            const r = { funcion: nombreCorto(p.vuelve.funcion) };
            const fd = die(f ? f.die : null);
            const tr = ref(fd, A.tipo) ?? ref(die(ref(fd, A.especificacion)), A.tipo) ?? ref(die(ref(fd, 0x31)), A.tipo);
            if (tr != null) {
                const cod = codigoDe(tr);
                if (["int", "bool", "char", "real", "enum"].includes(cod)) {
                    const sz = tam(tr);
                    const bs = cod === "real" ? desdeHex(p.vuelve.xmm0).slice(0, sz) : desdeHex(p.vuelve.rax).slice(0, sz);
                    try { r.valor = valor({ tipo: tr, dir: null, bytes: bs }); } catch { /* nada */ }
                }
            }
            paso.vuelve = r;
        }
        pasos.push(paso);
    }
    // el final
    aplicaEventos(tj.fin.eventos);
    const ult = pasos.length ? pasos[pasos.length - 1].linea : null;
    const termina = { linea: ult, eventos: [] };
    const senal = tj.fin.senal ? SENALES[tj.fin.senal] || "SIG" + tj.fin.senal : null;
    if (senal) {
        if (tj.fin.linea) termina.linea = tj.fin.linea;
        termina.senal = senal;
        termina.eventos = limpiaEventos().filter(e => e.tipo === "lanza");
    } else {
        // todos los hilos esperan algo que nadie va a hacer: el programa se ha quedado colgado
        if (tj.fin.interbloqueo) termina.interbloqueo = true;
        termina.eventos = limpiaEventos();
    }
    const hechos = sinRebotes(pasos, codigo);
    // con hilos, todos los pasos dicen de quién son (los de antes del primer hilo nuevo, del de main)
    if (tj.fin.hilos) for (const p of hechos) { if (p.hilo == null) p.hilo = 1; if (p.hilos == null) p.hilos = []; }
    return { pasos: hechos, fin: termina, cortado: !!tj.fin.cortado, salida: tj.salida, codigo_salida: senal || tj.fin.interbloqueo ? null : tj.fin.codigo, hilos: !!tj.fin.hilos };
}

// GCC lleva a la llave final de main la limpieza de una lista de inicialización: la flecha bajaba a la
// última línea y volvía. Esos pasos se quitan; lo que escribieran pasa al siguiente.
function sinRebotes(ps, codigo) {
    const ls = codigo.split("\n");
    const ini = ls.findIndex(l => /^int main\(/.test(l));
    if (ini < 0) return ps;
    let fin = null;
    for (let j = ini + 1; j < ls.length; j++) if (ls[j].trimEnd() === "}") { fin = j + 1; break; }
    const soloMain = q => q != null && q.pila.length === 1 && q.pila[0].funcion === "main";
    const junta = (de, a) => {
        if (de.escribe) a.escribe = de.escribe + (a.escribe || "");
        if (de.eventos && de.eventos.length) a.eventos = [...de.eventos, ...(a.eventos || [])];
    };
    const out = [];
    let quitado = false;
    ps.forEach((p, i) => {
        const sig = i + 1 < ps.length ? ps[i + 1] : null;
        const ant = out.length ? out[out.length - 1] : null;
        if (soloMain(p) && p.linea === fin && soloMain(sig) && sig.linea < fin && soloMain(ant)) { junta(p, sig); quitado = true; return; }
        if (quitado && soloMain(ant) && soloMain(p) && ant.linea === p.linea) { junta(ant, p); out[out.length - 1] = p; return; }
        quitado = false;
        out.push(p);
    });
    return out;
}
