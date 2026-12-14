// laboratorio.mjs · el laboratorio de C++ (AC Institut · anywidget)
//
// Tu programa, con el mismo compilador que el libro: viaja a Compiler Explorer (godbolt.org), que lo compila
// con GCC 15.2 y lo ejecuta. De allí vuelven los errores y avisos de GCC (en SARIF, como los guarda
// herramientas/trazar.py, para marcarlos sobre sus líneas con el visualizador de los capítulos) y lo que
// escribe el programa.
//
// Si ejecutas un ejemplo del libro sin cambiar nada, se dibuja su traza, la de los capítulos: hecha con
// GCC 15.2 y gdb (herramientas/trazar.py).
//
// Las funciones que tocan texto (preparado, piezasDe, mensajesDe, ejecucionDe, traza) se exportan para
// comprobarlas con los programas del libro: herramientas/laboratorio_prueba.mjs.

export const CE = "https://godbolt.org";
export const COMPILADOR = "g152";                 // x86-64 gcc 15.2 en Compiler Explorer
export const OPCIONES = "-std=c++23 -Wall -Wextra";
// malloc y los suyos, del programa, pasan por el trujamán (como por vigia.cpp en el libro)
const ENVUELVE = "-Wl,--wrap=malloc,--wrap=free,--wrap=calloc,--wrap=realloc";
const MARCA = /^\/\/ ── (\S+) ──$/;

// Un programa de varios archivos llega en un solo bloque, con una línea «// ── nombre ──» delante de cada
// archivo (como en trazar.py). [{nombre, desp, texto}], o null si es de un solo archivo.
export function partes(codigo) {
  const ls = codigo.split("\n");
  const marcas = [];
  ls.forEach((l, i) => { const m = MARCA.exec(l); if (m) marcas.push([i, m[1]]); });
  if (!marcas.length) return null;
  return marcas.map(([i, nombre], n) => {
    const j = n + 1 < marcas.length ? marcas[n + 1][0] : ls.length;
    const cuerpo = ls.slice(i + 1, j);
    while (cuerpo.length && !cuerpo[cuerpo.length - 1].trim()) cuerpo.pop();
    return { nombre, desp: i + 1, texto: cuerpo.join("\n") + "\n" };
  });
}

// Con la salida en un tubo, lo que escribe printf se queda en el búfer y se pierde si el programa se rompe.
// En una terminal no: va línea a línea. Estas tres líneas, puestas al final del archivo (para no mover los
// números de línea), hacen lo mismo que la terminal. Usan nombres propios, así que no chocan con los tuyos.
const COMO_TERMINAL = `
extern void* lab_salida__ asm("stdout");
int lab_setvbuf__(void*, char*, int, unsigned long) asm("setvbuf");
[[gnu::constructor]] static void lab_linea__() { lab_setvbuf__(lab_salida__, nullptr, 1, 0); }
`;

// Lo que se manda a Compiler Explorer: el archivo principal (source), los demás (files), qué .cpp se compilan
// y dónde empieza cada archivo en el listado (desp), para devolver los errores a su línea.
export function preparado(codigo) {
  const ps = partes(codigo);
  if (!ps) return { source: codigo, files: [], unidades: ["programa.cpp"], principal: "programa.cpp", desp: { "programa.cpp": 0 } };
  const cpps = ps.filter(p => p.nombre.endsWith(".cpp"));
  const main = cpps.find(p => /\bint\s+main\s*\(/.test(p.texto)) || cpps[cpps.length - 1];
  return { source: main.texto, files: ps.filter(p => p !== main).map(p => ({ filename: p.nombre, contents: p.texto })),
    unidades: cpps.map(p => p.nombre), principal: main.nombre, desp: Object.fromEntries(ps.map(p => [p.nombre, p.desp])) };
}

export function orden(prep) { return "g++ " + OPCIONES + " " + prep.unidades.join(" ") + " -o programa"; }

// Los argumentos de GCC: los del libro, sin colores, y los otros .cpp (el principal ya lo pone Compiler Explorer)
// El GCC de Ubuntu (el del libro) protege la pila y los saltos sin que se lo pidas, y avisa de los formatos
// peligrosos; el de Compiler Explorer no. Se le pide lo mismo, para que el código máquina sea el de Ubuntu (el
// enlazador cita posiciones de ese código) y el programa se comporte igual. No sale en la orden del libro.
// También enlaza como Ubuntu (-z relro -z now): las funciones de las bibliotecas quedan resueltas antes de main.
export const COMO_UBUNTU = "-fcf-protection=full -fstack-protector-strong -fstack-clash-protection -fPIE -pie -Wformat -Wformat-security -Wl,-z,relro,-z,now";

// (Compiler Explorer compila con -g: -g0 lo quita, porque con él el enlazador cita líneas y no posiciones del código)
function argumentos(prep, extra) {
  return [OPCIONES, COMO_UBUNTU, "-g0", "-fdiagnostics-color=never", extra || "", ...prep.unidades.filter(u => u !== prep.principal)].filter(Boolean).join(" ");
}

export function cuerpo(prep, { sarif = false, ejecuta = false, entrada = "" } = {}) {
  const source = ejecuta ? prep.source + COMO_TERMINAL : prep.source;
  return { source, lang: "c++", files: prep.files, allowStoreCodeDebug: true,
    options: { userArguments: argumentos(prep, sarif ? "-fdiagnostics-format=sarif-stderr" : ""),
      // binary: compila y enlaza, sin ejecutar (sin él, Compiler Explorer pide código máquina con -S, y con varios
      // archivos GCC no puede)
      compilerOptions: { skipAsm: true, executorRequest: ejecuta }, filters: ejecuta ? { execute: true } : { binary: true },
      executeParameters: { args: [], stdin: entrada || "" }, tools: [], libraries: [] } };
}

const nombreDe = (uri, prep) => uri === "<source>" ? prep.principal : String(uri || "").replace(/^\/app\//, "");
const sinEnlaces = t => t.replace(/\{\{/g, "{").replace(/\}\}/g, "}").replace(/\[([^\]]+)\]\(https?:[^)]*\)/g, "$1");

// Los errores y avisos de GCC, como los guarda trazar.py: [{nivel, codigo, mensaje, marcas: [{linea, col, hasta,
// principal, etiqueta}]}]. sarif es el texto que Compiler Explorer devuelve en stderr con -fdiagnostics-format=sarif-stderr.
// Con varios archivos, GCC escribe un SARIF por archivo, uno detrás de otro.
export function documentos(texto) {
  const docs = [];
  let nivel = 0, dentro = false, escape = false, desde = -1;
  for (let i = 0; i < texto.length; i++) {
    const c = texto[i];
    if (dentro) { if (escape) escape = false; else if (c === "\\") escape = true; else if (c === '"') dentro = false; continue; }
    if (c === '"') dentro = true;
    else if (c === "{") { if (!nivel++) desde = i; }
    else if (c === "}" && nivel && !--nivel) { try { docs.push(JSON.parse(texto.slice(desde, i + 1))); } catch {} }
  }
  return docs;
}

