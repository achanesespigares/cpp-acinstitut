// conformidad.mjs · ¿dice el laboratorio inglés lo mismo que el libro inglés? Como herramientas/laboratorio_prueba.mjs y
// laboratorio_trujaman_prueba.mjs, con los programas en inglés, el laboratorio ya traducido (en/_obra) y el g++-15 de aquí en el
// lugar de Compiler Explorer (ce.mjs).
//     node en/comprobaciones/conformidad.mjs [nombre…]
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { compilaYEjecuta, trazaTrujaman } from "../_obra/widgets/laboratorio.mjs";
import { rehaz, descomprime } from "../_obra/widgets/trujaman.mjs";
import { diferencia } from "../../lab/comparar_trazas.mjs";
import { fetcher } from "./ce.mjs";

const EN = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const fuente = fs.readFileSync(path.join(EN, "..", "lab/trujaman.cpp"), "utf8");
const pedidos = process.argv.slice(2);
const casos = JSON.parse(fs.readFileSync(path.join(EN, "datos/laboratorio.json"), "utf8")).filter(x => !pedidos.length || pedidos.some(p => x.archivo.includes(p)));
const pieza = p => JSON.stringify({ n: p.nivel, c: p.codigo, m: p.mensaje, e: !!p.enlazador, a: p.archivo || null, k: (p.marcas || []).map(m => [m.linea, m.col, m.hasta ?? null, !!m.principal, m.etiqueta]) });

async function uno(x) {
  const libro = JSON.parse(fs.readFileSync(path.join(EN, x.archivo), "utf8")), fallos = [];
  const lab = await compilaYEjecuta(libro.codigo, libro.entrada || "", fetcher);
  if (lab.compilacion.orden !== libro.compilacion.orden) fallos.push("orden: " + lab.compilacion.orden);
  if (lab.compilacion.ok !== libro.compilacion.ok) fallos.push("compila: libro " + libro.compilacion.ok + ", laboratorio " + lab.compilacion.ok);
  const a = libro.compilacion.piezas.map(pieza), b = lab.compilacion.piezas.map(pieza);
  if (a.join("\n") !== b.join("\n")) fallos.push("piezas:\n  libro " + a.join("\n        ") + "\n  lab   " + b.join("\n        "));
  if (libro.compilacion.mensajes !== lab.compilacion.mensajes) fallos.push("mensajes de GCC:\n--- libro\n" + libro.compilacion.mensajes + "--- laboratorio\n" + lab.compilacion.mensajes);
  let dibujo = null;
  if (libro.compilacion.ok && lab.compilacion.ok) {
    const e = libro.ejecucion, f = lab.ejecucion;
    if (!e.turnos) {
      if ((e.salida || "") !== (f.salida || "")) fallos.push("salida:\n--- libro\n" + e.salida + "--- laboratorio\n" + f.salida);
      if ((e.codigo_salida ?? null) !== (f.codigo_salida ?? null) || (e.senal || null) !== (f.senal || null)) fallos.push("acaba: libro " + (e.senal || e.codigo_salida) + ", laboratorio " + (f.senal || f.codigo_salida));
    }
    const r = await trazaTrujaman({ codigo: libro.codigo, compilacion: libro.compilacion, ejecucion: libro.ejecucion, entrada: libro.entrada }, libro.entrada || "", { fuente, sinEntrar: x.sin_entrar || [], fetcher, rehaz, descomprime });
    const d = r.traza ? diferencia(libro, r.traza) : ["sin dibujo: " + r.motivo];
    const corta = v => { const s = JSON.stringify(v); return s && s.length > 200 ? s.slice(0, 200) + "…" : s; };
    dibujo = d ? "difiere en " + d[0] + "  gdb: " + corta(d[1]) + "  trujamán: " + corta(d[2]) : "igual";
  }
  return { x, fallos, dibujo };
}
const res = [], cola = casos.slice();
await Promise.all([0, 1].map(async () => { while (cola.length) { const r = await uno(cola.shift()); res.push(r);
  if (r.fallos.length) console.log("✗", r.x.archivo, "\n" + r.fallos.join("\n")); if (r.dibujo && r.dibujo !== "igual") console.log("·", r.x.archivo, r.dibujo); } }));
const con = res.filter(r => r.dibujo);
console.log(`${res.filter(r => !r.fallos.length).length} de ${res.length} programas: el laboratorio dice lo mismo que el libro; ${con.filter(r => r.dibujo === "igual").length} de ${con.length} dibujos del trujamán, iguales que los de gdb`);
process.exitCode = res.some(r => r.fallos.length) ? 1 : 0;
