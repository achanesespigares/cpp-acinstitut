// trujaman.cpp · el trujamán: un depurador pequeño que viaja dentro del programa del lector.
//
// En el retablo de maese Pedro (Quijote II, XXV-XXVI), maese Pedro mueve los títeres desde dentro y el
// trujamán, fuera, señala cada figura con su varilla y cuenta lo que pasa. Aquí, el programa del lector es
// el retablo y este archivo es el trujamán. Se compila junto al programa (g++ … programa.cpp trujaman.cpp):
//
//   1. Antes de main, un constructor se vuelve a ejecutar sin direcciones al azar (como gdb) y se parte en
//      dos con fork. El hijo sigue: es el programa del lector, que se deja seguir (ptrace).
//   2. El padre es el trujamán. Lee la información de depuración del propio ejecutable (DWARF: la tabla de
//      líneas, las funciones, las variables y los tipos), pone puntos de parada y para al hijo donde lo
//      pararía gdb en herramientas/rastro_gdb.py: al empezar cada función del programa y en cada línea.
//      Con hilos, como gdb con «set scheduler-locking on»: los para a todos y les da turnos fijos, una línea a
//      cada uno por orden de nacimiento; el que espera (un cerrojo, un join: la llamada futex) cede su turno.
//   3. En cada parada apunta los marcos de la pila, la memoria (la pila, los bloques del montón, los datos)
//      y lo que ha pasado (bloques pedidos y liberados, objetos que nacen y mueren, excepciones), y con hilos,
//      dónde está cada uno y qué espera.
//   4. Al acabar lo escribe todo como JSON, comprimido (deflate) y en base64, en su salida estándar.
//      El laboratorio (widgets/trujaman.mjs) lo descomprime y rehace las variables con los tipos, como
//      rastro_gdb.py con gdb.
//
// La configuración llega por la primera línea de la entrada estándar, que empieza por «#trujaman»; el resto de
// la entrada es para el programa. Ver lee_config().
#include <algorithm>
#include <array>
#include <cctype>
#include <cerrno>
#include <cinttypes>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cxxabi.h>
#include <dlfcn.h>
#include <elf.h>
#include <fcntl.h>
#include <link.h>
#include <map>
#include <new>
#include <set>
#include <string>
#include <sys/ioctl.h>
#include <sys/personality.h>
#include <sys/ptrace.h>
#include <sys/uio.h>
#include <sys/user.h>
#include <sys/wait.h>
#include <unistd.h>
#include <ucontext.h>
#include <poll.h>
#include <unordered_map>
#include <vector>

// ── el montón: operator new y delete avisan, como vigia.cpp del libro ───────────────────────────────────
// Como vigia.cpp, que el libro compila con -O1: así ocupan en la pila lo mismo y dejan los mismos restos.
#pragma GCC push_options
#pragma GCC optimize("O1")
extern "C" __attribute__((noinline, used)) void rastro_evento(int tipo, void *p, std::size_t tam) { __asm__ volatile("" : : "r"(tipo), "r"(p), "r"(tam) : "memory"); }
// malloc, calloc, realloc y free del programa: el laboratorio enlaza con -Wl,--wrap=malloc,--wrap=free,
// --wrap=calloc,--wrap=realloc, que cambia sus llamadas (no las de las bibliotecas) por estas; __real_ son las de verdad
extern "C" void *__real_malloc(std::size_t);
extern "C" void *__real_calloc(std::size_t, std::size_t);
extern "C" void *__real_realloc(void *, std::size_t);
extern "C" void __real_free(void *);
extern "C" void *__wrap_malloc(std::size_t n) { void *p = __real_malloc(n); if (p) rastro_evento(1, p, n); return p; }
extern "C" void *__wrap_calloc(std::size_t k, std::size_t n) { void *p = __real_calloc(k, n); if (p) rastro_evento(1, p, k * n); return p; }
extern "C" void *__wrap_realloc(void *q, std::size_t n) {
    void *p = __real_realloc(q, n);
    if (p && q) rastro_evento(2, q, 0);   // el bloque viejo se va (aunque el nuevo quede en el mismo sitio)
    if (p) rastro_evento(1, p, n);
    return p;
}
extern "C" void __wrap_free(void *p) { if (p) rastro_evento(2, p, 0); __real_free(p); }
static void *tj_pide(std::size_t n) { void *p = __real_malloc(n ? n : 1); if (!p) throw std::bad_alloc{}; rastro_evento(1, p, n); return p; }
static void tj_suelta(void *p) noexcept { if (p) rastro_evento(2, p, 0); __real_free(p); }
void *operator new(std::size_t n) { return tj_pide(n); }
void *operator new[](std::size_t n) { return tj_pide(n); }
void operator delete(void *p) noexcept { tj_suelta(p); }
void operator delete[](void *p) noexcept { tj_suelta(p); }
void operator delete(void *p, std::size_t) noexcept { tj_suelta(p); }
void operator delete[](void *p, std::size_t) noexcept { tj_suelta(p); }
// la salida, sin búfer: en el hijo (el padre nunca vuelve del arranque), y en la pila de verdad, como vigia.cpp
__attribute__((constructor)) static void tj_sin_bufer() { std::setvbuf(stdout, nullptr, _IONBF, 0); }
#pragma GCC pop_options

namespace tj {

// El trujamán arranca en un constructor que corre antes que los objetos globales normales; los suyos se
// construyen antes todavía (prioridad 101), y el constructor que lo pone en marcha va justo detrás (102).
#define TJ_ANTES __attribute__((init_priority(102)))

using u8 = uint8_t;
using u64 = uint64_t;
using i64 = int64_t;
using Bytes = std::vector<u8>;

// ── JSON de salida ──────────────────────────────────────────────────────────────────────────────────────
struct Salida {
    std::string s;
    void raw(const char *x) { s += x; }
    void raw(const std::string &x) { s += x; }
    void num(i64 x) { s += std::to_string(x); }
    void unum(u64 x) { s += std::to_string(x); }
    void str(const std::string &x) {
        s += '"';
        for (unsigned char c : x) {
            if (c == '"' || c == '\\') { s += '\\'; s += (char)c; }
            else if (c < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c); s += b; }
            else s += (char)c;
        }
        s += '"';
    }
    void hex(const u8 *p, size_t n) {
        static const char *H = "0123456789abcdef";
        s += '"';
        for (size_t i = 0; i < n; i++) { s += H[p[i] >> 4]; s += H[p[i] & 15]; }
        s += '"';
    }
};

