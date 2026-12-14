// traza-cpp.mjs · el visualizador de C++ (AC Institut · anywidget)
// Enseña un programa de C++ línea a línea, con la memoria a la vista (la pila y el montón) y, sobre
// todo, la vida de cada objeto: cuándo nace, de quién es lo que guarda y cuándo muere.
// Si el programa no compila, enseña lo que ha visto el compilador sobre el código.
// Todo sale de datos/trazas/NOMBRE.json, que escribe herramientas/trazar.py con GCC y gdb:
// el visualizador no calcula nada, solo lo cuenta.
const ESTILOS = `
.tc{ --acento:#7A1F36; --suave:#F6F0EE; --oscuro:#5A1628; --banda:#6B6B6B; --filete:#9A9A9A; --fila:#D4D4D4;
  --fondo:#F4F4F4; --sub:#333; --tinta:#111; --si:#2D5A48; --sisuave:#E6EFEA; --monton:#1E4A6B; --montonsuave:#E8EFF5;
  --titulo:"Montserrat","Helvetica Neue",Arial,sans-serif; --texto:"Arimo","Liberation Sans",Arial,sans-serif;
  --mono:"IBM Plex Mono",ui-monospace,Menlo,monospace;
  font:400 15px/1.55 var(--texto); color:var(--tinta); background:#fff; display:flex; flex-direction:column; gap:16px;
  padding:16px; border:1px solid var(--fila); border-radius:10px; margin:1.25rem 0; }
.tc *{ box-sizing:border-box; min-width:0; }
.tc p{ margin:0; }
.tc-cab{ display:flex; justify-content:space-between; align-items:baseline; gap:10px; flex-wrap:wrap; }
.tc-tit{ font:700 18px/1.2 var(--titulo); }
.tc-etq{ font:600 10.5px/1 var(--titulo); letter-spacing:.1em; text-transform:uppercase; color:var(--acento);
  border:1.5px solid var(--acento); border-radius:6px; padding:5px 8px; }
.tc-idea{ border-left:4px solid var(--acento); padding:2px 0 2px 12px; color:var(--sub); }
.tc-caja{ border:2px solid var(--tinta); background:#fff; }
.tc-barra{ background:var(--acento); color:#fff; padding:6px 12px; font:600 10.5px/1.2 var(--titulo); letter-spacing:.12em;
  text-transform:uppercase; display:flex; justify-content:space-between; gap:2px 8px; flex-wrap:wrap; }
.tc-barra.negro{ background:var(--tinta); }
.tc-barra.azul{ background:var(--monton); }
pre.tc-codigo{ margin:0; font:400 14px/1.85 var(--mono); overflow-x:auto; background:var(--fondo); padding:6px 0; border:0; }
.tc .ln{ display:flex; align-items:center; white-space:pre; padding-right:12px; border-left:4px solid transparent; min-width:max-content; }
.tc .ln .fl{ width:20px; flex:none; text-align:center; font-size:11px; color:transparent; }
.tc .ln .no{ width:2.4ch; flex:none; text-align:right; color:var(--filete); margin-right:12px; }
.tc .ln.activa{ border-left-color:var(--acento); background:#F2DDE2; }
.tc .ln.activa .fl{ color:var(--acento); }
.tc .ln.error{ background:#F3E3E6; border-left-color:var(--acento); }
.tc .ln.aviso{ background:#FBF0D5; border-left-color:#B8862B; }
.tc .ln.otro{ border-left-color:var(--monton); background:var(--montonsuave); }
.tc .ln.otro .fl{ color:var(--monton); font-weight:700; }
.tc-hilo{ font:600 10.5px/1.3 var(--titulo); letter-spacing:.1em; text-transform:uppercase; color:var(--monton); margin:12px 0 4px; }
.tc-hilo:first-child{ margin-top:0; }
.tc-hilo.toca{ color:var(--acento); }
.tc .ln.archivo{ font-weight:600; color:var(--acento); background:rgba(0,0,0,.035); margin-top:2px; }
.tc .kw{ color:var(--acento); font-weight:600; } .tc .ty{ color:var(--oscuro); } .tc .str{ color:#4A5A2A; }
.tc .num{ color:#1E4A6B; } .tc .com{ color:var(--filete); font-style:italic; } .tc .pp{ color:#7A5A1F; }
pre.tc-term{ margin:0; padding:10px 12px; font:400 13px/1.4 var(--mono); background:#1B1B1B; color:#EDEDED; overflow:auto; min-height:3em; max-height:22em; white-space:pre; }
pre.tc-term .prompt{ color:#9A9A9A; } pre.tc-term .err{ color:#F2A7B6; } pre.tc-term .avi{ color:#F2D38A; }
pre.tc-term .fin{ color:#9A9A9A; font-style:italic; } pre.tc-term .nuevo{ background:#3A4A40; }
pre.tc-term .lee{ color:#F2D38A; }
.tc-teclado{ padding:7px 12px; font:400 13px/1.5 var(--mono); background:var(--fondo, #F4F4F4); border-top:2px solid #1B1B1B; white-space:pre-wrap; overflow-wrap:anywhere; }
.tc-teclado[hidden]{ display:none; }
.tc-teclado .etq{ font:600 10.5px/1.2 var(--titulo); letter-spacing:.1em; text-transform:uppercase; color:var(--acento); margin-right:8px; }
.tc-teclado .ya{ color:#9A9A9A; text-decoration:line-through; } .tc-teclado .falta{ font-weight:600; }
.tc-teclado .salto{ color:#9A9A9A; font-size:.85em; } .tc-teclado .cursor{ border-left:2px solid var(--acento); margin:0 1px; }
.tc-teclado .nota{ font:400 12px/1.4 var(--texto, sans-serif); color:#666; margin-left:8px; }
.tc-mem{ display:flex; flex-direction:column; gap:12px; padding:12px; }
.tc-sec{ font:700 11px/1 var(--titulo); letter-spacing:.1em; text-transform:uppercase; color:var(--banda); }
.tc-marco{ border:2px solid var(--acento); border-radius:6px; overflow:hidden; }
.tc-marco.viejo{ border-color:var(--fila); }
.tc-marco-cab{ background:var(--acento); color:#fff; font:600 12.5px/1.2 var(--mono); padding:5px 10px; display:flex; justify-content:space-between; gap:8px; flex-wrap:wrap; }
.tc-marco.viejo .tc-marco-cab{ background:var(--fondo); color:var(--banda); }
.tc-var{ padding:7px 10px; border-top:1px solid var(--fila); display:flex; flex-direction:column; gap:2px; }
.tc-var:first-of-type{ border-top:0; }
.tc-var .l1{ display:flex; flex-wrap:wrap; gap:2px 10px; align-items:baseline; font:500 14px/1.35 var(--mono); }
.tc-var .ty{ color:var(--banda); font-weight:400; }
.tc-var .nm{ font-weight:700; }
.tc-var .vl{ font-weight:700; color:var(--tinta); }
.tc-var .l2{ font:400 12px/1.4 var(--mono); color:var(--banda); display:flex; flex-wrap:wrap; gap:2px 10px; }
.tc-var .exacto{ flex-basis:100%; color:var(--oscuro); }
.tc-var .bytes span{ display:inline-block; padding:0 2px; border:1px solid var(--fila); border-radius:2px; margin-right:2px; background:#fff; }
.tc-var .bytes span.tz{ background:#F0D9DD; border-color:var(--acento); }
.tc .bytes span.nada{ border-style:dashed !important; color:var(--filete); }
.tc-el.tz{ background:#F7ECEE; }
.tc-elems{ display:flex; flex-direction:column; gap:1px; margin-top:4px; border-left:2px solid var(--fila); padding-left:8px; }
.tc-el{ display:flex; flex-wrap:wrap; gap:0 10px; align-items:baseline; font:400 12.5px/1.5 var(--mono); }
.tc-el .ix{ color:var(--banda); min-width:3ch; }
.tc-el .vl{ font-weight:700; min-width:3ch; }
.tc-el .dir{ color:var(--banda); font-size:11.5px; }
.tc-el .off{ color:var(--banda); font-size:11.5px; min-width:3.5ch; }
.tc-campos .tc-el .ix{ min-width:7ch; }
.tc-el.relleno{ color:var(--banda); font-style:italic; }
.tc-el.relleno .vl{ font-weight:400; }
.tc-el.relleno .bytes span{ border-style:dashed; color:var(--filete); }
.tc-el.cambia{ background:var(--sisuave); }
.tc-el.cambia .vl{ color:var(--si); }
.tc-var.cambia{ background:var(--sisuave); }
.tc-var.cambia .vl{ color:var(--si); }
.tc-var.nueva{ background:var(--sisuave); }
.tc-var.sinvalor .vl{ color:var(--banda); font-weight:400; }
.tc-var.antes{ opacity:.45; }
.tc-var .nota{ font:600 10px/1 var(--titulo); letter-spacing:.06em; text-transform:uppercase; color:var(--banda); border:1px dashed var(--filete); border-radius:3px; padding:2px 4px; }
.tc .ptr{ color:var(--acento); font-weight:700; }
.tc .ptr.mon{ color:var(--monton); }
.tc .ptr.mal{ color:#8A5A00; }
.tc-bloque{ border:2px solid var(--monton); border-radius:6px; overflow:hidden; }
.tc-bloque.libre{ border-style:dashed; border-color:var(--filete); }
.tc-bloque-cab{ background:var(--monton); color:#fff; font:600 12.5px/1.2 var(--mono); padding:5px 10px; display:flex; justify-content:space-between; gap:8px; flex-wrap:wrap; }
.tc-bloque.libre .tc-bloque-cab{ background:var(--fondo); color:var(--banda); text-decoration:line-through; }
.tc-bloque.nuevo{ box-shadow:0 0 0 3px var(--montonsuave); }
.tc-bloque.perdido{ border-color:#B8862B; }
.tc-bloque.perdido .tc-bloque-cab{ background:#8A5A00; }
.tc-vacio{ font-size:14px; color:var(--banda); font-style:italic; }
.tc-narr{ min-height:4.4em; padding:10px 12px; background:var(--suave); border-left:4px solid var(--acento); }
.tc-narr code{ font:500 13px/1 var(--mono); background:#fff; padding:2px 5px; border-radius:4px; }
.tc-narr.error{ background:#F3E3E6; }
.tc-mandos{ display:flex; gap:8px; flex-wrap:wrap; align-items:center; }
.tc-mandos button{ font:600 14px/1 var(--titulo); min-height:40px; padding:0 14px; border:2px solid var(--tinta); background:#fff; color:var(--tinta); border-radius:6px; cursor:pointer; }
.tc-mandos button.pri{ background:var(--acento); border-color:var(--acento); color:#fff; }
.tc-mandos button:disabled{ opacity:.4; cursor:default; }
.tc-mandos button:focus-visible{ outline:3px solid var(--acento); outline-offset:2px; }
.tc-cuenta{ font:500 12.5px/1 var(--mono); color:var(--banda); margin-left:auto; }
.tc .ln.marca{ color:var(--banda); line-height:1.45; } .tc .ln.marca.pral{ color:var(--acento); font-weight:600; }
.tc .ln.marca .etq{ font-style:italic; } .tc .ln.marca.ahora{ background:#F9EEF0; }
.tc-var.movida .nm, .tc-var.movida .ty{ text-decoration:line-through; color:var(--filete); }
.tc-var.movida{ background:#FAFAFA; } .tc-var.movida .l2{ color:var(--filete); }
.tc-var.movida .nota{ color:#8A5A00; border-color:#B8862B; }
.tc-elems .ix{ min-width:8.5ch !important; } .tc-mapa .ix{ min-width:10ch !important; } .tc-mapa .tc-vacio{ font-size:12.5px; font-weight:400; } .tc-elems .ptr{ font-weight:700; } .tc-futuro .ix{ min-width:13ch !important; } .tc-el .nota{ font:600 10px/1 var(--titulo); letter-spacing:.06em; text-transform:uppercase; color:var(--banda); border:1px dashed var(--filete); border-radius:3px; padding:2px 4px; }
`;

const PLANTILLA = `
<div class="tc-cab"><p class="tc-tit"></p><span class="tc-etq"></span></div>
<p class="tc-idea"></p>
<div class="tc-caja"><div class="tc-barra"><span>Programa</span><span class="tc-donde"></span></div><div class="tc-vidas" hidden></div><pre class="tc-codigo"></pre></div>
<div class="tc-caja tc-caja-mem"><div class="tc-barra negro"><span>Memoria</span><span class="tc-mem-tam"></span></div><div class="tc-mem"></div></div>
<p class="tc-narr" aria-live="polite"></p>
<div class="tc-caja"><div class="tc-barra negro"><span>Terminal</span><span>g++ y el programa</span></div><pre class="tc-term"></pre><div class="tc-teclado" hidden></div></div>
<div class="tc-mandos"><button class="atras" aria-label="Paso atrás">◀</button><button class="pri paso">Paso ▶</button>
  <button class="repro">Reproducir</button><button class="reini">Reiniciar</button><span class="tc-cuenta"></span></div>
`;

const PALABRAS = new Set(("alignas auto bool break case catch char class concept const consteval constexpr constinit continue co_await co_return co_yield default delete do double else enum explicit export " +
  "extern false final float for friend if inline int long mutable namespace new noexcept nullptr operator override private protected public requires return short signed sizeof static struct switch template this throw true try typedef typename union unsigned using virtual void volatile while").split(" "));
