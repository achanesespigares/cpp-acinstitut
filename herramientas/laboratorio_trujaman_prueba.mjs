// laboratorio_trujaman_prueba.mjs · ¿dibuja el laboratorio, con el trujamán, lo mismo que gdb en el libro?
//
// Manda cada programa del libro (datos/trazas/*.json) a Compiler Explorer con lab/trujaman.cpp, por el mismo
// camino que el laboratorio (trazaTrujaman en widgets/laboratorio.mjs), y compara la traza que sale con la que
// guardó herramientas/trazar.py con gdb: cada paso, con las direcciones relativas (lab/comparar_trazas.mjs).
// Necesita red: no va en el CI. Uso:  NODE_USE_ENV_PROXY=1 node herramientas/laboratorio_trujaman_prueba.mjs [nombre…]
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { trazaTrujaman } from "../widgets/laboratorio.mjs";
import { rehaz, descomprime } from "../widgets/trujaman.mjs";
import { diferencia } from "../lab/comparar_trazas.mjs";

const RAIZ = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const fuente = fs.readFileSync(path.join(RAIZ, "lab/trujaman.cpp"), "utf8");
const pedidos = process.argv.slice(2);
const nombres = fs.readdirSync(path.join(RAIZ, "datos/trazas")).filter(f => f.endsWith(".json")).map(f => f.slice(0, -5))
  .filter(n => !pedidos.length || pedidos.some(p => n.includes(p))).sort();

async function uno(n) {
  const libro = JSON.parse(fs.readFileSync(path.join(RAIZ, "datos/trazas", n + ".json"), "utf8"));
  if (!libro.compilacion.ok) return null;
  if (libro.ejecucion && libro.ejecucion.turnos) return "hilos";
  const op = path.join(RAIZ, "programas", n + ".opciones");
  const sinEntrar = fs.existsSync(op) ? JSON.parse(fs.readFileSync(op, "utf8")).sin_entrar || [] : [];
  const t = { codigo: libro.codigo, compilacion: libro.compilacion, ejecucion: libro.ejecucion, entrada: libro.entrada };
  let r;
  for (let intento = 0; ; intento++) {
    try { r = await trazaTrujaman(t, libro.entrada || "", { fuente, sinEntrar, intentos: 6, rehaz, descomprime }); break; }
    catch (e) { if (intento >= 3) return "no llega a Compiler Explorer: " + e.message; await new Promise(ok => setTimeout(ok, 3000 * (intento + 1))); }
  }
  if (!r.traza) return "sin dibujo: " + r.motivo;
  const d = diferencia(libro, r.traza);
  if (!d) return "igual";
  const corta = x => { const s = JSON.stringify(x); return s && s.length > 200 ? s.slice(0, 200) + "…" : s; };
  return "difiere en " + d[0] + "\n   gdb:       " + corta(d[1]) + "\n   trujamán:  " + corta(d[2]);
}

let iguales = 0, total = 0;
for (const n of nombres) {
  const inicio = Date.now();
  const res = await uno(n);
  if (res === null || res === "hilos") continue;
  total++;
  if (res === "igual") iguales++;
  console.log(n, res, `(${((Date.now() - inicio) / 1000).toFixed(1)} s)`);
  await new Promise(ok => setTimeout(ok, 1500));   // sin prisa: Compiler Explorer limita las peticiones seguidas
}
console.log(`${iguales} de ${total} programas: el trujamán en Compiler Explorer dibuja lo mismo que gdb`);
process.exitCode = iguales === total ? 0 : 1;