export function piezasDe(sarif, prep) {
  const region = s => {
    const f = s.physicalLocation || {}, r = f.region || {}, n = nombreDe((f.artifactLocation || {}).uri, prep);
    if (!(n in prep.desp) || !("startColumn" in r)) return null;
    return { linea: r.startLine + prep.desp[n], col: r.startColumn, hasta: (r.endLine || r.startLine) === r.startLine ? r.endColumn ?? null : null };
  };
  const piezas = [];
  for (const d of documentos(sarif).flatMap(x => (x.runs || [{}])[0].results || [])) {
    const sitios = (d.locations || []).map(region).filter(Boolean);
    if (!["error", "warning"].includes(d.level) || !sitios.length) continue;
    const marcas = [Object.assign(sitios[0], { principal: true, etiqueta: sinEnlaces(d.message.text) })];
    for (const s of d.relatedLocations || []) {
      const x = region(s);
      if (x && s.message && s.message.text) marcas.push(Object.assign(x, { principal: false, etiqueta: sinEnlaces(s.message.text) }));
    }
    piezas.push({ nivel: d.level, codigo: String(d.ruleId || "").startsWith("-W") ? d.ruleId : null, mensaje: sinEnlaces(d.message.text), marcas });
  }
  return piezas;
}

// GCC escribe antes de un error dentro de una plantilla de dónde viene («In instantiation of '…':» y una o varias
// líneas «required from …»); SARIF no lo trae. Como con_contexto() en trazar.py: cada error recibe, delante de sus
// marcas y en el orden en que pasó, una marca por cada «required from» del programa y otra en la cabecera de la
// plantilla que se estaba escribiendo.
const nombreCorto = f => { const m = /^(?:class|struct|union) (\w+)/.exec(f) || /((?:\w+(?:<[^<>()]*>)?::)*\w+)\s*\(/.exec(f); return m ? m[1] : f; };
const conDe = f => { const w = /\[with (.*)\]$/.exec(f); return w ? w[1] : null; };
export function conContexto(piezas, mensajes, listado, desp) {
  const ls = mensajes.split("\n"), src = listado.split("\n"), usadas = new Set();
  let inst = null, pides = [];
  ls.forEach((l, i) => {
    let m = /^(\S+?): In instantiation of '(.*)':$/.exec(l);
    if (m) { inst = m[2]; pides = []; return; }
    m = /^(\S+?):(\d+):(\d+):\s+required from (here|'(.*)')$/.exec(l);
    if (m && inst) {
      if (m[1] in desp) {
        let col = +m[3], hasta = +m[3] + 1;
        const sub = i + 2 < ls.length && /^\s*\d+ \| /.test(ls[i + 1]) ? ls[i + 2] : "", mm = /^\s*\| (.*)$/.exec(sub);
        if (mm && /[~^]/.test(mm[1])) { const js = [...mm[1]].map((c, j) => "~^".includes(c) ? j : -1).filter(j => j >= 0); col = js[0] + 1; hasta = js[js.length - 1] + 2; }
        pides.push({ linea: +m[2] + desp[m[1]], col, hasta, desde: m[4] === "here" ? null : m[5] });
      }
      return;
    }
    m = /^(\S+?):(\d+):(\d+): (fatal )?error: /.exec(l);
    if (m) {
      if (inst && m[1] in desp) {
        const L = +m[2] + desp[m[1]];
        const k = piezas.findIndex((p, j) => !usadas.has(j) && p.nivel === "error" && p.marcas.length && p.marcas[0].linea === L);
        if (k >= 0) {
          usadas.add(k);
          const p = piezas[k], nombre = nombreCorto(inst), con = conDe(inst), clase = /^(class|struct|union) /.test(inst);
          const ctx = [];
          pides.forEach((x, j) => {
            const pedida = j === 0 ? inst : pides[j - 1].desde;
            if (pedida == null) return;
            ctx.unshift(Object.assign({ linea: x.linea, col: x.col, hasta: x.hasta, principal: false,
              etiqueta: x.desde == null ? "required from here" : "required from '" + nombreCorto(x.desde) + "'",
              contexto: "pide", plantilla: nombreCorto(pedida), con: conDe(pedida) }, x.desde ? { desde: nombreCorto(x.desde) } : {}));
          });
          const esc_ = t => t.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
          const corto = nombre.split("::").pop();
          const reCab = clase ? new RegExp("\\b(class|struct|union)\\s+" + esc_(corto) + "\\b") : new RegExp("\\b" + esc_(corto) + "\\s*\\(");
          const esCab = t => { const mm = reCab.exec(t); if (!mm || /;\s*$/.test(t)) return false; if (clase) return true; const d = t.slice(0, mm.index).trim(); return d !== "" && !/[=(]|\breturn\b|\.$|->$/.test(d); };
          let cab = null;
          for (let j = L; j > 0; j--) if (esCab(src[j - 1])) { cab = j; break; }
          if (cab) {
            const t = src[cab - 1];
            ctx.push(Object.assign({ linea: cab, col: clase ? reCab.exec(t).index + 1 : t.indexOf(corto) + 1, hasta: t.indexOf(corto) + corto.length + 1, principal: false,
              etiqueta: "In instantiation of '" + nombre + "'" + (con ? " [with " + con + "]" : ""), contexto: "escribe", plantilla: nombre, con }, clase ? { clase: true } : {}));
          }
          p.marcas = ctx.concat(p.marcas);
        }
      }
      inst = null; pides = [];
    } else if (/^\S+?: In (function|member function|constructor|destructor|lambda function|static member function) /.test(l)) { inst = null; pides = []; }
  });
  return piezas;
}

// La biblioteca de C++ está en otra carpeta en Compiler Explorer: se escribe donde está en Ubuntu, como en el libro
export const rutas = t => t
  .replace(/\/cefs\/\S*?\/bin\/ld:/g, "/usr/bin/ld:")
  .replace(/\/cefs\/[^\s:'"]*?\/include\/c\+\+\/15\.2\.0\/x86_64-linux-gnu\//g, "/usr/include/x86_64-linux-gnu/c++/15/")
  .replace(/\/cefs\/[^\s:'"]*?\/include\/c\+\+\/15\.2\.0\//g, "/usr/include/c++/15/");

// Lo que dice GCC en la terminal, con los nombres de archivo del libro
export function mensajesDe(lineas, prep) {
  const t = (lineas || []).map(x => x.text).join("\n");
  if (!t) return "";
  return rutas(t.replace(/<source>/g, prep.principal).replace(/\/app\//g, "").replace(/\bexample\.cpp\b/g, prep.principal).replace(/\/tmp\/[\w.]+\.o/g, "(objeto)")) + "\n";
}

// Los errores del enlazador no vienen en SARIF: se sacan del texto (como del_enlazador en trazar.py)
export function delEnlazador(texto) {
  const piezas = [];
  for (const m of texto.matchAll(/(?:(\S+?\.(?:cpp|o)):\(\.\w+[^)]*\): )?(undefined reference to `[^']+'|multiple definition of `[^']+')/g)) {
    const msg = m[2].replace(/`/g, "'");
    if (!piezas.some(p => p.mensaje === msg))
      piezas.push({ nivel: "error", codigo: null, mensaje: msg, marcas: [], enlazador: true, archivo: (m[1] || "").replace(/\.o$/, ".cpp") || null });
  }
  return piezas;
}

// Cómo ha acabado el programa, como ejecuta() en trazar.py: lo que escribe (stdout y luego stderr: Compiler
// Explorer los da por separado) y el código de salida, o la señal.
export function ejecucionDe(r, prep) {
  const lineas = xs => (xs || []).map(x => x.text);
  let err = lineas(r.stderr), senal = null;
  err = err.filter(l => { const m = /^Program terminated with signal (SIG\w+)/.exec(l); if (m) { senal = m[1]; return false; } return true; });
  // assert escribe el nombre del ejecutable y del archivo: allí se llaman output.s y /app/example.cpp
  err = err.map(l => rutas(l.replace(/^output\.s: /, "programa: ").replace(/\/app\/example\.cpp/g, prep.principal).replace(/\/app\//g, "")));
  const out = lineas(r.stdout).filter(l => l !== "[Truncated]");
  const texto = xs => xs.length ? xs.join("\n") + "\n" : "";
  const e = { salida: texto(out) + texto(err), codigo_salida: senal ? null : r.code };
  if (senal) e.senal = senal;
  if (r.truncated) e.cortada = true;
  if (r.timedOut) e.colgado = true;
  return e;
}

// Las respuestas de Compiler Explorer convertidas en la traza de siempre (datos/trazas/*.json), sin pasos
export function traza(codigo, entrada, prep, texto, sarif, ejecucion) {
  const mensajes = mensajesDe(texto.buildResult ? texto.buildResult.stderr : texto.stderr, prep);
  let piezas = piezasDe(sarif.stderr ? sarif.stderr.map(x => x.text).join("\n") : "", prep);
  const codigoCompila = (texto.buildResult || texto).code;
  if (codigoCompila && !piezas.some(p => p.nivel === "error")) piezas = piezas.concat(delEnlazador(mensajes));
  piezas = conContexto(piezas, mensajes, codigo, prep.desp);
  const t = { codigo, compilacion: { orden: orden(prep), mensajes, piezas, ok: !codigoCompila } };
  if (entrada) t.entrada = entrada;
  if (t.compilacion.ok && ejecucion) t.ejecucion = ejecucionDe(ejecucion, prep);
  return t;
}

// Compiler Explorer abre un estado codificado en la dirección (/clientstate/<base64>), con GCC 15.2 y las
// opciones del libro, y lo ejecuta. Los caracteres de fuera de ASCII van como \uXXXX (lo pide su documentación).
export function enlaceCE(codigo, entrada) {
  const prep = preparado(codigo);
  const sesion = (id, nombre, source) => ({ id, language: "c++", source, filename: nombre });
  let estado;
  if (!prep.files.length) {
    estado = { sessions: [{ id: 1, language: "c++", source: codigo, compilers: [{ id: COMPILADOR, options: OPCIONES }],
      executors: [{ arguments: "", stdin: entrada || "", compiler: { id: COMPILADOR, libs: [], options: OPCIONES } }] }] };
  } else {
    // varios archivos: un «árbol» de Compiler Explorer, con un archivo por sesión. El árbol compila como
    // archivo principal el que se llama example.cpp: así se llama allí el que tiene main.
    const conOtros = [OPCIONES, ...prep.unidades.filter(u => u !== prep.principal)].join(" ");
    const todos = [{ nombre: "example.cpp", texto: prep.source }].concat(prep.files.map(f => ({ nombre: f.filename, texto: f.contents })));
    estado = { sessions: todos.map((f, i) => sesion(i + 1, f.nombre, f.texto)),
      trees: [{ id: 1, compilerLanguageId: "c++", isCMakeProject: false, files: todos.map((f, i) => ({ id: i + 1, filename: f.nombre, isIncluded: true, isOpen: true, editorId: i + 1, langId: "c++" })),
        // el código máquina, del principal; la ejecución, con los otros .cpp en las opciones (sin proyecto de
        // CMake, el árbol solo compila example.cpp)
        compilers: [{ id: COMPILADOR, options: OPCIONES }], executors: [{ arguments: "", stdin: entrada || "", compiler: { id: COMPILADOR, libs: [], options: conOtros } }] }] };
  }
  const json = JSON.stringify(estado).replace(/[\u007F-￿]/g, c => "\\u" + c.charCodeAt(0).toString(16).padStart(4, "0"));
  return CE + "/clientstate/" + encodeURIComponent(btoa(json));
}

// Compiler Explorer limita cuántas peticiones seguidas acepta: si contesta 429, se espera lo que pide (Retry-After)
// y se vuelve a probar.
export async function pide(c, fetcher = fetch, intentos = 2) {
  for (let i = 0; ; i++) {
    const r = await fetcher(CE + "/api/compiler/" + COMPILADOR + "/compile", { method: "POST",
      headers: { "Content-Type": "application/json", Accept: "application/json" }, body: JSON.stringify(c) });
    if (r.ok) return r.json();
    if (r.status !== 429 || i + 1 >= intentos) throw new Error("Compiler Explorer contesta " + r.status);
    const espera = Math.min(60, Number(r.headers.get("Retry-After")) || 5);
    await new Promise(ok => setTimeout(ok, espera * 1000));
  }
}

// Las tres peticiones a la vez: GCC con su texto de siempre, GCC en SARIF (para las marcas) y el programa en marcha
export async function compilaYEjecuta(codigo, entrada, fetcher = fetch, intentos = 2) {
  const prep = preparado(codigo);
  const [texto, sarif, ejecucion] = await Promise.all([
    pide(cuerpo(prep), fetcher, intentos), pide(cuerpo(prep, { sarif: true }), fetcher, intentos),
    pide(cuerpo(prep, { ejecuta: true, entrada }), fetcher, intentos).catch(() => null)]);
  const t = traza(codigo, entrada, prep, texto, sarif, ejecucion);
  if (t.compilacion.ok && !ejecucion) throw new Error("Compiler Explorer no ha podido ejecutar el programa");
  return t;
}

// ── vigilar la memoria: AddressSanitizer y UndefinedBehaviorSanitizer (capítulo 24) ──────────────────────────
// El programa se compila con -fsanitize=address,undefined y se ejecuta en Compiler Explorer. Si los vigilantes
// paran el programa, su informe se convierte en marcas sobre las líneas del programa, en el orden en que pasaron
// las cosas (dónde se pidió el bloque, dónde se liberó, dónde se usó), para recorrerlas con el visor de errores.
const VIGILA = "-g -fsanitize=address,undefined -fno-omit-frame-pointer";
// sus opciones, dentro del programa (Compiler Explorer no deja poner variables de entorno); al final del archivo
const VIGILANTES = `
extern "C" const char* __asan_default_options() { return "color=never:detect_leaks=1:detect_stack_use_after_return=1"; }
extern "C" const char* __ubsan_default_options() { return "color=never:print_stacktrace=1:halt_on_error=1"; }
`;
export function cuerpoVigilado(prep, entrada) {
  const c = cuerpo(prep, { ejecuta: true, entrada });
  c.source += VIGILANTES;
  c.options.userArguments += " " + VIGILA;
  return c;
}
export function ordenVigilada(prep) { return "g++ " + OPCIONES + " -g -fsanitize=address,undefined " + prep.unidades.join(" ") + " -o programa"; }

const sinColor = t => t.replace(/\x1b\[[0-9;]*m/g, "");
const TIPOS = {
  "heap-use-after-free": "usa un bloque del montón que ya se había liberado",
  "heap-buffer-overflow": "se sale de un bloque del montón",
  "stack-buffer-overflow": "se sale de una variable de la pila",
  "stack-buffer-underflow": "se sale de una variable de la pila, por delante",
  "global-buffer-overflow": "se sale de una variable global",
  "stack-use-after-return": "usa una variable de una función que ya ha terminado: una referencia o un puntero que cuelga",
  "stack-use-after-scope": "usa una variable después de cerrarse las { } en las que vivía",
  "double-free": "libera dos veces el mismo bloque",
  "new-delete-type-mismatch": "libera un objeto con un tamaño distinto del que tenía al pedirlo",
  "alloc-dealloc-mismatch": "libera un bloque de una forma que no casa con la que se pidió (new con delete[], o new[] con delete)",
  "SEGV": "lee o escribe en una dirección que no es de nadie",
  "container-overflow": "se sale de lo que guarda un contenedor, aunque siga dentro de su bloque",
};
const UB = [
  [/^signed integer overflow: (.+) cannot be represented in type '(.+)'$/, (m) => ["el resultado de " + m[1] + " no cabe en un " + m[2] + ": se desborda", "se desborda"]],
  [/^division by zero$/, () => ["una división entre cero", "divide entre cero"]],
  [/^shift exponent (-?\d+) is (?:too large|negative)/, (m) => ["un desplazamiento de " + m[1] + " bits, que el tipo no admite", "desplaza demasiado"]],
  [/^index (-?\d+) out of bounds for type '(.+)'$/, (m) => ["el índice " + m[1] + " se sale de un " + m[2], "el índice " + m[1] + " se sale"]],
  [/^(?:load|store) of null pointer/, () => ["se lee o se escribe a través de un puntero nulo", "usa un puntero nulo"]],
  [/^reference binding to null pointer/, () => ["una referencia a lo que señala un puntero nulo", "usa un puntero nulo"]],
  [/^member (?:access|call) .*null pointer/, () => ["se usa un objeto a través de un puntero nulo", "usa un puntero nulo"]],
  [/^load of value (\S+), which is not a valid value for type '(.+)'$/, (m) => ["el valor " + m[1] + " no es un " + m[2] + " válido (¿una variable sin iniciar?)", "valor no válido"]],
];

// El informe de los vigilantes, leído: null si no han visto nada. {herramienta, intro, piezas, informe}.
// Cada marca lleva su frase (sin el «Línea N:», que pone el visor) y su etiqueta, la que se ve bajo la línea.
export function informeVigilantes(texto, prep) {
  const ls = sinColor(texto).split("\n");
  const archivo = f => { const n = f === "example.cpp" ? prep.principal : f; return n in prep.desp ? n : null; };
  // un marco de la pila de llamadas, si es del programa: {linea, funcion, desp}
  const marco = l => {
    const m = /^\s*#\d+ 0x[0-9a-f]+ in (.*) \/app\/([\w.\-]+):(\d+)(?::\d+)?$/.exec(l); if (!m) return null;
    const n = archivo(m[2]); return n ? { linea: +m[3] + prep.desp[n], funcion: m[1].replace(/\(.*$/, ""), desp: prep.desp[n] } : null;
  };
  // el primer marco del programa de la pila que empieza en la línea i (las de la biblioteca se saltan)
  const primero = i => { for (let j = i; j < ls.length && (j === i || ls[j].trim() !== ""); j++) { const x = marco(ls[j]); if (x) return x; } return null; };
  const despues = (re, desde = 0) => ls.findIndex((l, j) => j >= desde && re.test(l));
  const lineasCod = codigoDe(prep).split("\n");
  const marca = (linea, etiqueta, frase, principal) => {
    const t = lineasCod[linea - 1] || "", col = Math.max(1, t.search(/\S/) + 1);
    return { linea, col, hasta: Math.max(col + 1, t.replace(/\s+$/, "").length + 1), principal, etiqueta, frase };
  };
  const cod = x => "<code>" + String(x).replace(/[&<>]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;" }[c])) + "</code>";
  const marcas = [];
  let herramienta = "AddressSanitizer", intro = "";
  const e = despues(/ERROR: AddressSanitizer: (\S+)/), fuga = despues(/ERROR: LeakSanitizer: detected memory leaks/), ub = despues(/: runtime error: /);
  if (e >= 0) {
    const tipo = /ERROR: AddressSanitizer: (?:attempting )?(\S+)/.exec(ls[e])[1];
    const acc = /^(READ|WRITE) of size (\d+)/.exec(ls[e + 1] || "");
    const donde = primero(e + 1);
    const pide = despues(/^(previously )?allocated by thread/, e), libera = despues(/^freed by thread/, e);
    const region = ls.map(l => /is located (\d+) bytes (inside of|after|before|to the right of|to the left of) (\d+)-byte region/.exec(l)).find(Boolean);
    const pila = despues(/is located in stack of thread/, e);
    intro = "El programa compila, pero <b>AddressSanitizer</b> lo para al ejecutarlo: " + (TIPOS[tipo] || "ha visto un error de memoria") + " (" + cod(tipo) + ").";
    if (pide >= 0) { const x = primero(pide + 1); if (x) marcas.push(marca(x.linea, "aquí se pide el bloque", "aquí se pide el bloque al montón" + (region ? ", de " + region[3] + " bytes" : "") + ".", false)); }
    if (libera >= 0) { const x = primero(libera + 1); if (x) marcas.push(marca(x.linea, tipo === "double-free" ? "aquí se libera la primera vez" : "aquí se libera", tipo === "double-free" ? "aquí se libera el bloque por primera vez." : "aquí se libera el bloque: desde ese momento ya no es del programa.", false)); }
    if (pila >= 0) {
      const f = primero(pila + 1), v = ls.slice(pila).map(l => /\[\d+, \d+\) '([^']+)' \(line (\d+)\)\s*<== Memory access/.exec(l)).find(Boolean);
      if (f && v) marcas.push(marca(+v[2] + f.desp, "aquí vive " + v[1], "aquí vive " + cod(v[1]) + ", en el marco de " + cod(f.funcion) + ", que desaparece cuando la función termina.", false));
    }
    if (donde) {
      let verboDel = "";
      const verbo = acc ? (acc[1] === "READ" ? "se lee" : "se escribe") : tipo === "double-free" ? "se libera otra vez" : tipo.includes("mismatch") ? "se libera" : "se usa";
      const fuera = region && region[2] !== "inside of" ? ", " + (region[1] === "0" ? "justo " : region[1] + " bytes ") + (/after|right/.test(region[2]) ? "después de su final" : "antes de su principio") : "";
      const tam = ls.map(l => /size of the (allocated|deallocated) type:\s+(\d+) bytes/.exec(l)).filter(Boolean);
      if (tipo === "new-delete-type-mismatch" && tam.length === 2) verboDel = " un objeto de " + tam[0][2] + " bytes como si fuera de " + tam[1][2] + ": el puntero es de la clase base y esta no tiene un destructor " + cod("virtual");
      const sufijo = { "heap-use-after-free": ", en un bloque ya liberado", "stack-use-after-return": ", en una variable de una función que ya ha terminado", "stack-use-after-scope": ", en una variable cuyas { } ya se han cerrado" }[tipo] || "";
      marcas.push(marca(donde.linea, "aquí " + verbo + (tipo === "heap-use-after-free" ? ", ya liberado" : /overflow|underflow/.test(tipo) ? ", fuera" : ""),
        "aquí " + verbo + verboDel + (acc ? " (" + acc[2] + (acc[2] === "1" ? " byte)" : " bytes)") : "") + fuera + sufijo + ". AddressSanitizer para el programa aquí; sin él, seguiría como si nada, con lo que hubiera en esa memoria.", true));
    }
  } else if (ub >= 0) {
    herramienta = "UndefinedBehaviorSanitizer";
    const m = /^(?:\/app\/)?(\S+?):(\d+):(\d+): runtime error: (.*)$/.exec(ls[ub]) || [];
    const n = m[1] && archivo(m[1].replace(/^.*\//, "")), x = n ? { linea: +m[2] + prep.desp[n] } : primero(ub + 1);
    const msg = m[4] || ls[ub].replace(/^.*runtime error: /, ""), [tr, corta] = UB.map(([re, f]) => { const y = re.exec(msg); return y ? f(y) : null; }).find(Boolean) || [];
    intro = "El programa compila, pero <b>UndefinedBehaviorSanitizer</b> lo para al ejecutarlo: hace algo que C++ deja sin definir, un <b>comportamiento indefinido</b>" + (tr ? " (" + tr + ")" : "") + ".";
    if (x) marcas.push(marca(x.linea, corta || "comportamiento indefinido", (tr || "comportamiento indefinido") + " (" + cod("runtime error: " + msg) + "). Sin el vigilante, el programa seguiría con lo que saliera, sin avisar.", true));
  } else if (fuga >= 0) {
    herramienta = "LeakSanitizer";
    const fs = ls.map((l, j) => /^(Direct|Indirect) leak of \d+ byte\(s\) in \d+ object\(s\)/.test(l) ? j : -1).filter(j => j >= 0);
    intro = "El programa termina, pero <b>LeakSanitizer</b> (va con AddressSanitizer) ve " + (fs.length === 1 ? "un sitio" : fs.length + " sitios") + " donde se piden bloques al montón que nadie libera: se pierden, una <b>fuga de memoria</b>.";
    fs.forEach(j => {
      const y = /leak of (\d+) byte\(s\) in (\d+) object\(s\)/.exec(ls[j]), x = primero(j + 1);
      if (x) marcas.push(marca(x.linea, "se pide y nadie lo libera", "aquí se " + (y[2] === "1" ? "pide un bloque" : "piden " + y[2] + " bloques") + " (" + y[1] + " bytes" + ") que nadie libera.", true));
    });
  } else return null;
  if (!marcas.length) return null;
  // el informe, sin lo que es de la biblioteca: las líneas de la pila fuera del programa y el mapa de la sombra
  const corte = despues(/^Shadow bytes around/);
  const informe = (corte >= 0 ? ls.slice(0, corte) : ls).filter(l => !(/^\s*#\d+ /.test(l) && !/ \/app\/[\w.\-]+:\d+/.test(l)) && !/^(==\d+==)?HINT: /.test(l) && !/^\s+\(longjmp/.test(l) && !/^==\d+==ABORTING/.test(l))
    .map(l => rutas(l.replace(/\/app\/example\.cpp/g, prep.principal).replace(/\/app\//g, ""))).join("\n").replace(/\n{3,}/g, "\n\n").trim() + "\n";
  return { herramienta, intro, piezas: [{ nivel: "error", codigo: null, mensaje: intro, marcas }], informe };
}
// el texto entero del programa, como lo ve el lector (con las marcas de archivo)
function codigoDe(prep) { return prep.codigo || prep.source; }

// Compila y ejecuta vigilado; con errores de compilación, como compilaYEjecuta (el visor de errores)
export async function vigila(codigo, entrada, fetcher = fetch, intentos = 2) {
  const prep = Object.assign(preparado(codigo), { codigo });
  const [texto, sarif, ejecucion] = await Promise.all([
    pide(cuerpo(prep), fetcher, intentos), pide(cuerpo(prep, { sarif: true }), fetcher, intentos),
    pide(cuerpoVigilado(prep, entrada), fetcher, intentos).catch(() => null)]);
  const t = traza(codigo, entrada, prep, texto, sarif, null);
  if (!t.compilacion.ok) return t;
  if (!ejecucion || (ejecucion.buildResult && ejecucion.buildResult.code)) throw new Error("Compiler Explorer no ha podido ejecutar el programa vigilado");
  t.compilacion.orden = ordenVigilada(prep);
  const err = (ejecucion.stderr || []).map(x => x.text).join("\n");
  const v = informeVigilantes(err, prep);
  // lo que escribe el programa, y después el informe (o lo que haya escrito en stderr)
  const e = ejecucionDe({ ...ejecucion, stderr: v ? [] : ejecucion.stderr }, prep);
  if (v) { e.salida += v.informe; t.vigilante = { herramienta: v.herramienta, intro: v.intro, piezas: v.piezas }; }
  t.ejecucion = e;
  return t;
}

// ── el dibujo paso a paso de un programa cualquiera: el trujamán ────────────────────────────────────────────
// lab/trujaman.cpp viaja con el programa a Compiler Explorer, se compila con él (con -g: necesita saber qué línea
// es cada instrucción y dónde vive cada variable) y lo hace andar paso a paso, como gdb en herramientas/trazar.py.
// Lo que ve sale por la terminal, comprimido; widgets/trujaman.mjs lo convierte en la traza de siempre.

// La primera línea de la entrada es para el trujamán: dónde empieza cada archivo en el listado, en qué funciones
// no se entra, qué líneas tienen «= default» y qué clases son del programa (como prepara en lab/comparar_paradas.py).
export function configTrujaman(codigo, prep, sinEntrar = []) {
  const arch = Object.entries(prep.desp).map(([n, d]) => n + ":" + d);
  const ls = codigo.split("\n");
  const defecto = ls.map((l, i) => /=\s*default/.test(l) ? String(i + 1) : null).filter(Boolean);
  const clases = [...new Set([...codigo.matchAll(/\b(?:class|struct)\s+(\w+)/g)].map(m => m[1]))].sort();
  let c = "#trujaman archivos=" + arch.join(";");
  if (sinEntrar.length) c += " sin_entrar=" + sinEntrar.join(";");
  if (defecto.length) c += " default=" + defecto.join(";");
  if (clases.length) c += " clases=" + clases.join(";");
  return c;
}

// El trujamán va como archivo principal (Compiler Explorer lo llama example.cpp y lo pone el último en la orden) y
// los del programa, con su nombre, en el orden de siempre. Así, cuando el programa y el trujamán usan la misma
// función de la biblioteca (vector<int>::operator[], por ejemplo), el enlazador se queda con la del programa,
// como sin el trujamán: un assert de la biblioteca escribe lo mismo.
export function cuerpoTrujaman(prep, entrada, fuente, config) {
  const otros = prep.unidades.filter(u => u !== prep.principal);
  return { source: fuente, lang: "c++", files: [{ filename: prep.principal, contents: prep.source }].concat(prep.files), allowStoreCodeDebug: true,
    options: { userArguments: [OPCIONES, COMO_UBUNTU, "-g", "-O0", "-w", "-fdiagnostics-color=never", ENVUELVE, ...otros, prep.principal].join(" "),
      compilerOptions: { skipAsm: true, executorRequest: true }, filters: { execute: true },
      executeParameters: { args: [], stdin: config + "\n" + (entrada || "") }, tools: [], libraries: [] } };
}

// Lo que escribe el trujamán: «#trujaman <largo>» (lo que mide el JSON, en bytes) y el JSON comprimido, en base64,
// en líneas. null si no está.
export function trozoTrujaman(lineas) {
  const t = (lineas || []).map(x => x.text);
  const i = t.findIndex(l => /^#trujaman \d+$/.test(l));
  if (i < 0) return null;
  const b64 = t.slice(i + 1).filter(l => /^[A-Za-z0-9+/=]+$/.test(l)).join("");
  return b64 ? { largo: +t[i].split(" ")[1], b64 } : null;
}

// El programa, con el trujamán: la traza con sus pasos, o null (y por qué) si no se puede dibujar
export async function trazaTrujaman(t, entrada, { fuente, sinEntrar = [], fetcher = fetch, intentos = 2, rehaz, descomprime }) {
  const prep = preparado(t.codigo);
  const r = await pide(cuerpoTrujaman(prep, entrada, fuente, configTrujaman(t.codigo, prep, sinEntrar)), fetcher, intentos);
  if ((r.buildResult || r).code) return { motivo: "no compila con el trujamán" };
  const trozo = trozoTrujaman(r.stdout);
  const porque = r.truncated ? "lo que ve el trujamán no cabe en lo que devuelve Compiler Explorer (unos 32 KB)"
    : r.timedOut ? "el programa tarda demasiado para ir paso a paso" : "el trujamán no ha terminado";
  if (!trozo) return { motivo: porque };
  let texto;
  try { texto = await descomprime(trozo.b64); } catch { return { motivo: porque }; }
  if (new TextEncoder().encode(texto).length !== trozo.largo) return { motivo: porque };
  const tj = JSON.parse(texto);
  const hecho = rehaz(tj, { codigo: t.codigo, sinEntrar });
  // lo que escribe el programa, con los nombres de allí cambiados por los del libro (como ejecucionDe)
  const nombres = x => rutas(x.replace(/^output\.s: /gm, "programa: ").replace(/\/app\/example\.cpp/g, prep.principal).replace(/\/app\//g, ""));
  const salida = nombres(hecho.salida);
  for (const p of hecho.pasos) if (p.escribe) p.escribe = nombres(p.escribe);
  if (hecho.hilos) {
    // con varios hilos, cada ejecución de verdad reparte los turnos a su manera: lo que se enseña es la del
    // trujamán, con sus turnos fijos (una línea cada hilo), como herramientas/trazar.py con gdb
    const ejecucion = { salida, codigo_salida: hecho.codigo_salida, turnos: true };
    if (hecho.fin.interbloqueo) ejecucion.colgado = true;
    return { traza: Object.assign({}, t, { pasos: hecho.pasos, fin: hecho.fin, cortado: hecho.cortado, ejecucion }), turnos: true };
  }
  const e = t.ejecucion || {};
  if (salida !== (e.salida || "")) return { motivo: "con el trujamán, el programa no ha escrito lo mismo que sin él" };
  return { traza: Object.assign({}, t, { pasos: hecho.pasos, fin: hecho.fin, cortado: hecho.cortado }) };
}

const ESTILOS = `
.lab{ --acento:#7A1F36; --tinta:#111; --sub:#333; --fila:#D4D4D4; --fondo:#F4F4F4; --si:#2D5A48; --sisuave:#E1EDE6;
  --titulo:"Montserrat","Helvetica Neue",Arial,sans-serif; --texto:"Arimo","Liberation Sans",Arial,sans-serif;
  --mono:"IBM Plex Mono",ui-monospace,Menlo,monospace;
  font:400 15px/1.55 var(--texto); color:var(--tinta); display:flex; flex-direction:column; gap:14px; margin:1.25rem 0; }
.lab *{ box-sizing:border-box; min-width:0; }
.lab label{ font:600 10.5px/1.2 var(--titulo); letter-spacing:.1em; text-transform:uppercase; color:var(--acento); display:block; margin-bottom:6px; }
.lab select{ font:400 14px/1.4 var(--texto); width:100%; padding:8px 10px; border:1.5px solid var(--tinta); border-radius:8px; background:#fff; color:var(--tinta); }
.lab textarea{ width:100%; font:400 14px/1.7 var(--mono); padding:10px 12px; border:2px solid var(--tinta); border-radius:0;
  background:var(--fondo); color:var(--tinta); resize:vertical; tab-size:4; white-space:pre; overflow-x:auto; }
.lab textarea.entrada{ min-height:3.6em; }
.lab-mandos{ display:flex; gap:10px; flex-wrap:wrap; }
.lab button{ font:600 15px/1 var(--titulo); padding:12px 16px; border-radius:8px; border:2px solid var(--tinta); background:#fff; color:var(--tinta); cursor:pointer; }
.lab button.pri{ background:var(--acento); border-color:var(--acento); color:#fff; }
.lab button:disabled{ opacity:.5; cursor:wait; }
.lab-estado{ margin:0; padding:10px 12px; border-left:4px solid var(--fila); color:var(--sub); }
.lab-estado.si{ border-left-color:var(--si); background:var(--sisuave); }
.lab-estado.aviso{ border-left-color:var(--acento); background:#F6F0EE; }
.lab-estado:empty{ display:none; }
.lab code{ font:400 .92em var(--mono); }
.lab-term{ border:2px solid var(--tinta); }
.lab-term .barra{ background:var(--tinta); color:#fff; padding:6px 12px; font:600 10.5px/1.2 var(--titulo); letter-spacing:.12em; text-transform:uppercase; display:flex; justify-content:space-between; gap:8px; flex-wrap:wrap; }
.lab-term pre{ margin:0; padding:10px 12px; font:400 13px/1.45 var(--mono); background:#1B1B1B; color:#EDEDED; white-space:pre-wrap; overflow-wrap:anywhere; max-height:28em; overflow:auto; }
.lab-term .prompt{ color:#9A9A9A; } .lab-term .err{ color:#F2A7B6; } .lab-term .fin{ color:#9A9A9A; font-style:italic; }
.lab-entrada[hidden]{ display:none; }
`;

const esc = s => String(s).replace(/[&<>"]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c]));
const BLANCO = '#include <print>\n\nint main() {\n    const int filas{20};\n    const int por_fila{12};\n    std::println("Caben {} personas", filas * por_fila);\n}\n';
const LEE = /\b(std::)?(cin|getline|scanf|getchar|fgets)\b/;
const SENALES = { SIGSEGV: "violación de segmento", SIGABRT: "abortar", SIGFPE: "error de cálculo", SIGILL: "instrucción ilegal" };

let trujaman = null;   // el texto de lab/trujaman.cpp, que se pide una vez

async function render({ model, el }) {
  const url = f => new URL("../datos/" + f, import.meta.url);
  el.innerHTML = `<style>${ESTILOS}</style><div class="lab">
    <div><label for="lab-ej">Empieza por un ejemplo del libro</label><select id="lab-ej"><option value="">Programa nuevo</option></select></div>
    <div><label for="lab-cod">Tu programa</label><textarea id="lab-cod" class="codigo" rows="14" spellcheck="false" autocapitalize="off" autocomplete="off"></textarea></div>
    <div class="lab-entrada" hidden><label for="lab-ent">Entrada: lo que se teclea</label><textarea id="lab-ent" class="entrada" rows="2" spellcheck="false"></textarea></div>
    <div class="lab-mandos"><button class="pri ejecuta">Ejecutar</button><button class="vigila" title="Compila con -fsanitize=address,undefined: AddressSanitizer y UBSan, los vigilantes del capítulo 24">Ejecutar con vigilantes</button><button class="abre">Abrir en Compiler Explorer</button></div>
    <p class="lab-estado" aria-live="polite"></p>
    <div class="lab-res"></div></div>`;
  const q = s => el.querySelector(s);
  const cod = q("#lab-cod"), ent = q("#lab-ent"), estado = q(".lab-estado"), res = q(".lab-res"), sel = q("#lab-ej");
  const pon = (clase, html) => { estado.className = "lab-estado " + (clase || ""); estado.innerHTML = html; };
  const verEntrada = () => { q(".lab-entrada").hidden = !LEE.test(cod.value); };
  const guarda = () => { try { localStorage.setItem("lab-cpp", JSON.stringify({ codigo: cod.value, entrada: ent.value })); } catch {} };
  try { const g = JSON.parse(localStorage.getItem("lab-cpp") || "null"); cod.value = g && g.codigo ? g.codigo : BLANCO; ent.value = g && g.entrada || ""; } catch { cod.value = BLANCO; }
  verEntrada();
  cod.addEventListener("input", () => { verEntrada(); guarda(); });
  ent.addEventListener("input", guarda);
  cod.addEventListener("keydown", ev => {
    if (ev.key !== "Tab" || ev.shiftKey) return;
    ev.preventDefault();
    const a = cod.selectionStart, b = cod.selectionEnd;
    cod.value = cod.value.slice(0, a) + "    " + cod.value.slice(b);
    cod.selectionStart = cod.selectionEnd = a + 4;
    guarda();
  });

  // los ejemplos: los programas de los capítulos (datos/laboratorio.json, de herramientas/laboratorio.py), con su traza
  let ejemplos = [], elegido = null, cargando = null, sinEntrar = [];
  fetch(url("laboratorio.json")).then(r => r.json()).then(lista => {
    ejemplos = lista;
    let grupo = null, cap = null;
    lista.forEach((x, i) => {
      if (x.capitulo !== cap) { cap = x.capitulo; grupo = document.createElement("optgroup"); grupo.label = x.capitulo; sel.appendChild(grupo); }
      const o = document.createElement("option"); o.value = String(i); o.textContent = x.titulo + (x.no_compila ? " (no compila)" : ""); grupo.appendChild(o);
    });
  }).catch(() => {});
  sel.addEventListener("change", () => {
    const x = sel.value === "" ? null : ejemplos[+sel.value];
    res.innerHTML = ""; pon("", "");
    sinEntrar = x && x.sin_entrar || [];
    if (!x) { elegido = null; cod.value = BLANCO; ent.value = ""; verEntrada(); guarda(); return; }
    q(".ejecuta").disabled = true;
    cargando = fetch(new URL("../" + x.archivo, import.meta.url)).then(r => r.json()).then(t => {
      elegido = t; cod.value = t.codigo; ent.value = t.entrada || ""; verEntrada(); guarda();
    }).catch(() => pon("aviso", "No se ha podido cargar el ejemplo.")).finally(() => { q(".ejecuta").disabled = false; cargando = null; });
  });

  const terminal = (t, cola) => {
    const c = t.compilacion, e = t.ejecucion || {};
    let h = '<span class="prompt">$ </span>' + esc(c.orden) + "\n" + (c.mensajes ? '<span class="err">' + esc(c.mensajes) + "</span>" : "");
    if (c.ok) {
      h += '<span class="prompt">$ </span>./programa\n' + esc(e.salida || "");
      if (e.cortada) h += '<span class="fin">(Compiler Explorer corta lo que escribe un programa a partir de unos 32 KB)</span>\n';
      h += '<span class="fin">' + (e.colgado ? "(el programa no ha acabado a tiempo: Compiler Explorer lo ha parado)" : e.senal ? "(el programa se para: el sistema le manda la señal " + e.senal + (SENALES[e.senal] ? ", " + SENALES[e.senal] : "") + ")"
        : "(el programa termina con el código de salida " + e.codigo_salida + ")") + "</span>";
    }
    return '<div class="lab-term"><div class="barra"><span>Terminal</span><span>' + esc(cola) + "</span></div><pre>" + h + "</pre></div>";
  };

  q(".ejecuta").addEventListener("click", async () => {
    if (cargando) await cargando;
    const codigo = cod.value.replace(/\s+$/, "") + "\n", entrada = LEE.test(codigo) ? ent.value.replace(/\s+$/, "") + "\n" : "";
    const botones = el.querySelectorAll("button"); botones.forEach(b => (b.disabled = true));
    res.innerHTML = "";
    const caja = document.createElement("div");
    const C = { titulo: "Tu programa", etiqueta: "laboratorio" };
    try {
      const { dibuja } = await import(url("traza-cpp.mjs"));
      // un ejemplo del libro tal cual: su traza de los capítulos
      if (elegido && elegido.codigo === codigo && (elegido.entrada || "") === entrada) {
        pon("si", "Es un ejemplo del libro tal cual: lo que ves es su traza, hecha con GCC 15.2 y gdb, la misma que en su capítulo.");
        res.appendChild(caja); dibuja(caja, C, elegido); return;
      }
      pon("", "Enviando el programa a GCC 15.2, en Compiler Explorer…");
      let t;
      try { t = await compilaYEjecuta(codigo, entrada); }
      catch (x) { pon("aviso", "No se ha podido llegar a Compiler Explorer (" + esc(x && x.message || x) + "). Vuelve a probar en un momento, o ábrelo allí con el botón de arriba."); return; }
      if (!t.compilacion.ok) {
        pon("", "GCC no ha creado el programa. Recorre lo que ha visto, error a error, con <b>Paso ▶</b>.");
        res.appendChild(caja); dibuja(caja, C, t); return;
      }
      res.innerHTML = terminal(t, "GCC 15.2 en Compiler Explorer");
      // y ahora, el dibujo paso a paso: el programa vuelve a Compiler Explorer con el trujamán
      pon("", "Compilado con GCC 15.2 y ejecutado en Compiler Explorer. Ahora vuelve allí con el trujamán, que lo recorre paso a paso para dibujarlo…");
      let r;
      try {
        const [fuente, mod] = await Promise.all([trujaman || (trujaman = fetch(url("trujaman.cpp")).then(x => { if (!x.ok) throw new Error(x.status); return x.text(); })),
          import(url("trujaman.mjs"))]);
        r = await trazaTrujaman(t, entrada, { fuente, sinEntrar, rehaz: mod.rehaz, descomprime: mod.descomprime });
      } catch (x) { trujaman = null; r = { motivo: "no se ha podido hablar con Compiler Explorer (" + esc(x && x.message || x) + ")" }; }
      if (r.traza) {
        pon("si", "Compilado con GCC 15.2 y ejecutado en Compiler Explorer. El dibujo lo hace el trujamán: va con tu programa y lo recorre paso a paso, como gdb en los capítulos."
          + (r.turnos ? " Tu programa crea hilos: el trujamán les da turnos fijos, una línea cada uno por orden de nacimiento, como gdb en el capítulo de los hilos; así que lo que escribe puede salir distinto que suelto." : ""));
        res.innerHTML = ""; res.appendChild(caja); dibuja(caja, C, r.traza);
      } else {
        pon("", "Compilado con GCC 15.2 y ejecutado en Compiler Explorer: esto es lo que dice el compilador y lo que escribe el programa. No hay dibujo paso a paso: " + r.motivo + ".");
      }
    } finally { botones.forEach(b => (b.disabled = false)); }
  });

  // con los vigilantes: si paran el programa, su informe se recorre sobre las líneas, como un error de GCC
  q(".vigila").addEventListener("click", async () => {
    if (cargando) await cargando;
    const codigo = cod.value.replace(/\s+$/, "") + "\n", entrada = LEE.test(codigo) ? ent.value.replace(/\s+$/, "") + "\n" : "";
    const botones = el.querySelectorAll("button"); botones.forEach(b => (b.disabled = true));
    res.innerHTML = "";
    const caja = document.createElement("div");
    try {
      const { dibuja } = await import(url("traza-cpp.mjs"));
      pon("", "Enviando el programa a GCC 15.2, en Compiler Explorer, para compilarlo con los vigilantes…");
      let t;
      try { t = await vigila(codigo, entrada); }
      catch (x) { pon("aviso", "No se ha podido llegar a Compiler Explorer (" + esc(x && x.message || x) + "). Vuelve a probar en un momento."); return; }
      if (!t.compilacion.ok) {
        pon("", "GCC no ha creado el programa: no hay nada que vigilar. Recorre lo que ha visto, error a error, con <b>Paso ▶</b>.");
        res.appendChild(caja); dibuja(caja, { titulo: "Tu programa", etiqueta: "laboratorio" }, t); return;
      }
      if (t.vigilante) {
        pon("aviso", "Compilado con <code>-fsanitize=address,undefined</code> y ejecutado en Compiler Explorer. " + esc(t.vigilante.herramienta) + " ha parado el programa. Recorre lo que ha visto, en el orden en que pasó, con <b>Paso ▶</b>.");
        res.appendChild(caja); dibuja(caja, { titulo: "Tu programa", etiqueta: "con vigilantes" }, t); return;
      }
      res.innerHTML = terminal(t, "GCC 15.2 con vigilantes");
      pon("si", "Compilado con <code>-fsanitize=address,undefined</code> y ejecutado en Compiler Explorer: AddressSanitizer y UBSan no han visto nada en esta ejecución. Solo vigilan lo que pasa de verdad: un error en un camino por el que no ha pasado el programa no lo ven.");
    } finally { botones.forEach(b => (b.disabled = false)); }
  });

  q(".abre").addEventListener("click", () => {
    const codigo = cod.value.replace(/\s+$/, "") + "\n";
    window.open(enlaceCE(codigo, LEE.test(codigo) ? ent.value : ""), "_blank", "noopener");
  });
}

export default { render };
