// compara_trazas.mjs · rehace con widgets/trujaman.mjs la traza de cada programa (a partir de la salida
// del trujamán, $TRUJAMAN_PRUEBAS/<nombre>/tj.json) y la compara con la de gdb (datos/trazas/<nombre>.json).
// Las direcciones cambian de una máquina a otra: se comparan relativas (pila: al marco de main; montón:
// al bloque, por orden de aparición).
import fs from "node:fs";
import { rehaz } from "../widgets/trujaman.mjs";

const R = new URL("..", import.meta.url).pathname.replace(/\/$/, "");
const P = process.env.TRUJAMAN_PRUEBAS || "/tmp/tj/p";
// las trazas de gdb: las del libro, o las de $TRAZAS (las de lab/pruebas, que hace la integración continua)
const T = process.env.TRAZAS || `${R}/datos/trazas`;
const CAMPOS_DIR = new Set(["dir", "ptr", "marco", "raiz", "izq", "der", "sig", "desde", "control"]);

export function canonizador(t) {
    const pasos = t.pasos || [];
    const main = pasos.length ? pasos[0].pila[pasos[0].pila.length - 1].marco : 0;
    const bloques = [];
    const vistos = new Set();
    for (const p of pasos) for (const b of p.monton || []) if (!vistos.has(b.dir)) { vistos.add(b.dir); bloques.push(b); }
    for (const p of pasos) for (const e of p.eventos || []) if (e.tipo === "pide" && !vistos.has(e.dir)) { vistos.add(e.dir); bloques.push({ dir: e.dir, tam: e.tam }); }
    const lo = Math.min(...bloques.map(b => b.dir)), hi = Math.max(...bloques.map(b => b.dir + b.tam));
    const dir = x => {
        if (typeof x !== "number" || x < 65536) return x;
        const i = bloques.findIndex(b => b.dir <= x && x < b.dir + Math.max(b.tam, 1));
        if (i >= 0) return `H${i}+${x - bloques[i].dir}`;
        if (Math.abs(x - main) < (1 << 20)) return `S${x - main}`;
        if (bloques.length && x >= lo - (1 << 22) && x < hi + (1 << 22)) return "X";
        return "C";
    };
    const bytes = h => {
        if (typeof h !== "string") return h;
        let out = "";
        for (let i = 0; i < h.length; i += 16) {
            const w = h.slice(i, i + 16);
            if (w.length === 16) {
                const b = w.match(/../g).reverse().join("");
                const x = Number(BigInt("0x" + b));
                const c = dir(x);
                out += typeof c === "string" && x > 65536 ? `<${c}>` : w;
            } else out += w;
        }
        return out;
    };
    const anda = (v, clave) => {
        if (Array.isArray(v)) return clave === "cubetas" ? v.map(dir) : v.map(x => anda(x));
        if (v && typeof v === "object") {
            const o = {};
            for (const k of Object.keys(v).sort()) o[k] = CAMPOS_DIR.has(k) ? dir(v[k]) : k === "bytes" ? bytes(v[k]) : anda(v[k], k);
            return o;
        }
        return v;
    };
    return anda;
}

export function primeraDiferencia(a, b, ruta = "") {
    if (typeof a !== typeof b || Array.isArray(a) !== Array.isArray(b)) return [ruta, a, b];
    if (Array.isArray(a)) {
        for (let i = 0; i < Math.max(a.length, b.length); i++) { const d = primeraDiferencia(a[i], b[i], ruta + "[" + i + "]"); if (d) return d; }
        return null;
    }
    if (a && typeof a === "object") {
        for (const k of new Set([...Object.keys(a), ...Object.keys(b)])) { const d = primeraDiferencia(a[k], b[k], ruta + "." + k); if (d) return d; }
        return null;
    }
    return a === b ? null : [ruta, a, b];
}

// la traza de gdb y la del trujamán, con las direcciones relativas: null si son iguales, o [dónde, gdb, trujamán]
export function diferencia(gdb, mio) {
    const a = canonizador(gdb)({ pasos: gdb.pasos, fin: gdb.fin, cortado: gdb.cortado });
    const b = canonizador(mio)({ pasos: mio.pasos, fin: mio.fin, cortado: mio.cortado });
    return primeraDiferencia(a, b);
}

if (process.argv[1] && new URL(import.meta.url).pathname === fs.realpathSync(process.argv[1])) {
// Pueden salir distintos sin que el trujamán se equivoque: leen memoria sin iniciar que guarda direcciones
// absolutas (de la pila o del montón), y esas cambian con la máquina y con lo que hay en el entorno.
const PUEDEN_DIFERIR = new Set(["08-copiar-5", "09-mover-4", "20-algoritmos-4", "22-cabeceras-4"]);
const nombres = process.argv.slice(2).length ? process.argv.slice(2) : fs.readdirSync(P).filter(n => fs.existsSync(`${P}/${n}/tj.json`)).sort();
let iguales = 0; const malos = [];
for (const n of nombres) {
    const gdb = JSON.parse(fs.readFileSync(`${T}/${n}.json`, "utf8"));
    const tj = JSON.parse(fs.readFileSync(`${P}/${n}/tj.json`, "utf8"));
    const op = `${R}/programas/${n}.opciones`;
    const sinEntrar = fs.existsSync(op) ? JSON.parse(fs.readFileSync(op, "utf8")).sin_entrar || [] : [];
    let mio;
    try { mio = rehaz(tj, { codigo: gdb.codigo, sinEntrar }); }
    catch (e) { malos.push(n); console.log(n, "ERROR", e.stack.split("\n").slice(0, 3).join(" | ")); continue; }
    const d = diferencia(gdb, mio);
    if (!d) { iguales++; console.log(n, "igual"); continue; }
    const corta = x => { const s = JSON.stringify(x); return s && s.length > 300 ? s.slice(0, 300) + "…" : s; };
    if (!PUEDEN_DIFERIR.has(n)) malos.push(n);
    console.log(n, PUEDEN_DIFERIR.has(n) ? "difiere (puede: memoria sin iniciar)" : "DIFIERE", d[0], "\n   gdb:", corta(d[1]), "\n   yo: ", corta(d[2]));
}
console.log("iguales", iguales, "de", nombres.length, "· distintos sin excusa", malos.length, malos.join(" "));
process.exitCode = malos.length ? 1 : 0;
}