// ── deflate con códigos fijos (RFC 1951, tipo 01) y base64 ───────────────────────────────────────────────
struct Bits {
    Bytes out; u64 acc = 0; int n = 0;
    void put(u64 v, int k) { acc |= v << n; n += k; while (n >= 8) { out.push_back((u8)acc); acc >>= 8; n -= 8; } }
    void huff(unsigned code, int len) { unsigned r = 0; for (int i = 0; i < len; i++) r |= ((code >> i) & 1u) << (len - 1 - i); put(r, len); }
    void fin() { if (n) { out.push_back((u8)acc); acc = 0; n = 0; } }
};
static void literal(Bits &b, unsigned c) {
    if (c < 144) b.huff(0x30 + c, 8);
    else if (c < 256) b.huff(0x190 + c - 144, 9);
    else if (c < 280) b.huff(c - 256, 7);
    else b.huff(0xC0 + c - 280, 8);
}
static Bytes deflate(const std::string &s) {
    static const int LB[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
    static const int LE[29] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
    static const int DB[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
    static const int DE[30] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
    Bits b;
    b.put(1, 1); b.put(1, 2);   // último bloque, códigos fijos
    const u8 *p = (const u8 *)s.data();
    size_t n = s.size();
    std::vector<int> cabeza(1 << 15, -1), prev(n, -1);
    auto hash = [&](size_t i) { return ((p[i] << 10) ^ (p[i + 1] << 5) ^ p[i + 2]) & 0x7FFF; };
    size_t i = 0;
    while (i < n) {
        int mejor = 0, dist = 0;
        if (i + 2 < n) {
            int h = hash(i), j = cabeza[h], vueltas = 0;
            while (j >= 0 && i - j <= 32768 && vueltas++ < 64) {
                int k = 0;
                while (k < 258 && i + k < n && p[j + k] == p[i + k]) k++;
                if (k > mejor) { mejor = k; dist = (int)(i - j); if (k == 258) break; }
                j = prev[j];
            }
        }
        if (mejor >= 3) {
            int c = 28; while (LB[c] > mejor) c--;
            literal(b, 257 + c); b.put(mejor - LB[c], LE[c]);
            int d = 29; while (DB[d] > dist) d--;
            b.huff(d, 5); b.put(dist - DB[d], DE[d]);
            for (int k = 0; k < mejor; k++, i++) if (i + 2 < n) { int h = hash(i); prev[i] = cabeza[h]; cabeza[h] = (int)i; }
        } else {
            literal(b, p[i]);
            if (i + 2 < n) { int h = hash(i); prev[i] = cabeza[h]; cabeza[h] = (int)i; }
            i++;
        }
    }
    literal(b, 256);
    b.fin();
    return b.out;
}
static std::string base64(const Bytes &d) {
    static const char *T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string o;
    for (size_t i = 0; i < d.size(); i += 3) {
        unsigned v = d[i] << 16 | (i + 1 < d.size() ? d[i + 1] << 8 : 0) | (i + 2 < d.size() ? d[i + 2] : 0);
        o += T[v >> 18]; o += T[(v >> 12) & 63];
        o += i + 1 < d.size() ? T[(v >> 6) & 63] : '=';
        o += i + 2 < d.size() ? T[v & 63] : '=';
    }
    return o;
}

// ── el ejecutable: ELF ───────────────────────────────────────────────────────────────────────────────────
struct Seccion { const u8 *p = nullptr; size_t n = 0; u64 addr = 0; };
Bytes exe TJ_ANTES;
std::map<std::string, Seccion> secciones TJ_ANTES;
u64 imagen_fin = 0;   // dónde acaba lo que ocupa el ejecutable en memoria (sin sesgo)
u64 sesgo = 0;   // dónde ha cargado el sistema el ejecutable (PIE)
struct Simbolo { u64 dir, tam; std::string nombre; };
std::vector<Simbolo> simbolos TJ_ANTES;   // las funciones del ejecutable (.symtab), ordenadas
std::vector<Simbolo> vtablas TJ_ANTES;    // las tablas de métodos virtuales: el tipo de verdad de un objeto

// «int mayor<int>(int, int)» → «mayor<int>(int, int)»: el nombre como lo enseña gdb, sin el tipo que devuelve
static std::string sin_tipo_de_vuelta(std::string n) {
    const std::string anon = "(anonymous namespace)";
    std::string marca = "\x01";
    for (size_t k; (k = n.find(anon)) != std::string::npos;) n.replace(k, anon.size(), marca);
    int ang = 0, par = 0; long corte = -1;
    for (size_t i = 0; i < n.size(); i++) {
        if (n.compare(i, 8, "operator") == 0 && (i == 0 || !(std::isalnum((unsigned char)n[i - 1]) || n[i - 1] == '_'))) {
            // operator<, operator(), operator<=>…: sus signos no abren ni cierran nada
            i += 8;
            while (i < n.size() && n[i] == ' ') i++;
            if (n.compare(i, 2, "()") == 0) i += 1;            // queda en su «)»
            else {
                while (i < n.size() && n[i] && std::strchr("<>=!+-*/%&|^~[],", n[i])) i++;
                i--;                                           // queda en su último signo
            }
            continue;
        }
        char c = n[i];
        if (c == '<') ang++; else if (c == '>') ang--;
        else if (c == '(') { if (!ang && !par) break; par++; }
        else if (c == ')') par--;
        else if (c == ' ' && !ang && !par) corte = (long)i;
    }
    if (corte >= 0) n = n.substr(corte + 1);
    for (size_t k; (k = n.find(marca)) != std::string::npos;) n.replace(k, marca.size(), anon);
    return n;
}
static std::string desenreda(const std::string &m) {
    int st = 0;
    char *d = abi::__cxa_demangle(m.c_str(), nullptr, nullptr, &st);
    if (!d && m.rfind("_Z", 0) == 0 && m.find("Tk") != std::string::npos) {
        // los parámetros con concepto (C++20, «Tk<concepto>» en el nombre decorado): se quitan y se prueba otra vez
        std::string s;
        for (size_t i = 0; i < m.size();) {
            if (m.compare(i, 2, "Tk") == 0) {
                size_t j = i + 2;
                if (m.compare(j, 2, "St") == 0) j += 2;
                size_t k = j; while (k < m.size() && std::isdigit((unsigned char)m[k])) k++;
                if (k > j) { i = k + std::stoul(m.substr(j, k - j)); continue; }
            }
            s += m[i++];
        }
        d = abi::__cxa_demangle(s.c_str(), nullptr, nullptr, &st);
    }
    if (!d) return m;
    std::string r = d;
    std::free(d);
    return sin_tipo_de_vuelta(r);
}

static bool lee_elf() {
    FILE *f = std::fopen("/proc/self/exe", "rb");
    if (!f) return false;
    u8 buf[65536]; size_t k;
    while ((k = std::fread(buf, 1, sizeof buf, f)) > 0) exe.insert(exe.end(), buf, buf + k);
    std::fclose(f);
    auto *eh = (const Elf64_Ehdr *)exe.data();
    auto *ph = (const Elf64_Phdr *)(exe.data() + eh->e_phoff);
    for (int i = 0; i < eh->e_phnum; i++) if (ph[i].p_type == PT_LOAD) imagen_fin = std::max<u64>(imagen_fin, ph[i].p_vaddr + ph[i].p_memsz);
    auto *sh = (const Elf64_Shdr *)(exe.data() + eh->e_shoff);
    const char *nombres = (const char *)exe.data() + sh[eh->e_shstrndx].sh_offset;
    for (int i = 0; i < eh->e_shnum; i++) {
        Seccion s{exe.data() + sh[i].sh_offset, (size_t)sh[i].sh_size, sh[i].sh_addr};
        if (sh[i].sh_type == SHT_NOBITS) s.p = nullptr;
        secciones[nombres + sh[i].sh_name] = s;
        if (sh[i].sh_type == SHT_SYMTAB) {
            auto *sy = (const Elf64_Sym *)(exe.data() + sh[i].sh_offset);
            const char *str = (const char *)exe.data() + sh[sh[i].sh_link].sh_offset;
            for (size_t j = 0; j < sh[i].sh_size / sizeof(Elf64_Sym); j++)
                if (ELF64_ST_TYPE(sy[j].st_info) == STT_FUNC && sy[j].st_value)
                    simbolos.push_back({sy[j].st_value, sy[j].st_size, str + sy[j].st_name});
                else if (ELF64_ST_TYPE(sy[j].st_info) == STT_OBJECT && sy[j].st_value && !std::strncmp(str + sy[j].st_name, "_ZTV", 4))
                    vtablas.push_back({sy[j].st_value, sy[j].st_size, str + sy[j].st_name});
        }
    }
    std::sort(simbolos.begin(), simbolos.end(), [](auto &a, auto &b) { return a.dir < b.dir; });
    return true;
}

static const Simbolo *simbolo_en(u64 d) {   // d: dirección del ejecutable, sin sesgo
    auto it = std::upper_bound(simbolos.begin(), simbolos.end(), d, [](u64 x, const Simbolo &s) { return x < s.dir; });
    if (it == simbolos.begin()) return nullptr;
    --it;
    return d < it->dir + std::max<u64>(it->tam, 1) ? &*it : nullptr;
}

// las constantes de DWARF 5 que se usan (dwarf.h no siempre está instalado)
enum : unsigned {
    DW_UT_compile = 1,
    DW_TAG_array_type = 0x01, DW_TAG_class_type = 0x02, DW_TAG_enumeration_type = 0x04, DW_TAG_formal_parameter = 0x05,
    DW_TAG_lexical_block = 0x0b, DW_TAG_member = 0x0d, DW_TAG_compile_unit = 0x11, DW_TAG_structure_type = 0x13,
    DW_TAG_inlined_subroutine = 0x1d, DW_TAG_union_type = 0x17, DW_TAG_subrange_type = 0x21, DW_TAG_subprogram = 0x2e,
    DW_TAG_variable = 0x34, DW_TAG_namespace = 0x39, DW_TAG_variant = 0x19, DW_TAG_variant_part = 0x33,
    DW_TAG_call_site = 0x48, DW_TAG_GNU_call_site = 0x4109,
    DW_AT_sibling = 0x01, DW_AT_location = 0x02, DW_AT_name = 0x03, DW_AT_low_pc = 0x11, DW_AT_high_pc = 0x12,
    DW_AT_stmt_list = 0x10, DW_AT_abstract_origin = 0x31, DW_AT_decl_column = 0x39, DW_AT_decl_line = 0x3b,
    DW_AT_specification = 0x47, DW_AT_linkage_name = 0x6e,
    DW_FORM_addr = 0x01, DW_FORM_block2 = 0x03, DW_FORM_block4 = 0x04, DW_FORM_data2 = 0x05, DW_FORM_data4 = 0x06,
    DW_FORM_data8 = 0x07, DW_FORM_string = 0x08, DW_FORM_block = 0x09, DW_FORM_block1 = 0x0a, DW_FORM_data1 = 0x0b,
    DW_FORM_flag = 0x0c, DW_FORM_sdata = 0x0d, DW_FORM_strp = 0x0e, DW_FORM_udata = 0x0f, DW_FORM_ref_addr = 0x10,
    DW_FORM_ref1 = 0x11, DW_FORM_ref2 = 0x12, DW_FORM_ref4 = 0x13, DW_FORM_ref8 = 0x14, DW_FORM_ref_udata = 0x15,
    DW_FORM_indirect = 0x16, DW_FORM_sec_offset = 0x17, DW_FORM_exprloc = 0x18, DW_FORM_flag_present = 0x19,
    DW_FORM_strx = 0x1a, DW_FORM_addrx = 0x1b, DW_FORM_ref_sup4 = 0x1c, DW_FORM_strp_sup = 0x1d, DW_FORM_data16 = 0x1e,
    DW_FORM_line_strp = 0x1f, DW_FORM_ref_sig8 = 0x20, DW_FORM_implicit_const = 0x21, DW_FORM_loclistx = 0x22,
    DW_FORM_rnglistx = 0x23, DW_FORM_ref_sup8 = 0x24, DW_FORM_strx1 = 0x25, DW_FORM_strx2 = 0x26, DW_FORM_strx3 = 0x27,
    DW_FORM_strx4 = 0x28, DW_FORM_addrx1 = 0x29, DW_FORM_addrx2 = 0x2a, DW_FORM_addrx3 = 0x2b, DW_FORM_addrx4 = 0x2c,
    DW_LNCT_path = 1,
    DW_LNS_copy = 1, DW_LNS_advance_pc, DW_LNS_advance_line, DW_LNS_set_file, DW_LNS_set_column, DW_LNS_negate_stmt,
    DW_LNS_set_basic_block, DW_LNS_const_add_pc, DW_LNS_fixed_advance_pc,
    DW_LNE_end_sequence = 1, DW_LNE_set_address = 2,
};

// ── DWARF 5 ──────────────────────────────────────────────────────────────────────────────────────────────
struct Lector {
    const u8 *p, *fin;
    u8 u1() { return *p++; }
    uint16_t u2() { uint16_t v; std::memcpy(&v, p, 2); p += 2; return v; }
    uint32_t u4() { uint32_t v; std::memcpy(&v, p, 4); p += 4; return v; }
    u64 u8_() { u64 v; std::memcpy(&v, p, 8); p += 8; return v; }
    u64 uleb() { u64 r = 0; int s = 0; u8 b; do { b = *p++; r |= (u64)(b & 0x7f) << s; s += 7; } while (b & 0x80); return r; }
    i64 sleb() { i64 r = 0; int s = 0; u8 b; do { b = *p++; r |= (i64)(b & 0x7f) << s; s += 7; } while (b & 0x80); if (s < 64 && (b & 0x40)) r |= -((i64)1 << s); return r; }
    const char *cstr() { const char *s = (const char *)p; p += std::strlen(s) + 1; return s; }
};

enum { V_NUM, V_SNUM, V_STR, V_BLOQUE, V_REF };
struct Valor { int clase; u64 u = 0; i64 s = 0; std::string str; Bytes bloque; };
struct Atributo { uint16_t at; uint16_t forma; Valor v; };
struct Die {
    u64 off = 0;                  // posición en .debug_info: su nombre para todos
    uint16_t tag = 0;
    u64 padre = 0;
    std::vector<Atributo> atr;
    std::vector<u64> hijos;
    const Atributo *a(int at) const { for (auto &x : atr) if (x.at == at) return &x; return nullptr; }
    u64 ref(int at) const { auto *x = a(at); return x && x->v.clase == V_REF ? x->v.u : 0; }
    u64 num(int at, u64 d = 0) const { auto *x = a(at); return x && (x->v.clase == V_NUM || x->v.clase == V_REF) ? x->v.u : x && x->v.clase == V_SNUM ? (u64)x->v.s : d; }
    std::string str(int at) const { auto *x = a(at); return x && x->v.clase == V_STR ? x->v.str : std::string(); }
};
std::unordered_map<u64, Die> dies TJ_ANTES;
std::vector<u64> unidades TJ_ANTES;          // las unidades de compilación del programa (sus DIE)

struct Fila { u64 dir; uint32_t linea; uint32_t archivo; bool stmt; bool fin; };
struct Tabla { std::vector<Fila> filas; std::vector<std::string> archivos; std::vector<int> ids; u64 cu = 0; };
std::map<std::string, int> ids_archivo TJ_ANTES;   // cada archivo (con su carpeta), un número
std::vector<Tabla> tablas TJ_ANTES;          // una por unidad del programa

// el programa: sus archivos (por el nombre, sin carpeta) y lo que suma cada uno en el listado del lector
std::map<std::string, int> ARCHIVOS TJ_ANTES;
std::set<std::string> SIN_ENTRAR TJ_ANTES, POR_DEFECTO TJ_ANTES, CLASES TJ_ANTES;
int MAX = 1500;

static std::string sin_carpeta(const std::string &s) { auto k = s.rfind('/'); return k == std::string::npos ? s : s.substr(k + 1); }

static bool lee_unidad(Lector &L, const u8 *base_info) {
    const u8 *ini = L.p;
    u64 largo = L.u4();
    const u8 *fin = L.p + largo;
    uint16_t version = L.u2();
    if (version != 5) { L.p = fin; return false; }
    u8 tipo = L.u1(); u8 tam_dir = L.u1(); (void)tam_dir;
    u64 abrev_off = L.u4();
    if (tipo != DW_UT_compile) { L.p = fin; return false; }
    // las abreviaturas
    struct Abrev { uint16_t tag; bool hijos; std::vector<std::tuple<uint16_t, uint16_t, i64>> at; };
    std::unordered_map<u64, Abrev> ab;
    Lector A{secciones[".debug_abbrev"].p + abrev_off, nullptr};
    for (;;) {
        u64 cod = A.uleb(); if (!cod) break;
        Abrev x; x.tag = (uint16_t)A.uleb(); x.hijos = A.u1();
        for (;;) {
            u64 at = A.uleb(), fo = A.uleb(); i64 imp = 0;
            if (fo == DW_FORM_implicit_const) imp = A.sleb();
            if (!at && !fo) break;
            x.at.emplace_back((uint16_t)at, (uint16_t)fo, imp);
        }
        ab[cod] = std::move(x);
    }
    const char *str = (const char *)secciones[".debug_str"].p, *lstr = (const char *)secciones[".debug_line_str"].p;
    std::vector<u64> pila;
    bool primera = true, delprograma = false;
    while (L.p < fin) {
        u64 off = L.p - base_info;
        u64 cod = L.uleb();
        if (!cod) { if (!pila.empty()) pila.pop_back(); continue; }
        auto &x = ab[cod];
        Die d; d.off = off; d.tag = x.tag; d.padre = pila.empty() ? 0 : pila.back();
        for (auto &[at, fo, imp] : x.at) {
            Valor v{V_NUM};
            switch (fo) {
                case DW_FORM_addr: v.u = L.u8_(); break;
                case DW_FORM_data1: case DW_FORM_ref1: case DW_FORM_flag: case DW_FORM_strx1: case DW_FORM_addrx1: v.u = L.u1(); break;
                case DW_FORM_data2: case DW_FORM_ref2: case DW_FORM_strx2: case DW_FORM_addrx2: v.u = L.u2(); break;
                case DW_FORM_data4: case DW_FORM_ref4: case DW_FORM_ref_sup4: case DW_FORM_strx4: case DW_FORM_addrx4: case DW_FORM_sec_offset: v.u = L.u4(); break;
                case DW_FORM_data8: case DW_FORM_ref8: case DW_FORM_ref_sig8: case DW_FORM_ref_sup8: v.u = L.u8_(); break;
                case DW_FORM_data16: L.p += 16; break;
                case DW_FORM_sdata: v.clase = V_SNUM; v.s = L.sleb(); break;
                case DW_FORM_udata: case DW_FORM_ref_udata: case DW_FORM_strx: case DW_FORM_addrx: case DW_FORM_loclistx: case DW_FORM_rnglistx: v.u = L.uleb(); break;
                case DW_FORM_string: v.clase = V_STR; v.str = L.cstr(); break;
                case DW_FORM_strp: v.clase = V_STR; v.str = str + L.u4(); break;
                case DW_FORM_line_strp: v.clase = V_STR; v.str = lstr + L.u4(); break;
                case DW_FORM_ref_addr: v.clase = V_REF; v.u = L.u4(); break;
                case DW_FORM_flag_present: v.u = 1; break;
                case DW_FORM_implicit_const: v.clase = V_SNUM; v.s = imp; break;
                case DW_FORM_exprloc: case DW_FORM_block: { u64 k = L.uleb(); v.clase = V_BLOQUE; v.bloque.assign(L.p, L.p + k); L.p += k; break; }
                case DW_FORM_block1: { u64 k = L.u1(); v.clase = V_BLOQUE; v.bloque.assign(L.p, L.p + k); L.p += k; break; }
                case DW_FORM_block2: { u64 k = L.u2(); v.clase = V_BLOQUE; v.bloque.assign(L.p, L.p + k); L.p += k; break; }
                case DW_FORM_block4: { u64 k = L.u4(); v.clase = V_BLOQUE; v.bloque.assign(L.p, L.p + k); L.p += k; break; }
                default: return false;
            }
            if (fo == DW_FORM_ref1 || fo == DW_FORM_ref2 || fo == DW_FORM_ref4 || fo == DW_FORM_ref8 || fo == DW_FORM_ref_udata) { v.clase = V_REF; v.u += ini - base_info; }
            d.atr.push_back({at, (uint16_t)fo, std::move(v)});
        }
        if (primera) {
            primera = false;
            delprograma = ARCHIVOS.count(sin_carpeta(d.str(DW_AT_name))) > 0;
            if (!delprograma) { L.p = fin; return true; }
            unidades.push_back(off);
        }
        if (d.padre) dies[d.padre].hijos.push_back(off);
        dies[off] = std::move(d);
        if (x.hijos) pila.push_back(off);
    }
    return true;
}

static void lee_lineas(u64 off, u64 cu) {
    Lector L{secciones[".debug_line"].p + off, nullptr};
    u64 largo = L.u4();
    const u8 *fin = L.p + largo;
    uint16_t version = L.u2();
    if (version != 5) return;
    L.u1(); L.u1();   // tamaño de dirección y de selector
    u64 cab = L.u4();
    const u8 *programa = L.p + cab;
    u8 min_ins = L.u1(); L.u1(); u8 stmt0 = L.u1(); i64 base = (int8_t)L.u1(); u8 rango = L.u1(); u8 op0 = L.u1();
    std::vector<u8> largos(op0);
    for (int i = 1; i < op0; i++) largos[i] = L.u1();
    const char *lstr = (const char *)secciones[".debug_line_str"].p, *str = (const char *)secciones[".debug_str"].p;
    auto entradas = [&](std::vector<std::string> &out, std::vector<u64> *dirs) {
        u8 nf = L.u1();
        std::vector<std::pair<u64, u64>> fmt(nf);
        for (auto &f : fmt) { f.first = L.uleb(); f.second = L.uleb(); }
        u64 n = L.uleb();
        for (u64 i = 0; i < n; i++) {
            std::string nombre; u64 carpeta = 0;
            for (auto [tipo, forma] : fmt) {
                std::string v; u64 num = 0;
                if (forma == DW_FORM_line_strp) v = lstr + L.u4();
                else if (forma == DW_FORM_strp) v = str + L.u4();
                else if (forma == DW_FORM_string) v = L.cstr();
                else if (forma == DW_FORM_udata) num = L.uleb();
                else if (forma == DW_FORM_data16) L.p += 16;
                else if (forma == DW_FORM_data1) L.u1();
                else if (forma == DW_FORM_data2) L.u2();
                else if (forma == DW_FORM_data4) L.u4();
                if (tipo == DW_LNCT_path) nombre = v;
                if (tipo == 2) carpeta = num;   // DW_LNCT_directory_index
            }
            out.push_back(nombre);
            if (dirs) dirs->push_back(carpeta);
        }
    };
    std::vector<std::string> carpetas;
    std::vector<u64> de_carpeta;
    Tabla t;
    entradas(carpetas, nullptr);
    entradas(t.archivos, &de_carpeta);
    for (size_t i = 0; i < t.archivos.size(); i++) {
        std::string completo = t.archivos[i][0] == '/' || de_carpeta[i] >= carpetas.size() ? t.archivos[i] : carpetas[de_carpeta[i]] + "/" + t.archivos[i];
        auto it = ids_archivo.emplace(completo, (int)ids_archivo.size() + 1).first;
        t.ids.push_back(it->second);
    }
    L.p = programa;
    u64 dir = 0; uint32_t archivo = 1, linea = 1; bool stmt = stmt0;
    // como gdb (dwarf_record_line_p): dos filas seguidas de la misma línea y archivo se juntan en una si esa
    // línea ha tenido algún discriminador distinto de 0; y una fila que cambia de archivo en la misma dirección
    // sin ser sentencia no cuenta
    u64 disc = 0, ultima_dir = ~0ull; bool con_disc = false; uint32_t ultima_linea = 0, ultimo_archivo = ~0u;
    auto apunta = [&](bool fin_) {
        if (fin_) {
            t.filas.push_back({dir, linea, archivo, stmt, true});
            ultima_linea = 0; ultimo_archivo = ~0u; ultima_dir = ~0ull; con_disc = false;
        } else {
            bool cambia = archivo != ultimo_archivo;
            bool ignora = (cambia && dir == ultima_dir && !stmt) || linea == 0;
            if (!ignora) {
                if (cambia || linea != ultima_linea || !con_disc) t.filas.push_back({dir, linea, archivo, stmt, false});
                ultimo_archivo = archivo; ultima_linea = linea;
            }
            ultima_dir = dir;
        }
        disc = 0;
    };
    auto avanza = [&](i64 d) { linea += (uint32_t)d; if (d != 0) con_disc = disc != 0; };
    while (L.p < fin) {
        u8 op = L.u1();
        if (op >= op0) {
            int aj = op - op0;
            dir += (aj / rango) * min_ins;
            avanza(base + aj % rango);
            apunta(false);
        } else if (op == 0) {
            u64 k = L.uleb(); const u8 *sig = L.p + k; u8 sub = L.u1();
            if (sub == DW_LNE_end_sequence) { apunta(true); dir = 0; archivo = 1; linea = 1; stmt = stmt0; }
            else if (sub == DW_LNE_set_address) dir = L.u8_();
            else if (sub == 4) { disc = L.uleb(); con_disc |= disc != 0; }   // DW_LNE_set_discriminator
            L.p = sig;
        } else switch (op) {
            case DW_LNS_copy: apunta(false); break;
            case DW_LNS_advance_pc: dir += L.uleb() * min_ins; break;
            case DW_LNS_advance_line: avanza(L.sleb()); break;
            case DW_LNS_set_file: archivo = (uint32_t)L.uleb(); break;
            case DW_LNS_set_column: L.uleb(); break;
            case DW_LNS_negate_stmt: stmt = !stmt; break;
            case DW_LNS_set_basic_block: break;
            case DW_LNS_const_add_pc: dir += ((255 - op0) / rango) * min_ins; break;
            case DW_LNS_fixed_advance_pc: dir += L.u2(); break;
            default: for (int i = 0; i < largos[op]; i++) L.uleb();
        }
    }
    t.cu = cu;
    tablas.push_back(std::move(t));
}

// ── las líneas: como find_pc_line de gdb ─────────────────────────────────────────────────────────────────
struct Sal { const Fila *fila = nullptr; u64 desde = 0, hasta = 0; const Tabla *tabla = nullptr; };
// todas las filas de todas las tablas, ordenadas por dirección (con la tabla de cada una)
struct FilaG { Fila f; const Tabla *t; };
std::vector<FilaG> filas TJ_ANTES;
std::set<u64> con_codigo_lineas TJ_ANTES;   // (archivo del programa, línea) con código: clave = desplazamiento + línea

static int desplazamiento(const Tabla *t, uint32_t archivo) {
    if (archivo >= t->archivos.size()) return -1;
    auto it = ARCHIVOS.find(sin_carpeta(t->archivos[archivo]));
    return it == ARCHIVOS.end() ? -1 : it->second;
}

static void ordena_filas() {
    for (auto &t : tablas) for (auto &f : t.filas) filas.push_back({f, &t});
    // en una misma dirección, el final de una secuencia va antes que las filas que empiezan ahí
    std::stable_sort(filas.begin(), filas.end(), [](auto &a, auto &b) { return a.f.dir != b.f.dir ? a.f.dir < b.f.dir : a.f.fin > b.f.fin; });
    for (auto &x : filas) if (!x.f.fin) { int d = desplazamiento(x.t, x.f.archivo); if (d >= 0) con_codigo_lineas.insert((u64)(d + x.f.linea)); }
}

// la fila de pc (sin sesgo): la última con dirección <= pc; su tramo acaba en la primera dirección mayor
static Sal sal_de(u64 pc) {
    Sal s;
    auto it = std::upper_bound(filas.begin(), filas.end(), pc, [](u64 x, const FilaG &g) { return x < g.f.dir; });
    if (it == filas.begin()) return s;
    auto j = it; --j;
    if (j->f.fin) return s;
    // varias filas en la misma dirección: vale la última
    s.fila = &j->f; s.tabla = j->t; s.desde = j->f.dir;
    s.hasta = it == filas.end() ? s.desde + 1 : it->f.dir;
    return s;
}
// archivo y línea de una fila, juntos (0 sin fila): lo que gdb compara para saber si ha cambiado de línea
static u64 clave_de(const Sal &s) {
    if (!s.fila) return 0;
    int id = s.fila->archivo < s.tabla->ids.size() ? s.tabla->ids[s.fila->archivo] : 0;
    return (u64)id << 32 | s.fila->linea;
}
// la línea del listado del lector (0 si no es de un archivo del programa)
static int linea_de(const Sal &s) {
    if (!s.fila) return 0;
    int d = desplazamiento(s.tabla, s.fila->archivo);
    return d < 0 ? 0 : d + (int)s.fila->linea;
}

// dónde está pc (sin sesgo) para gdb: su fila, o la llamada si es código en línea
struct Donde { bool hay = false; u64 clave = 0; int linea = 0; bool inicio = false; bool stmt = false; bool en_linea = false; };
struct EnLinea;
static const EnLinea *en_linea_de(u64 pc);
static Donde donde(u64 pc);
// ── el código en línea (always_inline de la biblioteca, también a -O0) ──────────────────────────────────
// gdb lo trata como una llamada: «next» pasa por encima, y la línea que cuenta es la de la llamada
struct EnLinea { u64 desde, hasta; u64 clave; int linea; u64 die = 0, entrada = 0; };   // entrada: donde empieza (su primer rango)
std::vector<EnLinea> en_linea TJ_ANTES;

static std::vector<std::pair<u64, u64>> rangos(const Die &d, u64 base) {
    std::vector<std::pair<u64, u64>> out;
    if (auto *lo = d.a(DW_AT_low_pc)) {
        auto *hp = d.a(DW_AT_high_pc);
        u64 a = lo->v.u, b = hp ? (hp->forma == DW_FORM_addr ? hp->v.u : a + hp->v.u) : a + 1;
        out.push_back({a, b});
        return out;
    }
    auto *r = d.a(0x55);   // DW_AT_ranges
    if (!r || r->forma != DW_FORM_sec_offset) return out;
    auto &sec = secciones[".debug_rnglists"];
    if (!sec.p || r->v.u >= sec.n) return out;
    Lector L{sec.p + r->v.u, sec.p + sec.n};
    for (int k = 0; k < 1000 && L.p < L.fin; k++) {
        u8 tipo = L.u1();
        if (tipo == 0) break;
        if (tipo == 4) { u64 a = L.uleb(), b = L.uleb(); out.push_back({base + a, base + b}); }
        else if (tipo == 5) base = L.u8_();
        else if (tipo == 6) { u64 a = L.u8_(), b = L.u8_(); out.push_back({a, b}); }
        else if (tipo == 7) { u64 a = L.u8_(), n = L.uleb(); out.push_back({a, a + n}); }
        else break;   // base_addressx, startx_*: no salen sin -gsplit-dwarf
    }
    return out;
}

// ── las funciones del programa ───────────────────────────────────────────────────────────────────────────
struct Funcion {
    u64 die = 0, desde = 0, hasta = 0, entrada = 0;   // sin sesgo
    std::string nombre;    // desenredado, como el print_name de gdb
    int linea = 0;         // la de su definición, en el listado
    bool lambda = false;
    bool entra = true;     // ¿se para al entrar? (no en std:: ni en las comparaciones «= default»)
    bool vuelve_objeto = false;   // devuelve una clase: rastro_gdb.py no sabe leer ese valor y gdb se para al volver
    bool por_defecto = false;
};
std::vector<Funcion> funciones TJ_ANTES;

static const Die *die(u64 off) { auto it = dies.find(off); return it == dies.end() ? nullptr : &it->second; }
static const Die *origen(const Die *d) {   // la declaración de una definición (DW_AT_specification)
    for (int k = 0; d && k < 4; k++) {
        u64 r = d->ref(DW_AT_specification); if (!r) r = d->ref(DW_AT_abstract_origin);
        if (!r) return d;
        d = die(r);
    }
    return d;
}
static std::string nombre_cualificado(const Die *d) {
    std::string n = d->str(DW_AT_name);
    for (const Die *p = die(d->padre); p; p = die(p->padre)) {
        if (p->tag == DW_TAG_namespace || p->tag == DW_TAG_structure_type || p->tag == DW_TAG_class_type || p->tag == DW_TAG_union_type) {
            std::string pn = p->str(DW_AT_name);
            n = (pn.empty() ? std::string(p->tag == DW_TAG_namespace ? "(anonymous namespace)" : "{lambda}") : pn) + "::" + n;
        } else if (p->tag == DW_TAG_compile_unit) break;
    }
    return n;
}

// ¿falla valor() de rastro_gdb.py con este tipo cuando el valor no tiene dirección (el que devuelve una
// función)? Lo hace con std::string, unique_ptr y mutex, y con las clases y opcionales que los llevan dentro
static bool falla_sin_direccion(u64 tr, int hondo = 0) {
    for (int k = 0; k < 8 && tr && dies.count(tr); k++) {
        const Die &x = dies[tr];
        if (x.tag == 0x16 || x.tag == 0x26 || x.tag == 0x35) { tr = x.ref(0x49); continue; }   // typedef, const, volatile
        if (x.tag != DW_TAG_structure_type && x.tag != DW_TAG_class_type && x.tag != DW_TAG_union_type) return false;
        if (hondo > 6) return false;
        std::string n = nombre_cualificado(&x);
        for (std::string q : {"std::__cxx11::", "std::__1::"}) if (n.rfind(q, 0) == 0) n = "std::" + n.substr(q.size());
        if (n.rfind("std::basic_string<char,", 0) == 0 || n.rfind("std::unique_ptr<", 0) == 0 || n == "std::mutex") return true;
        if (n.rfind("std::optional<", 0) == 0 || n.rfind("std::variant<", 0) == 0) {
            // su valor se lee del propio objeto (sin dirección): falla si lo que lleva falla
            for (u64 h : x.hijos) { const Die &c = dies[h]; if (c.tag == 0x2f && falla_sin_direccion(c.ref(0x49), hondo + 1)) return true; }   // template_type_param
            return false;
        }
        if (n.rfind("std::", 0) == 0) return false;
        for (u64 h : x.hijos) {
            const Die &c = dies[h];
            if ((c.tag == DW_TAG_member && c.a(0x38) && !c.a(0x34)) || c.tag == 0x1c)   // data_member_location, artificial; inheritance
                if (falla_sin_direccion(c.ref(0x49), hondo + 1)) return true;
        }
        return false;
    }
    return false;
}

static bool comparacion_por_defecto(const std::string &nombre, int linea) {
    static const char *ops[] = {"operator==", "operator!=", "operator<=>", "operator<=", "operator>=", "operator<", "operator>"};
    bool es = false;
    for (auto *o : ops) if (nombre.find(o) != std::string::npos) es = true;
    return es && POR_DEFECTO.count(std::to_string(linea));
}
static bool formatter_propio(const std::string &n) {
    if (n.rfind("std::formatter<", 0) != 0) return false;
    size_t i = 15, j = i; while (j < n.size() && (std::isalnum((unsigned char)n[j]) || n[j] == '_')) j++;
    return CLASES.count(n.substr(i, j - i)) > 0;
}

static int desplazamiento(const Tabla *t, uint32_t archivo);
static void busca_en_linea() {
    for (auto &[off, d] : dies) {
        if (d.tag != DW_TAG_inlined_subroutine) continue;
        // solo las de fuera: las de dentro de otra en línea caen dentro de su rango
        bool dentro = false; u64 cu = d.padre;
        for (; dies.count(cu) && dies[cu].tag != DW_TAG_compile_unit; cu = dies[cu].padre)
            if (dies[cu].tag == DW_TAG_inlined_subroutine) dentro = true;
        if (dentro) continue;
        const Tabla *tc = nullptr;
        for (auto &t : tablas) if (t.cu == cu) tc = &t;
        if (!tc) continue;
        uint32_t archivo = (uint32_t)d.num(0x58), linea = (uint32_t)d.num(0x59);   // DW_AT_call_file, DW_AT_call_line
        int id = archivo < tc->ids.size() ? tc->ids[archivo] : 0;
        int desp = desplazamiento(tc, archivo);
        u64 base = dies.count(cu) ? dies[cu].num(DW_AT_low_pc) : 0;
        auto rs = rangos(d, base);
        u64 entrada = 0; for (auto [a, b] : rs) if (!entrada || a < entrada) entrada = a;
        for (auto [a, b] : rs) en_linea.push_back({a, b, (u64)id << 32 | linea, desp < 0 ? 0 : desp + (int)linea, off, entrada});
    }
    std::sort(en_linea.begin(), en_linea.end(), [](auto &a, auto &b) { return a.desde < b.desde; });
}
static const EnLinea *en_linea_de(u64 pc) {
    for (auto &e : en_linea) { if (e.desde > pc) break; if (pc < e.hasta) return &e; }
    return nullptr;
}

static Donde donde(u64 pc) {
    Donde w;
    if (const EnLinea *e = en_linea_de(pc)) {
        // al principio de una función en línea, gdb se para si la llamada está en otra línea (como una fila nueva)
        w.hay = true; w.clave = e->clave; w.linea = e->linea; w.inicio = w.stmt = pc == e->desde; w.en_linea = true;
        return w;
    }
    Sal t = sal_de(pc);
    if (!t.fila) return w;
    w.hay = true; w.clave = clave_de(t); w.linea = linea_de(t); w.inicio = pc == t.desde; w.stmt = t.fila->stmt;
    return w;
}

// las variables globales y estáticas del programa (su dirección sin sesgo y su tamaño): su memoria viaja en
// cada paso; la del resto del ejecutable (la biblioteca, el propio trujamán) no
std::vector<std::pair<u64, size_t>> globales TJ_ANTES;
static size_t tam_tipo(u64 tr, int hondo = 0) {
    for (int k = 0; k < 16 && tr && dies.count(tr) && hondo < 8; k++) {
        const Die &x = dies[tr];
        if (x.a(0x0b)) return (size_t)x.num(0x0b);   // DW_AT_byte_size
        if (x.tag == 0x01) {                          // array
            size_t n = 1;
            for (u64 h : x.hijos) { const Die &c = dies[h]; if (c.tag == DW_TAG_subrange_type) n *= c.a(0x37) ? (size_t)c.num(0x37) : c.a(0x2f) ? (size_t)c.num(0x2f) + 1 : 0; }
            return n * tam_tipo(x.ref(0x49), hondo + 1);
        }
        tr = x.ref(0x49);
    }
    return 0;
}
static void busca_globales() {
    std::set<u64> vistas;
    for (auto &[off, d] : dies) {
        if (d.tag != DW_TAG_variable) continue;
        auto *loc = d.a(DW_AT_location);
        if (!loc || loc->v.clase != V_BLOQUE || loc->v.bloque.size() != 9 || loc->v.bloque[0] != 0x03) continue;   // DW_OP_addr
        u64 dir; std::memcpy(&dir, loc->v.bloque.data() + 1, 8);
        const Die *o = d.ref(DW_AT_specification) ? die(d.ref(DW_AT_specification)) : &d;
        u64 tr = d.ref(0x49) ? d.ref(0x49) : o ? o->ref(0x49) : 0;
        size_t n = tam_tipo(tr);
        if (!n || n > 65536 || vistas.count(dir)) continue;
        vistas.insert(dir);
        globales.push_back({dir, n});
    }
}

static void busca_funciones() {
    for (auto &[off, d] : dies) {
        if (d.tag != DW_TAG_subprogram || !d.a(DW_AT_low_pc)) continue;
        Funcion f;
        f.die = off;
        f.desde = d.num(DW_AT_low_pc);
        auto *hp = d.a(DW_AT_high_pc);
        f.hasta = hp && hp->forma != DW_FORM_addr ? f.desde + hp->v.u : hp ? hp->v.u : f.desde;
        Sal s = sal_de(f.desde);
        if (!s.fila || desplazamiento(s.tabla, s.fila->archivo) < 0) continue;   // su código no es de un archivo del programa
        const Die *o = origen(&d);
        std::string ln = o->str(DW_AT_linkage_name); if (ln.empty()) ln = d.str(DW_AT_linkage_name);
        f.nombre = ln.empty() ? nombre_cualificado(o) : desenreda(ln);
        f.lambda = o->str(DW_AT_name) == "operator()" && dies.count(o->padre) && die(o->padre)->str(DW_AT_name).empty();
        // la línea de la definición (la suya, o la de la declaración), en su archivo
        // el primero de la cadena (abstract_origin, specification) que tiene línea: la de la definición
        const Die *dd = &d;
        for (int k = 0; k < 4 && dd && !dd->a(DW_AT_decl_line); k++) { u64 r = dd->ref(DW_AT_abstract_origin); if (!r) r = dd->ref(DW_AT_specification); dd = r ? die(r) : nullptr; }
        if (!dd) dd = o;
        int dl = (int)dd->num(DW_AT_decl_line);
        const Tabla *tc = nullptr;
        u64 cu = off; while (dies.count(cu) && dies[cu].tag != DW_TAG_compile_unit) cu = dies[cu].padre;
        for (auto &t : tablas) if (t.cu == cu) tc = &t;
        int desp = s.fila ? std::max(0, desplazamiento(s.tabla, s.fila->archivo)) : 0;
        if (tc && dd->a(0x3a)) { int k = desplazamiento(tc, (uint32_t)dd->num(0x3a)); if (k >= 0) desp = k; }   // DW_AT_decl_file
        f.linea = dl ? dl + desp : 0;
        if ((f.nombre.rfind("std::", 0) == 0 || f.nombre.rfind("__gnu_cxx::", 0) == 0) && !formatter_propio(f.nombre)) f.entra = false;
        if (comparacion_por_defecto(f.nombre, f.linea)) f.entra = false, f.por_defecto = true;
        { u64 tr = d.ref(0x49); if (!tr) tr = o->ref(0x49); f.vuelve_objeto = falla_sin_direccion(tr); }   // DW_AT_type
        // la entrada: donde acaba la primera fila (después de preparar el marco), como Entrada.sitio; si la
        // función entera es una sola fila, eso es ya la función siguiente (y gdb pone ahí la parada)
        f.entrada = s.hasta > f.desde ? s.hasta : f.desde;
        funciones.push_back(f);
    }
    // gdb (funciones_del_programa) se queda con una sola de las que comparten nombre y línea: los destructores
    // D0 (el que libera) y D2 (el del objeto) tienen las dos «Clase::~Clase()», y gdb
    // se queda con la primera que GCC describe (la de DIE menor: D0). Las demás no tienen parada de entrada.
    std::map<std::pair<std::string, int>, u64> elegida;
    for (auto &f : funciones) if (f.entra && !f.lambda) { auto [it, nueva] = elegida.emplace(std::make_pair(f.nombre, f.linea), f.die); if (!nueva) it->second = std::min(it->second, f.die); }
    for (auto &f : funciones) if (f.entra && !f.lambda && elegida[{f.nombre, f.linea}] != f.die) f.entra = false;
    std::sort(funciones.begin(), funciones.end(), [](auto &a, auto &b) { return a.desde < b.desde; });
}
static const Funcion *funcion_en(u64 pc) {   // pc sin sesgo
    for (auto &f : funciones) if (f.desde <= pc && pc < f.hasta) return &f;
    return nullptr;
}

// ── la longitud de una instrucción x86-64 (lo que emite GCC -O0; 0 si no la conoce) ──────────────────────
static int largo_modrm(const u8 *p, bool ad32) {
    (void)ad32;
    u8 m = p[0]; int mod = m >> 6, rm = m & 7, n = 1;
    if (mod != 3 && rm == 4) { u8 sib = p[1]; n++; if (mod == 0 && (sib & 7) == 5) n += 4; }
    if (mod == 1) n += 1; else if (mod == 2) n += 4; else if (mod == 0 && rm == 5) n += 4;
    return n;
}
struct Ins { int largo = 0; bool llamada = false, vuelve = false; i64 rel = 0; bool directa = false; };
static Ins decodifica(const u8 *p) {
    Ins r; const u8 *q = p; bool op16 = false, rexw = false, ad32 = false;
    for (;;) {
        u8 b = *q;
        if (b == 0x66) op16 = true; else if (b == 0x67) ad32 = true;
        else if (b == 0xF0 || b == 0xF2 || b == 0xF3 || b == 0x2E || b == 0x36 || b == 0x3E || b == 0x26 || b == 0x64 || b == 0x65) {}
        else break;
        q++;
    }
    if ((*q & 0xF0) == 0x40) { rexw = *q & 8; q++; }
    u8 op = *q++;
    int iz = op16 ? 2 : 4;
    if (op == 0x0F) {
        u8 o2 = *q++;
        if (o2 == 0x38) { q++; q += largo_modrm(q, ad32); }
        else if (o2 == 0x3A) { q++; q += largo_modrm(q, ad32) + 1; }
        else if (o2 >= 0x80 && o2 <= 0x8F) q += 4;
        else if (o2 == 0x05 || o2 == 0x06 || o2 == 0x07 || o2 == 0x08 || o2 == 0x09 || o2 == 0x0B || o2 == 0x0E || o2 == 0x31 || o2 == 0x77 || o2 == 0xA2 || (o2 >= 0xC8 && o2 <= 0xCF) || o2 == 0xA0 || o2 == 0xA1 || o2 == 0xA8 || o2 == 0xA9) {}
        else {
            q += largo_modrm(q, ad32);
            if ((o2 >= 0x70 && o2 <= 0x73) || o2 == 0xA4 || o2 == 0xAC || o2 == 0xBA || o2 == 0xC2 || o2 == 0xC4 || o2 == 0xC5 || o2 == 0xC6) q += 1;
        }
        r.largo = (int)(q - p); return r;
    }
    if (op == 0xC4 || op == 0xC5) return r;   // VEX: no sale a -O0
    static const u8 conmodrm[256] = {
        1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,0, 1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,0,
        1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,0, 1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,1,1,0,0,0,0,0,1,0,1,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        1,1,0,0,1,1,1,1,0,0,0,0,0,0,0,0, 1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,1,1,0,0,0,0,0,0,1,1};
    if (conmodrm[op]) {
        u8 reg = (*q >> 3) & 7;
        q += largo_modrm(q, ad32);
        if (op == 0x80 || op == 0x82 || op == 0x83 || op == 0x6B || op == 0xC0 || op == 0xC1 || op == 0xC6) q += 1;
        else if (op == 0x81 || op == 0x69 || op == 0xC7) q += iz;
        else if (op == 0xF6 && reg < 2) q += 1;
        else if (op == 0xF7 && reg < 2) q += iz;
        if (op == 0xFF && reg == 2) r.llamada = true;
    } else {
        if ((op & 0xC7) == 0x04 || op == 0x6A || (op >= 0x70 && op <= 0x7F) || op == 0xA8 || (op >= 0xB0 && op <= 0xB7) || op == 0xCD || (op >= 0xE0 && op <= 0xE7) || op == 0xEB) q += 1;
        else if ((op & 0xC7) == 0x05 || op == 0x68 || op == 0xA9) q += iz;
        else if (op >= 0xB8 && op <= 0xBF) q += rexw ? 8 : iz;
        else if (op == 0xC2 || op == 0xCA) q += 2;
        else if (op == 0xC8) q += 3;
        else if (op >= 0xA0 && op <= 0xA3) q += 8;
        else if (op == 0xE8 || op == 0xE9) { std::memcpy(&r.rel, q, 4); r.rel = (int32_t)r.rel; q += 4; }
        if (op == 0xE8) { r.llamada = true; r.directa = true; }
        if (op == 0xC3 || op == 0xC2) r.vuelve = true;
    }
    r.largo = (int)(q - p);
    return r;
}

// ── el hijo: leer y escribir su memoria y sus registros ─────────────────────────────────────────────────
pid_t hijo = 0;    // el hilo que avanza ahora (al principio, el único: el de main)
pid_t lider = 0;   // el hilo de main, que es el proceso
int memfd = -1;
static bool lee(u64 d, void *buf, size_t n) { return n == 0 || pread(memfd, buf, n, (off_t)d) == (ssize_t)n; }
// la entrada estándar del programa: cuántos bytes trae (lo que queda tras la configuración), y cuántos quedan
// por leer en cada parada: los que siguen en el descriptor 0 (FIONREAD; el padre lo comparte con el hijo) más
// los que stdio ya ha traído a su búfer y nadie ha usado (_IO_read_end - _IO_read_ptr del FILE de stdin, que
// está en la misma dirección en el hijo: es un fork). Como quedan() en rastro_gdb.py.
int total_entrada = 0;
static long quedan_entrada() {
    int n = 0;
    if (ioctl(0, FIONREAD, &n) != 0) n = 0;
    u64 pe[2] = {0, 0};
    lee((u64)(uintptr_t)stdin + 8, pe, sizeof pe);
    return (long)n + (pe[1] >= pe[0] ? (long)(pe[1] - pe[0]) : 0);
}
static Bytes lee(u64 d, size_t n) { Bytes b(n); if (!lee(d, b.data(), n)) b.clear(); return b; }
static u64 palabra(u64 d) { u64 v = 0; lee(d, &v, 8); return v; }
static user_regs_struct regs_de(pid_t t) { user_regs_struct r{}; ptrace(PTRACE_GETREGS, t, 0, &r); return r; }
static user_regs_struct regs() { return regs_de(hijo); }
static void pon_rip(u64 rip) { auto r = regs(); r.rip = rip; ptrace(PTRACE_SETREGS, hijo, 0, &r); }

// ── los hilos ────────────────────────────────────────────────────────────────────────────────────────────
// Como rastro_gdb.py con «set scheduler-locking on»: avanza un solo hilo cada vez (hijo) y los demás se
// quedan parados por ptrace. Se numeran por orden de nacimiento, como gdb: el 1 es el de main. Los turnos,
// en el bucle de trujaman().
struct Hilo {
    int num = 0; pid_t tid = 0;
    bool vivo = true, nuevo = true;   // nuevo: ha nacido y aún no ha llegado al programa
    bool espera = false; u64 dir = 0; uint32_t val = 0;   // espera (futex) a que cambie la palabra de dir
};
std::vector<Hilo> los_hilos TJ_ANTES;
std::set<pid_t> parados_antes TJ_ANTES;   // hilos nuevos cuya primera parada llega antes que su aviso
int ultimo_num = 1;
bool varios = false;   // ¿ha habido alguna vez más de un hilo? (si no, la traza es como siempre)
static Hilo *de_tid(pid_t t) { for (auto &h : los_hilos) if (h.tid == t) return &h; return nullptr; }
static Hilo *de_num(int n) { for (auto &h : los_hilos) if (h.num == n) return &h; return nullptr; }
// los puntos de parada se ponen y se quitan a través de un hilo parado (el que avanza puede haber terminado)
static pid_t por_quien() {
    Hilo *h = de_tid(hijo);
    if (!h || h->vivo) return hijo;
    for (auto &x : los_hilos) if (x.vivo) return x.tid;
    return hijo;
}

// los puntos de parada: la dirección y el byte que tapa el int3
std::map<u64, u8> puestos TJ_ANTES;
static void pon_todos() {
    pid_t t = por_quien();
    for (auto &[d, orig] : puestos) {
        long w = ptrace(PTRACE_PEEKTEXT, t, (void *)d, 0);
        orig = (u8)(w & 0xff);
        ptrace(PTRACE_POKETEXT, t, (void *)d, (void *)((w & ~0xffL) | 0xCC));
    }
}
static void quita_todos() {
    pid_t t = por_quien();
    for (auto &[d, orig] : puestos) {
        long w = ptrace(PTRACE_PEEKTEXT, t, (void *)d, 0);
        ptrace(PTRACE_POKETEXT, t, (void *)d, (void *)((w & ~0xffL) | orig));
    }
}

// ── lo que pasa entre dos paradas ────────────────────────────────────────────────────────────────────────
struct Evento { std::string json; };
std::vector<std::string> eventos TJ_ANTES;        // ya en JSON
std::vector<u64> entradas_paso TJ_ANTES;         // los marcos (rbp) en los que ha empezado una llamada
std::string vuelve_paso TJ_ANTES;                 // JSON de lo que ha devuelto la última función
std::map<u64, std::pair<u64, bool>> monton TJ_ANTES;   // dirección → (tamaño, vivo)
std::vector<u64> orden_monton TJ_ANTES;
std::map<u64, u64> antes_de_main TJ_ANTES;   // los bloques pedidos antes de main que siguen vivos
// lo que pide la maquinaria de std::thread / std::jthread (lo que ejecutará el hilo, el estado de parada):
// rastro_gdb.py no lo cuenta como bloque del montón, pero gdb lee esa memoria (allí están las capturas de
// la lambda que ejecuta el hilo), así que viaja igual
std::map<u64, u64> ocultos TJ_ANTES;                       // los vivos: dirección → tamaño
std::vector<std::pair<u64, u64>> ocultos_todos TJ_ANTES;   // todos los que ha habido
int pipe_salida = -1;
std::string escrito_total TJ_ANTES;
size_t escrito_visto = 0;

static void lee_salida() {
    char b[4096];
    for (;;) { ssize_t k = read(pipe_salida, b, sizeof b); if (k <= 0) break; escrito_total.append(b, (size_t)k); }
}

// lo que vigila el trujamán sin parar: el montón, las excepciones, los constructores y destructores
enum { B_ENTRADA, B_VIGIA, B_LANZA, B_RECOGE, B_ANTES, B_DESPUES, B_VUELTA, B_TEMPORAL };
struct Marco { const Funcion *f; u64 pc, rbp, cfa; int linea; };
static std::vector<Marco> marcos();
struct Vigilado { int tipo; std::string que, clase, especial; u64 vuelta = 0; u64 marco_cfa = 0; std::string funcion; u64 fdie = 0; bool para = false; pid_t tid = 0; };
std::multimap<u64, Vigilado> vigilados TJ_ANTES;
u64 dir_vigia = 0, dir_lanza = 0, dir_recoge = 0;
std::vector<std::string> en_vuelo TJ_ANTES;     // clase|dir de las excepciones lanzadas sin recoger
struct Pendiente { std::string que, clase, especial; u64 obj, rbp, rsi; };
std::map<u64, std::vector<Pendiente>> pendiente TJ_ANTES;   // dirección de vuelta → llamadas en curso

static std::string cadena_c(u64 d, size_t maximo = 200) {
    Bytes b = lee(d, maximo);
    std::string s;
    for (u8 c : b) { if (!c) break; s += (char)c; }
    return s;
}

static bool de_un_hilo(const user_regs_struct &r);

// ¿Hay que parar aquí? Lo que hace cada punto de parada al llegar (como su stop() en rastro_gdb.py).
static bool al_llegar_a(u64 pc) {
    bool para = false;
    auto r = regs();
    auto [a, b] = vigilados.equal_range(pc);
    std::vector<std::multimap<u64, Vigilado>::iterator> borrar;
    for (auto it = a; it != b; ++it) {
        auto &v = it->second;
        if (v.tipo == B_ENTRADA) {
            entradas_paso.push_back(r.rbp);
            para = true;
        } else if (v.tipo == B_VIGIA) {
            int tipo = (int)(r.rdi & 0xffffffff);
            if (tipo == 1 && de_un_hilo(r)) {
                ocultos[r.rsi] = r.rdx;
                ocultos_todos.push_back({r.rsi, r.rdx});
            } else if (tipo == 1) {
                monton[r.rsi] = {r.rdx, true};
                orden_monton.push_back(r.rsi);
                eventos.push_back("{\"tipo\":\"pide\",\"dir\":" + std::to_string(r.rsi) + ",\"tam\":" + std::to_string(r.rdx) + "}");
            } else {
                // gdb no aparta los bloques de los hilos: si uno ocupaba la dirección de un bloque ya liberado,
                // su liberación se cuenta como la de aquel
                ocultos.erase(r.rsi);
                if (!monton.count(r.rsi)) continue;
                monton[r.rsi].second = false;
                eventos.push_back("{\"tipo\":\"libera\",\"dir\":" + std::to_string(r.rsi) + "}");
            }
        } else if (v.tipo == B_LANZA) {
            u64 obj = r.rdi, ti = r.rsi;
            std::string nombre = cadena_c(palabra(ti + 8));
            while (!nombre.empty() && nombre[0] == '*') nombre.erase(0, 1);
            int st = 0; char *dm = abi::__cxa_demangle(nombre.c_str(), nullptr, nullptr, &st);
            std::string clase = dm ? dm : nombre; std::free(dm);
            Salida o; o.raw("{\"tipo\":\"lanza\",\"clase\":"); o.str(clase); o.raw(",\"dir\":"); o.unum(obj);
            // el mensaje de runtime_error y los suyos: una cadena con cabecera (longitud, capacidad, cuenta)
            u64 m = palabra(obj + 8);
            for (auto &[d, x] : monton)
                if (x.second && d <= m - 24 && m < d + x.first) {
                    u64 k = palabra(m - 24);
                    Bytes z = lee(m + k, 1);
                    if (k < 4096 && z.size() == 1 && z[0] == 0) {
                        Bytes t = lee(m, k);
                        o.raw(",\"que\":"); o.str(std::string(t.begin(), t.end())); o.raw(",\"bloque\":"); o.unum(d);
                    }
                    break;
                }
            // dónde se lanza: el primer marco del programa
            auto ms = marcos();
            if (!ms.empty()) { o.raw(",\"linea\":"); o.num(ms[0].linea); o.raw(",\"f\":"); o.unum(ms[0].f->die); }
            // el objeto lanzado: sus bytes (está fuera de los bloques que se siguen; el laboratorio los pone en su
            // sitio, para el catch que lo recoge por referencia, y los lee con su tipo si es una clase del programa)
            { Bytes ob = lee(obj, 256); if (ob.empty()) ob = lee(obj, 64); if (!ob.empty()) { o.raw(",\"bytes\":"); o.hex(ob.data(), ob.size()); } }
            o.raw("}");
            eventos.push_back(o.s);
            en_vuelo.push_back(clase + "|" + std::to_string(obj));
        } else if (v.tipo == B_RECOGE) {
            if (!en_vuelo.empty()) {
                auto x = en_vuelo.back(); en_vuelo.pop_back();
                auto k = x.rfind('|');
                Salida o; o.raw("{\"tipo\":\"recoge\",\"clase\":"); o.str(x.substr(0, k)); o.raw(",\"dir\":"); o.raw(x.substr(k + 1)); o.raw("}");
                eventos.push_back(o.s);
                para = true;
            }
        } else if (v.tipo == B_ANTES) {
            pendiente[v.vuelta].push_back({v.que, v.clase, v.especial, r.rdi, r.rbp, r.rsi});
        } else if (v.tipo == B_DESPUES) {
            auto &xs = pendiente[pc];
            if (!xs.empty() && xs.back().rbp == r.rbp) {
                auto x = xs.back(); xs.pop_back();
                Salida o; o.raw("{\"tipo\":"); o.str(x.que); o.raw(",\"clase\":"); o.str(x.clase); o.raw(",\"dir\":"); o.unum(x.obj); o.raw(",\"marco\":"); o.unum(x.rbp);
                if (!x.especial.empty() && x.que == "nace") { o.raw(",\"especial\":"); o.str(x.especial); o.raw(",\"desde\":"); o.unum(x.rsi); }
                o.raw("}");
                eventos.push_back(o.s);
            }
        } else if (v.tipo == B_VUELTA) {
            // AlVolver: la función de este marco ha terminado (rsp vuelve a estar donde estaba su CFA)
            if (r.rsp == v.marco_cfa && v.para) {
                // AlVolver.stop() de rastro_gdb.py falla al leer una clase devuelta (no tiene dirección): gdb lo
                // toma como «parar», y la flecha se para justo al volver
                para = true;
                borrar.push_back(it);
            } else if (r.rsp == v.marco_cfa) {
                Salida o; o.raw("{\"funcion\":"); o.str(v.funcion); o.raw(",\"f\":"); o.unum(v.fdie);
                o.raw(",\"rax\":"); o.hex((const u8 *)&r.rax, 8); o.raw(",\"rdx\":"); o.hex((const u8 *)&r.rdx, 8);
                user_fpregs_struct fp{}; ptrace(PTRACE_GETFPREGS, hijo, 0, &fp);
                o.raw(",\"xmm0\":"); o.hex((const u8 *)fp.xmm_space, 16); o.raw("}");
                vuelve_paso = o.s;
                borrar.push_back(it);
            }
        } else if (v.tipo == B_TEMPORAL) {
            // lo decide quien la puso
        }
    }
    for (auto it : borrar) vigilados.erase(it);
    std::set<u64> siguen; for (auto &[d, v] : vigilados) siguen.insert(d);
    for (auto it = puestos.begin(); it != puestos.end();) { if (!siguen.count(it->first)) it = puestos.erase(it); else ++it; }
    return para;
}

// ── avanzar ──────────────────────────────────────────────────────────────────────────────────────────────
enum Estado { E_PARADO, E_ACABADO, E_SENAL };
Estado estado = E_PARADO;   // el del proceso
int codigo_salida = 0, senal = 0;
bool se_para = false;   // el hilo que avanza se ha puesto a esperar o ha terminado: se acaba su turno
__ptrace_request peticion = PTRACE_CONT;   // cómo se ha dejado seguir al hilo (para seguir igual tras un aviso)
bool una_llamada = false;     // paso a paso por encima de una instrucción syscall: se para a la vuelta

// un hilo nuevo (PTRACE_O_TRACECLONE): nace parado, y así se queda hasta su turno
static void nace_hilo(pid_t t) {
    Hilo h; h.num = ++ultimo_num; h.tid = t;
    if (!parados_antes.erase(t)) { int st; waitpid(t, &st, __WALL); }
    los_hilos.push_back(h);
    varios = true;
}
// una espera de verdad, como la parada «catch syscall futex» de rastro_gdb.py: la llamada al sistema futex,
// a la entrada ($rax = -ENOSYS), con FUTEX_WAIT (0) o FUTEX_WAIT_BITSET (9); las demás (despertar a otros)
// siguen sin parar
static bool es_espera(const user_regs_struct &r) {
    return (long)r.rax == -38 && r.orig_rax == 202 && ((r.rsi & 127) == 0 || (r.rsi & 127) == 9);
}
static void apunta_espera(pid_t t, const user_regs_struct &r) {
    Hilo *h = de_tid(t);
    if (!h) return;
    h->espera = true; h->dir = r.rdi; h->val = (uint32_t)(r.rdx & 0xffffffff);
}
static void sigue(__ptrace_request como) {
    peticion = como;
    if (ptrace(como, hijo, 0, 0) < 0) {
        // el hilo ya no está (ha terminado con todo el proceso, sin que se viera aún)
        Hilo *h = de_tid(hijo);
        if (h) h->vivo = false;
        se_para = true;
    }
}
static void espera() {
    if (se_para) return;
    for (;;) {
        int st;
        pid_t w = waitpid(-1, &st, __WALL);
        if (w < 0) { estado = E_ACABADO; return; }
        Hilo *h = de_tid(w);
        if (!h) { if (WIFSTOPPED(st)) parados_antes.insert(w); continue; }
        if (WIFEXITED(st) || WIFSIGNALED(st)) {
            h->vivo = false;
            if (w == lider) {
                if (WIFEXITED(st)) { estado = E_ACABADO; codigo_salida = WEXITSTATUS(st); }
                else { estado = E_SENAL; senal = WTERMSIG(st); }
                return;
            }
            if (w == hijo) { se_para = true; return; }   // un hilo que no es main ha terminado
            continue;
        }
        if (!WIFSTOPPED(st)) continue;
        if (w != hijo) continue;   // otro hilo, parado: sigue parado
        int sg = WSTOPSIG(st);
        if (sg == SIGTRAP && (st >> 16) == PTRACE_EVENT_CLONE) {
            unsigned long nt = 0;
            ptrace(PTRACE_GETEVENTMSG, w, 0, &nt);
            nace_hilo((pid_t)nt);
            ptrace(peticion, w, 0, 0);
            continue;
        }
        if (sg == (SIGTRAP | 0x80)) {   // una llamada al sistema (PTRACE_SYSCALL, PTRACE_O_TRACESYSGOOD)
            auto r = regs_de(w);
            if (es_espera(r)) { apunta_espera(w, r); se_para = true; estado = E_PARADO; return; }
            if (una_llamada && (long)r.rax != -38) { estado = E_PARADO; return; }
            ptrace(peticion, w, 0, 0);
            continue;
        }
        if (sg == SIGTRAP) { estado = E_PARADO; return; }
        estado = E_SENAL; senal = sg; return;
    }
}
static bool vivo() { return estado == E_PARADO && !se_para; }

static u64 pc() { return regs().rip; }
static Ins ins_en(u64 d) { u8 b[16] = {0}; lee(d, b, 16); return decodifica(b); }

// una instrucción, sin puntos de parada; al llegar, lo que toque
static bool stepi() {
    u8 b[2] = {0}; lee(pc(), b, 2);
    if (b[0] == 0x0F && b[1] == 0x05) {
        // una llamada al sistema: hasta su vuelta (o hasta que se ponga a esperar)
        una_llamada = true; sigue(PTRACE_SYSCALL); espera(); una_llamada = false;
    } else { sigue(PTRACE_SINGLESTEP); espera(); }
    lee_salida();
    return vivo() && al_llegar_a(pc());
}
// seguir hasta un punto de parada; para en uno que pide parar o en la temporal (devuelve true si pide parar)
static u64 temporal = 0, temporal_rsp = 0;
static bool cont() {
    for (;;) {
        u64 p = pc();
        if (puestos.count(p) || p == temporal) { if (stepi()) return true; if (!vivo()) return false; if (pc() == temporal && regs().rsp == temporal_rsp) return false; }
        bool hay_temp = temporal && !puestos.count(temporal);
        if (hay_temp) puestos[temporal] = 0;
        pon_todos();
        sigue(PTRACE_SYSCALL);   // como PTRACE_CONT, pero parando en las llamadas al sistema (las esperas)
        espera();
        if (vivo()) {
            auto r = regs();
            if (puestos.count(r.rip - 1)) pon_rip(r.rip - 1);
        }
        quita_todos();
        if (hay_temp) puestos.erase(temporal);
        lee_salida();
        if (!vivo()) return false;
        u64 q = pc();
        bool para = vigilados.count(q) ? al_llegar_a(q) : false;
        if (para) return true;
        if (q == temporal && regs().rsp == temporal_rsp) return false;
    }
}
// pasar por encima de la llamada que empieza en pc: hasta que vuelva (o hasta una parada que pide parar)
static bool salta_llamada(u64 p, int largo) {
    auto r = regs();
    u64 vt = temporal, vr = temporal_rsp;
    temporal = p + largo; temporal_rsp = r.rsp;
    // la instrucción call en sí, paso a paso: así se ve la llegada a la función (Entrada, vigía…)
    bool para = stepi();
    if (!para && vivo()) para = cont();
    temporal = vt; temporal_rsp = vr;
    return para;
}

// ¿es del programa la dirección (con sesgo)? Su fila es de un archivo del programa
// ¿es del programa la dirección (con sesgo)? Su fila es de un archivo del programa, y no es una comparación «= default»
static bool del_programa(u64 pc_real) {
    if (donde(pc_real - sesgo).linea <= 0) return false;
    const Funcion *f = funcion_en(pc_real - sesgo);
    return !(f && f->por_defecto);
}

// el «next» de gdb: hasta el principio de otra línea del mismo marco o de uno de fuera
static bool VER = false;   // TJ_VER en el entorno: cuenta cada paso por stderr
static void ver(const char *que, u64 p) {
    if (!VER) return;
    const Funcion *f = funcion_en(p - sesgo);
    std::fprintf(stderr, "%s %#lx %s l%d\n", que, (unsigned long)(p - sesgo), f ? f->nombre.c_str() : "-", linea_de(sal_de(p - sesgo)));
}
static bool next() {
    // el «next» de gdb: se pasa por encima de las llamadas; se para al llegar al principio de una fila de otra
    // línea (otro archivo u otro número); al volver a quien llamó, su línea es la de la instrucción call
    u64 clave = donde(pc() - sesgo).clave;
    for (int vueltas = 0; vivo() && vueltas < 5000000; vueltas++) {
        u64 p = pc();
        Ins in = ins_en(p);
        if (in.largo && in.llamada) { if (salta_llamada(p, in.largo)) { ver("para-en-llamada", pc()); return true; } }
        else if (stepi()) { ver("para", pc()); return true; }
        if (!vivo()) return false;
        u64 q = pc();
        ver(in.vuelve ? "vuelve" : "paso", q);
        Donde t = donde(q - sesgo);
        if (!t.hay) return false;                      // código sin líneas (la biblioteca, el final de main)
        if (in.vuelve) clave = donde(q - 1 - sesgo).clave;
        u64 c = t.clave;
        if (c == clave) continue;
        if (t.inicio) {
            if (t.stmt) return false;                  // el principio de otra línea
            continue;                                  // una fila que no es sentencia: se sigue sin cambiar de línea
        }
        clave = c;                                     // a mitad de otra línea: se sigue, ya en ella
    }
    return false;
}

// ── la pila: los marcos (por la cadena de rbp) ───────────────────────────────────────────────────────────
// En el prólogo de una función (endbr64; push %rbp; mov %rsp,%rbp) el marco aún no está hecho: la vuelta
// se lee de rsp. Vale también para las funciones de las bibliotecas, solo en su primera instrucción.
struct Prologo { bool en = false; u64 vuelta = 0, marco = 0, rsp_tras = 0; };
static Prologo prologo(u64 pc_, u64 rsp) {
    Prologo w;
    const Funcion *f = funcion_en(pc_ - sesgo);
    const Simbolo *sy = f ? nullptr : simbolo_en(pc_ - sesgo);
    u64 ini = f ? f->desde + sesgo : sy ? sy->dir + sesgo : 0;
    if (!ini) { Dl_info info{}; if (dladdr((void *)pc_, &info) && info.dli_saddr) ini = (u64)info.dli_saddr; }
    if (!ini || pc_ < ini) return w;
    u8 b[8] = {0}; lee(ini, b, 8);
    u64 a = ini;
    if (b[0] == 0xF3 && b[1] == 0x0F && b[2] == 0x1E && b[3] == 0xFA) a += 4;
    u8 c[4] = {0}; lee(a, c, 4);
    u64 tras_push = c[0] == 0x55 ? a + 1 : a;
    u64 tras_mov = c[0] == 0x55 && c[1] == 0x48 && c[2] == 0x89 && c[3] == 0xE5 ? a + 4 : 0;
    if (pc_ <= a) { w.en = true; w.vuelta = palabra(rsp); w.marco = rsp - 8; w.rsp_tras = rsp + 8; }   // antes de push %rbp
    else if (tras_mov && pc_ >= tras_push && pc_ < tras_mov) { w.en = true; w.vuelta = palabra(rsp + 8); w.marco = rsp; w.rsp_tras = rsp + 16; }
    return w;
}
// ¿Hay una instrucción call justo antes de esta dirección? (call rel32, call *reg, call *[reg+d], call *[rip+d])
static bool tras_llamada(u64 ret) {
    u8 b[8] = {0}; lee(ret - 7, b, 7);   // b[7 - k] es el byte en ret - k
    auto en = [&](int k) { return b[7 - k]; };
    if (en(5) == 0xE8) return true;
    if (en(2) == 0xFF && (en(1) & 0xF8) == 0xD0) return true;
    if (en(3) == 0xFF && (en(2) & 0xF8) == 0x50) return true;
    if (en(3) == 0x41 && en(2) == 0xFF && (en(1) & 0xF8) == 0xD0) return true;
    if (en(6) == 0xFF && (en(5) == 0x15 || (en(5) & 0xF8) == 0x90)) return true;
    return false;
}
// Cuánto hay entre el rbp de una función del programa y su rsp en el cuerpo: endbr64; push rbp; mov rbp,rsp;
// push de registros; sub rsp,N. Sin ese prólogo, -1.
static long hueco_desde(u64 ini) {
    u8 b[40] = {0}; lee(ini, b, sizeof b);
    size_t i = 0;
    if (b[0] == 0xF3 && b[1] == 0x0F && b[2] == 0x1E && b[3] == 0xFA) i = 4;
    if (b[i] != 0x55 || b[i + 1] != 0x48 || b[i + 2] != 0x89 || b[i + 3] != 0xE5) return -1;
    i += 4;
    long h = 0;
    while (i + 1 < sizeof b) {
        if (b[i] >= 0x50 && b[i] <= 0x57) { h += 8; i += 1; }
        else if (b[i] == 0x41 && b[i + 1] >= 0x50 && b[i + 1] <= 0x57) { h += 8; i += 2; }
        else break;
    }
    if (i + 3 < sizeof b && b[i] == 0x48 && b[i + 1] == 0x83 && b[i + 2] == 0xEC) h += b[i + 3];
    else if (i + 6 < sizeof b && b[i] == 0x48 && b[i + 1] == 0x81 && b[i + 2] == 0xEC) { int32_t n; std::memcpy(&n, b + i + 3, 4); h += n; }
    return h;
}
static long hueco_del_cuerpo(const Funcion *f) { return hueco_desde(f->desde + sesgo); }
static bool en_imagen(u64 p) { return p >= sesgo && p < sesgo + imagen_fin; }
// Parado dentro de una biblioteca (un hilo que espera en un futex): la primera vuelta al ejecutable que hay
// en la pila, comprobada con el prólogo de su función (como los «finish» de gdb hasta salir de ella)
static bool vuelta_al_ejecutable(u64 rsp, u64 &vuelta, u64 &donde_) {
    for (u64 a = rsp; a < rsp + (1 << 16); a += 8) {
        u64 v = palabra(a);
        if (!en_imagen(v) || !tras_llamada(v)) continue;
        if (const Simbolo *sy = simbolo_en(v - 1 - sesgo)) {
            long h = hueco_desde(sy->dir + sesgo);
            if (h >= 0) { u64 m = a + 8 + (u64)h; if (palabra(m) <= m || !tras_llamada(palabra(m + 8))) continue; }
        }
        vuelta = v; donde_ = a;
        return true;
    }
    return false;
}

// ¿Pide memoria la maquinaria de std::thread / std::jthread (el estado con lo que ejecutará el hilo)? Como
// de_un_hilo() de rastro_gdb.py: los marcos, del más nuevo al más viejo, hasta uno del programa. Desde la
// parada en rastro_evento: la vuelta a quien llamó a operator new, y de ahí por la cadena de rbp.
bool usa_hilos = false;                   // ¿hay std::thread, std::jthread o stop_source en el ejecutable?
std::map<u64, int> que_marco TJ_ANTES;    // dirección de vuelta → 1: del programa; 2: de los hilos; 0: otra
static int marco_de(u64 v) {
    auto it = que_marco.find(v);
    if (it != que_marco.end()) return it->second;
    int q = 0;
    if (en_imagen(v) && del_programa(v - 1)) q = 1;
    else {
        std::string n;
        if (en_imagen(v)) { if (const Simbolo *sy = simbolo_en(v - 1 - sesgo)) n = desenreda(sy->nombre); }
        else { Dl_info info{}; if (dladdr((void *)(v - 1), &info) && info.dli_sname) n = desenreda(info.dli_sname); }
        for (const char *x : {"std::thread::", "std::jthread::", "std::stop_source", "std::__stop"}) if (n.find(x) != std::string::npos) q = 2;
    }
    que_marco[v] = q;
    return q;
}
static bool de_un_hilo(const user_regs_struct &r) {
    if (!usa_hilos) return false;
    std::vector<u64> vs;
    for (u64 a = r.rsp; a < r.rsp + 512; a += 8) {
        u64 v = palabra(a);
        if (!tras_llamada(v)) continue;
        if (en_imagen(v)) {
            const Simbolo *sy = simbolo_en(v - 1 - sesgo);
            std::string n = sy ? sy->nombre : "";
            if (n == "rastro_evento" || n.find("tj_pide") != std::string::npos || n == "_Znwm" || n == "_Znam") continue;   // los del trujamán
        }
        vs.push_back(v);
        break;
    }
    u64 rbp = r.rbp;
    for (int k = 0; k < 24 && rbp; k++) {
        u64 v = palabra(rbp + 8), s = palabra(rbp);
        if (!v) break;
        vs.push_back(v);
        if (s <= rbp) break;
        rbp = s;
    }
    for (size_t k = 0; k < vs.size() && k < 24; k++) {
        int q = marco_de(vs[k]);
        if (q == 1) return false;
        if (q == 2) return true;
    }
    return false;
}
// Parado dentro de una biblioteca que no guarda rbp (abort, tras un free doble): la función del programa que
// la llamó es la de la primera dirección de vuelta a ella que hay en la pila, y su rbp sale de su prólogo
// (como la encuentra gdb con la información de desenrollar de la biblioteca)
static bool desde_biblioteca(u64 rsp, u64 &pc_, u64 &rbp) {
    for (u64 a = rsp; a < rsp + (1 << 16); a += 8) {
        u64 v = palabra(a);
        if (!del_programa(v) || !tras_llamada(v)) continue;
        const Funcion *f = funcion_en(v - sesgo);
        if (!f) continue;
        long h = hueco_del_cuerpo(f);
        if (h < 0) continue;
        u64 m = a + 8 + (u64)h;
        u64 sig = palabra(m), vu = palabra(m + 8);
        if (sig <= m || !tras_llamada(vu)) continue;
        pc_ = v; rbp = m;
        return true;
    }
    return false;
}
static std::vector<Marco> marcos() {
    std::vector<Marco> out;
    auto r = regs();
    u64 pc_ = r.rip, rbp = r.rbp;
    bool primero = true;
    for (int k = 0; k < 64 && rbp; k++) {
        const Funcion *f = funcion_en(pc_ - sesgo);
        if (primero) {
            Prologo w = prologo(pc_, r.rsp);
            if (w.en) {
                int l = f ? donde(pc_ - sesgo).linea : 0;
                if (l > 0) { out.push_back({f, pc_, w.marco, w.marco + 16, l}); if (f->nombre == "main") break; }
                pc_ = w.vuelta; primero = false;
                continue;
            }
            if (!f && desde_biblioteca(r.rsp, pc_, rbp)) { primero = false; continue; }
        }
        int l = f ? donde((primero ? pc_ : pc_ - 1) - sesgo).linea : 0;
        if (l > 0) {
            out.push_back({f, pc_, rbp, rbp + 16, l});
            if (f->nombre == "main") break;
        }
        u64 vuelta = palabra(rbp + 8);
        u64 sig = palabra(rbp);
        if (sig <= rbp) break;
        pc_ = vuelta; rbp = sig; primero = false;
    }
    return out;
}

// ── la memoria de cada paso: lo que ha cambiado desde el anterior ───────────────────────────────────────
// los textos de .rodata a los que apunta algo (un const char*, una string_view de un literal): solo esos
// trozos viajan, no la sección entera
std::set<u64> a_rodata TJ_ANTES;
static u64 fin_constante(u64 w);
static void apunta_a_rodata(const Bytes &b);
std::map<u64, Bytes> textos TJ_ANTES;   // lo leído de cada una, al verla por primera vez
// cada texto, hasta su 0 (como mucho 400 bytes, y al menos 32: un source_location son punteros y números)
static Bytes trozo_constante(u64 d) {
    Bytes b = lee(d, 400);
    if (b.empty()) b = lee(d, std::min<u64>(400, fin_constante(d) - d));
    size_t k = 0; while (k < b.size() && b[k]) k++;
    if (k < b.size()) k++;
    b.resize(std::min(b.size(), std::max<size_t>(k, 32)));
    return b;
}
static void lee_textos() {
    // lo que señalan los 32 primeros bytes de cada uno también viaja (un nivel)
    for (int vuelta = 0; vuelta < 2; vuelta++) {
        std::vector<u64> nuevas;
        for (u64 d : a_rodata) if (!textos.count(d)) nuevas.push_back(d);
        for (u64 d : nuevas) {
            Bytes b = trozo_constante(d);
            textos[d] = b;
            if (vuelta == 0) { b.resize(std::min<size_t>(32, b.size())); apunta_a_rodata(b); }
        }
    }
}
// .rodata y .data.rel.ro (lo constante que lleva punteros, como el de un source_location)
// y lo de las bibliotecas (su código, sus tablas): una variable sin iniciar puede señalar ahí, y gdb lo lee
std::vector<std::pair<u64, u64>> bibliotecas TJ_ANTES;   // [desde, hasta) de cada segmento cargado
static bool constante(u64 w) {
    for (const char *n : {".rodata", ".data.rel.ro", ".data"}) { auto &s = secciones[n]; if (s.n && w >= s.addr + sesgo && w < s.addr + sesgo + s.n) return true; }
    for (auto [a, b] : bibliotecas) if (w >= a && w < b) return true;
    return false;
}
static u64 fin_constante(u64 w) {
    for (const char *n : {".rodata", ".data.rel.ro", ".data"}) { auto &s = secciones[n]; if (s.n && w >= s.addr + sesgo && w < s.addr + sesgo + s.n) return s.addr + sesgo + s.n; }
    for (auto [a, b] : bibliotecas) if (w >= a && w < b) return b;
    return w;
}
static void apunta_a_rodata(const Bytes &b) {
    for (size_t i = 0; i + 8 <= b.size(); i += 8) {
        u64 w; std::memcpy(&w, b.data() + i, 8);
        if (constante(w)) a_rodata.insert(w);
    }
}
// lo que sabe ya el laboratorio de la memoria (lo mismo que su Memoria de trujaman.mjs: lo no enviado es 0)
std::unordered_map<u64, std::array<u8, 4096>> sombra TJ_ANTES;
static void memoria(Salida &o, const std::vector<std::pair<u64, size_t>> &trozos) {
    o.raw("[");
    bool primero = true;
    for (auto [d, n] : trozos) {
        Bytes b = lee(d, n);
        if (b.empty()) continue;
        // de 64 en 64 bytes (alineados), solo lo que cambia respecto a lo que ya se ha enviado
        for (u64 a = d & ~63ull; a < d + b.size(); a += 64) {
            u64 x0 = std::max(a, d), x1 = std::min(a + 64, d + (u64)b.size());
            bool cambia = false;
            for (u64 x = x0; x < x1; x++) {
                auto &pg = sombra[x >> 12];
                if (pg[x & 4095] != b[x - d]) { cambia = true; pg[x & 4095] = b[x - d]; }
            }
            if (!cambia) continue;
            if (!primero) o.raw(","); primero = false;
            o.raw("["); o.unum(x0); o.raw(","); o.hex(b.data() + (x0 - d), x1 - x0); o.raw("]");
        }
    }
    o.raw("]");
}

// ── los pasos ────────────────────────────────────────────────────────────────────────────────────────────
Salida pasos TJ_ANTES;
int npasos = 0;
std::vector<u64> ultima_pila TJ_ANTES;   // las funciones (sus DIE) de la pila del último paso
static void escribe_pila(Salida &o, const std::vector<Marco> &ms) {
    o.raw("[");
    for (size_t i = 0; i < ms.size(); i++) {
        if (i) o.raw(",");
        o.raw("{\"f\":"); o.unum(ms[i].f->die); o.raw(",\"pc\":"); o.unum(ms[i].pc - sesgo); o.raw(",\"rbp\":"); o.unum(ms[i].rbp);
        o.raw(",\"linea\":"); o.num(ms[i].linea); o.raw("}");
    }
    o.raw("]");
}
// la pila de un hilo, desde 128 bytes por debajo de rsp (una función que no llama a nadie guarda ahí sus
// variables: la zona roja) hasta su primer marco del programa (el de main, o el de la función del hilo)
static void trozo_de_pila(std::vector<std::pair<u64, size_t>> &trozos, u64 rsp, const std::vector<Marco> &ms) {
    u64 tope = ms.back().cfa + 16;
    u64 abajo_pila = (rsp - 128) & ~63ull;
    if (tope > rsp && tope - rsp < (8u << 20)) trozos.push_back({abajo_pila, (size_t)(tope - abajo_pila)});
}
static void textos_de_pila(u64 rsp, const std::vector<Marco> &ms) {
    u64 abajo = rsp - 128;
    for (auto &m : ms) { if (m.cfa > abajo && m.cfa - abajo < (1u << 20)) apunta_a_rodata(lee(abajo, m.cfa - abajo)); abajo = m.cfa; }
}
// ¿Puede avanzar el hilo? Si espera, cuando la palabra que espera ha cambiado (puede() de rastro_gdb.py)
static bool puede(const Hilo &h) {
    if (!h.espera) return true;
    uint32_t x = 0; lee(h.dir, &x, 4);
    return x != h.val;
}
// lo que espera un hilo parado, dicho para el lector: que acabe otro hilo (un join: la palabra está en su
// struct pthread, la que señala su fs) o un cerrojo (pthread_mutex_t: el hilo del sistema que lo tiene, en +8)
static std::string que_espera(const Hilo &h) {
    for (auto &t : los_hilos) {
        if (!t.vivo || t.num == h.num) continue;
        u64 p = regs_de(t.tid).fs_base;
        if (h.dir >= p && h.dir - p < 4096) return "{\"tipo\":\"hilo\",\"de\":" + std::to_string(t.num) + "}";
    }
    uint32_t dueno = 0; lee(h.dir + 8, &dueno, 4);
    int de = 0;
    for (auto &t : los_hilos) if (t.vivo && (uint32_t)t.tid == dueno) de = t.num;
    return "{\"tipo\":\"cerrojo\",\"dir\":" + std::to_string(h.dir) + ",\"de\":" + std::to_string(de) + "}";
}
static void guarda(int actual = 1) {
    auto ms = marcos();
    if (ms.empty()) return;
    ultima_pila.clear();
    for (auto &m : ms) ultima_pila.push_back(m.f->die);
    lee_salida();
    auto r = regs();
    // como el FinishBreakpoint de gdb (out_of_scope): si el marco de la función ya no está en la pila
    // (una excepción lo ha deshecho sin pasar por su ret), lo que se esperaba a su vuelta ya no llegará
    // Y como gdb busca ese marco en la pila del hilo que se acaba de parar, la vuelta de una función de otro
    // hilo se pierde en cuanto avanza un hilo distinto
    for (auto it = vigilados.begin(); it != vigilados.end();) {
        auto &v = it->second;
        if (v.tipo == B_VUELTA && (r.rsp > v.marco_cfa - 16 || (v.tid && v.tid != hijo))) it = vigilados.erase(it); else ++it;
    }
    { std::set<u64> siguen; for (auto &[d, v] : vigilados) siguen.insert(d);
      for (auto it = puestos.begin(); it != puestos.end();) { if (!siguen.count(it->first)) it = puestos.erase(it); else ++it; } }
    Salida o;
    o.raw(npasos ? ",{" : "{");
    o.raw("\"linea\":"); o.num(ms[0].linea);
    o.raw(",\"rsp\":"); o.unum(r.rsp);
    o.raw(",\"pila\":"); escribe_pila(o, ms);
    // los demás hilos, por orden de nacimiento: su pila (vacía si aún no han llegado al programa) y qué esperan
    struct Otro { const Hilo *h; u64 rsp; std::vector<Marco> ms; };
    std::vector<Otro> otros;
    if (varios) {
        o.raw(",\"hilo\":"); o.num(actual);
        if (Hilo *yo = de_num(actual); yo && yo->espera) { o.raw(",\"espera\":"); o.raw(que_espera(*yo)); }
        pid_t mio = hijo;
        for (auto &h : los_hilos) {
            if (!h.vivo || h.num == actual) continue;
            Otro x{&h, 0, {}};
            if (!h.nuevo) { hijo = h.tid; x.ms = marcos(); x.rsp = regs().rsp; }
            otros.push_back(std::move(x));
        }
        hijo = mio;
        o.raw(",\"hilos\":[");
        for (size_t i = 0; i < otros.size(); i++) {
            auto &x = otros[i];
            if (i) o.raw(",");
            o.raw("{\"hilo\":"); o.num(x.h->num); o.raw(",\"rsp\":"); o.unum(x.rsp); o.raw(",\"pila\":"); escribe_pila(o, x.ms);
            if (x.h->espera) { o.raw(",\"espera\":"); o.raw(que_espera(*x.h)); }
            if (x.h->nuevo) o.raw(",\"nuevo\":true");
            o.raw("}");
        }
        // los hilos vivos: su número, el del sistema y su pthread_t (lo que señala su fs), para leer quién tiene
        // un cerrojo y a quién lleva un std::thread
        o.raw("],\"vivos\":[");
        bool pv = true;
        for (auto &h : los_hilos) {
            if (!h.vivo) continue;
            if (!pv) o.raw(","); pv = false;
            o.raw("["); o.num(h.num); o.raw(","); o.num(h.tid); o.raw(","); o.unum(regs_de(h.tid).fs_base); o.raw("]");
        }
        o.raw("]");
    }
    o.raw(",\"entradas\":[");
    for (size_t i = 0; i < entradas_paso.size(); i++) { if (i) o.raw(","); o.unum(entradas_paso[i]); }
    entradas_paso.clear();
    o.raw("],\"eventos\":[");
    for (size_t i = 0; i < eventos.size(); i++) { if (i) o.raw(","); o.raw(eventos[i]); }
    eventos.clear();
    o.raw("],\"monton\":[");
    bool pm = true;
    for (u64 d : orden_monton) {
        auto &x = monton[d];
        if (!pm) o.raw(","); pm = false;
        o.raw("["); o.unum(d); o.raw(","); o.unum(x.first); o.raw(","); o.raw(x.second ? "1" : "0"); o.raw("]");
    }
    o.raw("]");
    if (!vuelve_paso.empty()) { o.raw(",\"vuelve\":"); o.raw(vuelve_paso); vuelve_paso.clear(); }
    o.raw(",\"escribe\":"); o.str(escrito_total.substr(escrito_visto)); escrito_visto = escrito_total.size();
    if (total_entrada > 0) { o.raw(",\"quedan\":"); o.num(quedan_entrada()); }
    // la memoria: la pila (desde rsp hasta el marco de main), los bloques vivos del montón y los datos
    std::vector<std::pair<u64, size_t>> trozos;
    trozo_de_pila(trozos, r.rsp, ms);
    for (auto &x : otros) if (!x.ms.empty()) trozo_de_pila(trozos, x.rsp, x.ms);
    for (u64 d : orden_monton) if (monton[d].second) trozos.push_back({d, (size_t)std::min<u64>(monton[d].first, 16384)});
    for (auto [d, n] : ocultos) trozos.push_back({d, (size_t)std::min<u64>(n, 16384)});
    // también los liberados: malloc escribe en ellos (sus listas), y gdb lee eso si algo los sigue señalando
    for (u64 d : orden_monton) if (!monton[d].second) trozos.push_back({d, (size_t)std::min<u64>(monton[d].first, 4096)});
    for (auto [d, n] : globales) trozos.push_back({d + sesgo, n});
    o.raw(",\"memoria\":"); memoria(o, trozos);
    // los textos de .rodata que señalan las variables: se miran los marcos del programa (no los de la
    // biblioteca, que llevan tablas suyas), los bloques vivos y las globales
    {
        textos_de_pila(r.rsp, ms);
        for (auto &x : otros) if (!x.ms.empty()) textos_de_pila(x.rsp, x.ms);
        for (u64 d : orden_monton) if (monton[d].second) apunta_a_rodata(lee(d, (size_t)std::min<u64>(monton[d].first, 16384)));
        for (auto [d, n] : ocultos) apunta_a_rodata(lee(d, (size_t)std::min<u64>(n, 16384)));
        for (auto [d, n] : globales) apunta_a_rodata(lee(d + sesgo, n));
        lee_textos();
    }
    o.raw("}");
    pasos.raw(o.s);
    npasos++;
}

// AlVolver: al entrar en una función del programa (salvo main), se apunta para saber qué devuelve
static void al_entrar() {
    auto r = regs();
    const Funcion *f = funcion_en(r.rip - sesgo);
    if (!f || f->nombre == "main" || r.rip - sesgo != f->entrada) return;
    Vigilado v; v.tipo = B_VUELTA; v.marco_cfa = r.rbp + 16; v.funcion = f->nombre; v.fdie = f->die; v.para = f->vuelve_objeto; v.tid = hijo;
    u64 vuelta = palabra(r.rbp + 8);
    vigilados.emplace(vuelta, v);
    puestos[vuelta] = 0;
}

static bool en_programa() { return del_programa(pc()); }

// «finish»: hasta que la función de ahora vuelva a quien la llamó
static bool finish() {
    auto r = regs();
    Prologo w = prologo(r.rip, r.rsp);
    u64 vuelta = w.en ? w.vuelta : palabra(r.rbp + 8), rsp_tras = w.en ? w.rsp_tras : r.rbp + 16;
    if (!en_imagen(r.rip)) {
        // en una biblioteca (un hilo que vuelve de una espera): hasta volver al ejecutable
        u64 v, a;
        if (!vuelta_al_ejecutable(r.rsp, v, a)) return cont();
        vuelta = v; rsp_tras = a + 8;
    }
    u64 vt = temporal, vr = temporal_rsp;
    temporal = vuelta; temporal_rsp = rsp_tras;
    bool para = cont();
    temporal = vt; temporal_rsp = vr;
    return para;
}

// Dentro de código en línea de la biblioteca, pasado su principio: gdb enseña ese marco en línea (no es del
// programa), y su «finish» va hasta salir de él. En su primera instrucción, gdb aún enseña a quien lo llama.
static const EnLinea *dentro_en_linea(u64 p) {
    const EnLinea *e = en_linea_de(p - sesgo);
    return e && p - sesgo != e->entrada ? e : nullptr;
}
static bool finish_en_linea(const EnLinea *e) {
    u64 die = e->die;
    for (int vueltas = 0; vivo() && vueltas < 5000000; vueltas++) {
        u64 p = pc();
        Ins in = ins_en(p);
        if (in.largo && in.llamada) { if (salta_llamada(p, in.largo)) return true; }
        else if (stepi()) return true;
        if (!vivo()) return false;
        const EnLinea *a = en_linea_de(pc() - sesgo);
        if (!a || a->die != die) return false;
    }
    return false;
}

static bool sin_entrar(const Funcion &f) { return f.nombre == "main" || !f.entra || SIN_ENTRAR.count(f.nombre.substr(0, f.nombre.find('('))) || SIN_ENTRAR.count(f.nombre); }
static bool en_entrada(u64 p) { for (auto &f : funciones) if (f.entrada + sesgo == p && !sin_entrar(f)) return true; return false; }

// Una línea del hilo que avanza: next (N_NEXT), seguir tras una espera (N_SIGUE) o llegar al programa (N_EMPIEZA)
enum { N_NEXT, N_SIGUE, N_EMPIEZA };
static void un_paso(int modo = N_NEXT) {
    if (modo == N_EMPIEZA) cont();
    else if (modo == N_NEXT) next();
    int vueltas = 0;
    while (vivo() && (!en_programa() || dentro_en_linea(pc()))) {
        if (marcos().empty()) { cont(); break; }
        if (const EnLinea *e = en_programa() ? dentro_en_linea(pc()) : nullptr) finish_en_linea(e);
        else finish();
        vueltas++;
        if (vivo() && donde(pc() - sesgo).linea > 0 && !dentro_en_linea(pc())) {
            u64 p = pc();
            if (en_entrada(p)) break;
            // la vuelta cae justo al principio de otra línea (al principio de código en línea, gdb no da la
            // dirección de la línea: no cuenta)
            if (Donde w = donde(p - sesgo); w.inicio && !w.en_linea) break;
            next();
        }
        if (vueltas > 200) break;
    }
}

// ── poner en marcha ──────────────────────────────────────────────────────────────────────────────────────
// re.sub(r"<.*>", "", t) de rastro_gdb.py: del primer «<» al último «>»; sin «>» detrás, nada
static std::string sin_angulos(const std::string &t) {
    auto lt = t.find('<'), gt = t.rfind('>');
    if (lt == std::string::npos || gt == std::string::npos || gt < lt) return t;
    return t.substr(0, lt) + t.substr(gt + 1);
}
static std::string base_clase(const std::string &clase) {
    std::string b = sin_angulos(clase);
    auto k = b.rfind("::"); return k == std::string::npos ? b : b.substr(k + 2);
}
// «std::vector<int, A>::~vector()» → («std::vector<int, A>», «~vector»)
static std::pair<std::string, std::string> partes_de(std::string n) {
    auto par = n.find('('); if (par != std::string::npos && n[0] != '(') n = n.substr(0, par);
    int nivel = 0; long corte = -1;
    for (size_t i = 0; i < n.size(); i++) { if (n[i] == '<') nivel++; else if (n[i] == '>') nivel--; else if (!nivel && n.compare(i, 2, "::") == 0) corte = (long)i; }
    return corte >= 0 ? std::make_pair(n.substr(0, corte), n.substr(corte + 2)) : std::make_pair(std::string(), n);
}
static std::string especial_de(const std::string &n) {
    // «Sala::Sala(Sala const&)» → copia; «Sala::Sala(Sala&&)» → movimiento
    auto par = n.find('('); if (par == std::string::npos) return "";
    auto [clase, metodo] = partes_de(n);
    std::string b = base_clase(clase);
    std::string m = sin_angulos(metodo);
    if (m != b && m != "operator=") return "";
    std::string arg = n.substr(par + 1); arg = arg.substr(0, arg.rfind(')'));
    std::string sin; for (char c : arg) if (c != ' ') sin += c;
    std::string bb = b;
    auto acaba = [&](const std::string &x, const std::string &suf) { return x.size() >= suf.size() && x.compare(x.size() - suf.size(), suf.size(), suf) == 0; };
    if (acaba(sin, bb + "&&") && (sin == bb + "&&" || acaba(sin, "::" + bb + "&&"))) return "movimiento";
    if ((acaba(sin, bb + "const&") && (sin == bb + "const&" || acaba(sin, "::" + bb + "const&"))) || sin == "const" + bb + "&") return "copia";
    return "";
}
// el nombre de la función a la que salta una llamada directa (en el ejecutable o, por la PLT, en una biblioteca)
static std::string destino(u64 d) {
    const Simbolo *s = simbolo_en(d - sesgo);
    if (s && s->dir == d - sesgo) return desenreda(s->nombre);
    // una entrada de la PLT: endbr64; bnd jmp *[rip+x] → la dirección ya resuelta (BIND_NOW)
    u8 b[16]; lee(d, b, 16);
    size_t i = 0;
    if (b[0] == 0xF3 && b[1] == 0x0F && b[2] == 0x1E && b[3] == 0xFA) i = 4;
    if (b[i] == 0xF2) i++;
    if (b[i] == 0xFF && b[i + 1] == 0x25) {
        int32_t disp; std::memcpy(&disp, b + i + 2, 4);
        u64 slot = d + i + 6 + disp;
        u64 fin_ = palabra(slot);
        Dl_info info{};
        if (dladdr((void *)fin_, &info) && info.dli_sname && (u64)info.dli_saddr == fin_) return desenreda(info.dli_sname);
    }
    return "";
}
static void vigila_vidas() {
    std::set<u64> ya;
    for (auto &f : funciones) {
        if (!f.entra) continue;   // como gdb: solo en las funciones de funciones_del_programa
        for (u64 p = f.desde; p < f.hasta;) {
            Ins in = ins_en(p + sesgo);
            if (!in.largo) break;
            if (in.llamada && in.directa) {
                u64 dst = p + sesgo + in.largo + in.rel;
                std::string nombre = destino(dst);
                auto [clase, metodo] = partes_de(nombre);
                std::string b = base_clase(clase);
                std::string m = sin_angulos(metodo);
                std::string que = !m.empty() && m[0] == '~' ? "muere" : (!b.empty() && m == b) ? "nace" : "";
                if (!que.empty() && b != "allocator" && b != "new_allocator" && b != "basic_format_string" && b != "initializer_list" && !ya.count(p)) {
                    ya.insert(p);
                    Vigilado a; a.tipo = B_ANTES; a.que = que; a.clase = clase; a.vuelta = p + sesgo + in.largo; a.especial = que == "nace" ? especial_de(nombre) : "";
                    vigilados.emplace(p + sesgo, a); puestos[p + sesgo] = 0;
                    Vigilado dsp; dsp.tipo = B_DESPUES;
                    vigilados.emplace(p + sesgo + in.largo, dsp); puestos[p + sesgo + in.largo] = 0;
                }
            }
            p += in.largo;
        }
    }
}

// la primera línea de la entrada, leída antes de partirse en dos sin pedir memoria: el montón del programa
// tiene que empezar como empezaría sin el trujamán (si no, malloc reparte otros huecos)
char linea_config[8192];
static void lee_linea_config() {
    size_t k = 0; char c;
    while (k + 1 < sizeof linea_config && read(0, &c, 1) == 1 && c != '\n') linea_config[k++] = c;
    linea_config[k] = 0;
}
static void lee_config() {
    // «#trujaman archivos=a.cpp:0;b.h:3 sin_entrar=x;y max=1500 default=12;40 clases=Color;Sala»
    std::string l = linea_config;
    if (l.rfind("#trujaman", 0) != 0) return;
    size_t i = 9;
    while (i < l.size()) {
        while (i < l.size() && l[i] == ' ') i++;
        size_t j = l.find(' ', i); if (j == std::string::npos) j = l.size();
        std::string kv = l.substr(i, j - i); i = j;
        auto eq = kv.find('='); if (eq == std::string::npos) continue;
        std::string k = kv.substr(0, eq), v = kv.substr(eq + 1);
        std::vector<std::string> xs; size_t a = 0;
        while (a <= v.size()) { size_t b = v.find(';', a); if (b == std::string::npos) b = v.size(); if (b > a) xs.push_back(v.substr(a, b - a)); a = b + 1; }
        if (k == "archivos") for (auto &x : xs) { auto dp = x.rfind(':'); ARCHIVOS[x.substr(0, dp)] = std::atoi(x.c_str() + dp + 1); }
        else if (k == "sin_entrar") SIN_ENTRAR.insert(xs.begin(), xs.end());
        else if (k == "default") POR_DEFECTO.insert(xs.begin(), xs.end());
        else if (k == "clases") CLASES.insert(xs.begin(), xs.end());
        else if (k == "max") MAX = std::atoi(v.c_str());
    }
}

// los DIE que necesita el laboratorio: las funciones del programa, con todo lo de dentro, y los tipos que usan
static void escribe_dies(Salida &o) {
    std::set<u64> quiero, hechos;
    std::vector<u64> cola;
    // quiero: lo que se escribe; hechos: lo que ya se ha mirado por dentro (un padre se escribe sin mirarlo)
    auto pide = [&](u64 off) { if (off && !hechos.count(off) && dies.count(off)) { hechos.insert(off); quiero.insert(off); cola.push_back(off); } };
    for (auto &f : funciones) {
        pide(f.die);
        const Die *o_ = origen(die(f.die)); if (o_) pide(o_->off);
    }
    // las variables globales del programa (fuera de las funciones, en sus archivos): viven todo el programa
    std::set<u64> de_programa(unidades.begin(), unidades.end());
    for (auto &[off, d] : dies) {
        if (d.tag != DW_TAG_variable) continue;
        auto *loc = d.a(DW_AT_location);
        if (!loc || loc->v.clase != V_BLOQUE || loc->v.bloque.size() != 9 || loc->v.bloque[0] != 0x03) continue;   // DW_OP_addr
        u64 cu = d.padre; bool fuera = true;
        while (cu && dies.count(cu) && dies[cu].tag != DW_TAG_compile_unit) { if (dies[cu].tag != DW_TAG_namespace) fuera = false; cu = dies[cu].padre; }
        if (!fuera || !de_programa.count(cu)) continue;
        const Die *o_ = d.ref(DW_AT_specification) ? die(d.ref(DW_AT_specification)) : &d;
        const Tabla *tc = nullptr;
        for (auto &t : tablas) if (t.cu == cu) tc = &t;
        uint32_t archivo = d.a(0x3a) ? (uint32_t)d.num(0x3a) : o_ && o_->a(0x3a) ? (uint32_t)o_->num(0x3a) : 0;
        if (!tc || desplazamiento(tc, archivo) < 0) continue;
        pide(off);
        if (o_ && o_ != &d) pide(o_->off);
    }
    while (!cola.empty()) {
        u64 off = cola.back(); cola.pop_back();
        const Die &d = dies[off];
        for (auto &x : d.atr) if (x.v.clase == V_REF && x.at != DW_AT_sibling) pide(x.v.u);
        // los padres (para el nombre con su espacio de nombres o su clase), sin sus hijos
        for (u64 p = d.padre; p && dies[p].tag != DW_TAG_compile_unit; p = dies[p].padre) { if (!quiero.count(p)) { quiero.insert(p); } }
        bool tipo_compuesto = d.tag == DW_TAG_structure_type || d.tag == DW_TAG_class_type || d.tag == DW_TAG_union_type || d.tag == DW_TAG_enumeration_type;
        bool funcion = d.tag == DW_TAG_subprogram && d.a(DW_AT_low_pc);
        bool bloque = d.tag == DW_TAG_lexical_block || d.tag == DW_TAG_subrange_type || d.tag == DW_TAG_variant_part || d.tag == DW_TAG_variant;
        if (tipo_compuesto || funcion || bloque || d.tag == DW_TAG_array_type)
            for (u64 h : d.hijos) {
                const Die &x = dies[h];
                if (x.tag == DW_TAG_subprogram && !x.a(DW_AT_low_pc)) continue;   // los métodos de una clase, no
                if (x.tag == DW_TAG_inlined_subroutine || x.tag == DW_TAG_call_site || x.tag == DW_TAG_GNU_call_site) continue;
                pide(h);
            }
    }
    o.raw("{");
    bool primero = true;
    for (u64 off : quiero) {
        const Die &d = dies[off];
        if (!primero) o.raw(","); primero = false;
        o.raw("\""); o.unum(off); o.raw("\":{\"t\":"); o.num(d.tag);
        if (d.padre) { o.raw(",\"p\":"); o.unum(d.padre); }
        u64 cu = d.padre; while (cu && dies.count(cu) && dies[cu].tag != DW_TAG_compile_unit) cu = dies[cu].padre;
        if (d.tag == DW_TAG_lexical_block || (d.tag == DW_TAG_subprogram && (d.a(DW_AT_low_pc) || d.a(0x55)))) {
            // sus tramos de código (sin sesgo), ya resueltos (DW_AT_ranges incluido)
            o.raw(",\"rg\":[");
            bool p1 = true;
            for (auto [a, b] : rangos(d, dies.count(cu) ? dies[cu].num(DW_AT_low_pc) : 0)) { if (!p1) o.raw(","); p1 = false; o.raw("["); o.unum(a); o.raw(","); o.unum(b); o.raw("]"); }
            o.raw("]");
        }
        if (d.a(DW_AT_decl_line)) {
            // la línea de la declaración en el listado del lector (la del archivo si no es del programa)
            const Tabla *tc = nullptr;
            for (auto &t : tablas) if (t.cu == cu) tc = &t;
            int k = tc && d.a(0x3a) ? desplazamiento(tc, (uint32_t)d.num(0x3a)) : -1;
            o.raw(",\"L\":"); o.num((int)d.num(DW_AT_decl_line) + std::max(k, 0));
        }
        for (auto &x : d.atr) {
            if (x.at == DW_AT_sibling || x.at == DW_AT_decl_column) continue;
            o.raw(",\""); o.num(x.at); o.raw("\":");
            if (x.v.clase == V_STR) o.str(x.v.str);
            else if (x.v.clase == V_BLOQUE) { o.raw("{\"b\":"); o.hex(x.v.bloque.data(), x.v.bloque.size()); o.raw("}"); }
            else if (x.v.clase == V_REF) { o.raw("{\"r\":"); o.unum(x.v.u); o.raw("}"); }
            else if (x.v.clase == V_SNUM) o.num(x.v.s);
            else o.unum(x.v.u);
        }
        o.raw("}");
    }
    o.raw("}");
}

[[noreturn]] static void trujaman(int fd_salida) {
    lee_config();
    VER = getenv("TJ_VER") != nullptr;
    if (!lee_elf()) _exit(97);
    auto *info = &secciones[".debug_info"];
    // el sesgo: la primera biblioteca que enseña dl_iterate_phdr es el propio ejecutable
    dl_iterate_phdr([](dl_phdr_info *x, size_t, void *) -> int { sesgo = x->dlpi_addr; return 1; }, nullptr);
    // las bibliotecas: el hijo, recién partido, las tiene en los mismos sitios
    int cuenta = 0;
    dl_iterate_phdr([](dl_phdr_info *x, size_t, void *n) -> int {
        if ((*(int *)n)++ == 0) return 0;   // el ejecutable
        for (int i = 0; i < x->dlpi_phnum; i++)
            if (x->dlpi_phdr[i].p_type == PT_LOAD && x->dlpi_phdr[i].p_memsz)
                bibliotecas.push_back({x->dlpi_addr + x->dlpi_phdr[i].p_vaddr, x->dlpi_addr + x->dlpi_phdr[i].p_vaddr + x->dlpi_phdr[i].p_memsz});
        return 0;
    }, &cuenta);
    Lector L{info->p, info->p + info->n};
    while (L.p < L.fin) if (!lee_unidad(L, info->p)) break;
    for (u64 u : unidades) { auto *stl = dies[u].a(DW_AT_stmt_list); if (stl) lee_lineas(stl->v.u, u); }
    ordena_filas();
    busca_en_linea();
    busca_funciones();
    busca_globales();
    if (VER) {
        for (u64 u : unidades) std::fprintf(stderr, "unidad %s\n", dies[u].str(DW_AT_name).c_str());
        for (auto &t : tablas) std::fprintf(stderr, "tabla cu=%lu filas=%zu\n", (unsigned long)t.cu, t.filas.size());
        for (auto &f : funciones) std::fprintf(stderr, "funcion %s %#lx\n", f.nombre.c_str(), (unsigned long)f.desde);
    }

    for (auto &s : simbolos)
        for (const char *x : {"St6thread", "St7jthread", "11stop_source"}) if (s.nombre.find(x) != std::string::npos) usa_hilos = true;

    int st;
    waitpid(hijo, &st, 0);     // el hijo se ha parado solo (SIGSTOP)
    lider = hijo;
    { Hilo h; h.num = 1; h.tid = lider; h.nuevo = false; los_hilos.push_back(h); }
    ptrace(PTRACE_SETOPTIONS, hijo, 0, PTRACE_O_EXITKILL | PTRACE_O_TRACECLONE | PTRACE_O_TRACESYSGOOD);
    memfd = open(("/proc/" + std::to_string(hijo) + "/mem").c_str(), O_RDWR);
    // como «break main» y «run»
    const Funcion *fmain = nullptr;
    for (auto &f : funciones) if (f.nombre == "main") fmain = &f;
    if (fmain) {
        Vigilado v; v.tipo = B_TEMPORAL; vigilados.emplace(fmain->entrada + sesgo, v); puestos[fmain->entrada + sesgo] = 0;
        temporal = fmain->entrada + sesgo; temporal_rsp = 0;
        // hasta main: la parada temporal sin comprobar la pila; por el camino, los bloques que piden los
        // constructores de las globales (y la biblioteca: de esos solo se quedan los que señalan las globales)
        const u64 vigia0 = (u64)(void *)&rastro_evento;
        puestos[vigia0] = 0;
        for (;;) {
            pon_todos(); ptrace(PTRACE_CONT, hijo, 0, 0); espera();
            if (!vivo()) break;
            u64 en = regs().rip - 1;
            pon_rip(en);
            quita_todos();
            if (en != vigia0) break;
            auto r = regs();
            if ((int)(r.rdi & 0xffffffff) == 1) antes_de_main[r.rsi] = r.rdx; else antes_de_main.erase(r.rsi);
            sigue(PTRACE_SINGLESTEP); espera();
            if (!vivo()) break;
        }
        puestos.clear(); vigilados.clear(); temporal = 0;
    }
    // lo que se vigila desde main
    dir_vigia = (u64)(void *)&rastro_evento;
    dir_lanza = (u64)dlsym(RTLD_DEFAULT, "__cxa_throw");
    dir_recoge = (u64)dlsym(RTLD_DEFAULT, "__cxa_begin_catch");
    { Vigilado v; v.tipo = B_VIGIA; vigilados.emplace(dir_vigia, v); puestos[dir_vigia] = 0; }
    if (dir_lanza) { Vigilado v; v.tipo = B_LANZA; vigilados.emplace(dir_lanza, v); puestos[dir_lanza] = 0; }
    if (dir_recoge) { Vigilado v; v.tipo = B_RECOGE; vigilados.emplace(dir_recoge, v); puestos[dir_recoge] = 0; }
    if (vivo()) vigila_vidas();
    for (auto &f : funciones) {
        if (sin_entrar(f)) continue;
        Vigilado v; v.tipo = B_ENTRADA; vigilados.emplace(f.entrada + sesgo, v); puestos[f.entrada + sesgo] = 0;
    }
    monton.clear(); orden_monton.clear(); eventos.clear(); ocultos.clear(); ocultos_todos.clear();
    entradas_paso.clear();
    // los bloques que ya tienen las globales al llegar a main (como bloques_de_las_globales de rastro_gdb.py)
    if (vivo()) {
        std::vector<u64> vistos;
        std::vector<std::pair<u64, size_t>> cola;
        for (auto [d, n] : globales) cola.push_back({d + sesgo, n});
        for (size_t c = 0; c < cola.size(); c++) {
            auto [d, n] = cola[c];
            if (n > 65536) continue;
            std::vector<u8> bs(n); lee(d, bs.data(), n);
            for (size_t i = 0; i + 8 <= n; i += 8) {
                u64 x; std::memcpy(&x, bs.data() + i, 8);
                if (antes_de_main.count(x) && std::find(vistos.begin(), vistos.end(), x) == vistos.end()) { vistos.push_back(x); cola.push_back({x, antes_de_main[x]}); }
            }
        }
        std::sort(vistos.begin(), vistos.end());
        for (u64 d : vistos) {
            monton[d] = {antes_de_main[d], true};
            orden_monton.push_back(d);
            eventos.push_back("{\"tipo\":\"pide\",\"dir\":" + std::to_string(d) + ",\"tam\":" + std::to_string(antes_de_main[d]) + ",\"antes\":true}");
        }
    }

    // Los turnos, como rastro_gdb.py: fijos, una línea cada hilo por orden de nacimiento, para que la traza
    // sea la misma en cada máquina. Un hilo que se pone a esperar (un cerrojo cogido, un join) deja el turno
    // a otro, y vuelve a tenerlo cuando la palabra que espera ha cambiado. Con un solo hilo, siempre es él.
    bool cortado = false, interbloqueo = false;
    int actual = 1;
    if (vivo()) guarda(actual);
    while (estado == E_PARADO) {
        if (npasos >= MAX) { cortado = true; break; }
        std::vector<int> orden;
        for (auto &h : los_hilos) if (h.vivo && h.num > actual) orden.push_back(h.num);
        for (auto &h : los_hilos) if (h.vivo && h.num <= actual) orden.push_back(h.num);
        if (orden.empty()) { int s2; if (waitpid(lider, &s2, __WALL) == lider && WIFEXITED(s2)) codigo_salida = WEXITSTATUS(s2); estado = E_ACABADO; break; }
        Hilo *el = nullptr;
        for (int n : orden) if (puede(*de_num(n))) { el = de_num(n); break; }
        if (!el) { interbloqueo = true; break; }   // todos esperan algo que nadie va a hacer
        int modo = el->nuevo ? N_EMPIEZA : el->espera ? N_SIGUE : N_NEXT;
        el->nuevo = false; el->espera = false;
        actual = el->num; hijo = el->tid; se_para = false;
        un_paso(modo);
        if (estado != E_PARADO) break;
        Hilo *h = de_num(actual);
        if (!h->vivo) continue;   // el hilo ha terminado: no hay línea que enseñar; lo cuenta el paso siguiente
        if (!h->espera) al_entrar();
        guarda(actual);
    }
    // la señal: si llega en una función que aún no se ha enseñado, se enseña ese momento
    int sen = estado == E_SENAL ? senal : 0;
    int linea_senal = 0;
    if (sen) { auto ms = marcos(); if (!ms.empty()) linea_senal = ms[0].linea; }
    if (sen) {
        std::vector<u64> ahora;
        for (auto &m : marcos()) ahora.push_back(m.f->die);
        if (!ahora.empty() && ahora != ultima_pila) guarda(actual);
    }
    std::string final_eventos;
    for (size_t i = 0; i < eventos.size(); i++) { if (i) final_eventos += ","; final_eventos += eventos[i]; }
    if (estado == E_PARADO || (estado == E_SENAL && sen)) { kill(lider, SIGKILL); while (waitpid(-1, &st, __WALL) > 0) {} }
    lee_salida();

    Salida o;
    o.raw("{\"version\":1,\"sesgo\":"); o.unum(sesgo); o.raw(",\"imagen\":"); o.unum(imagen_fin);
    o.raw(",\"funciones\":[");
    for (size_t i = 0; i < funciones.size(); i++) {
        auto &f = funciones[i];
        if (i) o.raw(",");
        o.raw("{\"die\":"); o.unum(f.die); o.raw(",\"nombre\":"); o.str(f.nombre); o.raw(",\"linea\":"); o.num(f.linea);
        o.raw(",\"desde\":"); o.unum(f.desde); o.raw(",\"hasta\":"); o.unum(f.hasta); o.raw(",\"entrada\":"); o.unum(f.entrada);
        if (!f.entra) o.raw(",\"sin_parada\":true");
        if (f.por_defecto) o.raw(",\"por_defecto\":true");
        o.raw("}");
    }
    // cada vptr apunta 16 bytes dentro de su tabla (detrás del desplazamiento y de la typeinfo)
    o.raw("],\"vtablas\":[");
    { bool pr = true; for (auto &v : vtablas) { int st = 0; char *dm = abi::__cxa_demangle(v.nombre.c_str(), nullptr, nullptr, &st); std::string n = dm ? dm : ""; std::free(dm); if (n.rfind("vtable for ", 0)) continue; if (!pr) o.raw(","); pr = false; o.raw("["); o.unum(v.dir + 16); o.raw(","); o.str(n.substr(11)); o.raw("]"); } }
    o.raw("],\"lineas\":[");
    { bool pr = true; for (u64 l : con_codigo_lineas) { if (!pr) o.raw(","); pr = false; o.unum(l); } }
    o.raw("],\"filas\":[");
    // las filas del programa (dirección, línea del listado, archivo del programa): para la llave final de cada función
    { bool pr = true; for (auto &x : filas) { if (x.f.fin) continue; int d = desplazamiento(x.t, x.f.archivo); if (d < 0) continue; if (!pr) o.raw(","); pr = false; o.raw("["); o.unum(x.f.dir); o.raw(","); o.num(d + (int)x.f.linea); o.raw("]"); } }
    o.raw("],\"rodata\":[");
    {
        bool pr = true; u64 hasta = 0, ini = 0; Bytes junto;
        auto suelta = [&]() { if (junto.empty()) return; if (!pr) o.raw(","); pr = false; o.raw("["); o.unum(ini); o.raw(","); o.hex(junto.data(), junto.size()); o.raw("]"); junto.clear(); };
        for (auto &[d, b] : textos) {
            if (!junto.empty() && d <= hasta) {
                if (d + b.size() > hasta) { junto.insert(junto.end(), b.begin() + (hasta - d), b.end()); hasta = d + b.size(); }
                continue;
            }
            suelta();
            ini = d; hasta = d + b.size(); junto = b;
        }
        suelta();
    }
    o.raw("]");
    o.raw(",\"dies\":"); escribe_dies(o);
    o.raw(",\"pasos\":["); o.raw(pasos.s); o.raw("]");
    o.raw(",\"fin\":{\"estado\":"); o.str(estado == E_ACABADO ? "acaba" : sen ? "senal" : "otro");
    o.raw(",\"codigo\":"); o.num(codigo_salida); o.raw(",\"senal\":"); o.num(sen); o.raw(",\"linea\":"); o.num(linea_senal);
    o.raw(",\"eventos\":["); o.raw(final_eventos); o.raw("]");
    o.raw(",\"hilos\":"); o.raw(varios ? "true" : "false");
    if (interbloqueo) o.raw(",\"interbloqueo\":true");
    o.raw(",\"cortado\":"); o.raw(cortado ? "true" : "false"); o.raw("}");
    // los bloques de la maquinaria de los hilos (no son del montón del programa, pero su memoria viaja)
    o.raw(",\"ocultos\":[");
    for (size_t i = 0; i < ocultos_todos.size(); i++) { if (i) o.raw(","); o.raw("["); o.unum(ocultos_todos[i].first); o.raw(","); o.unum(ocultos_todos[i].second); o.raw("]"); }
    o.raw("]");
    o.raw(",\"salida\":"); o.str(escrito_total);
    o.raw("}");
    std::string b64 = base64(deflate(o.s));
    std::string txt = "#trujaman " + std::to_string(o.s.size()) + "\n";
    for (size_t i = 0; i < b64.size(); i += 120) txt += b64.substr(i, 120) + "\n";
    size_t k = 0;
    // la salida puede ser un tubo que no espera (Compiler Explorer): se escribe todo, esperando si está lleno
    { int fl = fcntl(fd_salida, F_GETFL); if (fl >= 0 && (fl & O_NONBLOCK)) fcntl(fd_salida, F_SETFL, fl & ~O_NONBLOCK); }
    while (k < txt.size()) {
        ssize_t w = write(fd_salida, txt.data() + k, txt.size() - k);
        if (w < 0 && (errno == EINTR || errno == EAGAIN)) { pollfd q{fd_salida, POLLOUT, 0}; poll(&q, 1, 1000); continue; }
        if (w <= 0) break;
        k += (size_t)w;
    }
    _exit(0);
}

}  // namespace tj

// Lo que hay en la pila antes de que el trujamán haga nada: el hijo lo repone antes de seguir, y así las
// variables sin iniciar del programa encuentran los mismos restos que sin el trujamán (y que con gdb).
static const unsigned long TJ_FOTO = 1 << 16;
alignas(64) static unsigned char tj_foto[TJ_FOTO];
static unsigned char *tj_foto_base, *tj_foto_fin, *tj_rsp_arranque;
static inline unsigned char *tj_rsp() { unsigned char *r; __asm__ volatile("mov %%rsp, %0" : "=r"(r)); return r; }
__attribute__((constructor(101))) static void tj_foto_pila() {
    // hasta donde llega este marco, sin llamar a nada (una llamada escribiría justo debajo)
    unsigned char *fin = tj_rsp();
    tj_foto_fin = fin; tj_foto_base = fin - TJ_FOTO;
    for (unsigned long i = 0; i < TJ_FOTO; i += 8) *(volatile unsigned long *)(tj_foto + i) = *(volatile unsigned long *)(tj_foto_base + i);
}

// El trabajo de arranque corre en una pila aparte: así no deja en la pila de verdad restos que el programa
// encontraría luego en sus variables sin iniciar (gdb no deja ninguno, y esos restos se ven en la traza).
static char **tj_argv;
static ucontext_t tj_vuelta, tj_aparte;
alignas(64) static char tj_pila_aparte[1 << 18];

static void trujaman_arranca() {
    if (!getenv("TRUJAMAN_SIN_AZAR")) {
        // como gdb (set disable-randomization on): la misma memoria en cada ejecución
        personality(ADDR_NO_RANDOMIZE);
        setenv("TRUJAMAN_SIN_AZAR", "1", 1);
        execv("/proc/self/exe", tj_argv);
    }
    unsetenv("TRUJAMAN_SIN_AZAR");
    int tubo[2];
    if (pipe(tubo) != 0) return;
    int real = dup(1);
    // la configuración, antes de partirse: así el hijo lee de la entrada lo que es suyo
    tj::lee_linea_config();
    if (ioctl(0, FIONREAD, &tj::total_entrada) != 0) tj::total_entrada = 0;
    pid_t h = fork();
    if (h == 0) {
        close(tubo[0]);
        dup2(tubo[1], 1); dup2(tubo[1], 2); close(tubo[1]); close(real);
        // la pila de verdad, como estaba, hasta el marco del constructor que espera la vuelta a ella
        if (tj_foto_base) {
            unsigned char *hasta = tj_foto_fin < tj_rsp_arranque ? tj_foto_fin : tj_rsp_arranque;
            if (hasta > tj_foto_base) std::memcpy(tj_foto_base, tj_foto, (size_t)(hasta - tj_foto_base));
        }
        ptrace(PTRACE_TRACEME, 0, 0, 0);
        raise(SIGSTOP);
        return;   // uc_link: de vuelta a la pila de verdad, y el programa sigue
    }
    close(tubo[1]);
    fcntl(tubo[0], F_SETFL, O_NONBLOCK);
    tj::pipe_salida = tubo[0];
    tj::hijo = h;
    tj::trujaman(real);
}

// antes que nada del programa: el trujamán se queda en el padre; el hijo sigue y es el programa
__attribute__((constructor(103))) static void trujaman_empieza(int argc, char **argv, char **envp) {
    (void)argc; (void)envp;
    tj_argv = argv;
    getcontext(&tj_aparte);
    tj_aparte.uc_stack.ss_sp = tj_pila_aparte;
    tj_aparte.uc_stack.ss_size = sizeof tj_pila_aparte;
    tj_aparte.uc_link = &tj_vuelta;
    makecontext(&tj_aparte, trujaman_arranca, 0);
    tj_rsp_arranque = tj_rsp();
    swapcontext(&tj_vuelta, &tj_aparte);
}
