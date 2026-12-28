// narra.cjs · recorre cada visualizador en inglés, paso a paso, y guarda todo lo que se lee en él.
//
//   node en/comprobaciones/narra.cjs SALIDA.txt [14 15…]
//
// Lee en/_obra (hay que haber pasado antes en/construye.py). Avisa de lo que parece español en la narración, en la
// memoria, en la terminal o en la cabecera. SALIDA.txt es para leerlo entero.
const { chromium } = require("playwright");
const fs = require("fs"), path = require("path"), http = require("http");
const EN = path.resolve(__dirname, ".."), OBRA = path.join(EN, "_obra");
const [salida, ...solo] = process.argv.slice(2);
const RAROS = /[áéíóúñÁÉÍÓÚÑ¿¡«»]/, PALABRAS = /\b(el|la|los|las|del|una|unos|que|para|con|por|está|esta|este|sin|más|como|cuando|línea|fila|paso|pasos|siguiente|bloque|vacío|hilo|dueño|pasa|valer|nace|muere)\b/;
// lo que está en español a propósito: las palabras del Quijote del capítulo 26, los nombres propios
const DEJADO = [/Niño, niño|Niño|niño|SEÑOR|señor|SEÑ|señ|ñ|Ñ|É|é/g, /"(y|de|que|la|el)"|\b(que|de|y): \d|\d (que|de|y)\b/g, /Piñata|Misérables|Martínez|Dürer/g];
(async () => {
  const srv = http.createServer((q, r) => { const f = path.join(OBRA, decodeURIComponent(q.url.split("?")[0])); fs.readFile(f, (e, b) => { r.writeHead(e ? 404 : 200, { "Content-Type": f.endsWith("mjs") ? "text/javascript" : f.endsWith("json") ? "application/json" : "text/html" }); r.end(e ? "" : b); }); }).listen(0);
  const base = "http://127.0.0.1:" + srv.address().port;
  const nav = await chromium.launch(), pag = await nav.newPage();
  await pag.goto(base + "/index.md").catch(() => {});
  let todo = "", mal = 0, pasos = 0;
  const vistos = [];
  for (const cap of fs.readdirSync(path.join(EN, "chapters")).filter(f => /^\d\d/.test(f)).sort()) {
    if (solo.length && !solo.includes(cap.slice(0, 2))) continue;
    const md = fs.readFileSync(path.join(EN, "chapters", cap), "utf8");
    for (const m of md.matchAll(/```\{anywidget\} \.\.\/widgets\/traza-cpp\.mjs\n(.*?)\n\s*```/gs)) {
      const d = JSON.parse(m[1]);
      const textos = await pag.evaluate(async ([base, d]) => {
        const { dibuja } = await import(base + "/widgets/traza-cpp.mjs");
        const t = await (await fetch(base + "/" + d.archivo)).json();
        const el = document.createElement("div"); document.body.innerHTML = ""; document.body.appendChild(el);
        dibuja(el, d.config || {}, t);
        const out = [el.querySelector(".tc-tit").textContent + " · " + el.querySelector(".tc-etq").textContent + " · " + el.querySelector(".tc-idea").textContent];
        const foto = () => out.push(["▸ " + el.querySelector(".tc-cuenta").textContent + " · " + el.querySelector(".tc-donde").textContent + " · " + el.querySelector(".tc-narr").textContent, "   mem: " + el.querySelector(".tc-mem").innerText.replace(/\s*\n\s*/g, " | ")].join("\n"));
        foto();
        const b = el.querySelector(".paso");
        while (!b.disabled) { b.click(); foto(); }
        out.push("   term: " + el.querySelector(".tc-term").textContent.replace(/\n/g, "\n         "));
        return out;
      }, [base, d]).catch(e => ["ERROR " + e.message]);
      todo += `\n════ ${d.archivo}\n` + textos.join("\n") + "\n";
      pasos += textos.length - 2;
      for (const t of textos.flatMap(x => x.split("\n"))) {
        let s = t; for (const r of DEJADO) s = s.replace(r, " ");
        if (/^ERROR/.test(t) || RAROS.test(s) || PALABRAS.test(s)) { mal++; if (vistos.length < 60) vistos.push(d.archivo.replace(/^.*\//, "") + ": " + t.slice(0, 400)); }
      }
    }
  }
  fs.writeFileSync(salida, todo);
  vistos.forEach(v => console.log("✗", v));
  console.log(`${pasos} pasos, ${mal} con algo que mirar`);
  await nav.close(); srv.close();
  process.exitCode = mal ? 1 : 0;
})();
