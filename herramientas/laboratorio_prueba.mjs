// laboratorio_prueba.mjs · ¿dice el laboratorio lo mismo que el libro?
//
// Manda cada programa del libro (datos/trazas/*.json) a Compiler Explorer por el mismo camino que el laboratorio
// (widgets/laboratorio.mjs) y compara con lo que guardó herramientas/trazar.py con GCC 15.2 en Ubuntu:
//   · si compila;
//   · cada error y aviso: nivel, opción (-Wxxx), mensaje y marcas (línea, columnas, etiqueta);
//   · lo que escribe GCC en la terminal;
//   · lo que escribe el programa y cómo acaba (código de salida o señal).
// Necesita red: no va en el CI. Uso:  NODE_USE_ENV_PROXY=1 node herramientas/laboratorio_prueba.mjs [nombre…]
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { compilaYEjecuta } from "../widgets/laboratorio.mjs";

const RAIZ = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const lista = JSON.parse(fs.readFileSync(path.join(RAIZ, "datos/laboratorio.json"), "utf8"));
const pedidos = process.argv.slice(2);
const casos = lista.filter(x => !pedidos.length || pedidos.some(p => x.archivo.includes(p)));

const pieza = p => JSON.stringify({ n: p.nivel, c: p.codigo, m: p.mensaje, e: !!p.enlazador, a: p.archivo || null,
  k: (p.marcas || []).map(m => [m.linea, m.col, m.hasta ?? null, !!m.principal, m.etiqueta]) });

async function uno(x) {
  const libro = JSON.parse(fs.readFileSync(path.join(RAIZ, x.archivo), "utf8"));
  let lab;
  for (let intento = 0; ; intento++) {
    try { lab = await compilaYEjecuta(libro.codigo, libro.entrada || "", fetch, 6); break; }
    catch (e) { if (intento >= 3) return { x, fallos: ["no llega a Compiler Explorer: " + e.message] }; await new Promise(r => setTimeout(r, 3000 * (intento + 1))); }
  }
  const fallos = [];
  if (lab.compilacion.ok !== libro.compilacion.ok) fallos.push("compila: libro " + libro.compilacion.ok + ", laboratorio " + lab.compilacion.ok);
  const a = libro.compilacion.piezas.map(pieza), b = lab.compilacion.piezas.map(pieza);
  if (a.join("\n") !== b.join("\n")) fallos.push("piezas:\n  libro " + a.join("\n        ") + "\n  lab   " + b.join("\n        "));
  if (libro.compilacion.mensajes !== lab.compilacion.mensajes) fallos.push("mensajes de GCC:\n--- libro\n" + libro.compilacion.mensajes + "--- laboratorio\n" + lab.compilacion.mensajes);
  if (libro.compilacion.ok && lab.compilacion.ok) {
    const e = libro.ejecucion, f = lab.ejecucion;
    if (e.turnos) { /* hilos: el libro enseña sus turnos fijos; la ejecución de verdad reparte a su manera */ }
    else {
      if ((e.salida || "") !== (f.salida || "")) fallos.push("salida:\n--- libro\n" + e.salida + "--- laboratorio\n" + f.salida);
      if ((e.codigo_salida ?? null) !== (f.codigo_salida ?? null) || (e.senal || null) !== (f.senal || null))
        fallos.push("acaba: libro " + (e.senal || e.codigo_salida) + ", laboratorio " + (f.senal || f.codigo_salida));
    }
  }
  return { x, fallos, hilos: !!(libro.ejecucion && libro.ejecucion.turnos) };
}

const res = [];
// de uno en uno y sin prisa: Compiler Explorer limita las peticiones seguidas
for (const x of casos) { res.push(await uno(x)); await new Promise(r => setTimeout(r, 1500)); }
const malos = res.filter(r => r.fallos.length);
for (const r of malos) console.log("✗", r.x.archivo, "\n" + r.fallos.join("\n") + "\n");
console.log(`${res.length - malos.length} de ${res.length} programas del libro: el laboratorio dice lo mismo que el libro`
  + ` (${res.filter(r => r.hilos).length} con hilos: solo se compara la compilación)`);
process.exitCode = malos.length ? 1 : 0;
