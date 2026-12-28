// ce.mjs · un Compiler Explorer de mentira, con el g++-15 de este ordenador: contesta a las mismas peticiones que manda el
// laboratorio (widgets/laboratorio.mjs, cuerpo y cuerpoTrujaman) y con la misma forma. Así se comprueban todos los programas sin
// cansar al de verdad, que se prueba aparte con unos pocos.
import { spawn } from "node:child_process";
import fs from "node:fs";
import path from "node:path";
import os from "node:os";

const corre = (orden, args, { cwd, entrada = "", tope = 60000, env } = {}) => new Promise(ok => {
  const p = spawn(orden, args, { cwd, env: env || { PATH: process.env.PATH, LC_ALL: "C" } });
  const out = [], err = []; let colgado = false;
  const reloj = setTimeout(() => { colgado = true; p.kill("SIGKILL"); }, tope);
  p.stdout.on("data", b => { if (out.reduce((s, x) => s + x.length, 0) < 4e6) out.push(b); });
  p.stderr.on("data", b => err.push(b));
  p.stdin.on("error", () => {}); p.stdin.end(entrada);
  p.on("close", (code, senal) => { clearTimeout(reloj); ok({ code, senal, colgado, out: Buffer.concat(out), err: Buffer.concat(err).toString() }); });
});
const lineas = t => { const ls = String(t).split("\n"); if (ls[ls.length - 1] === "") ls.pop(); return ls.map(text => ({ text })); };

export async function contesta(c) {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "ce-"));
  try {
    fs.writeFileSync(path.join(dir, "example.cpp"), c.source);
    for (const f of c.files || []) fs.writeFileSync(path.join(dir, f.filename), f.contents);
    const ejecuta = !!(c.options.filters || {}).execute;
    const args = c.options.userArguments.split(" ").filter(Boolean);
    const lugar = t => t.replaceAll(dir + "/", "/app/").replace(/\/app\/example\.cpp/g, "<source>").replace(/(^|[\s"'(])example\.cpp/gm, "$1<source>");
    const g = await corre("g++-15", ["-g", "-fmacro-prefix-map=" + dir + "/=/app/", "-ffile-prefix-map=" + dir + "/=/app/", ...args, path.join(dir, "example.cpp"), "-o", "output.s"], { cwd: dir });
    const compila = { code: g.code, stdout: [], stderr: lineas(lugar(g.err)) };
    if (!ejecuta || g.code) return ejecuta ? { code: -1, stdout: [], stderr: [], buildResult: compila } : compila;
    const r = await corre("./output.s", [], { cwd: dir, entrada: c.options.executeParameters.stdin || "", tope: 10000, env: { PATH: "/usr/bin", ASAN_OPTIONS: "verify_asan_link_order=0" } });   // el contenedor de Claude precarga una biblioteca
    const corta = r.out.length > 32768, salida = (corta ? r.out.subarray(0, 32768) : r.out).toString();
    const err = lineas(r.err.replaceAll(dir + "/", "/app/"));
    if (r.senal && !r.colgado) err.push({ text: "Program terminated with signal " + r.senal });
    return { code: r.code ?? (r.colgado ? 143 : 139), stdout: lineas(salida).concat(corta ? [{ text: "[Truncated]" }] : []), stderr: err, truncated: corta, timedOut: r.colgado, buildResult: compila };
  } finally { fs.rmSync(dir, { recursive: true, force: true }); }
}
// en lugar de fetch, para compilaYEjecuta y trazaTrujaman
export const fetcher = async (_, o) => { const j = await contesta(JSON.parse(o.body)); return { ok: true, status: 200, json: async () => j }; };
