// hilo.mjs · «El mismo hilo en otros libros» (AC Institut · anywidget)
// Enlaza una idea del capítulo con los libros de la colección que la cuentan desde otro lado.
// Los libros que todavía no existen salen como «en preparación». Cuáles están publicados lo dice
// datos/coleccion.json: al publicar uno, basta con cambiarlo ahí y se encienden todos sus enlaces.
// En el capítulo:  {"hilos":[{"libro":"c","ruta":"/capitulos/compilar","texto":"…"}]}
// («listo» puede ser false en un hilo si el libro existe, pero ese capítulo aún no.)
const ESTILOS = `
.hl, .hl *{ box-sizing:border-box; }
.hl{ font:400 15px/1.5 "Arimo","Liberation Sans",Arial,sans-serif; color:#111; background:#fff; border:1px solid #D4D4D4; border-radius:10px; padding:16px; margin:1.25rem 0; }
.hl p{ margin:0 0 12px; font:700 11px/1 "Montserrat",Arial,sans-serif; letter-spacing:.1em; text-transform:uppercase; color:#7A1F36; }
.hl ul{ list-style:none; margin:0; padding:0; display:grid; grid-template-columns:repeat(auto-fit,minmax(220px,1fr)); gap:12px; }
.hl li{ margin:0; padding:0; } .hl li > *{ display:block; height:100%; padding:12px 14px; border:2px solid #7A1F36; border-radius:8px; text-decoration:none; color:#111; }
.hl b{ display:flex; justify-content:space-between; gap:8px; align-items:baseline; font:700 15px/1.2 "Montserrat",Arial,sans-serif; color:#7A1F36; margin-bottom:5px; }
.hl a:hover{ background:#F6F0EE; } .hl a:focus-visible{ outline:3px solid #7A1F36; outline-offset:2px; }
.hl .aun{ border:1.5px dashed #9A9A9A; } .hl .aun b{ color:#555; }
.hl .aun i{ font:600 10px/1 "Montserrat",Arial,sans-serif; letter-spacing:.05em; text-transform:uppercase; color:#555; }
`;
const esc = s => String(s).replace(/[&<>"]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c]));
const conCodigo = s => esc(s).replace(/`([^`]+)`/g, '<code style="font:500 13px/1 \'IBM Plex Mono\',monospace">$1</code>');

function render({ model, el }) {
  const hilos = model.get("hilos") || [];
  const pinta = libros => {
    el.innerHTML = "<style>" + ESTILOS + '</style><div class="hl"><p>El mismo hilo en otros libros</p><ul>' + hilos.map(h => {
      const l = libros[h.libro] || { nombre: h.libro };
      const listo = l.publicado && l.web && h.listo !== false;
      const dentro = "<b>" + esc(l.nombre) + (listo ? "<span aria-hidden=true>→</span>" : "<i>en preparación</i>") + "</b>" + conCodigo(h.texto);
      return "<li>" + (listo ? '<a href="' + esc(l.web + (h.ruta || "")) + '">' + dentro + "</a>" : '<div class="aun">' + dentro + "</div>") + "</li>";
    }).join("") + "</ul></div>";
  };
  return fetch(new URL("../datos/coleccion.json", import.meta.url)).then(r => r.json()).then(pinta).catch(() => pinta({}));
}
export default { render };
