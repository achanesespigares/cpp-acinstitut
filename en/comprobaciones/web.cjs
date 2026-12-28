// web.cjs · recorre la web inglesa entera a dos anchos: abre cada página, lleva cada visualizador hasta el final, pulsa todas
// sus pestañas y busca errores, desbordes y español en pantalla. Con la web servida en /en (python3 -m http.server 8123, desde
// una carpeta en la que en/ sea _build/html):
//     node en/comprobaciones/web.cjs [http://localhost:8123/en]
// laboratorio.cjs, igual, ejecuta los programas del laboratorio con el g++-15 de aquí en lugar de Compiler Explorer.
const { chromium } = require('playwright');
const fs = require('fs');
const S = __dirname, BASE = process.argv[2] || 'http://localhost:8123/en';
const ES = /\b(el|la|los|las|una|unos|que|para|con|por|está|este|esta|más|como|cuando|línea|fila|paso|pasos|vuelta|siguiente|todavía|nuevo|cambia|valor|también|del|se|su|sus|función|programa|página|montón|pila|aviso|sin)\b/gi;
(async () => {
  const b = await chromium.launch();
  let mal = 0;
  for (const ancho of [1280, 390]) {
    const ctx = await b.newContext({ viewport: { width: ancho, height: 900 }, deviceScaleFactor: 1 });
    const p = await ctx.newPage();
    const errores = [];
    p.on('pageerror', e => errores.push('pageerror: ' + e.message.slice(0, 160)));
    p.on('console', m => { if (m.type() === 'error') errores.push('console: ' + m.text().slice(0, 160)); });
    p.on('response', r => { if (r.status() >= 400 && r.url().includes('localhost')) errores.push(r.status() + ' ' + r.url()); });
    const paginas = ['', ...fs.readdirSync(S + '/../chapters').filter(f => f.endsWith('.md')).sort().map(f => 'chapters/' + f.replace(/^\d+-|\.md$/g, ''))];
    let visores = 0;
    for (const u of paginas) {
      errores.length = 0;
      await p.goto(BASE + '/' + u, { waitUntil: 'load' });
      await p.waitForTimeout(1200);
      const r = await p.evaluate(async () => {
        const cajas = []; const rec = r => r.querySelectorAll('*').forEach(e => { if (e.shadowRoot) { cajas.push(e.shadowRoot); rec(e.shadowRoot); } }); rec(document);
        const out = { n: 0, pasos: 0, pestanas: 0, falla: [], t: new Set(), vacios: 0 };
        for (const c of cajas) {
          const cuerpo = [...c.children].find(x => x.tagName !== 'STYLE' && x.innerText !== undefined) || c;
          const coge = () => [...c.querySelectorAll('*')].forEach(e => { if (e.tagName !== 'STYLE' && (!e.children.length || e.childNodes.length > e.children.length)) (e.innerText || '').split('\n').forEach(l => l.trim() && out.t.add(l.trim())); });
          const texto = c.textContent.trim();
          if (texto.length < 40) { out.vacios++; continue; }
          out.n++;
          coge();
          const pest = [...c.querySelectorAll('[class$="-pestanas"] button')];
          const vueltas = pest.length ? pest : [null];
          for (const q of vueltas) {
            if (q) { q.click(); out.pestanas++; await new Promise(r => setTimeout(r, 5)); coge(); }
            const sig = c.querySelector('.paso') || c.querySelector('.sig');
            let k = 0;
            if (sig) { while (!sig.disabled && k < 2100) { sig.click(); k++; coge(); } if (!sig.disabled) out.falla.push('un visor no llega al final'); }
            out.pasos += k;
            const ancha = [...c.children].some(x => x.scrollWidth > x.clientWidth + 1 && getComputedStyle(x).overflowX === 'visible');
            if (ancha) out.falla.push('un visor se sale de su caja: ' + texto.slice(0, 40));
          }
        }
        return { ...out, t: [...out.t], desborde: document.documentElement.scrollWidth - document.documentElement.clientWidth, cuerpo: document.body.innerText };
      });
      visores += r.n;
      const textos = new Set([...r.t, ...r.cuerpo.split('\n')]);
      const esp = [...textos].filter(x => (x.match(ES) || []).length >= 2 || /[¿¡]/.test(x)).slice(0, 8);
      const errs = [...new Set(errores)].filter(e => !/cdn\.jsdelivr|net::ERR_/.test(e));   // la hoja de KaTeX del tema, si aquí no hay red
      const falla = r.desborde > 0 || r.falla.length || errs.length;
      if (falla) mal++;
      console.log(ancho, u || '(portada)', '· visores', r.n, 'pasos', r.pasos, 'pestañas', r.pestanas, r.vacios ? '· vacíos ' + r.vacios : '', r.desborde > 0 ? '· DESBORDA ' + r.desborde : '',
        r.falla.length ? '· ' + [...new Set(r.falla)].join('; ') : '', errs.slice(0, 3).join(' | '), esp.length ? '\n    ES? ' + esp.map(x => x.slice(0, 150)).join('\n    ES? ') : '');
    }
    console.log(ancho, 'visores en total:', visores);
    await ctx.close();
  }
  await b.close();
  console.log(mal ? '✗ ' + mal + ' páginas con problemas' : '✓ sin problemas');
})();
