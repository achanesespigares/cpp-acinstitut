// laboratorio.cjs · ejecuta en Chromium todos los ejemplos del laboratorio con el intérprete del libro, hasta el último paso, y
// unos cuantos programas que no salen bien: un error de sintaxis, un aviso, algo que el laboratorio no sabe hacer, un bucle y una
// recursión sin fin, un puntero nulo, un free de más y una lectura del teclado. Con la web servida:
//     node en/comprobaciones/laboratorio.cjs [http://localhost:8123/en]
const { chromium } = require('playwright');
const BASE = process.argv[2] || 'http://localhost:8123/en';
const ES = /[¿¡]|\b(línea|paso|pasos|todavía|montón|pila|aviso|función|variable de|ejecuta|está)\b|aviso/i;
const PROPIOS = {
  'error de sintaxis': ['int main(void) {\n    int x = 3\n    return x;\n}'],
  'sin include': ['int main(void) {\n    printf("%d\\n", 3);\n    return 0;\n}'],
  'aviso': ['#include <stdio.h>\n\nint main(void) {\n    int x = 3;\n    if (x = 4)\n        printf("%f\\n", x);\n    return 0;\n}'],
  'no sabe': ['#include <stdio.h>\n#include <pthread.h>\n\nint main(void) {\n    pthread_t t;\n    printf("%d\\n", (int) sizeof t);\n    return 0;\n}'],
  'sin fin': ['int main(void) {\n    int i = 0;\n    while (1)\n        i = (i + 1) % 10;\n}'],
  'recursión sin fin': ['int down(int n) {\n    return down(n + 1) + 1;\n}\n\nint main(void) {\n    return down(0);\n}'],
  'nulo': ['#include <stdio.h>\n\nint main(void) {\n    int *p = NULL;\n    printf("before\\n");\n    *p = 3;\n    return 0;\n}'],
  'doble free': ['#include <stdlib.h>\n\nint main(void) {\n    int *p = malloc(4);\n    free(p);\n    free(p);\n    return 0;\n}'],
  'fuga': ['#include <stdlib.h>\n\nint main(void) {\n    int *p = malloc(4);\n    p = NULL;\n    return p != NULL;\n}'],
  'teclado': ['#include <stdio.h>\n\nint main(void) {\n    int n;\n    if (scanf("%d", &n) == 1)\n        printf("%d\\n", n * 2);\n    return 0;\n}', '21\n'],
};
(async () => {
  const b = await chromium.launch();
  let mal = 0;
  for (const w of [1280, 390]) {
    const p = await (await b.newContext({ viewport: { width: w, height: 1000 } })).newPage();
    p.on('console', m => { if (m.type() === 'error' && !/jsdelivr|net::ERR_/.test(m.text())) { mal++; console.log('  consola:', m.text().slice(0, 200)); } });
    p.on('pageerror', e => { mal++; console.log('  error:', e.message.slice(0, 200)); });
    await p.goto(BASE + '/chapters/lab'); await p.locator('.lab-ej option[value]').first().waitFor({ state: 'attached' });
    await p.waitForFunction(() => { const q = r => { for (const e of r.querySelectorAll('*')) { if (e.matches('.lab-cod')) return e; if (e.shadowRoot) { const x = q(e.shadowRoot); if (x) return x; } } return null; }; const c = q(document); return c && c.value.length > 20; });
    const ejecuta = async () => {
      await p.locator('.lab-ejecuta').click();
      await p.waitForFunction(() => { const q = r => { for (const e of r.querySelectorAll('*')) { if (e.matches('.lab-ejecuta')) return e; if (e.shadowRoot) { const x = q(e.shadowRoot); if (x) return x; } } return null; }; return !q(document).disabled; }, null, { timeout: 60000 });
      return p.locator('.lab').evaluate(el => {
        const t = new Set(); const coge = () => el.querySelector('.lab-salida').innerText.split('\n').forEach(l => l.trim() && t.add(l.trim()));
        coge();
        const s = el.querySelector('.lab-salida .paso'); let k = 0;
        if (s) while (!s.disabled && k++ < 2100) { s.click(); coge(); }
        return { k, fin: !s || s.disabled, aviso: [...el.querySelectorAll('.lab-aviso, .lab-gcc li')].map(x => x.innerText.replace(/\s+/g, ' ')), t: [...t],
          estado: el.querySelector('.lab-estado').innerText, ancho: el.scrollWidth > el.clientWidth + 1 };
      });
    };
    const ops = await p.locator('.lab-ej option').evaluateAll(o => o.map(x => [x.value, x.textContent]));
    let bien = 0, pasos = 0;
    for (const [v, nombre] of ops) {
      await p.locator('.lab-ej').selectOption(v);
      await p.waitForFunction(() => { const q = r => { for (const e of r.querySelectorAll('*')) { if (e.matches('.lab-ejecuta')) return e; if (e.shadowRoot) { const x = q(e.shadowRoot); if (x) return x; } } return null; }; return !q(document).disabled; });
      const r = await ejecuta();
      const es = r.t.filter(x => ES.test(x) && !/Él, SEÑOR/.test(x));
      if (r.fin && !r.ancho && !es.length) { bien++; pasos += r.k; } else { mal++; console.log(w, '✗', nombre, r.fin ? '' : 'no llega al final', r.ancho ? 'se sale' : '', es.slice(0, 3)); }
      if (w === 1280 && r.aviso.length) console.log('   ', nombre, '→', r.aviso.map(x => x.slice(0, 160)).join(' // '));
    }
    console.log(w, bien, 'de', ops.length, 'ejemplos hasta el final,', pasos, 'pasos');
    for (const [n, [cod, ent]] of Object.entries(PROPIOS)) {
      await p.locator('.lab-cod').fill(cod); await p.locator('.lab-ent').fill(ent || '');
      const r = await ejecuta();
      const es = r.t.filter(x => ES.test(x)); if (es.length) mal++;
      if (w === 1280) console.log('  [' + n + ']', r.estado, '|', r.aviso.map(x => x.slice(0, 260)).join(' // '), '|', r.t.slice(-6).join(' ⏎ ').slice(0, 420), es.length ? 'ES? ' + es : '');
    }
    const d = await p.evaluate(() => document.documentElement.scrollWidth - document.documentElement.clientWidth);
    if (d > 0) mal++;
    console.log(w, 'desborde', d);
  }
  await b.close();
  console.log(mal ? '✗ ' + mal + ' problemas' : '✓ sin problemas');
})();
