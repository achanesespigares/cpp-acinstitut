// sonda_prueba.mjs · compara las trazas que saca widgets/sonda.mjs de lo que escribe la sonda con las de gdb
// (datos/trazas/*.json), campo a campo.
//
//   python3 herramientas/sonda_volcar.py          # compila y ejecuta cada programa con la sonda → /tmp/sonda_out
//   node herramientas/sonda_prueba.mjs [nombre…] [-v] [--dir=/tmp/sonda_out]
//
// Las direcciones no pueden coincidir (otra máquina, otra disposición de la memoria): cada una se cambia por
// su zona y su distancia al principio de la zona (la pila desde el marco de main, el montón desde el primer
// bloque), y las del ejecutable solo por su zona. Lo mismo con las palabras de 8 bytes de los «bytes».
import fs from "node:fs";
import path from "node:path";
import { traza } from "../widgets/sonda.mjs";

const RAIZ = path.resolve(path.dirname(new URL(import.meta.url).pathname), "..");
const args = process.argv.slice(2);
const ver = args.includes("-v");
const dir = (args.find((a) => a.startsWith("--dir=")) || "--dir=/tmp/sonda_out").slice(6);
const nombres = args.filter((a) => !a.startsWith("-"));

function zonas(t, imagen) {
  const p0 = t.pasos[0];
  const pila = p0 ? p0.pila[p0.pila.length - 1].marco : 0;
  let monton = null;
  for (const p of t.pasos) { if (p.monton.length) { monton = p.monton[0].dir; break; } }
  return (x) => {
    if (x >= 0x7f0000000000 && x < 0x800000000000) return "S" + (x - pila);
    if (monton !== null && x >= monton - 0x11000 && x < monton + 0x10000000) return "H" + (x - monton);
    if (x >= imagen[0] && x < imagen[1]) return "I";
    return null;
  };
}
function normal(v, z) {
  if (Array.isArray(v)) return v.map((x) => normal(x, z));
  if (v && typeof v === "object") {
    const o = {};
    for (const k of Object.keys(v).sort()) {
      let x = v[k];
      if (k === "bytes" && typeof x === "string") {
        let s = "";
        for (let i = 0; i < x.length; i += 16) {
          const w = x.slice(i, i + 16);
          if (w.length === 16) {
            const n = Number(BigInt("0x" + w.match(/../g).reverse().join("")));
            const c = n > 0x10000 ? z(n) : null;
            s += c ? "<" + c + ">" : w;
          } else s += w;
        }
        o[k] = s;
      } else o[k] = normal(x, z);
    }
    return o;
  }
  if (typeof v === "number" && v > 0x10000) return z(v) || v;
  return v;
}
function difs(a, b, ruta, out) {
  if (out.length > 12) return;
  if (typeof a !== typeof b || Array.isArray(a) !== Array.isArray(b) || (a === null) !== (b === null)) { out.push(ruta + ": " + JSON.stringify(a)?.slice(0, 160) + " ≠ " + JSON.stringify(b)?.slice(0, 160)); return; }
  if (Array.isArray(a)) {
    if (a.length !== b.length) out.push(ruta + ": longitud " + a.length + " ≠ " + b.length);
    for (let i = 0; i < Math.min(a.length, b.length); i++) difs(a[i], b[i], ruta + "[" + i + "]", out);
    return;
  }
  if (a && typeof a === "object") {
    for (const k of new Set([...Object.keys(a), ...Object.keys(b)])) {
      if (!(k in a)) out.push(ruta + "." + k + ": falta (gdb: " + JSON.stringify(b[k])?.slice(0, 120) + ")");
      else if (!(k in b)) out.push(ruta + "." + k + ": sobra (" + JSON.stringify(a[k])?.slice(0, 120) + ")");
      else difs(a[k], b[k], ruta + "." + k, out);
    }
    return;
  }
  if (a !== b) out.push(ruta + ": " + JSON.stringify(a)?.slice(0, 160) + " ≠ " + JSON.stringify(b)?.slice(0, 160));
}

let iguales = 0, distintos = 0;
const malos = [];
for (const f of fs.readdirSync(dir).filter((f) => f.endsWith(".txt")).sort()) {
  const nombre = f.slice(0, -4);
  if (nombres.length && !nombres.includes(nombre)) continue;
  const ref = JSON.parse(fs.readFileSync(path.join(RAIZ, "datos/trazas", nombre + ".json"), "utf8"));
  if (ref.hilos) continue;
  const fuente = fs.readFileSync(path.join(RAIZ, "programas", nombre + ".cpp"), "utf8");
  const salida = fs.readFileSync(path.join(dir, f), "utf8");
  let mia;
  try { mia = traza(salida, fuente); } catch (e) { malos.push(nombre + ": " + e.stack.split("\n").slice(0, 3).join(" | ")); distintos++; continue; }
  const t = JSON.parse(salida.match(/@@T ([^\n]*)/)[1]);
  const lo = Math.min(...t.funciones.map((x) => x[1]));
  const a = normal({ pasos: mia.pasos, fin: mia.fin, cortado: mia.cortado }, zonas(mia, [lo - 0x400000, lo + 0x2000000]));
  const b = normal({ pasos: ref.pasos, fin: ref.fin, cortado: ref.cortado }, zonas(ref, [0x555555554000, 0x555555554000 + 0x2000000]));
  const out = [];
  difs(a, b, "", out);
  if (!out.length) { iguales++; continue; }
  distintos++;
  malos.push(nombre + ": " + out.length + (out.length > 12 ? "+" : "") + " diferencias\n    " + out.slice(0, ver ? 12 : 3).join("\n    "));
}
for (const m of malos) console.log(m);
console.log(`iguales ${iguales} · distintas ${distintos}`);
