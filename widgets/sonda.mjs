// sonda.mjs · convierte lo que escribe herramientas/sonda.h en una traza como las del libro
// (las de herramientas/rastro_gdb.py), para que el laboratorio pueda dibujar paso a paso un programa que el
// lector ha cambiado. La sonda solo cuenta lo que ha pasado (paradas, bytes que cambian, bloques del montón,
// constructores y destructores); aquí se leen esos bytes con los tipos del DWARF, con las mismas reglas que
// rastro_gdb.py: qué variable ha nacido, cuál ha muerto, cómo se llama cada tipo, qué señala cada puntero.
//
//   import { traza } from "./sonda.mjs";
//   const t = traza(stderrDeLaSonda, fuente);   // → { pasos, fin, cortado }

// ── la memoria: lo que ha ido contando la sonda ──────────────────────────────────────────────────────────
class Memoria {
  constructor() { this.paginas = new Map(); this.zonas = null; this.legible = null; }
  // como gdb: leer donde no hay memoria es un error (un puntero o una referencia a ninguna parte)
  comprueba(d, n) {
    if (!this.legible || n <= 0) return;
    if (!this.legible(d) || !this.legible(d + n - 1)) throw new RangeError("no se puede leer 0x" + d.toString(16));
  }
  pon(d, bytes) {
    for (let i = 0; i < bytes.length; ) {
      const a = d + i, base = a - (a % 4096), desde = a - base;
      let p = this.paginas.get(base);
      if (!p) { p = new Uint8Array(4096); this.paginas.set(base, p); }
      const n = Math.min(4096 - desde, bytes.length - i);
      p.set(bytes.subarray(i, i + n), desde);
      i += n;
    }
  }
  lee(d, n) {
    this.comprueba(d, n);
    const out = new Uint8Array(Math.max(0, n));
    for (let i = 0; i < n; ) {
      const a = d + i, base = a - (a % 4096), desde = a - base;
      const k = Math.min(4096 - desde, n - i);
      const p = this.paginas.get(base);
      if (p) out.set(p.subarray(desde, desde + k), i);
      i += k;
    }
    return out;
  }
  u(d, n) { let x = 0n; const b = this.lee(d, n); for (let i = n - 1; i >= 0; i--) x = (x << 8n) | BigInt(b[i]); return x; }
  palabra(d) { return Number(this.u(d, 8)); }
  u32(d) { return Number(this.u(d, 4)); }
  cadena(d, maximo = 4096) {
    this.comprueba(d, 1);
    const xs = [];
    for (let i = 0; i < maximo; i++) {
      if (this.legible && !this.legible(d + i)) break;
      const c = this.lee(d + i, 1)[0];
      if (!c) break;
      xs.push(c);
    }
    return texto(Uint8Array.from(xs));
  }
}

const hex = (b) => Array.from(b, (x) => x.toString(16).padStart(2, "0")).join("");
const deB64 = (s) => { const t = typeof atob === "function" ? atob(s) : Buffer.from(s, "base64").toString("latin1"); const b = new Uint8Array(t.length); for (let i = 0; i < t.length; i++) b[i] = t.charCodeAt(i); return b; };
const deHex = (s) => { const b = new Uint8Array(s.length >> 1); for (let i = 0; i < b.length; i++) b[i] = parseInt(s.substr(2 * i, 2), 16); return b; };
const texto = (b) => new TextDecoder("utf-8").decode(b);
const leLE = (n, tam = 8) => { const b = new Uint8Array(tam); let x = BigInt(n); for (let i = 0; i < tam; i++) { b[i] = Number(x & 0xffn); x >>= 8n; } return b; };

// ── los números como los escribe Python (repr) ───────────────────────────────────────────────────────────
function reprFloat(x) {
  if (Number.isNaN(x)) return "nan";
  if (x === Infinity) return "inf";
  if (x === -Infinity) return "-inf";
  if (x === 0) return Object.is(x, -0) ? "-0.0" : "0.0";
  const e = x.toExponential();                      // las cifras más cortas que vuelven al mismo número
  const m = /^(-?)(\d)(?:\.(\d+))?e([+-]\d+)$/.exec(e);
  const signo = m[1], cifras = m[2] + (m[3] || ""), exp = parseInt(m[4], 10);
  if (exp >= -5 && exp < 16) {
    if (exp >= 0) {
      const ent = cifras.length > exp + 1 ? cifras.slice(0, exp + 1) : cifras + "0".repeat(exp + 1 - cifras.length);
      const dec = cifras.length > exp + 1 ? cifras.slice(exp + 1) : "0";
      return signo + ent + "." + dec;
    }
    return signo + "0." + "0".repeat(-exp - 1) + cifras;
  }
  const man = cifras.length > 1 ? cifras[0] + "." + cifras.slice(1) : cifras;
  return signo + man + "e" + (exp < 0 ? "-" : "+") + String(Math.abs(exp)).padStart(2, "0");
}
function decimal(x, tam) {
  if (!Number.isFinite(x)) return reprFloat(x);
  if (tam === 4) {
    for (let c = 1; c < 18; c++) {
      const y = Number(x.toPrecision(c));
      if (Math.fround(y) === Math.fround(x)) return reprFloat(y);
    }
  }
  return reprFloat(x);
}

