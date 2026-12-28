// laboratorio.cjs · ejecuta en Chromium todos los ejemplos del laboratorio tal cual, hasta el último paso, y unos cuantos programas
// que se escriben en él: uno cambiado, un error de sintaxis, un error dentro de una plantilla, un aviso, un bucle y una recursión sin
// fin, un puntero nulo, hilos, un interbloqueo, una lectura del teclado, y los que paran los vigilantes. Con la web servida:
//     node en/comprobaciones/laboratorio.cjs [http://localhost:8123/en] [--de-verdad]
// Compiler Explorer lo hace el g++-15 de este ordenador (ce.mjs), salvo con --de-verdad, que manda tres programas a godbolt.org.
const { chromium } = require('playwright');
const DV = process.argv.includes('--de-verdad');
const BASE = process.argv.slice(2).find(a => a.startsWith('http')) || 'http://localhost:8123/en';
const ES = /[¿¡]|[áéíóú]|\b(línea|paso|pasos|montón|pila|aviso|función|variable de|ejecuta|del|los|las|una|que|con|para|sin)\b/i;
const QUIJOTE = /Niño|SEÑOR|señor|ñ|trujamán|Trujamán|Muñoz|Piñata|Martínez|Misérables|"que"|\bque: |\d que\b|Íñigo/;
const M = '#include <print>\n\nint main() {\n';
const PROPIOS = {
  'cambiado': [M + '    int rows{3};\n    rows += 2;\n    std::println("{}", rows);\n}'],
  'error de sintaxis': [M + '    int x{3}\n    std::println("{}", x);\n}'],
  'plantilla': ['template <typename T>\nT larger(const T& a, const T& b) {\n    return a < b ? b : a;\n}\nstruct Color {\n    int red;\n};\nint main() {\n    larger(Color{1}, Color{2});\n}'],
  'enlazador': ['int seats(int rows);\n\nint main() {\n    return seats(3);\n}'],
  'aviso': [M + '    int x{3};\n    if (x = 4) {\n        std::println("{}", x);\n    }\n}'],
  'sin fin': ['int main() {\n    int i{0};\n    while (true) {\n        i = (i + 1) % 10;\n    }\n}'],
  'recursión sin fin': ['int down(int n) {\n    return down(n + 1) + 1;\n}\n\nint main() {\n    return down(0);\n}'],
  'nulo': [M + '    int* p{nullptr};\n    std::println("before");\n    *p = 3;\n}'],
  'excepción': ['#include <stdexcept>\n\nint main() {\n    throw std::runtime_error{"nobody catches me"};\n}'],
  'hilos': ['#include <print>\n#include <thread>\n\nint main() {\n    std::jthread ana{[] { std::println("Ana"); }};\n    std::jthread luis{[] { std::println("Luis"); }};\n}'],
  'interbloqueo': ['#include <mutex>\n#include <thread>\n\nint main() {\n    std::mutex a;\n    std::mutex b;\n    std::jthread one{[&] {\n        std::lock_guard x{a};\n        std::lock_guard y{b};\n    }};\n    std::jthread two{[&] {\n        std::lock_guard x{b};\n        std::lock_guard y{a};\n    }};\n}'],
  'varios archivos': ['// ── hall.h ──\n#pragma once\nint seats(int rows);\n\n// ── hall.cpp ──\n#include "hall.h"\nint seats(int rows) {\n    return rows * 12;\n}\n\n// ── main.cpp ──\n#include <print>\n#include "hall.h"\nint main() {\n    std::println("{}", seats(3));\n}'],
  'teclado': ['#include <iostream>\n\nint main() {\n    int n;\n    std::cin >> n;\n    std::cout << n * 2 << "\\n";\n}', '21\n'],
  'getline': ['#include <iostream>\n#include <string>\n\nint main() {\n    int n;\n    std::cin >> n;\n    std::string name;\n    std::getline(std::cin, name);\n    std::getline(std::cin, name);\n    std::cout << name << n << "\\n";\n}', '21\nAna Ruiz\n'],
};
const VIGILADOS = {
  'liberado': [M + '    int* p = new int{3};\n    delete p;\n    std::println("{}", *p);\n}'],
  'fuera': ['int main() {\n    int* p = new int[3]{};\n    p[3] = 7;\n    delete[] p;\n}'],
  'pila': ['int main() {\n    int v[3]{};\n    int i{3};\n    v[i] = 7;\n    return v[0];\n}'],
  'cuelga': ['const int& longer(const int& a) {\n    const int b = a;\n    const int* p = &b;\n    return *p;\n}\nint main() {\n    const int& r = longer(3);\n    return r;\n}'],
  'dos veces': ['int main() {\n    int* p = new int{3};\n    delete p;\n    delete p;\n}'],
  'fuga': ['int main() {\n    int* p = new int{3};\n    p = nullptr;\n    return p != nullptr;\n}'],
  'desborda': [M + '    int x{2147483647};\n    x += 1;\n    std::println("{}", x);\n}'],
  'entre cero': [M + '    int x{0};\n    std::println("{}", 7 / x);\n}'],
  'base sin virtual': ['struct Light {\n    ~Light() {}\n};\nstruct Spotlight : Light {\n    int degrees{30};\n};\nint main() {\n    Light* l = new Spotlight;\n    delete l;\n}'],
  'limpio': [M + '    std::println("fine");\n}'],
};
(async () => {
  const { contesta } = await import('./ce.mjs');
  const b = await chromium.launch(DV && process.env.HTTPS_PROXY ? { proxy: { server: process.env.HTTPS_PROXY, bypass: 'localhost' } } : {});
  let mal = 0, peticiones = 0;
  for (const w of DV ? [1280] : [1280, 390]) {
    const p = await (await b.newContext({ viewport: { width: w, height: 1000 }, ignoreHTTPSErrors: DV })).newPage();
    if (!DV) await p.route('https://godbolt.org/**', async r => { peticiones++; const j = await contesta(JSON.parse(r.request().postData())); await r.fulfill({ json: j, headers: { 'access-control-allow-origin': '*' } }); });
    else p.on('request', r => { if (r.url().includes('godbolt')) peticiones++; });
    p.on('console', m => { if (m.type() === 'error' && !/jsdelivr|net::ERR_/.test(m.text())) { mal++; console.log('  consola:', m.text().slice(0, 200)); } });
    p.on('pageerror', e => { mal++; console.log('  error:', e.message.slice(0, 200)); });
    await p.goto(BASE + '/chapters/lab');
    await p.locator('.lab optgroup').first().waitFor({ state: 'attached' });
    const lab = p.locator('.lab');
    const corre = async boton => {
      await p.locator('.lab ' + boton).click();
      await p.waitForFunction(() => { const q = r => { for (const e of r.querySelectorAll('*')) { if (e.matches('.lab .ejecuta')) return e; if (e.shadowRoot) { const x = q(e.shadowRoot); if (x) return x; } } return null; }; return !q(document).disabled; }, null, { timeout: 120000 });
      return lab.evaluate(el => {
        const t = new Set(), narr = [], res = el.querySelector('.lab-res');
        const coge = () => { res.innerText.split('\n').forEach(l => l.trim() && t.add(l.trim())); const n = res.querySelector('.tc-narr'); if (n) narr.push(n.innerText); };
        coge();
        const s = res.querySelector('.paso'); let k = 0;
        if (s) while (!s.disabled && k++ < 2100) { s.click(); coge(); }
        return { k, fin: !s || s.disabled, visor: !!s, t: [...t], narr, estado: el.querySelector('.lab-estado').innerText, ancho: el.scrollWidth > el.clientWidth + 1 };
      });
    };
    const espanol = r => [...r.t, r.estado].map(x => x.replace(/\bcon…/g, "")).filter(x => ES.test(x) && !QUIJOTE.test(x));
    if (!DV) {
      const ops = await p.locator('#lab-ej option').evaluateAll(o => o.map(x => [x.value, x.textContent]).filter(x => x[0] !== ''));
      let bien = 0, pasos = 0;
      for (const [v, nombre] of ops) {
        await p.locator('#lab-ej').selectOption(v);
        await p.waitForFunction(() => { const q = r => { for (const e of r.querySelectorAll('*')) { if (e.matches('.lab .ejecuta')) return e; if (e.shadowRoot) { const x = q(e.shadowRoot); if (x) return x; } } return null; }; return !q(document).disabled; });
        const r = await corre('.ejecuta'), es = espanol(r);
        if (r.fin && r.visor && !r.ancho && !es.length && /example from the book/.test(r.estado)) { bien++; pasos += r.k; } else { mal++; console.log(w, '✗', nombre, r.fin ? '' : 'no llega al final', r.ancho ? 'se sale' : '', r.estado.slice(0, 100), es.slice(0, 3)); }
      }
      console.log(w, bien, 'de', ops.length, 'ejemplos hasta el final,', pasos, 'pasos');
    }
    const lista = Object.entries(PROPIOS).map(x => [...x, '.ejecuta']).concat(Object.entries(VIGILADOS).map(x => [...x, '.vigila']));
    for (const [n, [cod, ent], boton] of DV ? lista.filter(([n]) => ['cambiado', 'error de sintaxis', 'liberado'].includes(n)) : lista) {
      await p.locator('#lab-cod').fill(cod); if (ent) await p.locator('#lab-ent').fill(ent);
      const r = await corre(boton), es = espanol(r);
      if (es.length || !r.fin || r.ancho) mal++;
      if (w === 1280) console.log(`\n[${n}] ${r.estado}\n   ` + (r.narr.length ? (r.narr.length > 9 ? r.narr.slice(0, 3).concat('…', r.narr.slice(-3)) : r.narr).join('\n   ') : r.t.slice(-6).join(' ⏎ ')) + (es.length ? '\n   ES? ' + es : ''));
    }
    const d = await p.evaluate(() => document.documentElement.scrollWidth - document.documentElement.clientWidth);
    if (d > 0) mal++;
    console.log(w, 'desborde', d);
  }
  await b.close();
  console.log(peticiones, 'peticiones de compilación.', mal ? '✗ ' + mal + ' problemas' : '✓ sin problemas');
  process.exitCode = mal ? 1 : 0;
})();