const TIPOS = new Set("std string vector unique_ptr shared_ptr optional variant expected map unordered_map set unordered_set array string_view span size_t".split(" "));
const SENALES = {
  SIGSEGV: " (violación de segmento): ha intentado usar una dirección de memoria que no es suya.",
  SIGABRT: " (abortar): el propio programa ha pedido pararse.",
  SIGFPE: " (error de cálculo): una división entre cero.",
  SIGILL: " (instrucción ilegal): ha llegado a una trampa que dejó el compilador, una instrucción que el procesador se niega a ejecutar.",
};
const esc = s => String(s).replace(/[&<>"]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c]));
const hex = n => "0x" + Number(n).toString(16);

// los mensajes de GCC salen en inglés, como en el ordenador del lector; al lado va su traducción.
// Lo que no está aquí se traduce en cada capítulo (config.traduce)
const TRADUCE = [
  [/^undefined reference to '(.*)'$/, "nadie define `$1`: se usa, pero ningún archivo trae su cuerpo"],
  [/^multiple definition of '(.*)'$/, "`$1` está definido más de una vez: lo trae más de un archivo"],
  [/^expected '(.)' before .*$/, "falta un `$1` antes de esto"],
  [/^expected primary-expression before .*$/, "aquí tendría que haber un valor"],
  [/^'(.*)' was not declared in this scope.*$/, "nadie ha presentado a `$1` hasta aquí"],
  [/^'(.*)' is not a member of 'std'.*$/, "en la biblioteca estándar no hay nada que se llame `$1`"],
  [/^use of deleted function .*\(const .*&\).*$/, "esto no se puede copiar: su copia está prohibida"],
  [/^assignment of read-only variable '(.*)'$/, "`$1` es constante: no se le puede dar otro valor"],
  [/^narrowing conversion of .* from '(.*)' to '(.*)'.*$/, "al pasar de `$1` a `$2` se podría perder algo, y entre llaves no se permite"],
  [/^unused variable '(.*)'.*$/, "nadie usa `$1`"],
  [/^no matching function for call to '(.*)'$/, "ninguna función encaja con esta llamada"],
  [/^no match for .*$/, "no se sabe hacer esta operación con estos tipos"],
  [/^invalid conversion from '(.*)' to '(.*)'.*$/, "no se puede convertir `$1` en `$2`"],
  [/^cannot convert '(.*)' to '(.*)'.*$/, "no se puede convertir `$1` en `$2`"],
  [/^'(.*)' is private within this context$/, "`$1` es privado: desde aquí no se puede tocar"],
  [/^declared private here$/, "aquí se declara privado"],
  [/^declared here$/, "aquí está declarado"],
  [/^division by zero.*$/, "una división entre cero"],
  [/^cannot bind non-const lvalue reference of type '(.*)' to an rvalue of type '(.*)'$/, "una referencia `$1` tiene que ser otro nombre de una variable, y aquí solo hay un valor suelto"],
  [/^initializing argument (\d+) of '(.*)'$/, "es el argumento $1 de `$2`"],
  [/^call of overloaded '(.*)' is ambiguous$/, "hay más de una función que podría servir para `$1`, y ninguna gana: el compilador no elige por ti"],
  [/^there are (\d+) candidates$/, "hay $1 candidatas"],
  [/^candidate (\d+): '(.*)'$/, "candidata $1: `$2`"],
  [/^no return statement in function returning non-void.*$/, "la función promete devolver algo y no tiene ningún `return`"],
  [/^candidate expects (\d+) arguments?, (\d+) provided$/, "esta pide $1 y le das $2"],
  [/^passing 'const (.*)' as 'this' argument discards qualifiers$/, "el objeto es `const`, y este método no ha prometido no cambiarlo"],
  [/^\s*in call to '(.*)'$/, "al llamar a `$1`"],
  [/^in passing argument (\d+) of '(.*)'$/, "es el argumento $1 de `$2`"],
  [/^conversion from '(.*)' to non-scalar type '(.*)' requested$/, "no hay forma permitida de convertir `$1` en `$2`"],
  [/^invalid initialization of reference of type '(.*)' from expression of type '(.*)'$/, "un `$2` no sirve para una referencia `$1`"],
];

function colorea(linea) {
  if (/^\s*#/.test(linea)) return '<span class="pp">' + esc(linea) + "</span>";
  const re = /(\/\/.*$)|("(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)')|(\b\d[\d']*(?:\.\d+)?(?:[eE][-+]?\d+)?[fuULl]*\b)|([A-Za-z_]\w*)/g;
  let out = "", ult = 0, m;
  while ((m = re.exec(linea))) {
    out += esc(linea.slice(ult, m.index));
    const t = m[0], c = m[1] ? "com" : m[2] ? "str" : m[3] ? "num" : PALABRAS.has(t) ? "kw" : TIPOS.has(t) ? "ty" : "";
    out += c ? '<span class="' + c + '">' + esc(t) + "</span>" : esc(t);
    ult = m.index + t.length;
  }
  return out + esc(linea.slice(ult));
}

// ── los valores, en palabras ────────────────────────────────────────────────────────────────────────
let TX = null;   // el paso que se narra: para nombrar los bloques a los que señala un puntero
function texto(v) {
  if (!v) return "?";
  switch (v.clase) {
    case "string": case "vista": return '"' + v.texto + '"';
    case "vector": case "array": return v.texto !== undefined ? '"' + v.texto + '"' : "{" + v.elementos.map(texto).join(", ") + "}";
    case "objeto": return v.tipo + "{" + v.campos.map(texto).join(", ") + "}";
    case "dueno": case "compartido": { if (!v.ptr) return "vacío"; const n = TX ? (TX.monton || []).findIndex(b => b.vivo && v.ptr >= b.dir && v.ptr < b.dir + Math.max(b.tam, 1)) : -1; return n < 0 ? hex(v.ptr) : "→ bloque " + (n + 1); }
    case "excepcion": return '"' + v.mensaje + '"';
    case "debil": { if (!v.ptr) return "vacío"; if (!v.cuenta) return "caducado"; const n = TX ? (TX.monton || []).findIndex(b => b.vivo && v.ptr >= b.dir && v.ptr < b.dir + Math.max(b.tam, 1)) : -1; return n < 0 ? hex(v.ptr) : "→ bloque " + (n + 1); }
    case "puntero": { if (!v.ptr) return "nullptr"; const n = TX ? (TX.monton || []).findIndex(b => b.vivo && v.ptr >= b.dir && v.ptr < b.dir + Math.max(b.tam, 1)) : -1; return n < 0 ? hex(v.ptr) : "→ bloque " + (n + 1); }
    case "ref": return v.vale ? texto(v.vale) : hex(v.ptr);
    case "opcional": return v.tiene ? texto(v.dentro) : "vacío";
    case "variante": return texto(v.dentro);
    case "mapa": return "{" + v.nodos.map(x => texto(x.clave) + ("valor" in x ? ": " + texto(x.valor) : "")).join(", ") + "}";
    case "char": return "'" + v.valor + "'";
    case "cerrojo": return v.cogido ? "cogido por el hilo " + v.de : "libre";
    case "hilo": return v.unido ? "sin hilo" : v.hilo ? "hilo " + v.hilo : "hilo terminado";
    default: return String(v.valor);
  }
}
const pares = b => (b || "").match(/../g) || [];
const bytesHtml = (b, max = 8) => { const p = pares(b); return '<span class="bytes">' + p.slice(0, max).map(x => "<span>" + x + "</span>").join("") + (p.length > max ? "…" : "") + "</span>"; };
const simple = v => ["entero", "real", "bool", "char", "otro"].includes(v.clase);
const apunta = v => ["puntero", "ref", "dueno", "compartido", "guarda"].includes(v.clase);
const clave = v => v.nombre + ":" + v.linea;

function render({ model, el }) {
  const C = model.get("config") || {};
  const archivo = model.get("archivo");
  if (!archivo) { el.textContent = "Falta la traza: ejecuta herramientas/trazar.py sobre este programa."; return; }
  el.innerHTML = '<p style="font:500 13px/1.4 sans-serif;color:#6B6B6B;margin:0;padding:12px 0">Cargando el visualizador…</p>';
  return fetch(new URL("../" + archivo, import.meta.url))
    .then(r => { if (!r.ok) throw new Error(r.status); return r.json(); })
    .then(t => { el.innerHTML = ""; dibuja(el, C, t); })
    .catch(e => { console.error("traza-cpp", archivo, e && e.stack); el.textContent = "No se ha podido cargar el visualizador (" + archivo + ")."; });
}

function dibuja(el, C, D) {
  el.innerHTML = "<style>" + ESTILOS + '</style><div class="tc">' + PLANTILLA + "</div>";
  const q = s => el.querySelector(s);
  const lineas = D.codigo.replace(/\n$/, "").split("\n");
  // con varios archivos, cada línea del listado es la línea k de un archivo: se numera y se nombra así
  const ARCH = [];
  { let nom = null, k = 0; lineas.forEach((l, i) => { const m = /^\/\/ ── (\S+) ──$/.exec(l); if (m) { nom = m[1]; k = 0; ARCH[i + 1] = null; } else { k++; ARCH[i + 1] = nom ? { nom, k } : null; } }); }
  const varios = lineas.some(l => /^\/\/ ── \S+ ──$/.test(l));
  const LN = n => varios && ARCH[n] ? ARCH[n].k + " de " + ARCH[n].nom : n;
  q(".tc-tit").textContent = C.titulo || "";
  q(".tc-etq").textContent = C.etiqueta || "";
  if (!C.etiqueta) q(".tc-etq").style.display = "none";
  q(".tc-idea").textContent = C.idea || "";
  if (!C.idea) q(".tc-idea").style.display = "none";
  const notas = C.notas || {};
  const cod = s => "<code>" + esc(s) + "</code>";
  const lista = xs => xs.length <= 1 ? xs.join("") : xs.slice(0, -1).join(", ") + " y " + xs[xs.length - 1];
  const conCodigo = s => esc(s).replace(/`([^`]+)`/g, "<code>$1</code>");
  // con los vigilantes (AddressSanitizer y UBSan, desde el laboratorio): compila, pero se recorre como un error
  const V = D.vigilante || null;
  const compila = D.compilacion.ok && !V;
  const pasos = compila ? D.pasos : [];
  // la entrada estándar: paso.quedan son los bytes de lo tecleado que el programa aún no ha leído
  const ENT = compila && D.entrada && pasos.some(p => p.quedan != null) ? new TextEncoder().encode(D.entrada) : null;
  const leido = i => ENT && pasos[i] && pasos[i].quedan != null ? Math.max(0, ENT.length - pasos[i].quedan) : null;
  const deBytes = (a, b) => new TextDecoder().decode(ENT.slice(a, b));
  // las líneas de lo tecleado, en bytes: en una terminal, una línea se teclea cuando el programa la pide
  const LT = [];
  if (ENT) { let s0 = 0; ENT.forEach((c, j) => { if (c === 10) { LT.push([s0, j + 1]); s0 = j + 1; } }); if (s0 < ENT.length) LT.push([s0, ENT.length]); }
  const eco = i => { const a = i ? leido(i - 1) : 0, b = leido(i); return a == null || b == null || b <= a ? "" : LT.filter(([x]) => x >= a && x < b).map(([x, y]) => deBytes(x, y)).join(""); };
  if (!compila) q(".tc-caja-mem").style.display = "none";

  const traduce = t => {
    if (C.traduce && C.traduce[t] !== undefined) return C.traduce[t];
    for (const [re, es] of TRADUCE) if (re.test(t)) return t.replace(re, es);
    return "";
  };
  const errores = (V ? V.piezas : D.compilacion.piezas).filter(p => p.nivel === "error");
  const marcas = [];
  errores.forEach(p => p.enlazador ? marcas.push({ pieza: p, enlazador: true, etiqueta: p.mensaje, linea: null, archivo: p.archivo })
    : p.marcas.forEach(m => marcas.push(Object.assign({ pieza: p }, m))));
  const enlaza = errores.length > 0 && errores.every(p => p.enlazador);
  const total = compila ? pasos.length + 1 : marcas.length + 1;
  let k = 0, timer = null;
  // varios hilos: cada paso es el turno de uno (paso.hilo); los demás van en paso.hilos, con su pila
  // ¿empieza en la línea n la cabecera de una función, aunque sus parámetros sigan en las líneas de abajo?
  const abreLlave = n => {
    for (let j = n; j < n + 4; j++) {
      const t = (lineas[j - 1] || "").trim();
      if (/[{]$/.test(t)) return true;
      if (!t || /[;}]$/.test(t)) return false;
    }
    return false;
  };
  const HILOS = pasos.some(p => p.hilo);
  // todos los marcos de un paso, y las globales del programa como si fueran uno más (sin función)
  const todas = paso => paso.pila.concat(...(paso.hilos || []).map(h => h.pila), paso.globales ? [{ funcion: "", variables: paso.globales }] : []);
  const deHilo = (j, h) => { const P = pasos[j]; if (!P) return null; if (P.hilo === h) return P.pila; const x = (P.hilos || []).find(y => y.hilo === h); return x ? x.pila : null; };

  // ── quién es quién ──
  function destino(dir, paso, crudo) {
    if (!dir) return null;
    if (EXC.has(dir)) return { nombre: "la excepción" };
    const dentro = (v, nombre) => {
      if (v.dir === null || v.dir === undefined || v.clase === "ref" || dir < v.dir || dir >= v.dir + v.tam) return null;
      const c = (v.campos || []).find(c => dir > v.dir && dir >= c.dir && dir < c.dir + c.tam);
      if (c) return nombre + "." + c.nombre;
      if (v.clase === "array" && v.elementos.length) return nombre + "[" + Math.floor((dir - v.dir) / v.elementos[0].tam) + "]";
      return nombre;
    };
    for (const m of todas(paso)) for (const v of m.variables) { const n = dentro(v, v.nombre); if (n) return { nombre: n, muerta: v.muerta, funcion: m.funcion }; }
    const n = (paso.monton || []).findIndex(b => dir >= b.dir && dir < b.dir + Math.max(b.tam, 1));
    if (n < 0) {
      const h = historia.find(e => dir >= e.dir && dir < e.dir + Math.max(e.tam, 1));
      // una variable que aún no ha aparecido: es el objeto que está naciendo (el this de su constructor)
      const ya = pasos.indexOf(paso);
      return h ? (ya >= 0 && h.desde > ya ? { nombre: h.nombre, funcion: h.funcion, naciendo: true } : { nombre: h.nombre, funcion: h.funcion, muerta: true }) : null;
    }
    const b = paso.monton[n];
    if (b.nodo && b.vivo) { const o = duenos(b, paso)[0]; if (o) { const cl = texto(b.nodo.clave), enValor = b.nodo.valor && b.nodo.valor.dir !== undefined && dir >= b.nodo.valor.dir; return { nombre: !b.nodo.valor ? "el " + cl + " de " + o : enValor ? o + "[" + cl + "]" : "la clave " + cl + " de " + o, monton: true, libre: false }; } }
    const deVector = v => (v.clase === "vector" && v.ptr === b.dir) || (v.campos || []).some(deVector);
    const enVector = b.uno && paso.pila.some(m => m.variables.some(v => !v.muerta && deVector(v)));
    const ini = b.inicio || 0;
    const idx = b.vivo && b.elementos && (!b.uno || enVector) && b.tam_el && dir >= b.dir + ini ? Math.floor((dir - b.dir - ini) / b.tam_el) : null, ow = idx !== null && !crudo ? duenos(b, paso)[0] : null;
    const suyo = !crudo && b.vivo && b.uno && !enVector && dir === b.dir + ini ? estrella(b, paso) : null;
    if (suyo) return { nombre: suyo, monton: true, libre: false };
    return { nombre: ow ? ow + "[" + idx + "]" : "bloque " + (n + 1) + (idx !== null ? "[" + idx + "]" : ""), monton: true, libre: !b.vivo };
  }
  // m: el marco de la variable; con él, un this sin nombre se dice según la función (constructor, destructor, método)
  function flecha(v, paso, m) {
    if (!v.ptr) return '<span class="tc-vacio">' + (v.clase === "puntero" ? "nullptr: a ningún sitio" : "vacío") + "</span>";
    const d = destino(v.ptr, paso, ["vector", "string", "dueno", "compartido"].includes(v.clase));
    if (!d) return v.cadena !== undefined ? '<span class="ptr">→ "' + esc(v.cadena) + '" (del propio programa)</span>' : v.nombre === "this" ? '<span class="ptr">→ ' + (() => { const c = m && partes(m.funcion); return !m || (c && !c.muere) ? "el objeto nuevo" : c ? "el objeto que muere" : "un objeto sin nombre"; })() + "</span>" : '<span class="ptr">→ ' + hex(v.ptr) + "</span>";
    // en su constructor, el objeto está naciendo (aunque en su sitio viviera antes otro del mismo nombre)
    if (v.nombre === "this" && d.muerta && m && partes(m.funcion) && !partes(m.funcion).muere) return '<span class="ptr">→ ' + esc(d.nombre) + " (naciendo)</span>";
    const nom = ["vector", "string", "dueno", "compartido"].includes(v.clase) ? d.nombre.replace(/^(bloque \d+)\[0\]$/, "$1") : d.nombre;
    return '<span class="ptr' + (d.monton ? " mon" : "") + (d.libre || d.muerta ? " mal" : "") + '">→ ' + esc(nom) + (d.libre ? " (liberado)" : d.muerta ? " (ya no existe)" : d.naciendo ? " (naciendo)" : "") + "</span>";
  }
  // ¿la clase hija hereda de la base? Se mira en el programa: «class Foco : public Luz»
  const hereda = (hija, base) => lineas.some(l => new RegExp("\\b(class|struct)\\s+" + hija + "\\s*(final\\s*)?:[^{]*\\b" + base + "\\b").test(l));
  // «*foco»: el objeto de un bloque que es de un puntero con dueño
  function estrella(b, paso) {
    let r = null;
    const mira = (v, nombre) => {
      if (r) return;
      if (["dueno", "compartido"].includes(v.clase) && v.ptr === b.dir + (b.inicio || 0)) { r = "*" + nombre; return; }
      (v.campos || []).forEach(c => mira(c, nombre + "." + c.nombre));
    };
    paso.pila.forEach(m => m.variables.forEach(v => { if (!v.muerta) mira(v, v.nombre); }));
    if (!r) (paso.monton || []).forEach(x => {
      if (r || !x.vivo || !x.elementos || x === b) return;
      x.elementos.forEach((e, j) => { if (!r && ["dueno", "compartido"].includes(e.clase) && e.ptr === b.dir + (b.inicio || 0)) { const o = duenos(x, paso)[0]; if (o) r = "*" + o + (x.uno ? "" : "[" + j + "]"); } });
    });
    return r;
  }
  // las excepciones lanzadas: dónde vive cada una, para llamarla «la excepción»
  const EXC = new Map();
  pasos.concat([D.fin || {}]).forEach(x => (x.eventos || []).forEach(e => { if (e.tipo === "lanza") EXC.set(e.dir, e); }));
  // ¿hay una excepción en vuelo justo antes del paso i? (lanzada y aún sin recoger)
  const enVuelo = i => { let n = 0; for (let k = 0; k < i && k <= pasos.length; k++) ((k < pasos.length ? pasos[k] : D.fin || {}).eventos || []).forEach(e => { if (e.tipo === "lanza") n++; if (e.tipo === "recoge") n--; }); return n > 0; };
  // una variable que «aparece» mientras la excepción sube es un objeto cuyo constructor no terminó: no ha
  // llegado a existir, así que no se enseña
  {
    const nonatos = new Set();
    pasos.forEach((p, i) => {
      if (!i || !(enVuelo(i) || (p.eventos || []).some(e => e.tipo === "lanza"))) return;
      const a = pasos[i - 1];
      p.pila.forEach(m => { const ma = a.pila.find(x => x.marco === m.marco && x.funcion === m.funcion); if (ma) m.variables.forEach(v => { if (!ma.variables.some(w => clave(w) === clave(v)) && !(v.clase === "ref" && EXC.has(v.ptr))) nonatos.add(m.marco + m.funcion + clave(v)); }); });
    });
    if (nonatos.size) pasos.forEach(p => p.pila.forEach(m => { m.variables = m.variables.filter(v => !nonatos.has(m.marco + m.funcion + clave(v))); }));
  }
  // las variables que han existido en algún paso: para nombrar lo que señala una referencia que cuelga
  const historia = [];
  pasos.forEach((x, i) => x.pila.forEach(m => m.variables.forEach(v => { if (v.dir && v.nombre !== "this" && v.clase !== "ref" && !historia.some(e => e.dir === v.dir && e.nombre === v.nombre)) historia.push({ dir: v.dir, tam: v.tam || 1, nombre: v.nombre, funcion: m.funcion, desde: i }); })));
  function duenos(b, paso, hondo = 0) {
    const out = [];
    const mira = (v, nombre) => {
      if (((["vector", "dueno", "compartido"].includes(v.clase)) || (v.clase === "string" && !v.local)) && v.ptr === b.dir + (b.inicio || 0) && !out.includes(nombre)) out.push(nombre);
      if (v.clase === "mapa" && (v.ptr === b.dir || v.nodos.some(x => x.dir === b.dir)) && !out.includes(nombre)) out.push(nombre);
      (v.campos || []).forEach(c => mira(c, nombre + "." + c.nombre));
      if (v.clase === "array") v.elementos.forEach((e, i) => mira(e, nombre + "[" + i + "]"));
    };
    paso.pila.forEach(m => m.variables.forEach(v => { if (!v.muerta) mira(v, v.nombre); }));
    (paso.globales || []).forEach(v => mira(v, v.nombre));
    (paso.monton || []).forEach((x, n) => {
      if (!x.vivo || x === b) return;
      const suyo = !x.uno && hondo < 2 ? duenos(x, paso, hondo + 1)[0] : null;
      (x.elementos || []).forEach((e, i) => mira(e, x.uno ? "bloque " + (n + 1) : (suyo || "bloque " + (n + 1)) + "[" + i + "]"));
    });
    return out;
  }

  // ── el programa y la terminal ──
  function pintaCodigo(linea, clase, otros) {
    const hasta = compila ? 0 : k;
    q(".tc-codigo").innerHTML = lineas.map((l, n) => {
      const ot = !clase && otros && otros[n + 1] && n + 1 !== linea ? otros[n + 1] : null;
      const act = n + 1 === linea, es = p => p.marcas.some(m => m.principal && m.linea === n + 1);
      const error = !compila && errores.some(es), aviso = D.compilacion.piezas.some(es);
      const arch = /^\/\/ ── (\S+) ──$/.exec(l);
      let h = arch ? '<span class="ln archivo"><span class="fl"></span><span class="no"></span><span>▤ ' + esc(arch[1]) + "</span></span>"
        : '<span class="ln' + (act ? " " + (clase || "activa") : ot ? " otro" : error ? " error" : aviso ? " aviso" : "") + '"><span class="fl">' + (act ? "▶" : ot ? ot.join("") : error || aviso ? "!" : "") + '</span><span class="no">' + (varios && ARCH[n + 1] ? ARCH[n + 1].k : n + 1) + "</span><span>" + (colorea(l) || " ") + "</span></span>";
      marcas.slice(0, hasta).forEach((m, i) => {
        if (m.linea !== n + 1) return;
        const e = m.etiqueta.length > 70 ? m.etiqueta.slice(0, 68) + "…" : m.etiqueta;
        h += '<span class="ln marca' + (m.principal ? " pral" : "") + (i === hasta - 1 ? " ahora" : "") + '"><span class="fl"></span><span class="no"></span><span>' + " ".repeat(m.col - 1) + "^".repeat(Math.max(1, (m.hasta || m.col + 1) - m.col)) + ' <span class="etq">' + esc(e) + "</span></span></span>";
      });
      return h;
    }).join("");
  }
  function pintaTerminal(hasta, fin) {
    let h = '<span class="prompt">$ </span>' + esc(D.compilacion.orden) + "\n";
    (D.compilacion.mensajes || "").split("\n").forEach((m, i, xs) => {
      if (!m && i === xs.length - 1) return;
      const c = /: (fatal )?error:|undefined reference|multiple definition/.test(m) ? "err" : /: warning:/.test(m) ? "avi" : "";
      h += (c ? '<span class="' + c + '">' + esc(m) + "</span>" : esc(m)) + "\n";
    });
    if (V) {
      const e = D.ejecucion || {};
      h += '<span class="prompt">$ </span>./programa\n' + esc(e.salida || "").replace(/^(.*(?:ERROR: \w+Sanitizer|runtime error:).*)$/gm, '<span class="err">$1</span>');
      q(".tc-term").innerHTML = h + '<span class="fin">(' + esc(V.herramienta) + " para el programa: termina con el código " + (e.codigo_salida ?? "?") + ")</span>";
      return;
    }
    if (!compila) { q(".tc-term").innerHTML = h + '<span class="fin">(no se ha creado el programa)</span>'; return; }
    h += '<span class="prompt">$ </span>./programa\n';
    let escrito = "";
    for (let i = 0; i < hasta; i++) {
      const e = pasos[i].escribe || "";
      escrito += e;
      h += i === hasta - 1 && e && !fin ? '<span class="nuevo">' + esc(e) + "</span>" : esc(e);
      const t = eco(i);
      if (t) h += '<span class="lee' + (i === hasta - 1 && !fin ? " nuevo" : "") + '">' + esc(t) + "</span>";
    }
    if (fin) {
      h += esc(D.ejecucion.salida.slice(escrito.length));
      if (!h.endsWith("\n")) h += "\n";
      h += '<span class="fin">' + (D.fin && D.fin.interbloqueo ? "(el programa se queda colgado: hay que pararlo a mano)" : D.ejecucion.senal ? "(el programa se para: " + esc(D.ejecucion.senal) + ")" : "(el programa termina con el código " + D.ejecucion.codigo_salida + ")") + "</span>";
    }
    q(".tc-term").innerHTML = h;
  }

  // ── la memoria ──
  const fila = (ix, vl, extra, cl) => '<div class="tc-el' + (cl ? " " + cl : "") + '"><span class="ix">' + ix + '</span><span class="vl">' + vl + "</span>" + (extra || "") + "</div>";
  const vale = (v, paso) => apunta(v) ? flecha(v, paso) : esc(texto(v));
  const cambia = (a, b) => a && b && a.bytes !== b.bytes ? "cambia" : "";
  const campos = (v, ant, paso) => v.campos.map((c, j) => fila("." + esc(c.nombre), vale(c, paso), '<span class="off">+' + c.desp + "</span>" + (simple(c) ? bytesHtml(c.bytes) : ""), ant && ant.campos ? cambia(c, ant.campos[j]) : "")).join("");
  function dentro(v, ant, paso) {
    if (v.objeto && v.objeto.campos && v.objeto.campos.length) return '<div class="tc-elems tc-campos">' + campos(v.objeto, ant && ant.objeto, paso) + "</div>";
    const caja = s => s ? '<div class="tc-elems">' + s + "</div>" : "";
    if (v.clase === "string")
      // un texto corto va dentro de la propia variable, a partir del byte 16: se ven sus letras y el 0 del final
      return caja(fila("el texto", v.local ? "cabe dentro de la variable" : flecha(v, paso), v.local && v.bytes ? '<span class="off">+16</span>' + bytesHtml(pares(v.bytes).slice(16, 17 + v.len).join(""), 16) : "", ant && v.local && ant.bytes !== v.bytes ? "cambia" : "") + fila("longitud", v.len, "", ant && ant.len !== v.len ? "cambia" : ""));
    if (v.clase === "vector")
      return caja(fila("los datos", v.ptr ? flecha(v, paso) : "todavía en ningún sitio", "", ant && ant.ptr !== v.ptr ? "cambia" : "") + fila("longitud", v.len, "", ant && ant.len !== v.len ? "cambia" : "") + fila("capacidad", v.cap, "", ant && ant.cap !== v.cap ? "cambia" : ""));
    if (v.clase === "mapa") {
      const nb = d => { const n = (paso.monton || []).findIndex(b => b.dir === d); return n < 0 ? "?" : "bloque " + (n + 1); };
      const viejo = x => ant && ant.nodos && ant.nodos.find(y => texto(y.clave) === texto(x.clave));
      const filas = v.nodos.map(x => { const o = viejo(x); return fila(esc(texto(x.clave)), ("valor" in x ? esc(texto(x.valor)) + " · " : "") + (x.cubeta !== undefined && x.cubeta !== null ? "cubeta " + x.cubeta + " " : "") + '<span class="ptr mon">→ ' + nb(x.dir) + "</span>", "", ant && (!o || ("valor" in x && texto(o.valor) !== texto(x.valor))) ? "cambia" : ""); }).join("");
      return caja((v.nodos.length ? filas : fila("", '<span class="tc-vacio">vacío: ningún nodo todavía</span>')) + fila("elementos", v.len, "", ant && ant.len !== v.len ? "cambia" : "") +
        (v.raiz ? fila("la raíz", '<span class="ptr mon">→ ' + nb(v.raiz) + "</span>", "", ant && ant.raiz !== v.raiz ? "cambia" : "") : "") +
        (v.cubetas !== undefined ? fila("cubetas", v.cubetas + (v.ptr ? ' <span class="ptr mon">→ ' + nb(v.ptr) + "</span>" : ""), "", ant && ant.cubetas !== v.cubetas ? "cambia" : "") : ""));
    }
    if (v.clase === "vista") return caja(fila("mira a", flecha(v, paso)) + fila("longitud", v.len));
    if (v.clase === "array" && v.texto === undefined) return caja(v.elementos.map((e, j) => fila("[" + j + "]", vale(e, paso), simple(e) ? bytesHtml(e.bytes) : "", ant && ant.elementos ? cambia(e, ant.elementos[j]) : "")).join(""));
    if (v.clase === "objeto") return v.campos.length ? '<div class="tc-elems tc-campos">' + campos(v, ant, paso) + "</div>" : "";
    if (v.clase === "opcional" || v.clase === "variante") {
      const bs = pares(v.bytes), dm = v.desp_marca, td = v.clase === "opcional" ? v.tam_dentro : dm;
      const marca = v.clase === "opcional" ? (v.tiene ? "sí" : "no") : v.indice + " · " + esc(v.tipos[v.indice] || "?");
      const cambiaM = ant && (v.clase === "opcional" ? ant.tiene !== v.tiene : ant.indice !== v.indice) ? "cambia" : "";
      const de = v.dentro;
      const valor = v.clase === "opcional" && !v.tiene ? '<span class="tc-vacio">nada: estos bytes no son de nadie</span>' : esc(texto(de));
      return '<div class="tc-elems tc-campos">' +
        fila(v.clase === "opcional" ? "el valor" : "lo que guarda", valor, '<span class="off">+0</span>' + bytesHtml(bs.slice(0, td).join(""), 8), ant && ant.bytes !== v.bytes && pares(ant.bytes).slice(0, td).join("") !== bs.slice(0, td).join("") ? "cambia" : "") +
        fila(v.clase === "opcional" ? "¿tiene valor?" : "cuál", marca, '<span class="off">+' + dm + "</span>" + bytesHtml(bs.slice(dm, dm + 1).join(""), 1), cambiaM) + "</div>";
    }
    return "";
  }
  function pintaMemoria(paso, antes) {
    const previa = {};
    if (antes) antes.pila.forEach(m => m.variables.forEach(v => { previa[m.marco + m.funcion + clave(v)] = v; }));
    if (antes && HILOS) (antes.hilos || []).forEach(x => x.pila.forEach(m => m.variables.forEach(v => { previa[m.marco + m.funcion + clave(v)] = v; })));
    let h = "";
    const gs = paso.globales || [];
    if (gs.length) {
      const ga = antes ? antes.globales || [] : [];
      h += '<p class="tc-sec">Globales y static</p><div class="tc-marco"><div class="tc-marco-cab"><span>fuera de las funciones</span><span>todo el programa</span></div>';
      gs.forEach(v => {
        const ant = ga.find(x => x.nombre === v.nombre && x.linea === v.linea);
        const cl = antes && ant && ant.bytes !== v.bytes && !["objeto", "array", "vector"].includes(v.clase) ? " cambia" : "";
        const ix = pasos.indexOf(paso), nacida = yaExiste(v, ix);
        const val = !nacida ? '<span class="tc-vacio">todavía no existe</span>' : apunta(v) ? flecha(v, paso, null) : v.clase === "objeto" || v.clase === "array" && v.texto === undefined ? "" : "= " + esc(texto(v));
        const nota = v.de ? "static de " + v.de : "global";
        if (!nacida) { h += '<div class="tc-var"><div class="l1"><span class="nm">' + esc(v.nombre) + '</span><span class="ty">' + esc(v.tipo) + '</span><span class="vl">' + val + '</span><span class="nota">' + esc(nota) + "</span></div></div>"; return; }
        h += '<div class="tc-var' + cl + '"><div class="l1"><span class="nm">' + esc(v.nombre) + '</span><span class="ty">' + esc(v.tipo) + '</span><span class="vl">' + val + '</span><span class="nota">' + esc(nota) + "</span></div>" +
          '<div class="l2"><span>' + hex(v.dir) + " · " + v.tam + (v.tam === 1 ? " byte" : " bytes") + "</span>" + (simple(v) ? bytesHtml(v.bytes, 16) : "") + "</div>" + dentro(v, ant, paso) + "</div>";
      });
      h += "</div>";
    }
    h += '<p class="tc-sec">Pila</p>';
    const espera = e => e.tipo === "cerrojo" ? "espera " + ((destino(e.dir, paso) || {}).nombre || "un cerrojo") : "espera al hilo " + e.de;
    const deUno = (pila, apagado) => pila.forEach((m, i) => {
      h += '<div class="tc-marco' + (i || apagado ? " viejo" : "") + '"><div class="tc-marco-cab"><span>' + esc(m.funcion) + "</span><span>" + (i ? "esperando en la línea " : "línea ") + LN(m.linea) + "</span></div>";
      if (!m.variables.length) h += '<div class="tc-var"><span class="tc-vacio">sin variables</span></div>';
      m.variables.forEach(v => {
        const ant = previa[m.marco + m.funcion + clave(v)];
        const cl = v.muerta ? " movida" : antes && !ant ? " nueva" : ant && ant.bytes !== v.bytes && !["objeto", "array", "vector"].includes(v.clase) ? " cambia" : "";
        const val = v.muerta ? "" : apunta(v) ? flecha(v, paso, m) : v.clase === "objeto" || v.clase === "array" && v.texto === undefined ? "" : v.clase === "opcional" && !v.tiene ? "vacío" : "= " + esc(texto(v));
        const nota = v.muerta ? "ya no existe" : v.tapada ? "tapada" : v.captura ? (v.clase === "ref" ? "capturada: otro nombre" : "capturada: una copia") : v.clase === "ref" ? "otro nombre" : v.clase === "dueno" && v.ptr ? "dueño" : v.clase === "compartido" && v.ptr ? "son " + v.cuenta : v.clase === "debil" && v.ptr ? (v.cuenta ? "mira, sin ser dueño" : "caducado") : v.clase === "excepcion" ? "excepción" : v.clase === "variante" ? "guarda " + v.tipos[v.indice] : v.captura ? "capturada" : "";
        h += '<div class="tc-var' + cl + '"><div class="l1"><span class="nm">' + esc(v.nombre) + '</span><span class="ty">' + esc(v.tipo) + '</span><span class="vl">' + val + "</span>" + (nota ? '<span class="nota">' + esc(nota) + "</span>" : "") + "</div>" +
          (v.clase === "ref" ? "" : '<div class="l2"><span>' + hex(v.dir) + " · " + v.tam + (v.tam === 1 ? " byte" : " bytes") + "</span>" + (simple(v) ? bytesHtml(v.bytes, 16) : "") + "</div>") + (v.muerta ? "" : dentro(v, ant, paso)) + "</div>";
      });
      h += "</div>";
    });
    if (!HILOS) deUno(paso.pila, false);
    else {
      h += '<p class="tc-hilo toca">Hilo ' + paso.hilo + (paso.hilo === 1 ? " · main" : "") + " · " + (paso.espera ? espera(paso.espera) : "le toca") + "</p>";
      deUno(paso.pila, false);
      (paso.hilos || []).forEach(x => {
        h += '<p class="tc-hilo">Hilo ' + x.hilo + (x.hilo === 1 ? " · main" : "") + " · " + (x.nuevo ? "todavía no ha empezado" : x.espera ? espera(x.espera) : "espera su turno") + "</p>";
        deUno(x.pila, true);
      });
    }
    const bs = paso.monton || [];
    if (bs.length) h += '<p class="tc-sec">Montón</p>';
    bs.forEach((b, i) => {
      const ba = antes && (antes.monton || []).find(x => x.dir === b.dir && x.vivo), de = b.vivo ? duenos(b, paso) : [];
      h += '<div class="tc-bloque' + (b.vivo ? "" : " libre") + (antes && !ba && b.vivo ? " nuevo" : "") + '"><div class="tc-bloque-cab"><span>bloque ' + (i + 1) + " · " + hex(b.dir) + "</span><span>" + b.tam + (b.tam === 1 ? " byte" : " bytes") + (b.vivo ? "" : " · liberado") + (de.length ? (de.length === 1 ? " · dueño: " : " · dueños: ") + esc(de.join(", ")) : "") + (b.excepcion ? " · el mensaje de la excepción" : b.mensaje_de ? (o => " · el mensaje de " + (o ? esc(o) : "una excepción"))(todas(paso).flatMap(m => m.variables).find(v => v.clase === "excepcion" && v.ptr === b.dir && !v.muerta)?.nombre) : "") + (b.nodo ? " · un nodo" : b.cubetas ? " · las cubetas" : "") + "</span></div>";
      if (b.vivo) {
        const nbm = d => { if (!d) return '<span class="tc-vacio">nada</span>'; const n = bs.findIndex(x => x.dir === d); return '<span class="ptr mon">→ ' + (n < 0 ? hex(d) : "bloque " + (n + 1)) + "</span>"; };
        if (b.nodo) { const x = b.nodo; h += '<div class="tc-var"><div class="tc-elems tc-campos">' + fila(x.valor ? "la clave" : "el valor", esc(texto(x.clave))) + (x.valor ? fila("lo que guarda", esc(texto(x.valor)), "", ba && ba.nodo && texto(ba.nodo.valor) !== texto(x.valor) ? "cambia" : "") : "") +
          (x.cubeta !== undefined ? fila("cubeta", x.cubeta) + fila("siguiente", nbm(x.sig), "", ba && ba.nodo && ba.nodo.sig !== x.sig ? "cambia" : "") : fila("a la izquierda", nbm(x.izq), "", ba && ba.nodo && ba.nodo.izq !== x.izq ? "cambia" : "") + fila("a la derecha", nbm(x.der), "", ba && ba.nodo && ba.nodo.der !== x.der ? "cambia" : "") + fila("color", x.rojo ? "rojo" : "negro", "", ba && ba.nodo && ba.nodo.rojo !== x.rojo ? "cambia" : "")) + "</div></div>"; }
        else if (b.cubetas) { const llenas = b.cubetas.map((d, j) => [d, j]).filter(([d]) => d); h += '<div class="tc-var"><div class="tc-elems">' + llenas.map(([d, j]) => fila("[" + j + "]", "empieza en " + nbm(d), "", ba && ba.cubetas && ba.cubetas[j] !== d ? "cambia" : "")).join("") + fila("", '<span class="tc-vacio">' + (llenas.length ? "las otras " + (b.cubetas.length - llenas.length) + ", vacías" : "las " + b.cubetas.length + ", vacías") + "</span>") + "</div></div>"; }
        else if (b.texto !== undefined) h += '<div class="tc-var"><div class="l1"><span class="vl">"' + esc(b.texto) + '"</span></div></div>';
        else if (b.elementos && b.uno) { const e = b.elementos[0], a = ba && ba.elementos && ba.elementos[0]; h += '<div class="tc-var">' + (e.clase === "objeto" ? '<div class="l1"><span class="ty">' + esc(e.tipo) + '</span></div><div class="tc-elems tc-campos">' + campos(e, a, paso) + "</div>" : '<div class="l1"><span class="vl">' + vale(e, paso) + "</span></div>") + "</div>"; }
        else if (b.elementos && b.elementos.length) h += '<div class="tc-var"><div class="tc-elems">' + b.elementos.map((e, j) => fila("[" + j + "]", vale(e, paso), simple(e) ? bytesHtml(e.bytes) : "", ba && ba.elementos ? (ba.elementos[j] ? cambia(e, ba.elementos[j]) : "cambia") : "")).join("") +
          (b.tam_el && b.tam > b.len * b.tam_el ? fila("", '<span class="tc-vacio">sitio libre para ' + Math.floor(b.tam / b.tam_el - b.len) + " más</span>") : "") + "</div></div>";
        else h += '<div class="tc-var"><div class="l2">' + bytesHtml(b.bytes, 24) + "</div></div>";
      }
      h += "</div>";
    });
    q(".tc-mem").innerHTML = h;
    const nv = bs.filter(b => b.vivo).length;
    q(".tc-mem-tam").textContent = (HILOS ? (1 + (paso.hilos || []).length) + ((paso.hilos || []).length ? " hilos" : " hilo") : paso.pila.length + (paso.pila.length === 1 ? " marco" : " marcos")) + (nv ? " · " + nv + " en el montón" : "");
  }

  // ── la narración ──
  const partes = f => { const m = f.match(/^(.*)::(~?)(\w+)$/); return m && m[1].replace(/<.*>/, "").split("::").pop() === m[3] ? { clase: m[1], muere: !!m[2] } : null; };
  function control(desde, hasta) {
    const t = (lineas[desde - 1] || "").trim(), sigue = hasta === desde + 1;
    let m;
    if ((m = t.match(/^(?:\} else )?if (?:constexpr )?\((.*)\) \{?$/))) return "la condición " + cod(m[1].split(";").pop().trim()) + (sigue ? " se cumple" : " no se cumple: la flecha salta a la línea " + LN(hasta));
    if ((m = t.match(/^\} while \((.*)\);$/))) return "la condición " + cod(m[1]) + (hasta < desde ? " se cumple: una vuelta más" : " no se cumple: el bucle termina");
    if ((m = t.match(/^while \((.*)\) \{?$/))) return "la condición " + cod(m[1]) + (sigue ? " se cumple: una vuelta más" : " no se cumple: el bucle termina");
    if (/^for \(.*:.*\) \{?$/.test(t)) return sigue ? "el bucle toma el siguiente elemento" : "no quedan elementos: el bucle termina";
    if ((m = t.match(/^for \([^;]*;\s*([^;]*);.*\) \{?$/))) return "la condición " + cod(m[1]) + (sigue ? " se cumple: una vuelta más" : " ya no se cumple: el bucle termina");
    if ((m = t.match(/^switch \((.*)\) \{$/))) return cod("switch") + " mira " + cod(m[1]) + " y salta a la línea " + LN(hasta);
    if (/^break;/.test(t)) return cod("break") + (envuelve(desde) === "switch" ? " sale del " + cod("switch") : " sale del bucle");
    if (/^continue;/.test(t)) return cod("continue") + " se salta el resto de la vuelta";
    if ((m = t.match(/^return (.+);$/))) return /^[\d.'"-]+$/.test(m[1]) ? cod("return") + " prepara el " + cod(m[1]) + " para devolverlo" : cod("return") + " calcula " + cod(m[1]) + ": es lo que va a devolver";
    return "";
  }
  // la línea en la que se cierra el bloque que abre la línea L
  function cierre(L) {
    let d = 0;
    for (let j = L; j <= lineas.length; j++) for (const ch of lineas[j - 1] || "") { if (ch === "{") d++; else if (ch === "}" && --d === 0) return j; }
    return 0;
  }
  // ¿la línea L está dentro de un switch o de un bucle?
  function envuelve(L) {
    let d = 0;
    for (let j = L - 1; j >= 1; j--) {
      const s = lineas[j - 1] || "";
      for (let x = s.length - 1; x >= 0; x--) {
        if (s[x] === "}") d++;
        else if (s[x] === "{") { if (d) d--; else { const t = s.trim(); if (/^switch \(/.test(t)) return "switch"; if (/^(for|while|do)\b/.test(t)) return "bucle"; } }
      }
    }
    return "";
  }
  // preguntas que el compilador ya ha contestado (sus datos son constantes) y no dejan parada
  function saltadas(desde, hasta) {
    const r = []; let L = desde + 1, m;
    if (!/^if /.test((lineas[L - 1] || "").trim()) && !/^switch /.test((lineas[L - 1] || "").trim())) return r;
    while (L < hasta) {
      const t = (lineas[L - 1] || "").trim();
      if ((m = t.match(/^(?:\} else )?if (?:constexpr )?\((.*)\) \{$/))) {
        const cond = "la condición " + cod(m[1].split(";").pop().trim());
        if (hasta === L + 1) { r.push([L, cond + " se cumple"]); break; }
        r.push([L, cond + " no se cumple"]);
        const c = cierre(L);
        if (c && c < hasta && /^\} else if/.test((lineas[c - 1] || "").trim())) { L = c; continue; }
        break;
      }
      if ((m = t.match(/^switch \((.*)\) \{$/))) r.push([L, cod("switch") + " mira " + cod(m[1]) + " y salta a la línea " + LN(hasta)]);
      break;
    }
    return r;
  }
  // ¿hay en el programa más de una función con este nombre?
  const sobrecargada = f => lineas.filter(l => new RegExp("^[A-Za-z_][\\w:<>&*\\s]*\\s" + f.replace(/[^\w]/g, "") + "\\(").test(l)).length > 1;
  // el mismo marco: misma dirección, misma función y, en un método, el mismo objeto
  const yoDe = m => { const y = m.variables.find(v => v.nombre === "this"); return y ? y.ptr : null; };
  const mismo = (x, m) => x.marco === m.marco && x.funcion === m.funcion && yoDe(x) === yoDe(m) && (x.llamada || 1) === (m.llamada || 1);
  const mencionados = new Set();
  // «pasa a valer 7», «pasa a señalar al bloque 2» o «se muda al bloque 2»
  function nuevoValor(c, antes, paso, recibe) {
    if (c.clase === "puntero" && c.ptr) { const d = destino(c.ptr, paso, true); mencionados.add(c.ptr); return " pasa a señalar " + (d ? (/^bloque/.test(d.nombre) ? "al " + cod(d.nombre.replace(/\[0\]$/, "")) : "a " + cod(d.nombre)) : "a otro sitio"); }
    if ((c.clase === "dueno" || c.clase === "compartido") && antes && antes.ptr && !c.ptr) return " se queda vacío: ha entregado lo que tenía";
    if (c.clase === "debil" && c.ptr && c.cuenta) { mencionados.add(c.ptr); return " pasa a mirar " + bloqueDe(c.ptr, paso).replace(/^el /, "al ") + ", sin ser su dueño: " + (c.cuenta === 1 ? "el objeto sigue con un solo dueño" : "el objeto sigue con " + c.cuenta + " dueños"); }
    if (c.clase === "debil" && antes && antes.ptr && !c.ptr) return " se queda vacío: ya no mira nada";
    if ((c.clase === "dueno" || c.clase === "compartido") && c.ptr) { mencionados.add(c.ptr); return " pasa a señalar " + bloqueDe(c.ptr, paso).replace(/^el /, "al "); }
    if (c.clase === "string" && antes && antes.texto && !c.texto) return " se queda vacío: ha entregado su texto" + (antes.local ? "" : " y su bloque del montón");
    if (c.clase === "vector" && antes && antes.ptr && !c.ptr) return " se queda vacío: ha entregado su bloque del montón";
    if (c.clase === "vector" && antes && antes.ptr && c.ptr && antes.ptr !== c.ptr && c.len) { mencionados.add(c.ptr); return " no tenía más sitio: se muda " + bloqueDe(c.ptr, paso).replace(/^el /, "al ") + ", con sitio para " + c.cap + ", y pasa a valer " + cod(texto(c)); }
    return (recibe ? " recibe " : " pasa a valer ") + cod(texto(c));
  }
  // cambios dentro de los bloques del montón que no se ven en ninguna variable
  function cambiosDelMonton(a, p) {
    const out = [];
    (p.monton || []).forEach(b => {
      if (!b.vivo || !b.elementos || mencionados.has(b.dir)) return;
      const w = (a.monton || []).find(x => x.dir === b.dir && x.vivo && x.elementos);
      if (!w) return;
      if (p.pila.some(m => m.variables.some(v => (v.clase === "vector" || v.clase === "string") && v.ptr === b.dir))) return;
      let nombre = b.uno ? estrella(b, p) || duenos(b, p)[0] : duenos(b, p)[0];
      if (!nombre) for (const m of p.pila) for (const v of m.variables) {
        if (nombre) continue;
        if (v.clase === "puntero" && v.ptr === b.dir && v.nombre !== "this") nombre = v.nombre;
        for (const c of v.campos || []) if (!nombre && c.clase === "puntero" && c.ptr === b.dir) nombre = v.nombre + "." + c.nombre;
        const o = v.objeto; for (const c of (o && o.campos) || []) if (!nombre && c.clase === "puntero" && c.ptr === b.dir) nombre = c.nombre;
      }
      const n = (p.monton || []).indexOf(b) + 1;
      const yo = (p.pila[0].variables || []).find(v => v.nombre === "this");
      b.elementos.forEach((e, j) => { const x = w.elementos[j]; if (yo && yo.ptr === b.dir + (b.inicio || 0) + j * (b.tam_el || 0)) return; if (x && x.bytes !== e.bytes && texto(x) !== texto(e) && x.tipo === e.tipo) out.push(cod((nombre || "bloque " + n) + (b.uno ? "" : "[" + j + "]")) + " pasa a valer " + cod(texto(e))); });
    });
    return out;
  }
  // el objeto de tipo «clase» que vive en dir: una variable o un campo (el primer campo comparte dirección con su objeto)
  function objetoEn(dir, clase, paso) {
    const tipo = s => String(s || "").replace(/^const /, "");
    for (const m of todas(paso)) for (const v of m.variables) {
      if (v.muerta || v.clase === "ref" || v.nombre === "this") continue;
      if (v.dir === dir && tipo(v.tipo) === clase) return { nombre: v.nombre };
      for (const f of v.campos || []) if (f.dir === dir && tipo(f.tipo) === clase) return { nombre: v.nombre + "." + f.nombre };
    }
    return null;
  }
  // «principal.vender» si es un método sobre un objeto con nombre
  const mayus = s => /^[a-zá-ú]/.test(s) ? s[0].toUpperCase() + s.slice(1) : s;
  function llamada(m, paso) {
    const yo = m.variables.find(v => v.nombre === "this"), d = yo && destino(yo.ptr, paso);
    if (m.funcion === "la lambda") return "la lambda";
    return d && !partes(m.funcion) ? cod((/^\*/.test(d.nombre) ? d.nombre.slice(1) + "->" : d.nombre + ".") + m.funcion.split("::").pop()) : cod(m.funcion);
  }
  const bloqueDe = (dir, paso) => { let n = (paso.monton || []).findIndex(b => b.dir === dir); if (n < 0) n = (paso.monton || []).findIndex(b => b.vivo && dir > b.dir && dir < b.dir + b.tam); return n < 0 ? "un bloque" : "el " + cod("bloque " + (n + 1)); };
  function dice(v, paso) {
    const d = v.ptr ? destino(v.ptr, paso) : null;
    if (v.clase === "ref") return ", otro nombre para " + cod(d ? d.nombre : hex(v.ptr));
    const guarda = () => { const b = (paso.monton || []).find(x => x.vivo && v.ptr >= x.dir && v.ptr < x.dir + x.tam); if (b) mencionados.add(b.dir); if (!(b && b.uno && b.elementos && b.elementos[0])) return "";
      // un puntero a la base que señala un objeto de la derivada: el objeto es lo que es (su vptr lo dice)
      const ve = ((v.tipo.match(/^std::(?:unique|shared|weak)_ptr<(.+)>$/) || [])[1] || v.tipo.replace(/^const /, "").replace(/\s*\*\s*(const)?$/, "")).replace(/^const /, "");
      const es = b.elementos[0].tipo;
      return ", que guarda " + cod(texto(b.elementos[0])) + (es && ve && es !== ve && b.elementos[0].clase === "objeto" ? " (un " + cod(es) + ", aunque " + cod(v.nombre) + " lo vea como " + cod(ve) + ")" : ""); };
    if (v.clase === "dueno") return v.ptr ? ", de tipo " + cod(v.tipo) + ": es el dueño " + (d && d.monton ? "del " + bloqueDe(v.ptr, paso).replace(/^el /, "") + " del montón" : "de lo que señala") + guarda() : ", de tipo " + cod(v.tipo) + ", vacío";
    if (v.clase === "compartido") return v.ptr ? ", de tipo " + cod(v.tipo) + ", que señala " + bloqueDe(v.ptr, paso).replace(/^el /, "al ") + guarda() + (v.cuenta === 1 ? ": es su único dueño" : ": ya son " + v.cuenta + " dueños") : ", vacío";
    if (v.clase === "excepcion") { mencionados.add(v.ptr); return ", de tipo " + cod(v.tipo) + ": una excepción con el mensaje " + cod('"' + v.mensaje + '"') + ", que se guarda en " + bloqueDe(v.ptr, paso) + " del montón"; }
    if (v.clase === "debil") return v.ptr && v.cuenta ? ", de tipo " + cod(v.tipo) + ", que mira " + bloqueDe(v.ptr, paso).replace(/^el /, "al ") + guarda() + " sin ser su dueño" : ", de tipo " + cod(v.tipo) + (v.ptr ? ", caducado: lo que miraba ya no existe" : ", vacío: no mira nada");
    if (v.clase === "opcional") { const tt = (v.tipo.match(/optional<(.+)>$/) || [])[1] || "valor"; return ", de tipo " + cod(v.tipo) + (v.tiene ? ", con el valor " + cod(texto(v)) : ", vacío: no guarda ningún " + cod(tt)); }
    if (v.clase === "variante") return ", de tipo " + cod(v.tipo) + ", que guarda un " + cod(v.tipos[v.indice]) + ": " + cod(texto(v));
    if (v.clase === "mapa") { v.nodos.forEach(x => mencionados.add(x.dir)); if (v.ptr) mencionados.add(v.ptr); return ", de tipo " + cod(v.tipo) + (v.len ? ", con " + cod(texto(v)) : ", vacío") + (v.cubetas !== undefined ? (v.ptr ? ", repartido en " + v.cubetas + " cubetas" : v.len ? "" : ": todavía no ha pedido sus cubetas al montón") : ""); }
    if (v.clase === "puntero" && v.iterador) return ", un iterador: una posición dentro del contenedor, que señala a " + cod(d ? d.nombre : hex(v.ptr));
    if (v.clase === "puntero") return v.ptr ? ", un puntero a " + cod(d ? d.nombre : hex(v.ptr)) : ", un puntero que no señala a nada";
    if (v.clase === "objeto" && v.lambda) return ", una <b>lambda</b>" + (v.campos.length ? ", que se lleva " + lista(v.campos.map(c => c.clase === "ref" ? cod(c.nombre) + " por referencia: guarda su dirección" : "su propia copia de " + cod(c.nombre + " = " + texto(c)))) : ": no se lleva nada, solo sabe qué hacer");
    if (v.clase === "objeto") return ", un objeto de tipo " + cod(v.tipo) + (v.campos.length ? ", con " + lista(v.campos.map(c => cod(c.nombre + " = " + (apunta(c) ? (c.ptr ? "→ " + ((destino(c.ptr, paso, true) || {}).nombre || hex(c.ptr)).replace(/^(bloque \d+)\[0\]$/, "$1") : "vacío") : texto(c))))) : "") + v.campos.filter(c => apunta(c) && c.ptr).map(c => { const dd = destino(c.ptr, paso, true); return dd && (dd.muerta || dd.libre) ? ". Ojo: " + cod(v.nombre + "." + c.nombre) + " <b>cuelga</b>: señala " + (dd.libre ? "un bloque ya liberado" : "el " + cod(dd.nombre) + (dd.funcion ? " de " + cod(dd.funcion) : "") + ", que ya no existe") : ""; }).join("");
    if (v.clase === "hilo") return ", de tipo " + cod(v.tipo) + (v.hilo ? ": pone en marcha el <b>hilo " + v.hilo + "</b>, con su propia pila. Todavía no ha empezado: avanzará cuando le toque" : "");
    if (v.clase === "cerrojo") return ", de tipo " + cod(v.tipo) + ", " + (v.cogido ? "cogido por el hilo " + v.de : "libre") + ": un <b>cerrojo</b>, que solo puede tenerlo un hilo a la vez";
    if (v.clase === "guarda") return ", que coge el cerrojo " + cod(d ? d.nombre : "?") + ": mientras " + cod(v.nombre) + " exista, ningún otro hilo puede cogerlo";
    if (v.clase === "string" && v.local && C.sso) return ", de tipo " + cod(v.tipo) + ", con el valor " + cod(texto(v)) + ": el texto cabe dentro de la propia variable, sin tocar el montón";
    if ((v.clase === "string" && !v.local) || (v.clase === "vector" && v.ptr)) mencionados.add(v.ptr);
    if ((v.clase === "string" && !v.local) || (v.clase === "vector" && v.ptr)) return ", de tipo " + cod(v.tipo) + ", con el valor " + cod(texto(v)) + ". En la pila ocupa " + v.tam + " bytes; lo que guarda está en " + bloqueDe(v.ptr, paso) + " del montón";
    return ", de tipo " + cod(v.tipo) + ", con el valor " + cod(texto(v)) + (simple(v) && v.clase !== "otro" && v.bytes && v.tam <= 8 ? (v.tam === 1 ? ": su byte es " : ": sus " + v.tam + " bytes son ") + cod(pares(v.bytes).join(" ")) : "");
  }
  function narraError(i) {
    if (V) return i === 0 ? V.intro + " Avanza para ver lo que ha visto, en el orden en que pasó." : "Línea " + LN(marcas[i - 1].linea) + ": " + marcas[i - 1].frase;
    if (i === 0 && enlaza) return "El compilador ha traducido cada archivo por separado sin quejarse, pero el <b>enlazador</b>, que junta las piezas en un solo programa, no puede: " + (errores.length === 1 ? "hay un error" : "hay " + errores.length + " errores") + ". No hay programa que ejecutar. Avanza para ver qué ha visto.";
    if (i === 0) return "El compilador ha leído el programa y no lo acepta: " + (errores.length === 1 ? "hay un error" : "hay " + errores.length + " errores") + ". No hay programa que ejecutar. " + (marcas.some(m => m.contexto) ? "El error sale dentro de una plantilla, y GCC cuenta también de dónde viene: avanza para verlo en el orden en que pasó." : "Avanza para ver qué ha visto.");
    const m = marcas[i - 1], es = traduce(m.etiqueta);
    // de dónde viene un error dentro de una plantilla (con_contexto en trazar.py)
    if (m.contexto) {
      const con = m.con ? " con " + cod(m.con) : "", uno = m.con && /^(\w+) = ([^;]+)$/.exec(m.con);
      if (m.contexto === "pide") return "Línea " + LN(m.linea) + ": " + (m.desde ? "dentro de esa copia de " + cod(m.desde) + ", esta línea pide a su vez " + cod(m.plantilla) + con + ". GCC lo dice con " + cod(m.etiqueta) + "."
        : "aquí empieza todo. Esta línea pide la plantilla " + cod(m.plantilla) + con + ", y el compilador tiene que escribir su copia. GCC lo dice con " + cod(m.etiqueta) + " («se necesita desde aquí»).");
      return "Línea " + LN(m.linea) + ": el compilador escribe la copia de " + cod(m.plantilla) + con + (uno ? ": cambia cada " + cod(uno[1]) + " por " + cod(uno[2]) : "") + ". GCC lo dice con " + cod("In instantiation of …") + " («al escribir la copia de…»). El error va a salir dentro de esa copia.";
    }
    if (m.enlazador) return "El enlazador dice " + cod(m.etiqueta) + (m.archivo ? ", al juntar " + cod(m.archivo) : "") + (es ? ", o sea: " + conCodigo(es) : "") + ".";
    return "Línea " + LN(m.linea) + ": el compilador dice " + cod(m.etiqueta) + (es ? ", o sea: " + conCodigo(es) : "") + ".";
  }
  // una static de una función nace la primera vez que se pasa por su declaración: el paso en que la ejecuta,
  // o (si esa línea no tiene código: se crea con un valor fijo) el primero en que su función ya ha pasado de ella
  const nacenStatic = new Map();
  if (compila) pasos.forEach((p, i) => (p.globales || []).forEach(v => {
    const k = v.nombre + ":" + v.linea;
    if (!v.de || nacenStatic.has(k)) return;
    if (i && pasos[i - 1].linea === v.linea && pasos[i - 1].pila[0] && pasos[i - 1].pila[0].funcion === v.de) nacenStatic.set(k, i);
    else if (p.pila[0] && p.pila[0].funcion === v.de && p.linea > v.linea && !lineasConCodigo(v.linea)) nacenStatic.set(k, i);
  }));
  const yaExiste = (v, i) => !v.de || (nacenStatic.has(v.nombre + ":" + v.linea) && nacenStatic.get(v.nombre + ":" + v.linea) <= i);
  function lineasConCodigo(L) { return pasos.some(p => p.linea === L || p.pila.some(m => m.linea === L)); }
  // lo que lee el programa en la línea de pasos[i - 1], o null
  function lectura(i) {
    const a = leido(i - 1), b = leido(i);
    if (a == null || b == null || b <= a) return null;
    const t = deBytes(a, b), lin = lineas[pasos[i - 1].linea - 1] || "";
    const g = /\bgetline\b/.test(lin);
    const quien = g ? cod((/std::getline/.test(lin) ? "std::" : "") + "getline") : /\bcin\b/.test(lin) ? cod(/std::cin/.test(lin) ? "std::cin" : "cin")
      : (x => x ? cod(x[1]) : "el programa")(/\b(scanf|getchar|fgets|getc|fread)\b/.exec(lin));
    const s0 = t.replace(/^[ \t\r\n]+/, ""), salto = s0.endsWith("\n"), tok = (salto ? s0.slice(0, -1) : s0).replace(/\n/g, "↵");
    if (!tok) return quien + " se salta " + (t === "\n" ? "el salto de línea que quedaba" : "los espacios y saltos de línea que quedaban") + " en lo que has tecleado";
    return quien + " lee " + cod(tok) + " de lo que has tecleado" + (salto ? (g ? " (y se lleva el salto de línea, sin guardarlo)" : " (con el salto de línea)") : "");
  }
  function narra(i) {
    const n = narraStatic(i);
    const L = compila && i > 0 && i < pasos.length ? lectura(i) : null;
    if (!L) return n;
    const pre = "Línea " + LN(pasos[i - 1].linea) + ": ", nada = /^no cambia nada de lo que se ve en la memoria\.\s*/;
    if (!n.startsWith(pre)) return pre + L + ". " + n;
    const resto = n.slice(pre.length);
    return pre + L + (nada.test(resto) ? ". " + resto.replace(nada, "") : ", y " + resto);
  }
  function narraStatic(i) {
    const n = narra0(i);
    if (!compila || i >= pasos.length || !i) return n;
    const nacen = (pasos[i].globales || []).filter(v => v.de && nacenStatic.get(v.nombre + ":" + v.linea) === i);
    if (!nacen.length) return n;
    const frase = v => { const b = v.ptr && (pasos[i].monton || []).find(x => x.dir === v.ptr && x.vivo); return "nace " + cod(v.nombre) + ", la " + cod("static") + " de " + cod(v.de) + ", con el valor " + cod(texto(v)) + (b ? " (" + (v.clase === "string" ? "su texto" : "sus datos") + " en " + bloqueDe(b.dir, pasos[i]) + " del montón)" : "") + ": una " + cod("static") + " se crea la primera vez que se pasa por su declaración, y desde entonces no se pierde al acabar la función"; };
    // nace en su línea: va delante, y el bloque que pide para su texto o sus datos ya está dicho con ella
    const enSuLinea = nacen.filter(v => pasos[i - 1].linea === v.linea), luego = nacen.filter(v => !enSuLinea.includes(v));
    let m = n;
    enSuLinea.forEach(v => { const b = v.ptr && (pasos[i].monton || []).find(x => x.dir === v.ptr && x.vivo); if (b) m = m.replace(new RegExp("\\s*" + cod(v.nombre).replace(/[.*+?^${}()|[\]\\]/g, "\\$&") + " pide su propio bloque en el montón: [^.]*\\."), ""); });
    if (/^Línea \d+: no cambia nada de lo que se ve en la memoria\.$/.test(m.trim())) m = "";
    return (enSuLinea.length ? "Línea " + LN(pasos[i - 1].linea) + ": " + enSuLinea.map(frase).join("; ") + ". " : "") + m.trim() + luego.map(v => " " + mayus(frase(v)) + ".").join("");
  }
  function narra0(i) {
    if (!compila) return narraError(i);
    if (i === pasos.length) {
      const F = D.fin, ult = pasos[pasos.length - 1];
      if (F.interbloqueo) {
        const est = [{ hilo: ult.hilo, espera: ult.espera }, ...(ult.hilos || [])].filter(h => h.espera).sort((x, y) => x.hilo - y.hilo);
        return "Nadie puede avanzar: " + lista(est.map(h => "el hilo " + h.hilo + " espera " + (h.espera.tipo === "cerrojo" ? (d => cod(d ? d.nombre : "un cerrojo"))(destino(h.espera.dir, ult)) + ", que tiene el hilo " + h.espera.de : "a que termine el hilo " + h.espera.de))) + ". Cada uno espera algo que tiene otro: es un <b>interbloqueo</b>, y el programa se queda parado para siempre. El visualizador lo corta aquí.";
      }
      if ((F.senal || D.ejecucion.senal) && enVuelo(pasos.length + 1)) { const l = (F.eventos || []).find(e => e.tipo === "lanza"); return (l ? (l.linea ? "Línea " + LN(l.linea) + ": " : "") + "<b>se lanza una excepción</b>, un " + cod(l.clase) + (l.que ? " con el mensaje " + cod('"' + l.que + '"') : "") + ". " : "") + "Nadie la recoge: cuando sale de " + cod("main") + ", se llama a " + cod("std::terminate") + ", que para el programa con la señal " + cod(F.senal || D.ejecucion.senal) + (SENALES[F.senal || D.ejecucion.senal] || "."); }
      if (F.senal || D.ejecucion.senal) return "El programa se para" + (F.linea ? " en la línea " + LN(F.linea) + (ult.pila.length > 1 ? ", dentro de " + cod(ult.pila[0].funcion) : "") : "") + ": el sistema le manda la señal " + cod(F.senal || D.ejecucion.senal) + (SENALES[F.senal || D.ejecucion.senal] || ".");
      const mueren = (F.eventos || []).filter(e => e.tipo === "muere" && !/^std::/.test(e.clase)), libera = (F.eventos || []).filter(e => e.tipo === "libera").length;
      const perdidos = (ult.monton || []).filter(b => b.vivo && !(F.eventos || []).some(e => e.tipo === "libera" && e.dir === b.dir)).length;
      const salida = D.ejecucion.salida.slice(pasos.reduce((s, p) => s + (p.escribe || ""), "").length);
      return (mueren.length ? "Termina el último destructor. " : "") + cod("main") + " ha terminado: su marco desaparece de la pila" + (ult.pila[ult.pila.length - 1].variables.length ? ", y con él todas sus variables" : "") + (libera ? ". Se " + (libera === 1 ? "libera el bloque" : "liberan los " + libera + " bloques") + " del montón, sin que nadie lo pida" : "") + (perdidos ? ". En el montón " + (perdidos === 1 ? "queda un bloque" : "quedan " + perdidos + " bloques") + " <b>sin liberar</b>" : "") + "." +
        (salida ? " En la terminal escribe " + cod(salida.replace(/\n/g, "↵")) + "." : "") + " El programa acaba con el código de salida " + cod(D.ejecucion.codigo_salida) + ".";
    }
    const p = pasos[i], out = [], pre = [];
    let a = i ? pasos[i - 1] : null, arranca = false;
    TX = p;
    if (!a) { const g = p.globales || [], gl = g.filter(v => !v.de), st = [];
      return "El programa empieza por " + cod("main") + ". Su <b>marco</b> ya está en la pila, todavía sin variables." + (g.length ? " Fuera de la pila, desde antes de " + cod("main") + ", ya existen " + [...(gl.length ? [(gl.length === 1 ? "la variable global " : "las variables globales ") + lista(gl.map(v => cod(v.nombre) + " = " + cod(texto(v))))] : []), ...(st.length ? [st.length === 1 ? "la " + cod("static") + " de " + cod(st[0].de) + ", " + cod(st[0].nombre) + " = " + cod(texto(st[0])) : "las " + cod("static") + " " + lista(st.map(v => cod(v.nombre) + " = " + cod(texto(v)) + " (de " + cod(v.de) + ")"))] : [])].join(", y ") + ": viven mientras dura el programa" + (st.length ? ", y una " + cod("static") + " no se pierde al acabar su función" : "") + "." : "") +
        (g.some(v => v.de) ? " " + mayus(lista(g.filter(v => v.de).map(v => "la " + cod("static") + " " + cod(v.nombre) + ", de " + cod(v.de)))) + (g.filter(v => v.de).length === 1 ? ", nacerá" : ", nacerán") + " la primera vez que se pase por su declaración." : "") +
        (p.eventos || []).filter(e => e.tipo === "pide" && e.antes).map(e => { const b = (p.monton || []).find(x => x.dir === e.dir), ow = b ? duenos(b, p)[0] : null; return " " + (ow ? cod(ow) + " ya tiene " + bloqueDe(e.dir, p) + " del montón" : "Ya está pedido " + bloqueDe(e.dir, p) + " del montón") + ": lo pidió al crearse, antes de " + cod("main") + "."; }).join(""); }
    if (HILOS) {
      // se compara con cómo estaba ESTE hilo justo antes de su turno: lo que han cambiado los otros ya lo contaron ellos
      const antes = a, vivos = new Set([p.hilo, ...(p.hilos || []).map(h => h.hilo)]);
      [antes.hilo, ...(antes.hilos || []).map(h => h.hilo)].forEach(h => { if (!vivos.has(h)) pre.push("El <b>hilo " + h + "</b> ha terminado: su pila desaparece."); });
      const suya = deHilo(i - 1, p.hilo);
      let ult = null;
      for (let j = i - 1; j >= 0 && !ult; j--) if (pasos[j].hilo === p.hilo) ult = pasos[j];
      if (!suya || !suya.length) { arranca = true; a = { pila: [], monton: antes.monton, linea: p.linea, hilos: [] }; pre.push("Turno del <b>hilo " + p.hilo + "</b>, que arranca: tiene su propia pila."); }
      else {
        if (p.hilo !== antes.hilo) pre.push("<b>Turno del hilo " + p.hilo + "</b>" + (p.hilo === 1 ? ", el de " + cod("main") : "") + ".");
        a = { pila: suya, monton: antes.monton, linea: suya[0].linea, hilos: [], vuelve: p.hilo === antes.hilo ? antes.vuelve : undefined };
      }
      if (ult && ult.espera && !p.espera) pre.push(ult.espera.tipo === "cerrojo" ? (() => { const d = destino(ult.espera.dir, p); return "Ya puede seguir: " + cod(d ? d.nombre : "el cerrojo") + " está libre, y ahora lo coge él."; })() : vivos.has(ult.espera.de) || !pre.some(x => x.includes("hilo " + ult.espera.de + "</b> ha terminado")) ? "Ya puede seguir: el hilo " + ult.espera.de + " ha terminado." : "Ya puede seguir.");
      if (p.espera) {
        const e = p.espera;
        if (e.tipo === "cerrojo") { const d = destino(e.dir, p); return pre.concat("Línea " + LN(p.linea) + ": quiere coger " + cod(d ? d.nombre : "el cerrojo") + ", pero lo tiene el hilo " + e.de + ": se queda <b>esperando</b>, sin avanzar, hasta que lo suelte.").join(" "); }
        const j = p.pila.flatMap(m => m.variables).find(v => v.clase === "hilo" && v.hilo === e.de);
        return pre.concat("Línea " + LN(p.linea) + ": " + (j ? cod(j.nombre) + " va a morir, y su destructor espera a que termine el hilo " + e.de : "espera a que termine el hilo " + e.de) + ": el hilo " + p.hilo + " se queda <b>esperando</b>.").join(" ");
      }
    }
    const sigueEn = a.pila.filter(m => p.pila.some(x => mismo(x, m)));
    const idas = a.pila.filter(m => !sigueEn.includes(m)), nuevos = p.pila.filter(m => !a.pila.some(x => mismo(x, m)));
    // el mismo destructor o constructor, llamado dos veces seguidas en el mismo sitio de la pila
    const otra = !idas.length && !nuevos.length && p.vuelve && p.pila.length > 1 && partes(p.pila[0].funcion);
    const lanza = (p.eventos || []).find(e => e.tipo === "lanza"), recoge = (p.eventos || []).find(e => e.tipo === "recoge");
    const porExc = !!lanza || enVuelo(i);
    if (lanza) {
      const pe = (p.eventos || []).find(e => e.tipo === "pide" && (p.monton || []).some(b => b.dir === e.dir && b.excepcion));
      // throw x;: lo que vuela es una copia de x (con las de la biblioteca, las dos comparten el bloque del mensaje)
      const tm = (lineas[(lanza.linea || 0) - 1] || "").trim().match(/^throw (\w+);$/), copia = tm && a.pila[0].variables.some(v => v.nombre === tm[1]) ? tm[1] : null;
      const comparte = copia && a.pila[0].variables.some(v => v.nombre === copia && v.clase === "excepcion");
      out.push((lanza.linea ? "Línea " + LN(lanza.linea) + ": " : "") + "<b>se lanza una excepción</b>, un " + cod(lanza.objeto ? texto(lanza.objeto) : lanza.clase) + (copia ? ", una copia de " + cod(copia) + (lanza.que ? "," : "") : "") + (lanza.que ? " con el mensaje " + cod('"' + lanza.que + '"') : "") + (comparte ? " (las dos comparten el bloque del mensaje)" : "") + "." + (pe ? " El mensaje se guarda en " + bloqueDe(pe.dir, p) + " del montón: la excepción tiene que sobrevivir a las funciones que va a dejar atrás." : ""));
    }
    // varios constructores que acaban a la vez (el de la base y el de la hija): una sola frase
    const acaban = [], nacenEn = [];
    (otra ? [a.pila[0]] : idas).forEach(m => {
      const c = partes(m.funcion);
      if (porExc && !(c && c.muere)) { out.push(c ? "El constructor se queda a medias: el objeto " + cod(c.clase) + " no llega a existir." : mayus(llamada(m, p)) + " se queda a medias: la excepción sale de ella, y su marco desaparece sin llegar al final."); return; }
      if (c && !c.muere) {
        // la parte de la base de un objeto que la hija sigue construyendo
        const yo = yoDe(m), sigue = p.pila[0], cs = sigue && partes(sigue.funcion);
        if (yo && cs && !cs.muere && cs.clase !== c.clase && yoDe(sigue) === yo && sigueEn.includes(a.pila.find(x => mismo(x, sigue)))) { out.push("La parte de " + cod(c.clase) + " ya está lista: sigue el constructor de " + cod(cs.clase) + "."); return; }
        if (!acaban.length) out.push(null); acaban.push(c.clase); return;
      }
      // el destructor que escribe el compilador (no hay ~Clase en el código): destruye los campos, del último al primero
      const deOficio = c && !lineas.some(l => new RegExp("~" + c.clase.split("::").pop().replace(/<.*$/, "") + "\\s*\\(").test(l));
      // (se cuenta la primera vez que uno así suelta algo del montón)
      // ¿suelta algún campo del objeto un bloque del montón? (los campos, como los vio el destructor al empezar)
      // ¿suelta algún campo del objeto un bloque del montón? (el dueño del bloque, justo antes, era uno de sus campos)
      const sueltaCampo = (fr, ant, ps) => { const yo = fr && fr.variables.find(v => v.nombre === "this"), d = yo && destino(yo.ptr, ant);
        return !!d && (ps.eventos || []).some(e => { const bw = e.tipo === "libera" && (ant.monton || []).find(x => x.dir === e.dir && x.vivo); return bw && duenos(bw, ant).some(o => o.startsWith(d.nombre + ".")); }); };
      const terminaYSuelta = j => { const f = j > 0 && pasos[j - 1].pila[0], pf = f && partes(f.funcion); return pf && pf.muere && pf.clase === c.clase && pasos[j].pila.length < pasos[j - 1].pila.length && sueltaCampo(f, pasos[j - 1], pasos[j]); };
      const suelta = deOficio && sueltaCampo(m, a, p) && !pasos.slice(0, i).some((_, j) => terminaYSuelta(j));
      out.push(c ? "El destructor termina" + (suelta ? " (lo escribe el compilador: destruye los campos del objeto, del último al primero, y cada uno suelta lo que tenía en el montón)" : "") + ": ese objeto " + cod(c.clase) + " ya no existe." : mayus(llamada(m, p)) + " termina" + (p.vuelve && p.vuelve.valor && p.vuelve.funcion === m.funcion ? " y devuelve " + cod(texto(p.vuelve.valor)) : "") + ": su marco desaparece de la pila.");
    });
    if (acaban.length) out[out.indexOf(null)] = acaban.length === 1 ? "El constructor termina: el objeto ya está listo." : "Terminan el constructor de " + cod(acaban[0]) + acaban.slice(1).map(x => " y el de " + cod(x)).join("") + ": el objeto ya está listo.";
    const atrapa = recoge ? p.pila[0].variables.find(v => v.clase === "ref" && EXC.has(v.ptr)) : null;
    if (recoge) out.push("La excepción llega al <b>catch</b> de " + cod(p.pila[0].funcion) + ", que la recoge" + (atrapa ? " con el nombre " + cod(atrapa.nombre) : "") + ": el programa sigue por ahí.");
    (otra ? [p.pila[0]] : nuevos.slice().reverse()).forEach(m => {
      const c = partes(m.funcion), yo = m.variables.find(v => v.nombre === "this"), d = yo && (c ? objetoEn(yo.ptr, c.clase, p) : null) || yo && destino(yo.ptr, p);
      const args = m.variables.filter(v => v.argumento && v.nombre !== "this").map(v => {
        if (v.clase === "ref") { const d = destino(v.ptr, p); if (!d && m.variables.length) return cod(v.nombre) + ", otro nombre para un objeto temporal, sin nombre"; if (d) return cod(v.nombre) + ", otro nombre para " + (d.nombre === v.nombre ? "el " + cod(d.nombre) + " de " + cod(d.funcion) : cod(d.nombre)); }
        if ((v.clase === "dueno" || v.clase === "compartido") && v.ptr) return cod(v.nombre) + ", " + (v.clase === "dueno" ? "nuevo dueño" : "un dueño más") + " " + bloqueDe(v.ptr, p).replace(/^el /, "del ");
        return cod(v.nombre + " = " + (apunta(v) && v.clase !== "ref" ? (destino(v.ptr, p) || { nombre: texto(v) }).nombre : texto(v)));
      });
      const sobre = !c && m.especial && /operator=$/.test(m.funcion) ? ", la asignación de " + m.especial : !c && sobrecargada(m.funcion) ? ", la que recibe " + lista(m.variables.filter(v => v.argumento).map(v => cod(v.tipo))) : "";
      // la parte de la clase base de un objeto: su constructor o destructor lo llama el de la clase hija
      const abajo = p.pila[p.pila.indexOf(m) + 1], cb = abajo && partes(abajo.funcion), yb = abajo && abajo.variables.find(v => v.nombre === "this");
      const hija = c && cb && yb && yo && yb.ptr === yo.ptr && cb.clase !== c.clase && !!cb.muere === !!c.muere && hereda(cb.clase, c.clase) ? cb.clase : null;
      const quien = hija && (objetoEn(yb.ptr, hija, p) || destino(yb.ptr, p));
      if (hija && c.muere) out.push("Muere la parte de " + cod(c.clase) + " de " + (quien ? cod(quien.nombre) : "ese " + cod(hija)) + ": el destructor de " + cod(hija) + " llama al de " + cod(c.clase) + ", " + cod(m.funcion) + ".");
      else if (hija) out.push("Empieza a nacer la parte de " + cod(c.clase) + " de este " + cod(hija) + ": se llama al <b>constructor</b> de " + cod(c.clase) + (args.length ? ", con " + lista(args) : "") + ".");
      else if (c && c.muere) out.push((porExc && !recoge && p.pila[p.pila.indexOf(m) + 1] ? "Por el camino se cierran las variables de " + cod(p.pila[p.pila.indexOf(m) + 1].funcion) + ": " : "") + (d ? (d.monton && /^bloque/.test(d.nombre) ? "El objeto " + cod(c.clase) + " del " + cod(d.nombre) : cod(d.nombre)) : "El objeto temporal " + cod(c.clase)) + " va a morir: sin que nadie lo pida, se llama a su <b>destructor</b>, " + cod(m.funcion) + ".");
      else if (c) {
        const modelo = m.variables.find(v => v.argumento && v.clase === "ref" && ["const" + c.clase + "&", c.clase + "&&"].includes(String(v.tipo).replace(/\s/g, "")));
        const ev = !modelo && m.especial && yo && pasos.slice(i).flatMap(x => x.eventos || []).find(e => e.tipo === "nace" && e.dir === yo.ptr && e.desde);
        const dm = modelo ? destino(modelo.ptr, p) : ev ? destino(ev.desde, p) : null;
        const solo = !modelo ? ", el que escribe el compilador" : "";
        if (m.especial === "movimiento" || modelo && /&&$/.test(String(modelo.tipo).replace(/\s/g, ""))) out.push("Nace un objeto " + cod(c.clase) + " que se lleva lo " + (dm ? "de " + cod(dm.nombre) : "de un objeto temporal") + ": se llama a su <b>constructor de movimiento</b>" + solo + (solo ? ", que mueve campo a campo." : "."));
        else if (m.especial === "copia" || modelo) out.push("Nace un objeto " + cod(c.clase) + ", copia " + (dm ? "de " + cod(dm.nombre) : "de un objeto temporal") + ": se llama a su <b>constructor de copia</b>" + solo + (solo ? ", que copia campo a campo." : "."));
        else {
          // dónde nace, si es en el montón: un bloque recién pedido (make_unique, new) o un elemento de un contenedor (emplace_back)
          const bl = d && d.monton ? (p.monton || []).find(b => b.vivo && yo.ptr >= b.dir && yo.ptr < b.dir + Math.max(b.tam, 1)) : null;
          const pedido = bl && (p.eventos || []).some(e => e.tipo === "pide" && e.dir === bl.dir);
          if (pedido) nacenEn.push(bl.dir);
          out.push((pedido ? "Se pide " + bloqueDe(bl.dir, p) + " al montón, y en él nace un objeto " + cod(c.clase) : "Nace un objeto " + cod(c.clase) + (bl && !/^bloque/.test(d.nombre) ? " directamente en " + cod(d.nombre) : "")) + ": se llama a su <b>constructor</b>" + (args.length ? ", con " + lista(args) : "") + ".");
        }
      }
      else {
        const caps = m.variables.filter(v => v.captura).map(v => v.clase === "ref" ? (() => { const r = destino(v.ptr, p); return cod(v.nombre) + ", otro nombre para " + (r ? (r.nombre === v.nombre && r.funcion ? "el " + cod(r.nombre) + " de " + cod(r.funcion) : cod(r.nombre)) : "una variable de fuera"); })() : "su copia de " + cod(v.nombre + " = " + texto(v)));
        out.push("Se llama a " + llamada(m, p) + sobre + (args.length ? (sobre ? "," : "") + " con " + (args.some(x => x.includes(", ")) && args.length > 1 ? args.slice(0, -1).join(", ") + ", y " + args[args.length - 1] : lista(args)) : "") + ": encima del marco de antes aparece el suyo" + (caps.length ? ". Lleva consigo lo que capturó: " + lista(caps) : "") + ".");
      }
    });
    const hechos = [], bucle = []; let adios = "";
    mencionados.clear();
    nacenEn.forEach(x => mencionados.add(x));
    // la línea que se acaba de ejecutar: la del marco que sigue arriba
    const arriba = p.pila.find(m => sigueEn.some(x => x.marco === m.marco)), base = arriba && a.pila.find(m => m.marco === arriba.marco);
    const quien = base ? base.linea : a.linea;
    p.pila.forEach(m => {
      const ma = a.pila.find(x => mismo(x, m));
      if (!ma || otra && m === p.pila[0]) return;
      const viejas = Object.fromEntries(ma.variables.map(v => [clave(v), v])), ahora = new Set(m.variables.map(clave));
      const salen = ma.variables.filter(v => !ahora.has(clave(v)));
      const una = v => {
        const w = viejas[clave(v)];
        if (!w) { hechos.push("aparece " + cod(v.nombre) + dice(v, p)); return; }
        if (v.muerta || w.muerta) return;
        if (v.clase === "dueno" && w.ptr && !v.ptr) { hechos.push(cod(v.nombre) + " se queda vacío: ha entregado lo que tenía"); return; }
        if (v.clase === "string" && w.texto && !v.texto) { const toc = p.pila.some(x => x !== m && x.funcion !== m.funcion && x.variables.some(u => u.nombre === v.nombre)); hechos.push(cod(v.nombre) + (toc ? " (el de " + cod(m.funcion) + ")" : "") + " se queda vacía: ha entregado su texto"); return; }
        if (v.clase === "string" && w.clase === "string" && w.local && !v.local && v.ptr) {
          mencionados.add(v.ptr);
          hechos.push(cod(v.nombre) + " pasa a valer " + cod(texto(v)) + ": ya no cabe dentro de la variable, y el texto se muda " + bloqueDe(v.ptr, p).replace(/^el /, "al ") + " del montón");
          return;
        }
        if (v.clase === "vector" && w.clase === "vector") {
          if (!w.ptr && v.ptr) { mencionados.add(v.ptr); hechos.push(cod(v.nombre) + " pide sitio en el montón para " + v.cap + ": " + bloqueDe(v.ptr, p)); }
          if (v.ptr !== w.ptr && w.ptr && v.len) { mencionados.add(v.ptr); hechos.push(cod(v.nombre) + " no tenía más sitio: se muda " + bloqueDe(v.ptr, p).replace(/^el /, "al ") + ", con sitio para " + v.cap + ((v.elementos || []).some(e => ["dueno", "compartido"].includes(e.clase) && e.ptr) ? ", y con él sus punteros con dueño (los objetos que señalan se quedan en sus bloques, sin copiarse)" : "")); }
          if (texto(v) !== texto(w)) hechos.push(cod(v.nombre) + " pasa a valer " + cod(texto(v)));
          return;
        }
        if (v.objeto && v.objeto.campos) { const dd = destino(v.ptr, p); const nuevo = !w.objeto && !(partes(m.funcion) || {}).muere;
          // lo que ya contó el constructor de la base, que acaba de terminar con el mismo objeto
          const dicho = new Set(idas.flatMap(f => f.variables.filter(y => y.nombre === "this" && y.ptr === v.ptr && y.objeto).flatMap(y => y.objeto.campos.map(c => c.nombre + "|" + c.bytes))));
          v.objeto.campos.forEach((c, j) => { if (dicho.has(c.nombre + "|" + c.bytes)) return; if (!partes(m.funcion) ? w.objeto && w.objeto.campos[j].bytes !== c.bytes : nuevo || w.objeto && w.objeto.campos[j].bytes !== c.bytes) hechos.push((dd && !nuevo ? "en " + cod(dd.nombre) + ", " : "en el objeto, ") + cod(c.nombre) + (c.clase === "ref" && nuevo ? (() => { const r = destino(c.ptr, p); return " pasa a ser otro nombre para " + (r ? (r.funcion && r.nombre === c.nombre.replace(/_$/, "") ? "el " + cod(r.nombre) + " de " + cod(r.funcion) : cod(r.nombre)) : "otra variable"); })() : nuevoValor(c, w.objeto && w.objeto.campos[j], p, nuevo))); }); return; }
        if ((v.clase === "ref" || v.clase === "puntero") && v.ptr && v.ptr === w.ptr) {
          const da = destino(w.ptr, a), dp = destino(v.ptr, p);
          if (da && !da.libre && !da.muerta && dp && (dp.libre || dp.muerta)) { hechos.push(cod(v.nombre) + " se queda <b>colgando</b>: señala " + (dp.libre ? "un bloque ya liberado" : "el " + cod(dp.nombre) + " de " + cod(dp.funcion) + ", que ya no existe")); return; }
        }
        if (v.clase === "debil" && w.clase === "debil" && v.ptr && v.ptr === w.ptr && v.cuenta !== w.cuenta) { if (!v.cuenta) { const b = (p.monton || []).find(x => x.vivo && v.ptr >= x.dir && v.ptr < x.dir + x.tam); hechos.push(cod(v.nombre) + " ha <b>caducado</b>: al irse el último dueño, lo que miraba ha muerto (" + cod(v.nombre + ".expired()") + " da " + cod("true") + ")" + (b ? "; " + bloqueDe(b.dir, p) + " sigue reservado mientras " + cod(v.nombre) + " lo mire" : "")); } return; }
        if (v.clase === "compartido" && w.clase === "compartido" && v.ptr && v.ptr === w.ptr && v.cuenta !== w.cuenta) { if (v.cuenta) hechos.push(cod(v.nombre) + (v.cuenta === 1 ? " vuelve a ser el único dueño" : ": ahora son " + v.cuenta + " dueños")); return; }
        if (v.clase === "ref" && v.bytes === w.bytes && v.vale && w.vale && v.vale.campos && w.vale.campos && !destino(v.ptr, p)) {
          v.vale.campos.forEach((c, j) => { const x = w.vale.campos[j]; if (x && x.bytes !== c.bytes) hechos.push("a través de " + cod(v.nombre) + ", en el objeto temporal, " + cod(c.nombre) + nuevoValor(c, x, p, false)); });
          return;
        }
        if (v.clase === "mapa" && w.clase === "mapa") {
          const nb = d => bloqueDe(d, p);
          if (v.ptr && v.ptr !== w.ptr) { mencionados.add(v.ptr); hechos.push(cod(v.nombre) + (w.ptr ? " se reparte en " + v.cubetas + " cubetas: pide un array nuevo, " : " pide su array de " + v.cubetas + " cubetas: ") + nb(v.ptr)); }
          v.nodos.forEach(x => {
            const o = w.nodos.find(y => texto(y.clave) === texto(x.clave));
            if (!o) { mencionados.add(x.dir); hechos.push(cod(v.nombre) + " gana " + ("valor" in x ? "la pareja " + cod(texto(x.clave) + ": " + texto(x.valor)) : cod(texto(x.clave))) + (x.cubeta !== undefined && x.cubeta !== null ? ", en la cubeta " + x.cubeta : "") + ": su nodo es " + nb(x.dir) + " del montón"); }
            else if ("valor" in x && texto(o.valor) !== texto(x.valor)) hechos.push(cod(v.nombre + "[" + texto(x.clave) + "]") + " pasa a valer " + cod(texto(x.valor)));
          });
          w.nodos.forEach(y => { if (!v.nodos.some(x => texto(x.clave) === texto(y.clave))) hechos.push(cod(v.nombre) + " pierde " + cod(texto(y.clave))); });
          if (v.raiz && w.raiz && v.raiz !== w.raiz) { const r = v.nodos.find(x => x.dir === v.raiz); hechos.push("el árbol <b>gira</b> para no torcerse: la raíz pasa a ser " + (r ? "el nodo de " + cod(texto(r.clave)) + ", " : "") + nb(v.raiz)); }
          return;
        }
        if (v.clase === "opcional" && w.clase === "opcional" && v.tiene !== w.tiene) { hechos.push(cod(v.nombre) + (v.tiene ? " deja de estar vacío: pasa a valer " + cod(texto(v)) : " se queda vacío: el " + cod(texto(w)) + " que guardaba deja de existir")); return; }
        if (v.clase === "variante" && w.clase === "variante" && v.indice !== w.indice) { hechos.push(cod(v.nombre) + " pasa a guardar un " + cod(v.tipos[v.indice]) + ", " + cod(texto(v)) + ": el " + cod(w.tipos[w.indice]) + " que había deja de existir y su sitio es ahora del " + cod(v.tipos[v.indice])); return; }
        if (HILOS && v.clase === "ref" && w.clase === "ref" && v.ptr === w.ptr && v.vale && w.vale && simple(v.vale) && texto(v.vale) !== texto(w.vale) && !p.pila.some(x => x.variables.some(u => u.dir === v.ptr))) {
          const r = destino(v.ptr, p);
          hechos.push("a través de " + cod(v.nombre) + ", " + (r ? "el " + cod(r.nombre) + " de " + cod(r.funcion) : "lo que señala") + " pasa a valer " + cod(texto(v.vale)));
          return;
        }
        if (v.bytes === w.bytes) return;
        if (v.clase === "objeto" && m !== p.pila[0] && p.pila[0].variables.some(r => r.nombre === "this" && r.ptr === v.dir)) return;
        if (v.clase === "objeto" && w.campos) v.campos.forEach((c, j) => { if (w.campos[j] && c.bytes !== w.campos[j].bytes) hechos.push(cod(v.nombre + "." + c.nombre) + nuevoValor(c, w.campos[j], p, false)); });
        else if (v.clase === "array" && w.elementos) v.elementos.forEach((e, j) => { if (w.elementos[j] && e.bytes !== w.elementos[j].bytes) hechos.push(cod(v.nombre + "[" + j + "]") + " pasa a valer " + cod(texto(e))); });
        else if (v.clase === "debil") hechos.push(cod(v.nombre) + (v.ptr && !v.cuenta ? " pasa a mirar algo que ya no existe: está caducado" : nuevoValor(v, w, p, false)));
        else if (apunta(v)) { const d = destino(v.ptr, p); hechos.push(cod(v.nombre) + " pasa a señalar " + (d ? "a " + cod(d.nombre) : "a otro sitio")); }
        else {
          const tocayo = p.pila.find(x => x !== m && x.funcion !== m.funcion && x.variables.some(u => u.nombre === v.nombre));
          const yoA = p.pila[0].variables.find(r => r.nombre === "this"), deCampo = yoA && yoA.objeto && (yoA.objeto.campos || []).find(r => r.clase === "ref" && r.ptr === v.dir);
          const via = m !== p.pila[0] ? p.pila[0].variables.find(r => r.clase === "ref" && r.ptr === v.dir) || deCampo : null;
          const otro = tocayo && tocayo.variables.find(u => u.nombre === v.nombre && u.clase !== "ref");
          hechos.push((via && via.nombre === v.nombre ? "a través de la referencia, el " + cod(v.nombre) + " de " + cod(m.funcion) : (via ? "a través de la referencia " + cod(via.nombre) + ", " : "") + cod(v.nombre) + (tocayo ? " (el de " + cod(m.funcion) + ")" : "")) + " pasa a valer " + cod(texto(v)) + (otro && !via ? ", y el " + cod(v.nombre) + " de " + cod(tocayo.funcion) + " sigue valiendo " + cod(texto(otro)) : ""));
        }
      };
      m.variables.forEach(v => {
        const h0 = hechos.length;
        una(v);
        // la variable de un for de rango que cambia en un paso que no empieza en el for (volvía de una llamada):
        // lo ha hecho el bucle, al tomar el siguiente elemento
        if (idas.length && viejas[clave(v)] && v.linea && v.linea !== quien && /^for \([^;]*[^:]:[^:][^;]*\) \{?$/.test((lineas[v.linea - 1] || "").trim()) && hechos.length > h0) { bucle.linea = v.linea; bucle.push(...hechos.splice(h0)); }
      });
      if (salen.length) { const dl = (lineas[salen[0].linea - 1] || "").trim(), suelta = salen.filter(v => v.clase === "guarda").map(v => { const r = destino(v.ptr, a); return r ? cod(r.nombre) : "el cerrojo"; }); adios = lista(salen.map(v => cod(v.nombre))) + (salen.length === 1 ? " desaparece" : " desaparecen") + (suelta.length ? " y suelta " + lista(suelta) : "") + (salen.length === 1 && /^for \(/.test(dl) ? ": vivía solo dentro del bucle" : salen.length === 1 && /^if \(/.test(dl) ? ": vivía solo dentro del " + cod("if") : ": se han cerrado las { } en las que " + (salen.length === 1 ? "vivía" : "vivían")); }
    });
    // las variables globales y las static de las funciones: no están en ningún marco, viven todo el programa
    (p.globales || []).forEach(v => {
      const w = (a.globales || []).find(x => x.nombre === v.nombre && x.linea === v.linea);
      if (!w || texto(v) === texto(w)) return;
      if (!yaExiste(v, i - 1)) return;   // la static aún no había nacido: lo cuenta narra
      hechos.push(cod(v.nombre) + (v.de ? " (la " + cod("static") + " de " + cod(v.de) + ")" : " (la global)") + nuevoValor(v, w, p, false));
    });
    hechos.push(...cambiosDelMonton(a, p));
    (p.monton || []).forEach((b, n) => {
      const w = (a.monton || []).find(x => x.dir === b.dir && x.vivo);
      if (!b.vivo || !w) return;
      const o1 = duenos(w, a)[0], o2 = duenos(b, p)[0];
      if (o1 && o2 && o1 !== o2) hechos.push("el " + cod("bloque " + (n + 1)) + " pasa a ser de " + cod(o2) + ", sin copiar nada");
    });
    // realloc que agranda (o achica) un bloque sin moverlo: se libera y se pide en la misma dirección
    const mismoSitio = d => (p.eventos || []).some(e => e.tipo === "pide" && e.dir === d) && (p.eventos || []).some(e => e.tipo === "libera" && e.dir === d);
    (p.eventos || []).forEach(e => { if (e.tipo === "libera" && mismoSitio(e.dir)) { mencionados.add(e.dir); const b = (p.monton || []).find(x => x.dir === e.dir); hechos.push(bloqueDe(e.dir, p) + " cambia de tamaño sin moverse: ahora tiene " + (b ? b.tam : "?") + " bytes"); return; } if (e.tipo === "libera") { const be = (a.monton || []).find(x => x.dir === e.dir && x.excepcion); const bw = (a.monton || []).find(x => x.dir === e.dir && x.vivo), ow = bw && !be ? duenos(bw, a)[0] : null; hechos.push(be ? "la excepción muere al cerrarse el " + cod("catch") + ": se <b>libera</b> " + bloqueDe(e.dir, p) + " del montón, el de su mensaje" : "se <b>libera</b> " + bloqueDe(e.dir, p) + " del montón" + (ow ? ", el que tenía " + cod(ow) : "")); } });
    if (!nuevos.length && !otra) { let c = control(quien, p.linea);
      // return x; con x hecha desde el principio en el sitio de quien llama (NRVO): no se copia nada
      const rv = c && (lineas[quien - 1] || "").trim().match(/^return (\w+);$/), xv = rv && a.pila[0].variables.find(v => v.nombre === rv[1] && v.clase !== "ref" && !v.argumento);
      if (xv) { const k = pasos.findIndex((x, j) => j > i && x.pila.length < a.pila.length); const llama = k > 0 ? pasos[k].pila[0].variables.find(v => v.dir === xv.dir) : null;
        if (llama) c = cod("return " + rv[1]) + " no copia nada: " + cod(rv[1]) + " se ha hecho desde el principio en el sitio donde la espera " + cod(pasos[k].pila[0].funcion) + " (el compilador se ahorra la copia: se llama <b>NRVO</b>)"; } if (c && !idas.some(m => partes(m.funcion))) hechos[/^\s*for \(/.test(lineas[quien - 1] || "") && p.linea === quien + 1 || /^\s*if \([^;]*;/.test(lineas[quien - 1] || "") ? "push" : "unshift"](c); }
    const tarde = adios && p.escribe;
    if (adios && !tarde) hechos.push(adios);
    if (atrapa) { const k = hechos.findIndex(h => h.startsWith("aparece " + cod(atrapa.nombre))); if (k >= 0) hechos.splice(k, 1); }
    if (hechos.length) out.push((recoge ? "Al salir del " + cod("try") + ", " : "Línea " + LN(quien) + ": ") + hechos.join("; ") + ".");
    if (bucle.length) out.push("Línea " + LN(bucle.linea) + ": el bucle toma el siguiente elemento: " + bucle.join("; ") + ".");
    if (!nuevos.length && !idas.length && !otra && base && p.pila[0].marco === base.marco && !control(quien, p.linea)) saltadas(quien, p.linea).forEach(([L, s]) => out.push("Línea " + LN(L) + ": " + s + "."));
    (p.eventos || []).filter(e => e.tipo === "pide" && !mencionados.has(e.dir)).forEach(e => {
      const b = (p.monton || []).find(x => x.dir === e.dir), ow = b ? duenos(b, p)[0] : null;
      if (b && b.excepcion && lanza) return;
      out.push(b && b.excepcion ? "El mensaje se guarda en " + bloqueDe(e.dir, p) + " del montón: la excepción tiene que sobrevivir a las funciones que va a dejar atrás." : ow ? cod(ow) + " pide su propio bloque en el montón: " + bloqueDe(e.dir, p) + "." : "Se pide " + bloqueDe(e.dir, p) + " al montón.");
    });
    if (p.escribe) out.push("Escribe en la terminal " + cod(p.escribe.replace(/\n/g, "↵")) + ".");
    if (tarde) out.push("Después, " + adios + ".");
    if (!out.length && base && abreLlave(a.linea) && a.pila[0].linea === a.linea && (i === 1 || !pasos[i - 2].pila.some(m => mismo(m, a.pila[0])) || (a.vuelve && a.pila.length > 1 && partes(a.pila[0].funcion) && pasos[i - 2].pila.length === a.pila.length)))
      out.push("Empieza " + (partes(p.pila[0].funcion) ? "el cuerpo " + (partes(p.pila[0].funcion).muere ? "del destructor" : "del constructor") : p.pila[0].funcion === "la lambda" ? "el cuerpo de la lambda" : cod(p.pila[0].funcion)) + ".");
    // con hilos: el paso de después de llegar a la función es la llave de apertura, como en un solo hilo
    if (!out.length && HILOS && !arranca && a.pila.length && abreLlave(a.linea) && mismo(a.pila[0], p.pila[0]) && (() => { for (let j = i - 1; j >= 0; j--) if (pasos[j].hilo === p.hilo) { for (let k2 = j - 1; k2 >= 0; k2--) if (pasos[k2].hilo === p.hilo) return !pasos[k2].pila.some(m => mismo(m, a.pila[0])); return true; } return false; })())
      out.push("Empieza " + (partes(p.pila[0].funcion) ? "el cuerpo " + (partes(p.pila[0].funcion).muere ? "del destructor" : "del constructor") : p.pila[0].funcion === "la lambda" ? "el cuerpo de la lambda" : cod(p.pila[0].funcion)) + ".");
    // delete de un puntero nulo: no hay nada que liberar
    if (!out.length) { const dm = (lineas[a.linea - 1] || "").trim().match(/^delete(\[\])? (\w+);$/), pv = dm && a.pila[0].variables.find(v => v.nombre === dm[2] && v.clase === "puntero"); if (pv && !pv.ptr) out.push("Línea " + LN(a.linea) + ": " + cod(pv.nombre) + " no señala a nada, así que " + cod("delete" + (dm[1] || "")) + " no tiene nada que liberar: no pasa nada."); }
    if (!out.length) out.push("Línea " + LN(a.linea) + ": no cambia nada de lo que se ve en la memoria.");
    return pre.concat(arranca ? out.map(s => s.replace(": encima del marco de antes aparece el suyo", ": es el primer marco de su pila")) : out).join(" ");
  }

  function pinta() {
    const n = q(".tc-narr");
    if (!compila) {
      const m = k ? marcas[k - 1] : null;
      pintaCodigo(m ? m.linea : null, m && m.contexto ? "activa" : "error");
      q(".tc-donde").textContent = V ? "falla al ejecutarlo" : enlaza ? "no enlaza" : "no compila";
      pintaTerminal(0, false);
    } else {
      const fin = k === pasos.length, paso = pasos[Math.min(k, pasos.length - 1)], roto = fin && (D.fin.senal || D.ejecucion.senal), colgado = fin && D.fin.interbloqueo;
      const otros = {};
      if (HILOS) (paso.hilos || []).forEach(x => { if (x.pila.length) (otros[x.pila[0].linea] = otros[x.pila[0].linea] || []).push(x.hilo); });
      pintaCodigo(fin ? (roto ? D.fin.linea : colgado ? paso.linea : null) : paso.linea, roto || colgado ? "error" : null, fin && !colgado ? null : otros);
      q(".tc-donde").textContent = colgado ? "se queda colgado" : fin ? (roto ? "se para" : "ha terminado") : (HILOS ? "hilo " + paso.hilo + " · " : "") + (HILOS && paso.espera ? "espera en la línea " : "va a ejecutar la línea ") + LN(paso.linea);
      pintaTerminal(fin ? pasos.length : k + 1, fin);
      if (ENT) {
        const c = leido(Math.min(k, pasos.length - 1)) ?? 0;
        const vis = (t, cl) => t.split("\n").map(x => (x ? '<span class="' + cl + '">' + esc(x) + "</span>" : "")).join('<span class="salto ' + cl + '">⏎</span>');
        const falta = deBytes(c);
        const tk = q(".tc-teclado"); tk.hidden = false;
        tk.innerHTML = '<span class="etq">Lo tecleado</span>' + vis(deBytes(0, c), "ya") + '<span class="cursor"></span>' + vis(falta, "falta")
          + '<span class="nota">' + (!c ? "(el programa todavía no ha leído nada)" : falta.trim() ? "(tachado: lo ya leído)" : "(ya lo ha leído todo)") + "</span>";
      }
      if (colgado) pintaMemoria(paso, null);
      else if (fin) { q(".tc-mem").innerHTML = '<p class="tc-vacio">La memoria está vacía: el programa ha terminado.</p>'; q(".tc-mem-tam").textContent = ""; }
      else pintaMemoria(paso, k > 0 ? pasos[k - 1] : null);
    }
    n.innerHTML = narra(k) + (notas[k + 1] ? " " + notas[k + 1] : "");
    n.classList.toggle("error", !compila || (k === pasos.length && (!!D.ejecucion.senal || !!D.fin.interbloqueo)));
    q(".tc-cuenta").textContent = "paso " + (k + 1) + " de " + total;
    q(".atras").disabled = k === 0;
    q(".paso").disabled = k === total - 1;
  }
  const para = () => { clearInterval(timer); timer = null; q(".repro").textContent = "Reproducir"; };
  q(".paso").onclick = () => { para(); if (k < total - 1) { k++; pinta(); } };
  q(".atras").onclick = () => { para(); if (k > 0) { k--; pinta(); } };
  q(".reini").onclick = () => { para(); k = 0; pinta(); };
  q(".repro").onclick = () => {
    if (timer) return para();
    if (k === total - 1) k = 0;
    q(".repro").textContent = "Pausa";
    timer = setInterval(() => { if (k >= total - 1) return para(); k++; pinta(); }, 1600);
  };
  pinta();
}

export { dibuja };
export default { render };