// ── los tipos, como los escribiría una persona (limpio de rastro_gdb) ────────────────────────────────────
function quita(t, plantilla) {
  let i = 0;
  const re = new RegExp(",\\s*" + plantilla.replace(/[.*+?^${}()|[\]\\]/g, "\\$&") + "<", "g");
  for (;;) {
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
  t = t.split("std::__cxx11::").join("std::").split("std::__1::").join("std::");
  t = t.replace(/std::basic_string<char, std::char_traits<char>, std::allocator<char> ?>/g, "std::string");
  t = t.replace(/std::basic_string_view<char, std::char_traits<char> ?>/g, "std::string_view");
  for (const p of ["std::allocator", "std::default_delete", "std::less", "std::hash", "std::equal_to"]) t = quita(t, p);
  return t.replace(/\s+>/g, ">").trim().replace(/ &$/, "&").replace(/ \*( const)?$/, "*");
}

// gdb escribe los nombres de los tipos fundamentales a su manera: «unsigned long» y no «long unsigned int»
const CANONICOS = [
  [/\blong long unsigned int\b/g, "unsigned long long"], [/\blong unsigned int\b/g, "unsigned long"],
  [/\bshort unsigned int\b/g, "unsigned short"], [/\blong long int\b/g, "long long"], [/\blong int\b/g, "long"],
  [/\bshort int\b/g, "short"],
];
const canonico = (s) => CANONICOS.reduce((a, [re, r]) => a.replace(re, r), s);

const T = { array: 0x01, clase: 0x02, enum: 0x04, puntero: 0x0f, ref: 0x10, estructura: 0x13, funcion: 0x15, typedef: 0x16,
  union: 0x17, miembro: 0x0d, base: 0x1c, subrango: 0x21, fundamental: 0x24, constante: 0x26, enumerador: 0x28,
  volatil: 0x35, refd: 0x42, arg: 0x2f, argv: 0x30, puntero_miembro: 0x1f, sin_especificar: 0x3b };
const COMPUESTO = new Set([T.clase, T.estructura, T.union]);

// ── la descripción del programa (@@T) ────────────────────────────────────────────────────────────────────
class Tipos {
  constructor(lista) {
    this.por = new Map();
    for (const [off, tag, nombre, tam, sub, enc, hijos] of lista) this.por.set(off, { off, tag, nombre, tam, sub, enc, hijos });
    this.porNombre = null;
    this.sinteticos = 0;
  }
  t(x) { return typeof x === "object" ? x : this.por.get(x) || null; }
  sub(t) { return t && t.sub ? this.t(t.sub) : null; }
  // un tipo que no está en el DWARF (const K de los nodos de un map)
  constante(t) { return { off: "c" + (this.sinteticos++), tag: T.constante, nombre: "", tam: 0, sub: t, enc: 0, hijos: [] }; }
  // sin typedef ni const: lo que gdb llama strip_typedefs().unqualified(), y si era const
  desnudo(t) {
    let c = false;
    for (let k = 0; t && k < 32; k++) {
      if (t.tag === T.typedef) t = this.sub(t);
      else if (t.tag === T.constante) { c = true; t = this.sub(t); }
      else if (t.tag === T.volatil) t = this.sub(t);
      else break;
    }
    return { t, c };
  }
  tam(t) {
    t = this.t(t);
    if (!t) return 0;
    if (t.tag === T.puntero || t.tag === T.ref || t.tag === T.refd || t.tag === T.puntero_miembro) return 8;
    if (t.tag === T.typedef || t.tag === T.constante || t.tag === T.volatil) return this.tam(this.sub(t));
    if (t.tag === T.array) {
      let n = this.tam(this.sub(t));
      for (const h of t.hijos) if (h[0] === T.subrango) n *= h[2] + 1;
      return t.tam || n;
    }
    return t.tam || 0;
  }
  alineacion(t) {
    const { t: d } = this.desnudo(this.t(t));
    if (!d) return 1;
    if (d.tag === T.puntero || d.tag === T.ref || d.tag === T.refd) return 8;
    if (d.tag === T.array) return this.alineacion(this.sub(d));
    if (d.tag === T.fundamental || d.tag === T.enum) return Math.min(this.tam(d) || 1, 16);
    if (COMPUESTO.has(d.tag)) {
      const ms = d.hijos.filter((h) => h[0] === T.miembro || h[0] === T.base);
      if (ms.length && !/^(std|__gnu_cxx)::/.test(d.nombre) || /^std::pair</.test(d.nombre)) return ms.reduce((a, h) => Math.max(a, this.alineacion(h[3])), 1);
      const n = this.tam(d);
      let a = 1;
      while (a < 8 && n % (a * 2) === 0) a *= 2;
      return a;
    }
    return 1;
  }
  // los argumentos de tipo de una plantilla; los que la sonda ha sacado del nombre traen su modificador
  args(t) {
    if (!t) return [];
    return t.hijos.filter((h) => h[0] === T.arg).map((h) => {
      let x = this.t(h[3]);
      if (!x) return null;
      if (h[1] === "const" || h[1] === "const*") x = this.constante(x);
      if (h[1] === "*" || h[1] === "const*") x = { off: "p" + (this.sinteticos++), tag: T.puntero, nombre: "", tam: 8, sub: x, enc: 0, hijos: [] };
      return x;
    });
  }
  valores(t) { return t ? t.hijos.filter((h) => h[0] === T.argv).map((h) => h[2]) : []; }
  // el nombre como lo escribe gdb (str(tipo)): con los typedef de dentro
  nombre(t) {
    t = this.t(t);
    if (!t) return "void";
    switch (t.tag) {
      case T.fundamental: case T.typedef: case T.clase: case T.estructura: case T.union: case T.enum:
        return canonico(t.nombre.endsWith("::") ? t.nombre.slice(0, -2) : t.nombre) || "{...}";
      case T.sin_especificar: return t.nombre || "decltype(nullptr)";
      case T.constante: case T.volatil: {
        const q = t.tag === T.constante ? "const" : "volatile";
        const s = this.sub(t);
        if (s && (s.tag === T.puntero || s.tag === T.ref || s.tag === T.refd)) return this.nombre(s) + " " + q;
        return q + " " + this.nombre(s);
      }
      case T.puntero: {
        const s = this.sub(t);
        if (s && s.tag === T.funcion) return this.funcion(s, "(*)");
        const n = this.nombre(s);
        return n.endsWith("*") ? n + "*" : n + " *";
      }
      case T.ref: case T.refd: {
        const n = this.nombre(this.sub(t)), r = t.tag === T.ref ? "&" : "&&";
        return n.endsWith("*") ? n + r : n + " " + r;
      }
      case T.array: {
        let n = this.nombre(this.sub(t)) + " ";
        const rs = t.hijos.filter((h) => h[0] === T.subrango);
        for (const h of rs) n += h[2] >= 0 ? "[" + (h[2] + 1) + "]" : "[]";
        return rs.length ? n : n + "[]";
      }
      case T.funcion: return this.funcion(t, "");
      default: return t.nombre || "?";
    }
  }
  funcion(t, en) {
    const r = this.nombre(this.sub(t));
    return r + " " + en + "(" + t.hijos.filter((h) => h[0] === 0x05).map((h) => this.nombre(h[3])).join(", ") + ")";
  }
  // str(t.strip_typedefs()): el typedef de fuera se quita, el const se queda
  sinTypedef(t) {
    const { t: d, c } = this.desnudo(this.t(t));
    if (!c) return this.nombre(d);
    if (d && (d.tag === T.puntero || d.tag === T.ref || d.tag === T.refd)) return this.nombre(d) + " const";
    return "const " + this.nombre(d);
  }
  buscar(nombre) {
    if (!this.porNombre) {
      this.porNombre = new Map();
      for (const t of this.por.values()) {
        if (![T.fundamental, T.typedef, T.clase, T.estructura, T.union, T.enum].includes(t.tag) || !t.nombre || t.nombre.endsWith("::")) continue;
        const k = limpio(this.nombre(t));
        const ya = this.porNombre.get(k);
        if (!ya || (ya.tag === T.typedef && t.tag !== T.typedef) || (!this.tam(ya) && this.tam(t))) this.porNombre.set(k, t);
      }
    }
    return this.porNombre.get(nombre) || null;
  }
}

// ── nombres de funciones (nombre_de, especial_de, partes) ────────────────────────────────────────────────
export function nombreDe(n) {
  n = (n || "?").replace(/\[abi:\w+\]/g, "");
  if (n.includes("lambda") || n.startsWith("operator()")) return "la lambda";
  n = n.replace(/std::formatter<(\w+), char>/g, "std::formatter<$1>");
  if (/::operator\(\)/.test(n)) return limpio(n.replace(/::operator\(\)(\(.*\))?( const)?$/, "")) + "::operator()";
  const corto = n.replace(/\(.*\)( const)?$/, "");
  return limpio(corto !== n ? corto : sinArgumentos(n)) || n;
}
// lo que va antes del primer paréntesis fuera de <> (un nombre largo puede llegar cortado)
function sinArgumentos(n) {
  let nivel = 0;
  for (let i = 0; i < n.length; i++) {
    if (n[i] === "<") nivel++;
    else if (n[i] === ">") nivel--;
    else if (n[i] === "(" && nivel === 0 && i > 0) return n.slice(0, i);
  }
  return n;
}
function especialDe(n) {
  n = (n || "").replace(/\[abi:\w+\]/g, "");
  const m = /^(?:.*::)?(\w+)::(\w+|operator=)\((.*)\)$/.exec(n);
  if (!m || (m[2] !== m[1] && m[2] !== "operator=")) return null;
  const clase = m[1], arg = m[3].replace(/ /g, "");
  if (new RegExp("^(?:.*::)?" + clase + "&&$").test(arg)) return "movimiento";
  if (new RegExp("^(?:(?:.*::)?" + clase + "const&|const(?:.*::)?" + clase + "&)$").test(arg)) return "copia";
  return null;
}
const SENALES = { 4: "SIGILL", 6: "SIGABRT", 7: "SIGBUS", 8: "SIGFPE", 11: "SIGSEGV", 5: "SIGTRAP", 13: "SIGPIPE" };

// ── la traza ─────────────────────────────────────────────────────────────────────────────────────────────
export function traza(salida, fuente = "") {
  const regs = [];
  const re = /@@([A-Z])(?: ([^\n]*))?/g;
  for (let m; (m = re.exec(salida)); ) regs.push([m[1], m[2] || ""]);
  const tRec = regs.find((r) => r[0] === "T");
  if (!tRec) return { pasos: [], fin: { linea: null, eventos: [] }, cortado: false, error: (regs.find((r) => r[0] === "E") || [, "la sonda no ha arrancado"])[1] };
  const desc = JSON.parse(tRec[1]);
  const tipos = new Tipos(desc.tipos);
  const funcs = desc.funciones.map(([nombre, lo, hi, vars, rt, fin, decl]) => ({ nombre, lo, hi, vars, rt, fin, decl, corto: nombreDe(nombre) }));
  const conCodigo = new Set(desc.lineas || []);
  const mem = new Memoria();
  const zonas = [];
  const zA = regs.find((r) => r[0] === "A");
  if (zA) { const xs = zA[1].trim().split(/\s+/).map((x) => parseInt(x, 16)); for (let i = 0; i + 1 < xs.length; i += 2) zonas.push([xs[i], xs[i + 1]]); }

  const monton = new Map();          // dirección → {dir, tam, vivo}
  let eventos = [];
  const enVuelo = [];
  const muertos = new Set();
  const ultimoValor = new Map();
  const nacidas = new Map();
  const visitadas = new Map();
  const llamadas = new Map();
  const vistasLlamadas = new Set();
  let devuelto = [];
  let escrito = [];
  let pilaSP = null;
  const pasos = [];
  let cortado = false, senal = null, terminado = false;

  if (zonas.length) {
    let pilaHi = 0;
    for (const [, h] of zonas) if (h >= 0x7f0000000000 && h < 0x800000000000) pilaHi = Math.max(pilaHi, h);
    mem.legible = (d) => {
      if (pilaHi && d < pilaHi && d >= pilaHi - (64 << 20)) return true;      // la pila crece hacia abajo
      for (const [l, h] of zonas) if (d >= l && d < h) return true;
      for (const b of monton.values()) if (d >= b.dir && d < b.dir + b.tam + 4096) return true;
      return false;
    };
  }
  // ¿es de alguien la dirección d? En la pila, si está por encima del tope; en el montón, si su bloque vive
  const vivoEn = (d) => {
    if (pilaSP !== null && Math.abs(d - pilaSP) < (8 << 20)) return d >= pilaSP;
    for (const b of monton.values()) if (b.dir <= d && d < b.dir + Math.max(b.tam, 1)) return b.vivo;
    return true;
  };

  // ── valor: un dato de la memoria, como rastro_gdb.valor ──
  function valor(t0, dir, hondo = 0) {
    t0 = tipos.t(t0);
    const { t } = tipos.desnudo(t0);
    let n = limpio(tipos.sinTypedef(t0));
    const alias = /\b(u?int(?:8|16|32|64)_t|size_t)$/.exec(tipos.nombre(t0));
    if (alias) n = "std::" + alias[1];
    const out = { tipo: n, dir, tam: tipos.tam(t) };
    if (!t) return Object.assign(out, { clase: "otro", valor: "?" });
    if ((t.tag === T.ref || t.tag === T.refd) && n.includes("tuple_element<")) {
      const dentro = tipos.desnudo(tipos.sub(t));
      const c = dentro.c || tipos.nombre(tipos.sub(t)).includes(" const");
      out.tipo = n = (c ? "const " : "") + limpio(tipos.nombre(dentro.t)) + "&";
    }
    if (t.tag === T.ref || t.tag === T.refd) {
      const p = mem.palabra(dir);
      Object.assign(out, { clase: "ref", tam: 8, ptr: p, dir: null });
      if (!vivoEn(p)) out.colgada = true;
      else if (hondo < 2) out.vale = valor(tipos.sub(t), p, 2);
      return out;
    }
    if (tipos.nombre(t).startsWith("__gnu_cxx::__normal_iterator<")) {
      const [pt, cont] = tipos.args(t);
      const el = tipos.sub(pt);
      const elConst = el && (el.tag === T.constante || tipos.desnudo(el).c);
      Object.assign(out, { clase: "puntero", ptr: mem.palabra(dir), iterador: true, bytes: dir !== null ? hex(mem.lee(dir, 8)) : "",
        tipo: (tipos.nombre(t0).startsWith("const ") ? "const " : "") + limpio(tipos.nombre(cont)) + (elConst ? "::const_iterator" : "::iterator") });
      return out;
    }
    const tam = tipos.tam(t);
    if (dir !== null && tam <= 4096) out.bytes = hex(mem.lee(dir, tam));
    const nt = limpio(tipos.nombre(t));
    if (t.tag === T.fundamental || t.tag === T.enum) Object.assign(out, escalar(t, nt, mem.lee(dir, tam)));
    else if (t.tag === T.puntero) {
      const p = mem.palabra(dir), s = tipos.sub(t);
      Object.assign(out, { clase: "puntero", ptr: p });
      if (s && s.tag === T.funcion) {
        const f = funcs.find((x) => x.lo === p);
        Object.assign(out, { clase: "funcion", valor: f ? f.nombre : "0x" + p.toString(16) });
      } else if (limpio(tipos.nombre(tipos.desnudo(s).t)) === "char" && p) {
        try { out.cadena = Array.from(mem.cadena(p)).slice(0, 80).join(""); } catch (e) { if (!(e instanceof RangeError)) throw e; }
      }
    } else if (t.tag === T.array) {
      const el = tipos.sub(t), sz = tipos.tam(el);
      const r = t.hijos.find((h) => h[0] === T.subrango);
      const hasta = r ? r[2] : -1;
      const xs = [];
      for (let i = 0; i <= Math.min(hasta, 63); i++) xs.push(valor(el, dir + i * sz, hondo + 1));
      Object.assign(out, { clase: "array", elementos: xs });
      if (limpio(tipos.nombre(tipos.desnudo(el).t)) === "char") {
        const b = mem.lee(dir, tam), k = b.indexOf(0);
        out.texto = texto(k < 0 ? b : b.subarray(0, k));
      }
    } else if (COMPUESTO.has(t.tag)) {
      const hechos = { s: null, o: null };
      Object.assign(out, deClase(t, nt, dir, hondo, hechos));
      if (nt === "std::string" && hechos.s !== null) out.bytes = hechos.s;
      if ((out.clase === "opcional" || out.clase === "variante") && hechos.o !== null) out.bytes = hechos.o;
      if (out.bytes && out.campos && out.campos.length && dir !== null) {
        let crudo = deHex(out.bytes);
        if (out.campos.every((c) => "desp" in c)) {
          const l = new Uint8Array(crudo.length);
          for (const c of out.campos) {
            const trozo = c.bytes ? deHex(c.bytes) : c.clase === "ref" ? leLE(c.ptr) : crudo.subarray(c.desp, c.desp + (c.tam || 0));
            l.set(trozo.subarray(0, Math.max(0, l.length - c.desp)), c.desp);
          }
          crudo = l;
        }
        for (const c of out.campos)
          if (c.bytes && c.dir !== null && c.dir !== undefined && c.dir - dir >= 0 && c.dir - dir < crudo.length) {
            const trozo = deHex(c.bytes);
            crudo.set(trozo.subarray(0, crudo.length - (c.dir - dir)), c.dir - dir);
          }
        out.bytes = hex(crudo);
      }
      out.tipo = n;
      if (out.clase === "objeto" && (n.includes("{...}") || n.includes("lambda"))) {
        out.tipo = "lambda";
        out.lambda = true;
        for (const c of out.campos) c.nombre = c.nombre.replace(/^__/, "");
      }
      if (out.clase === "opcional" || out.clase === "variante") out.tipo = n.replace(/\bunsigned long\b/g, "std::size_t");
      if (out.clase === "mapa") delete out.bytes;
      if (["otro", "cerrojo", "hilo", "guarda"].includes(out.clase) && n.startsWith("std::")) delete out.bytes;
    } else Object.assign(out, { clase: "otro", valor: "?" });
    return out;
  }

  function escalar(t, nt, b) {
    const tam = b.length;
    let x = 0n;
    for (let i = tam - 1; i >= 0; i--) x = (x << 8n) | BigInt(b[i]);
    const conSigno = t.tag === T.enum ? false : t.enc === 5 || t.enc === 6 || (t.enc === 0x0d);
    if (t.tag === T.enum) {
      const e = t.hijos.find((h) => h[0] === T.enumerador && BigInt.asUintN(tam * 8, BigInt(h[2])) === x);
      const base = (t.nombre || "").replace(/::$/, "");
      return { clase: "entero", valor: e ? (base ? base + "::" : "") + e[1] : String(x) };
    }
    if (t.enc === 2) return { clase: "bool", valor: x ? "true" : "false" };
    if (nt === "char") {
      const c = Number(x & 0xffn);
      return { clase: "char", valor: c >= 32 && c < 127 ? String.fromCharCode(c) : "\\x" + c.toString(16).padStart(2, "0") };
    }
    if (t.enc === 4) {
      const dv = new DataView(b.buffer, b.byteOffset, tam);
      const f = tam === 4 ? dv.getFloat32(0, true) : tam === 8 ? dv.getFloat64(0, true) : NaN;
      return { clase: "real", valor: decimal(f, tam) };
    }
    return { clase: "entero", valor: String(conSigno ? BigInt.asIntN(tam * 8, x) : x) };
  }

  function deClase(t, nt, dir, hondo, hechos) {
    const [a0] = tipos.args(t);
    if (nt === "std::string") {
      const p = mem.palabra(dir), k = mem.palabra(dir + 8);
      const local = p === dir + 16;
      if (tipos.tam(t) === 32) {
        const crudo = mem.lee(dir, 32);
        const desde = local && k >= 0 && k < 16 ? 16 + k + 1 : 24;
        crudo.fill(0, desde);
        hechos.s = hex(crudo);
      }
      const vive = local || vivoEn(p);
      const o = { clase: "string", ptr: p, len: k, cap: local ? 15 : mem.palabra(dir + 16), local,
        texto: k >= 0 && k < 1e6 && vive ? texto(mem.lee(p, Math.min(k, 400))) : "" };
      if (!vive) o.liberado = true;
      return o;
    }
    if (nt === "std::string_view") {
      const k = mem.palabra(dir), p = mem.palabra(dir + 8);
      if (!vivoEn(p)) return { clase: "vista", ptr: p, len: k, texto: "", liberado: true };
      return { clase: "vista", ptr: p, len: k, texto: texto(mem.lee(p, Math.min(k, 400))) };
    }
    if (nt.startsWith("std::vector<") && !nt.startsWith("std::vector<bool")) {
      const a = mem.palabra(dir), b = mem.palabra(dir + 8), c = mem.palabra(dir + 16);
      const sz = tipos.tam(a0) || 1;
      const k = Math.floor((b - a) / sz);
      const xs = [];
      for (let j = 0; j < Math.min(k, 64); j++) xs.push(valor(a0, a + j * sz, hondo + 1));
      return { clase: "vector", ptr: a, len: k, cap: Math.floor((c - a) / sz), elementos: xs, tam_el: sz };
    }
    if (nt.startsWith("std::unique_ptr<")) return { clase: "dueno", ptr: mem.palabra(dir) };
    if (nt.startsWith("std::shared_ptr<")) {
      const pi = mem.palabra(dir + 8);
      return { clase: "compartido", ptr: mem.palabra(dir), cuenta: pi ? mem.u32(pi + 8) : 0, control: pi };
    }
    if (nt.startsWith("std::array<")) {
      const xs = [];
      if (tipos.tam(t) > 1) {
        const sz = tipos.tam(a0), n = tipos.valores(t)[0] || 0;
        for (let i = 0; i < Math.min(n, 64); i++) xs.push(valor(a0, dir + i * sz, hondo + 1));
      }
      return { clase: "array", elementos: xs };
    }
    if (/^std::(unordered_)?(map|set|multimap|multiset)</.test(nt)) return mapa(t, nt, dir, hondo);
    if (nt.startsWith("std::optional<")) return opcional(t, dir, hondo, hechos);
    if (nt.startsWith("std::variant<")) return variante(t, dir, hondo, hechos);
    if (nt === "std::source_location") {
      const imp = mem.palabra(dir);
      if (!imp) return { clase: "otro", valor: "vacío" };
      return { clase: "otro", valor: "línea " + mem.u32(imp + 16) + ", en " + mem.cadena(mem.palabra(imp + 8)) };
    }
    if (nt === "std::mutex") {
      const cerrado = mem.u32(dir);
      return { clase: "cerrojo", cogido: cerrado !== 0, de: cerrado ? 1 : 0 };
    }
    if (/^std::(j?thread)$/.test(nt)) {
      const p = mem.palabra(nt === "std::jthread" ? dir + 8 : dir);
      return { clase: "hilo", hilo: p ? 2 : 0, unido: p === 0 };
    }
    if (/^std::(lock_guard|scoped_lock|unique_lock)<std::mutex>$/.test(nt)) return { clase: "guarda", ptr: mem.palabra(dir) };
    if (/^std::atomic<(int|long|unsigned int|unsigned long|bool)>$/.test(nt)) {
      const x = valor(a0, dir, hondo + 1);
      return { clase: x.clase, valor: x.valor, atomico: true };
    }
    if (nt.startsWith("std::")) return { clase: "otro", valor: "…" };
    const campos = [];
    for (const h of t.hijos) {
      const [tag, nombre, loc, sub, art] = h;
      if (tag === T.base) {
        for (const c of valor(sub, dir + Math.max(loc, 0), hondo + 1).campos || []) campos.push(c);
        continue;
      }
      if (tag !== T.miembro || !nombre || art) continue;
      const x = valor(sub, dir + Math.max(loc, 0), hondo + 1);
      x.nombre = nombre;
      x.desp = Math.max(loc, 0);
      campos.push(x);
    }
    return { clase: "objeto", campos };
  }

  function mapa(t, nt, dir, hondo) {
    const desordenado = nt.startsWith("std::unordered_");
    const claseM = /^std::((?:unordered_)?(?:multi)?(?:map|set))</.exec(nt)[1];
    const esSet = claseM.endsWith("set");
    const [k, v] = tipos.args(t);
    const kc = esSet ? k : tipos.constante(k);
    const segundo = esSet ? 0 : Math.ceil(tipos.tam(k) / tipos.alineacion(v)) * tipos.alineacion(v);
    const nodos = [];
    const nodo = (d, desp) => esSet ? { dir: d, clave: valor(kc, d + desp, hondo + 1) }
      : { dir: d, clave: valor(kc, d + desp, hondo + 1), valor: valor(v, d + desp + segundo, hondo + 1) };
    const out = { clase: "mapa", de: claseM };
    if (!desordenado) {
      const n = mem.palabra(dir + 40);
      const enOrden = (d, prof = 0) => {
        if (!d || prof > 64 || nodos.length >= 64) return;
        const izq = mem.palabra(d + 16), der = mem.palabra(d + 24);
        enOrden(izq, prof + 1);
        const x = nodo(d, 32);
        x.izq = izq; x.der = der; x.rojo = mem.u32(d) === 0;
        nodos.push(x);
        enOrden(der, prof + 1);
      };
      const raiz = mem.palabra(dir + 16);
      enOrden(raiz);
      Object.assign(out, { len: n, raiz });
    } else {
      const n = mem.palabra(dir + 24), cub = mem.palabra(dir), nc = mem.palabra(dir + 8);
      const primero = new Map();
      for (let i = 0; i < Math.min(nc, 512); i++) {
        const pre = mem.palabra(cub + 8 * i);
        if (pre) primero.set(mem.palabra(pre), i);
      }
      let d = mem.palabra(dir + 16), i = null;
      while (d && nodos.length < 64) {
        if (primero.has(d)) i = primero.get(d);
        const x = nodo(d, 8);
        x.cubeta = i; x.sig = mem.palabra(d);
        nodos.push(x);
        d = mem.palabra(d);
      }
      Object.assign(out, { len: n, cubetas: nc, ptr: cub !== dir + 48 ? cub : 0 });
    }
    out.nodos = nodos;
    return out;
  }

  function opcional(t, dir, hondo, hechos) {
    const [tt] = tipos.args(t);
    const de = tipos.tam(tt);
    const tiene = mem.lee(dir + de, 1)[0] !== 0;
    const out = { clase: "opcional", tiene, dentro: null };
    const crudo = new Uint8Array(tipos.tam(t));
    if (tiene) {
      const x = valor(tt, dir, hondo + 1);
      out.dentro = x;
      if (x.bytes) crudo.set(deHex(x.bytes).subarray(0, crudo.length));
    }
    if (de < crudo.length) crudo[de] = tiene ? 1 : 0;
    out.desp_marca = de;
    out.tam_dentro = tipos.tam(tt);
    hechos.o = hex(crudo);
    return out;
  }

  function variante(t, dir, hondo, hechos) {
    const ts = tipos.args(t);
    const al = ts.reduce((a, x) => Math.max(a, tipos.alineacion(x)), 1);
    const u = Math.ceil(ts.reduce((a, x) => Math.max(a, tipos.tam(x)), 0) / al) * al;
    const i = mem.lee(dir + u, 1)[0];
    const out = { clase: "variante", indice: i, tipos: ts.map((x) => limpio(tipos.nombre(x))), dentro: null };
    const crudo = new Uint8Array(tipos.tam(t));
    if (i < ts.length) {
      const x = valor(ts[i], dir, hondo + 1);
      out.dentro = x;
      if (x.bytes) crudo.set(deHex(x.bytes).subarray(0, crudo.length));
    }
    if (u < crudo.length) crudo[u] = i & 0xff;
    out.desp_marca = u;
    hechos.o = hex(crudo);
    return out;
  }

  // los tipos cuyo valor sin dirección rompe valor() en rastro_gdb (usa la dirección: string, optional…)
  function fallaAlVolver(t, hondo = 0) {
    const { t: d } = tipos.desnudo(tipos.t(t));
    if (!d || !COMPUESTO.has(d.tag) || hondo > 8) return false;
    const n = limpio(tipos.nombre(d));
    // comprobado con las trazas del libro: las que devuelven std::string se quedan sin vuelta; las que devuelven
    // std::optional, no
    return hondo === 0 && n === "std::string";
  }

  // ── la pila de una parada ──
  function variables(m) {
    const f = funcs[m.f], marco = m.cfa - 16, linea = m.linea;
    // las capas: los bloques abiertos que tienen la instrucción; gdb las recorre de dentro afuera
    const activas = [[]], pilaB = [{ vars: activas[0], ok: true }];
    for (const v of f.vars) {
      if (v[0] === "{") {
        const r = v[1];
        let esta = false;
        for (let i = 0; i < r.length; i += 2) if (r[i] <= m.pc && m.pc < r[i + 1]) esta = true;
        const c = { vars: [], ok: pilaB[pilaB.length - 1].ok && esta };
        pilaB.push(c);
        if (c.ok) activas.push(c.vars);
      } else if (v[0] === "}") pilaB.pop();
      else pilaB[pilaB.length - 1].vars.push(v);
    }
    activas.reverse();
    const nombreF = f.corto;
    const fin = nombreF !== "main" ? f.fin : null;
    const declF = nombreF === "la lambda" ? 0 : f.decl;
    const out = [], vistos = new Set();
    const vis = visitadas.get(marco) || new Set();
    for (const capa of activas)
      for (const s of capa) {
        const [nombre, fb, tipo, sl, esArg, , deref] = s;
        if (!nombre || nombre.startsWith("__") || nombre.startsWith("<")) continue;
        const k = marco + "|" + nombre + "|" + sl;
        if (!esArg && nombre !== "this") {
          if (linea !== sl && linea > sl && !(linea === fin && !vis.has(sl) && conCodigo.has(sl))) nacidas.set(k, true);
          if (!nacidas.has(k)) continue;
        }
        let v;
        try { v = valor(tipo, deref ? mem.palabra(m.cfa + fb) : m.cfa + fb); } catch (e) { if (e instanceof RangeError) continue; throw e; }
        if (v.clase === "ref") v.bytes = hex(leLE(v.ptr));
        Object.assign(v, { nombre, linea: sl, argumento: !!esArg });
        if (nombreF === "la lambda" && !esArg && (sl === 0 || sl < declF)) v.captura = true;
        if (nombre === "this" && linea !== declF) {
          const { t: pt } = tipos.desnudo(tipos.t(tipo));
          if (pt && pt.tag === T.puntero) try { v.objeto = valor(tipos.sub(pt), v.ptr); } catch (e) { if (!(e instanceof RangeError)) throw e; }
        }
        if (vistos.has(nombre)) v.tapada = true;
        vistos.add(nombre);
        const kv = marco + "|" + v.dir + "|" + nombre;
        if (muertos.has(marco + "|" + v.dir) && v.clase !== "ref" && v.clase !== "puntero") {
          const tap = v.tapada || false;
          v = Object.assign({}, ultimoValor.get(kv) || v, { muerta: true, tapada: tap });
          if (!v.tapada) delete v.tapada;
        } else if (v.clase !== "ref" && v.clase !== "puntero") ultimoValor.set(kv, v);
        out.push(v);
      }
    out.sort((a, b) => (a.argumento === b.argumento ? 0 : a.argumento ? -1 : 1) || a.linea - b.linea);
    if (!visitadas.has(marco)) visitadas.set(marco, new Set());
    visitadas.get(marco).add(linea);
    const aLaVista = new Set();
    for (const capa of activas) for (const s of capa) aLaVista.add(marco + "|" + s[0] + "|" + s[3]);
    for (const k of [...nacidas.keys()]) if (k.startsWith(marco + "|") && !aLaVista.has(k)) nacidas.delete(k);
    return out;
  }

  function punteros(v) {
    const out = [];
    if (v.clase === "vector" && v.ptr) out.push([v.ptr, "vector", v]);
    if ((v.clase === "dueno" || v.clase === "puntero" || v.clase === "ref") && v.ptr) out.push([v.ptr, "uno", v]);
    if (v.clase === "compartido" && v.ptr) out.push([v.ptr, "dentro", v]);
    if (v.clase === "string" && !v.local) out.push([v.ptr, "texto", v]);
    if (v.clase === "mapa") {
      for (const x of v.nodos) {
        out.push([x.dir, "nodo", x]);
        out.push(...punteros(x.clave), ...("valor" in x ? punteros(x.valor) : []));
      }
      if (v.ptr) out.push([v.ptr, "cubetas", v]);
    }
    for (const c of [...(v.campos || []), ...(v.elementos || []), ...(v.dentro ? [v.dentro] : []), ...((v.objeto || {}).campos || [])]) out.push(...punteros(c));
    return out;
  }
  function tipoApuntado(t) {
    const m = /^std::(?:unique|shared)_ptr<(.+)>$/.exec(t);
    if (m) return m[1].replace(/\s*\[\]$/, "");
    return t.replace(/^const /, "").replace(/\s*(\*|&+)\s*(const)?$/, "").replace(/\s*\[\]$/, "");
  }
  function pintaMonton(marcos) {
    const bloques = [...monton.values()].filter((b) => !b.olvidado).map((b) => ({ ...b }));
    const porDir = new Map(bloques.filter((b) => b.vivo).map((b) => [b.dir, b]));
    for (const b of porDir.values()) if (b.tam <= 4096) b.bytes = hex(mem.lee(b.dir, b.tam));
    const cola = [];
    for (const m of marcos) for (const v of m.variables) if (!v.muerta) cola.push(...punteros(v));
    while (cola.length) {
      const [d, que, v] = cola.shift();
      let b = porDir.get(d), inicio = 0;
      if (!b && que === "dentro") {
        b = [...porDir.values()].find((x) => x.dir < d && d < x.dir + x.tam);
        inicio = b ? d - b.dir : 0;
      }
      if (!b || b.visto) continue;
      b.visto = true;
      if (que === "texto") b.texto = v.texto;
      else if (que === "nodo") {
        b.nodo = {};
        for (const k of ["clave", "valor", "izq", "der", "rojo", "cubeta", "sig"]) if (k in v) b.nodo[k] = v[k];
        delete b.bytes;
      } else if (que === "cubetas") {
        b.cubetas = [];
        for (let i = 0; i < Math.min(v.cubetas, 64); i++) { const x = v.nodos.find((n) => n.cubeta === i); b.cubetas.push(x ? x.dir : 0); }
        delete b.bytes;
      } else if (que === "vector") {
        Object.assign(b, { elementos: v.elementos, len: v.len, tam_el: v.tam_el });
        for (const e of v.elementos) cola.push(...punteros(e));
      } else {
        const tt = tipos.buscar(tipoApuntado(v.tipo));
        if (!tt) continue;
        const sz = tipos.tam(tt);
        if (!sz || sz > b.tam - inicio) continue;
        let k = Math.floor((b.tam - inicio) / sz);
        if (inicio) { b.inicio = inicio; k = 1; }
        const xs = [];
        try { for (let j = 0; j < Math.min(k, 64); j++) xs.push(valor(tt, d + j * sz, 1)); } catch (e) { if (e instanceof RangeError) continue; throw e; }
        Object.assign(b, { elementos: xs, len: k, tam_el: sz, uno: k === 1 });
        for (const e of xs) cola.push(...punteros(e));
      }
    }
    for (const b of bloques) {
      delete b.visto;
      if (b.excepcion && b.vivo && !("texto" in b) && !("elementos" in b)) b.texto = b.mensaje;
    }
    return bloques;
  }

  function limpiaEventos() {
    const nacen = new Set(eventos.filter((e) => e.tipo === "pide").map((e) => e.dir));
    for (const d of nacen) { const b = monton.get(d); if (b && !b.vivo) b.olvidado = true; }
    const out = eventos.filter((e) => !((e.tipo === "pide" || e.tipo === "libera") && nacen.has(e.dir) && monton.get(e.dir).olvidado));
    eventos = [];
    return out;
  }

  // ── una parada (@@P): la pila se lee cuando ya han llegado sus bytes ──
  let pendiente = null, ultimaPila = null;
  function parada(campos) {
    const xs = campos.split(" ");
    const marcos = xs.slice(2).map((s) => {
      const [f, cfa, linea, llamada, pc] = s.split(":");
      return { f: +f, cfa: parseInt(cfa, 16), linea: +linea, llamada: +llamada, pc: funcs[+f].lo + parseInt(pc, 16) };
    });
    // una llamada nueva: sus variables vuelven a estar sin nacer, aunque el marco caiga en la misma dirección
    for (const m of marcos) {
      if (funcs[m.f].corto === "main" || vistasLlamadas.has(m.llamada)) continue;
      vistasLlamadas.add(m.llamada);
      const marco = m.cfa - 16;
      llamadas.set(marco, (llamadas.get(marco) || 0) + 1);
      for (const k of [...nacidas.keys()]) if (k.startsWith(marco + "|")) nacidas.delete(k);
      visitadas.delete(marco);
    }
    pendiente = { linea: +xs[0], sp: parseInt(xs[1], 16), marcos };
  }
  function guarda() {
    if (!pendiente) return;
    const { sp, marcos } = pendiente;
    pendiente = null;
    pilaSP = sp;
    const ev = limpiaEventos();
    const pila = marcos.map((m) => {
      const f = funcs[m.f];
      const x = { funcion: f.corto, linea: m.linea, marco: m.cfa - 16, variables: variables(m) };
      const n = llamadas.get(x.marco) || 0;
      if (n > 1 && f.corto !== "main") x.llamada = n;
      const e = especialDe(f.nombre);
      if (e) x.especial = e;
      return x;
    });
    ultimaPila = marcos.map((m) => m.f);
    const paso = { linea: pila[0].linea, pila, monton: pintaMonton(pila), escribe: texto(Uint8Array.from(escrito)) };
    escrito = [];
    if (ev.length) paso.eventos = ev;
    if (devuelto.length) { paso.vuelve = devuelto[devuelto.length - 1]; devuelto = []; }
    pasos.push(paso);
  }

  for (const [k, r] of regs) {
    if (k !== "M" && k !== "C") guarda();
    if (k === "P") parada(r);
    else if (k === "M" || k === "C") { const i = r.indexOf(" "); mem.pon(parseInt(r.slice(0, i), 16), deB64(r.slice(i + 1))); }
    else if (k === "W") escrito.push(...deB64(r));
    else if (k === "N") { const [d, n] = r.split(" "); const dir = parseInt(d, 16); monton.set(dir, { dir, tam: +n, vivo: true }); eventos.push({ tipo: "pide", dir, tam: +n }); }
    else if (k === "L") { const dir = parseInt(r, 16); const b = monton.get(dir); if (b) { b.vivo = false; eventos.push({ tipo: "libera", dir }); } }
    else if (k === "V") {
      const xs = r.split(" ");
      const que = xs[0], d = parseInt(xs[1], 16), marco = parseInt(xs[2], 16), esp = +xs[3], desde = parseInt(xs[4], 16);
      const clase = xs.slice(5).join(" ");
      if (que === "muere") muertos.add(marco + "|" + d); else muertos.delete(marco + "|" + d);
      const ev = { tipo: que, clase, dir: d };
      if (esp && que === "nace") Object.assign(ev, { especial: esp === 1 ? "copia" : "movimiento", desde });
      eventos.push(ev);
    } else if (k === "R") {
      const [f, rax, x0] = r.split(" ");
      const fn = funcs[+f];
      const out = { funcion: fn.corto };
      const rt = tipos.t(fn.rt);
      if (rt && fallaAlVolver(rt)) continue;     // rastro_gdb no llega a apuntar estas vueltas (su valor() falla sin dirección)
      if (rt) {
        const { t } = tipos.desnudo(rt);
        if (t && (t.tag === T.fundamental || t.tag === T.enum)) {
          const tam = tipos.tam(t);
          const crudo = leLE(BigInt("0x" + (t.enc === 4 ? x0 : rax)), 8).subarray(0, tam);
          let n = limpio(tipos.sinTypedef(rt));
          const alias = /\b(u?int(?:8|16|32|64)_t|size_t)$/.exec(tipos.nombre(rt));
          if (alias) n = "std::" + alias[1];
          out.valor = Object.assign({ tipo: n, dir: null, tam }, escalar(t, limpio(tipos.nombre(t)), crudo));
        }
      }
      devuelto.push(out);
    } else if (k === "X") {
      const xs = r.split(" ");
      if (xs[0] === "lanza") {
        const obj = parseInt(xs[1], 16), msj = parseInt(xs[2], 16), f = +xs[3], linea = +xs[4];
        const clase = limpio(xs.slice(6).join(" "));
        const ev = { tipo: "lanza", clase, dir: obj };
        if (xs[5] !== "-") {
          ev.que = texto(deB64(xs[5]));
          const b = [...monton.values()].find((x) => x.vivo && x.dir <= msj - 24 && msj < x.dir + x.tam);
          if (b) { b.excepcion = clase; b.mensaje = ev.que; }
        }
        if (linea) { ev.linea = linea; ev.funcion = funcs[f].corto; }
        enVuelo.push(ev);
        eventos.push(ev);
      } else if (xs[0] === "recoge" && enVuelo.length) {
        const ev = enVuelo.pop();
        eventos.push({ tipo: "recoge", clase: ev.clase, dir: ev.dir });
      }
    } else if (k === "S") senal = SENALES[+r] || "SIG" + r;
    else if (k === "K") cortado = true;
    else if (k === "F") terminado = true;
  }
  guarda();

  const fin = { linea: pasos.length ? pasos[pasos.length - 1].linea : null, eventos: [] };
  if (senal) {
    fin.senal = senal;
    fin.eventos = limpiaEventos().filter((e) => e.tipo === "lanza");
  } else fin.eventos = limpiaEventos();
  void terminado; void ultimaPila;
  return { pasos: sinRebotes(pasos, fuente), fin, cortado };
}

// GCC atribuye a la llave final de main la limpieza de una lista de inicialización: la flecha bajaba a la
// última línea y volvía. Esos pasos se quitan; lo que escribieran pasa al siguiente (como en rastro_gdb).
function sinRebotes(ps, fuente) {
  const ls = fuente.split("\n");
  const ini = ls.findIndex((l) => /^int main\(/.test(l));
  if (ini < 0) return ps;
  let fin = null;
  for (let j = ini + 1; j < ls.length; j++) if (ls[j].trimEnd() === "}") { fin = j + 1; break; }
  const soloMain = (q) => q && q.pila.length === 1 && q.pila[0].funcion === "main";
  const junta = (de, a) => {
    if (de.escribe) a.escribe = de.escribe + (a.escribe || "");
    if (de.eventos) a.eventos = [...de.eventos, ...(a.eventos || [])];
  };
  const out = [];
  let quitado = false;
  for (let i = 0; i < ps.length; i++) {
    const p = ps[i], sig = ps[i + 1], ant = out[out.length - 1];
    if (soloMain(p) && p.linea === fin && soloMain(sig) && sig.linea < fin && soloMain(ant)) { junta(p, sig); quitado = true; continue; }
    if (quitado && soloMain(ant) && soloMain(p) && ant.linea === p.linea) { junta(ant, p); out[out.length - 1] = p; continue; }
    quitado = false;
    out.push(p);
  }
  return out;
}
