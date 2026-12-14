// sonda.h · el laboratorio de «Mirar y ver · C++»
//
// Se añade al final del programa del lector (#include "sonda.h", después de su última línea) y hace que el
// programa se siga a sí mismo, sin gdb: antes de main lee su propio ejecutable (la tabla de líneas y el DWARF),
// y luego enciende el indicador de trampa del procesador (TF), que hace saltar SIGTRAP después de cada
// instrucción. El manejador decide, con las mismas reglas que herramientas/rastro_gdb.py, en qué instrucciones
// se habría parado gdb, y en cada parada escribe por stderr lo que ha cambiado: la pila del programa, los
// bloques del montón y lo escrito. El laboratorio (widgets/laboratorio.mjs) lo convierte en una traza como las
// del libro.
//
// Las reglas de las paradas, comprobadas con los 155 programas del libro (herramientas/sonda_prueba.py):
//   · al entrar en una función del programa, una parada al acabar su primera fila (como la Entrada de rastro);
//   · dentro de una función, una parada al llegar al principio de una línea distinta (filas seguidas con la
//     misma línea cuentan como una, como en gdb);
//   · al volver a una función pasando por la biblioteca (el finish de rastro), una parada si se cae justo al
//     principio de una línea; si se cae en código de una cabecera metido en la línea (always_inline), cuenta
//     la línea de la llamada;
//   · mientras vuela una excepción, nada en las funciones que ya estaban; al recogerla, la función que la
//     recoge sigue desde la línea del catch;
//   · si llega una señal dentro de una función que aún no se ha enseñado, una parada ahí.
//
// Lo que escribe (una línea por registro, todas empiezan por "@@"):
//   @@T {…}                       una vez: las funciones, sus variables y los tipos (JSON)
//   @@P linea rsp f:cfa:linea:n:pc …  una parada: la línea, el tope de la pila y la pila, de dentro afuera
//                                 (función, marco, línea, llamada, la instrucción en la que está, desde el principio de la función)
//   @@M dir b64                   bytes que han cambiado (pila y montón), en base64 (como todos los bytes)
//   @@N dir tam / @@L dir         un bloque nuevo del montón / un bloque liberado (en el momento en que pasa)
//   @@W b64                       lo que el programa ha escrito por stdout desde la parada anterior
//   @@X lanza dir msj f linea texto|- clase / @@X recoge   (msj: dónde está el mensaje; texto: en base64)
//   @@V nace|muere clase dir marco [copia|movimiento desde]   un constructor o un destructor llamado por el programa
//   @@R f rax xmm0               lo que devuelve una función en la que se ha entrado
//   @@C dir b64                   el texto de una cadena fija del programa a la que señala algo
//   @@S señal / @@F fin / @@K cortado

#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <cxxabi.h>
#include <dlfcn.h>
#include <elf.h>
#include <fcntl.h>
#include <new>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

#ifndef SONDA_ARCHIVOS
#define SONDA_ARCHIVOS "programa.cpp"          // los archivos del lector, separados por comas, con su desplazamiento: "a.cpp:0,b.cpp:40"
#endif
#ifndef SONDA_SIN_ENTRAR
#define SONDA_SIN_ENTRAR ""                    // funciones en las que no se entra, separadas por comas
#endif
#ifndef SONDA_MAX_PASOS
#define SONDA_MAX_PASOS 1500
#endif
#ifndef SONDA_MAX_BYTES
#define SONDA_MAX_BYTES (1u << 30)
#endif

extern "C" char __executable_start, etext;
extern "C" void* __libc_malloc(std::size_t);
extern "C" void __libc_free(void*);
extern "C" void* __libc_calloc(std::size_t, std::size_t);
extern "C" void* __libc_realloc(void*, std::size_t);

namespace sonda_ {


// ── las constantes de DWARF que hacen falta (sin <dwarf.h>, que no está en todas partes) ─────────────────────
enum : uint16_t {
    DW_TAG_array_type = 0x01, DW_TAG_class_type = 0x02, DW_TAG_enumeration_type = 0x04, DW_TAG_formal_parameter = 0x05,
    DW_TAG_lexical_block = 0x0b, DW_TAG_member = 0x0d, DW_TAG_pointer_type = 0x0f, DW_TAG_reference_type = 0x10,
    DW_TAG_compile_unit = 0x11, DW_TAG_structure_type = 0x13, DW_TAG_subroutine_type = 0x15, DW_TAG_typedef = 0x16,
    DW_TAG_union_type = 0x17, DW_TAG_inheritance = 0x1c, DW_TAG_inlined_subroutine = 0x1d, DW_TAG_subrange_type = 0x21,
    DW_TAG_base_type = 0x24, DW_TAG_const_type = 0x26, DW_TAG_enumerator = 0x28, DW_TAG_subprogram = 0x2e,
    DW_TAG_template_type_param = 0x2f, DW_TAG_template_value_param = 0x30, DW_TAG_variable = 0x34, DW_TAG_volatile_type = 0x35,
    DW_TAG_namespace = 0x39, DW_TAG_variant_part = 0x33, DW_TAG_rvalue_reference_type = 0x42, DW_TAG_GNU_template_parameter_pack = 0x4107,
};
enum : uint16_t {
    DW_AT_location = 0x02, DW_AT_declaration = 0x3c, DW_AT_name = 0x03, DW_AT_byte_size = 0x0b, DW_AT_low_pc = 0x11, DW_AT_high_pc = 0x12,
    DW_AT_const_value = 0x1c, DW_AT_upper_bound = 0x2f, DW_AT_abstract_origin = 0x31, DW_AT_artificial = 0x34,
    DW_AT_count = 0x37, DW_AT_data_member_location = 0x38, DW_AT_decl_file = 0x3a, DW_AT_decl_line = 0x3b,
    DW_AT_encoding = 0x3e, DW_AT_external = 0x3f, DW_AT_specification = 0x47, DW_AT_type = 0x49, DW_AT_ranges = 0x55,
    DW_AT_call_file = 0x58, DW_AT_call_line = 0x59, DW_AT_linkage_name = 0x6e, DW_AT_defaulted = 0x8b,
};
enum : uint16_t {
    DW_FORM_addr = 0x01, DW_FORM_block2 = 0x03, DW_FORM_block4 = 0x04, DW_FORM_data2 = 0x05, DW_FORM_data4 = 0x06,
    DW_FORM_data8 = 0x07, DW_FORM_string = 0x08, DW_FORM_block = 0x09, DW_FORM_block1 = 0x0a, DW_FORM_data1 = 0x0b,
    DW_FORM_flag = 0x0c, DW_FORM_sdata = 0x0d, DW_FORM_strp = 0x0e, DW_FORM_udata = 0x0f, DW_FORM_ref_addr = 0x10,
    DW_FORM_ref1 = 0x11, DW_FORM_ref2 = 0x12, DW_FORM_ref4 = 0x13, DW_FORM_ref8 = 0x14, DW_FORM_ref_udata = 0x15,
    DW_FORM_indirect = 0x16, DW_FORM_sec_offset = 0x17, DW_FORM_exprloc = 0x18, DW_FORM_flag_present = 0x19,
    DW_FORM_strx = 0x1a, DW_FORM_ref_sup4 = 0x1c, DW_FORM_strp_sup = 0x1d, DW_FORM_data16 = 0x1e, DW_FORM_line_strp = 0x1f,
    DW_FORM_ref_sig8 = 0x20, DW_FORM_implicit_const = 0x21, DW_FORM_loclistx = 0x22, DW_FORM_rnglistx = 0x23,
    DW_FORM_ref_sup8 = 0x24, DW_FORM_strx1 = 0x25, DW_FORM_strx2 = 0x26, DW_FORM_strx3 = 0x27, DW_FORM_strx4 = 0x28,
    DW_FORM_addrx = 0x1b, DW_FORM_addrx1 = 0x29, DW_FORM_addrx2 = 0x2a, DW_FORM_addrx3 = 0x2b, DW_FORM_addrx4 = 0x2c,
};
enum : uint8_t { DW_OP_fbreg = 0x91 };
enum : uint8_t {
    DW_LNS_copy = 1, DW_LNS_advance_pc, DW_LNS_advance_line, DW_LNS_set_file, DW_LNS_set_column, DW_LNS_negate_stmt,
    DW_LNS_set_basic_block, DW_LNS_const_add_pc, DW_LNS_fixed_advance_pc,
    DW_LNE_end_sequence = 1, DW_LNE_set_address = 2, DW_LNCT_path = 1,
};

// ── memoria propia, sin malloc: el manejador no puede pedir memoria ─────────────────────────────────────────
static void* reserva(std::size_t n) {
    void* p = mmap(nullptr, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    return p == MAP_FAILED ? nullptr : p;
}

// ── malloc durante el trabajo de la sonda: de su propia memoria ──────────────────────────────────────────
// __cxa_demangle pide y suelta memoria con malloc; esos trozos sueltos se los llevaría después el programa y
// sus bloques del montón saldrían en otros sitios y con otros restos que con gdb. Mientras trabaja la sonda,
// malloc sale de una reserva aparte; el resto del tiempo es el de glibc.
static bool propia;
static unsigned char* arena;
static std::size_t uarena, tarena;
static void* de_arena(std::size_t n) {
    if (!arena) { tarena = 1u << 26; arena = (unsigned char*)reserva(tarena); if (!arena) return nullptr; }
    n = (n + 15) & ~(std::size_t)15;
    if (uarena + n + 16 > tarena) return nullptr;
    unsigned char* p = arena + uarena;
    *(std::size_t*)p = n;
    uarena += n + 16;
    return p + 16;
}
static bool en_arena(const void* p) { return arena && (const unsigned char*)p >= arena && (const unsigned char*)p < arena + tarena; }

// ── la salida: un búfer que se vacía en stderr ────────────────────────────────────────────────────────────
static char* sal;
static std::size_t nsal, totsal;
static const std::size_t TAM_SAL = 1u << 16;
static bool cortado;
static void vacia() {
    std::size_t hecho = 0;
    while (hecho < nsal) {
        ssize_t k = write(2, sal + hecho, nsal - hecho);
        if (k <= 0) break;
        hecho += (std::size_t)k;
    }
    nsal = 0;
}
static void pon(const char* s, std::size_t n) {
    totsal += n;
    while (n) {
        std::size_t k = TAM_SAL - nsal < n ? TAM_SAL - nsal : n;
        memcpy(sal + nsal, s, k);
        nsal += k, s += k, n -= k;
        if (nsal == TAM_SAL) vacia();
    }
}
static void pon(const char* s) { pon(s, strlen(s)); }
static void pond(uint64_t x) {
    char b[24];
    int i = 23;
    b[i] = 0;
    do { b[--i] = char('0' + x % 10); x /= 10; } while (x);
    pon(b + i);
}
static void ponx(uint64_t x) {
    char b[20];
    int i = 19;
    b[i] = 0;
    do { b[--i] = "0123456789abcdef"[x & 15]; x >>= 4; } while (x);
    pon(b + i);
}
// los bytes, en base64 (un tercio menos que en hexadecimal: Compiler Explorer corta la salida hacia los 32 KB)
static void ponb64(const unsigned char* p, std::size_t n) {
    static const char* A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    char b[132];
    while (n) {
        std::size_t k = n > 96 ? 96 : n, m = 0;
        for (std::size_t i = 0; i < k; i += 3) {
            uint32_t x = (uint32_t)p[i] << 16 | (i + 1 < k ? (uint32_t)p[i + 1] << 8 : 0) | (i + 2 < k ? p[i + 2] : 0);
            b[m++] = A[x >> 18 & 63];
            b[m++] = A[x >> 12 & 63];
            b[m++] = i + 1 < k ? A[x >> 6 & 63] : '=';
            b[m++] = i + 2 < k ? A[x & 63] : '=';
        }
        pon(b, m);
        p += k, n -= k;
    }
}
static void ponjson(const char* s) {        // una cadena JSON entre comillas
    pon("\"");
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') { char b[2] = {'\\', *s}; pon(b, 2); }
        else if ((unsigned char)*s < 32) pon(" ");
        else pon(s, 1);
    }
    pon("\"");
}

// ── el ejecutable ──────────────────────────────────────────────────────────────────────────────────────────
static const unsigned char* elf;
static std::size_t tam_elf;
static uint64_t sesgo;                          // dirección en memoria − dirección en el ejecutable
static uint64_t ini_texto, fin_texto;           // en memoria
struct Seccion { const unsigned char* p = nullptr; std::size_t n = 0; };
static Seccion d_info, d_abbrev, d_line, d_str, d_line_str, d_rnglists, symtab, strtab;

static bool lee_ejecutable() {
    int fd = open("/proc/self/exe", O_RDONLY);
    if (fd < 0) return false;
    off_t t = lseek(fd, 0, SEEK_END);
    if (t <= 0) { close(fd); return false; }
    unsigned char* b = (unsigned char*)reserva((std::size_t)t);
    if (!b) { close(fd); return false; }
    std::size_t hecho = 0;
    while (hecho < (std::size_t)t) {
        ssize_t k = pread(fd, b + hecho, (std::size_t)t - hecho, (off_t)hecho);
        if (k <= 0) break;
        hecho += (std::size_t)k;
    }
    close(fd);
    elf = b, tam_elf = hecho;
    auto* eh = (const Elf64_Ehdr*)elf;
    if (memcmp(eh->e_ident, ELFMAG, SELFMAG)) return false;
    auto* ph = (const Elf64_Phdr*)(elf + eh->e_phoff);
    uint64_t base = ~0ull;
    for (int i = 0; i < eh->e_phnum; i++)
        if (ph[i].p_type == PT_LOAD && ph[i].p_vaddr < base) base = ph[i].p_vaddr;
    sesgo = (uint64_t)&__executable_start - base;
    auto* sh = (const Elf64_Shdr*)(elf + eh->e_shoff);
    const char* nombres = (const char*)elf + sh[eh->e_shstrndx].sh_offset;
    for (int i = 0; i < eh->e_shnum; i++) {
        const char* n = nombres + sh[i].sh_name;
        Seccion s{elf + sh[i].sh_offset, (std::size_t)sh[i].sh_size};
        if (!strcmp(n, ".debug_info")) d_info = s;
        else if (!strcmp(n, ".debug_abbrev")) d_abbrev = s;
        else if (!strcmp(n, ".debug_line")) d_line = s;
        else if (!strcmp(n, ".debug_str")) d_str = s;
        else if (!strcmp(n, ".debug_line_str")) d_line_str = s;
        else if (!strcmp(n, ".debug_rnglists")) d_rnglists = s;
        else if (!strcmp(n, ".symtab")) symtab = s;
        else if (!strcmp(n, ".strtab")) strtab = s;
    }
    ini_texto = (uint64_t)&__executable_start;
    fin_texto = (uint64_t)&etext;
    return d_info.p && d_abbrev.p && d_line.p;
}

// ── leer DWARF ─────────────────────────────────────────────────────────────────────────────────────────────
static uint64_t uleb(const unsigned char*& p) {
    uint64_t r = 0;
    int s = 0;
    for (;;) {
        unsigned char b = *p++;
        r |= uint64_t(b & 0x7f) << s;
        s += 7;
        if (!(b & 0x80)) return r;
    }
}
static int64_t sleb(const unsigned char*& p) {
    int64_t r = 0;
    int s = 0;
    unsigned char b;
    do {
        b = *p++;
        r |= int64_t(b & 0x7f) << s;
        s += 7;
    } while (b & 0x80);
    if (s < 64 && (b & 0x40)) r |= -(int64_t(1) << s);
    return r;
}
template <class T> static T lee(const unsigned char*& p) {
    T x;
    memcpy(&x, p, sizeof x);
    p += sizeof x;
    return x;
}

// abreviaturas: código → (etiqueta, hijos, atributos)
struct Atr { uint16_t nombre, forma; int64_t constante; };
struct Abrev { uint64_t codigo; uint16_t etiqueta; bool hijos; uint32_t primero, cuantos; };
static Atr* atrs;
static uint32_t natrs;
static Abrev* abrevs;
static uint32_t nabrevs;

// un DIE: dónde empiezan sus atributos, su abreviatura y su familia
struct Die { uint32_t off; uint32_t abrev; uint32_t datos; int32_t padre, hijo, hermano; uint32_t cu; };
static Die* dies;
static uint32_t ndies;
struct Cu { uint32_t off; uint32_t fin; uint64_t bajo; };
static Cu cus[64];
static int ncus;

static void lee_abreviaturas() {
    // se cuentan primero, para reservar
    atrs = (Atr*)reserva(sizeof(Atr) * (d_abbrev.n + 16));
    abrevs = (Abrev*)reserva(sizeof(Abrev) * (d_abbrev.n / 2 + 16));
}

// las tablas de abreviaturas, por su desplazamiento
struct Tabla { uint32_t off; uint32_t primero, cuantos; };
static Tabla tablas[64];
static int ntablas;
static int tabla_en(uint32_t off) {
    for (int i = 0; i < ntablas; i++)
        if (tablas[i].off == off) return i;
    Tabla t{off, nabrevs, 0};
    const unsigned char* p = d_abbrev.p + off;
    for (;;) {
        uint64_t c = uleb(p);
        if (!c) break;
        Abrev a{c, (uint16_t)uleb(p), *p++ != 0, natrs, 0};
        for (;;) {
            uint64_t n = uleb(p), f = uleb(p);
            int64_t k = 0;
            if (f == DW_FORM_implicit_const) k = sleb(p);
            if (!n && !f) break;
            atrs[natrs++] = {(uint16_t)n, (uint16_t)f, k};
            a.cuantos++;
        }
        abrevs[nabrevs++] = a;
        t.cuantos++;
    }
    tablas[ntablas] = t;
    return ntablas++;
}
static uint32_t abrev_en(int tabla, uint64_t codigo) {
    const Tabla& t = tablas[tabla];
    if (codigo - 1 < t.cuantos && abrevs[t.primero + codigo - 1].codigo == codigo) return t.primero + (uint32_t)codigo - 1;
    for (uint32_t i = 0; i < t.cuantos; i++)
        if (abrevs[t.primero + i].codigo == codigo) return t.primero + i;
    return ~0u;
}

// saltar o leer un atributo de una forma
struct Valor { uint64_t u = 0; int64_t s = 0; const unsigned char* p = nullptr; std::size_t n = 0; bool hay = false; };
static Valor lee_forma(const unsigned char*& p, uint16_t forma, int64_t constante, uint32_t cu_off) {
    Valor v;
    v.hay = true;
    switch (forma) {
        case DW_FORM_addr: v.u = lee<uint64_t>(p); break;
        case DW_FORM_data1: case DW_FORM_ref1: case DW_FORM_flag: case DW_FORM_strx1: case DW_FORM_addrx1: v.u = lee<uint8_t>(p); break;
        case DW_FORM_data2: case DW_FORM_ref2: case DW_FORM_strx2: case DW_FORM_addrx2: v.u = lee<uint16_t>(p); break;
        case DW_FORM_strx3: case DW_FORM_addrx3: v.u = p[0] | (p[1] << 8) | (p[2] << 16); p += 3; break;
        case DW_FORM_data4: case DW_FORM_ref4: case DW_FORM_sec_offset: case DW_FORM_strp: case DW_FORM_line_strp: case DW_FORM_ref_addr: case DW_FORM_strx4: case DW_FORM_addrx4: case DW_FORM_ref_sup4: case DW_FORM_strp_sup:
            v.u = lee<uint32_t>(p); break;
        case DW_FORM_data8: case DW_FORM_ref8: case DW_FORM_ref_sig8: case DW_FORM_ref_sup8: v.u = lee<uint64_t>(p); break;
        case DW_FORM_data16: v.p = p; v.n = 16; p += 16; break;
        case DW_FORM_sdata: v.s = sleb(p); v.u = (uint64_t)v.s; break;
        case DW_FORM_udata: case DW_FORM_ref_udata: case DW_FORM_strx: case DW_FORM_addrx: case DW_FORM_rnglistx: case DW_FORM_loclistx: v.u = uleb(p); break;
        case DW_FORM_string: v.p = p; v.n = strlen((const char*)p); p += v.n + 1; break;
        case DW_FORM_exprloc: case DW_FORM_block: v.n = uleb(p); v.p = p; p += v.n; break;
        case DW_FORM_block1: v.n = lee<uint8_t>(p); v.p = p; p += v.n; break;
        case DW_FORM_block2: v.n = lee<uint16_t>(p); v.p = p; p += v.n; break;
        case DW_FORM_block4: v.n = lee<uint32_t>(p); v.p = p; p += v.n; break;
        case DW_FORM_flag_present: v.u = 1; break;
        case DW_FORM_implicit_const: v.s = constante; v.u = (uint64_t)constante; break;
        case DW_FORM_indirect: { uint16_t f = (uint16_t)uleb(p); return lee_forma(p, f, constante, cu_off); }
        default: v.hay = false; break;
    }
    if (forma == DW_FORM_ref1 || forma == DW_FORM_ref2 || forma == DW_FORM_ref4 || forma == DW_FORM_ref8 || forma == DW_FORM_ref_udata) v.u += cu_off;
    return v;
}
static Valor atributo(uint32_t d, uint16_t nombre) {
    const Die& x = dies[d];
    const Abrev& a = abrevs[x.abrev];
    const unsigned char* p = d_info.p + x.datos;
    for (uint32_t i = 0; i < a.cuantos; i++) {
        const Atr& t = atrs[a.primero + i];
        Valor v = lee_forma(p, t.forma, t.constante, cus[x.cu].off);
        if (t.nombre == nombre) {
            if (t.forma == DW_FORM_strp && d_str.p) { v.p = d_str.p + v.u; v.n = strlen((const char*)v.p); }
            if (t.forma == DW_FORM_line_strp && d_line_str.p) { v.p = d_line_str.p + v.u; v.n = strlen((const char*)v.p); }
            return v;
        }
    }
    return Valor{};
}
static uint16_t etiqueta(uint32_t d) { return abrevs[dies[d].abrev].etiqueta; }
static int32_t die_en(uint64_t off) {          // búsqueda binaria por desplazamiento
    uint32_t lo = 0, hi = ndies;
    while (lo < hi) {
        uint32_t m = (lo + hi) / 2;
        if (dies[m].off < off) lo = m + 1;
        else hi = m;
    }
    return lo < ndies && dies[lo].off == off ? (int32_t)lo : -1;
}
static int32_t ref(uint32_t d, uint16_t nombre) {
    Valor v = atributo(d, nombre);
    return v.hay ? die_en(v.u) : -1;
}
static const char* texto(uint32_t d, uint16_t nombre) {
    Valor v = atributo(d, nombre);
    return v.hay && v.p ? (const char*)v.p : nullptr;
}
// un atributo que puede estar en la declaración (specification) o en el original (abstract_origin)
static Valor heredado(uint32_t d, uint16_t nombre) {
    for (int k = 0; k < 8; k++) {
        Valor v = atributo(d, nombre);
        if (v.hay) {
            if (nombre == DW_AT_name || nombre == DW_AT_linkage_name) {
                if (!v.p) { /* strp ya resuelto en atributo() */ }
            }
            v.u = v.u;
            // los atributos de referencia se devuelven con el desplazamiento ya absoluto
            return v;
        }
        int32_t s = ref(d, DW_AT_specification);
        if (s < 0) s = ref(d, DW_AT_abstract_origin);
        if (s < 0) break;
        d = (uint32_t)s;
    }
    return Valor{};
}
static const char* texto_heredado(uint32_t d, uint16_t nombre) {
    for (int k = 0; k < 8; k++) {
        const char* t = texto(d, nombre);
        if (t) return t;
        int32_t s = ref(d, DW_AT_specification);
        if (s < 0) s = ref(d, DW_AT_abstract_origin);
        if (s < 0) break;
        d = (uint32_t)s;
    }
    return nullptr;
}

static void lee_dies() {
    // una cota: cada DIE ocupa al menos 1 byte
    dies = (Die*)reserva(sizeof(Die) * (d_info.n + 1));
    const unsigned char* p = d_info.p;
    const unsigned char* fin = d_info.p + d_info.n;
    while (p < fin && ncus < 64) {
        uint32_t cu_off = (uint32_t)(p - d_info.p);
        uint32_t largo = lee<uint32_t>(p);
        const unsigned char* fin_cu = p + largo;
        uint16_t version = lee<uint16_t>(p);
        uint32_t abbr_off;
        if (version >= 5) {
            p++;                 // unit_type
            p++;                 // address_size
            abbr_off = lee<uint32_t>(p);
        } else {
            abbr_off = lee<uint32_t>(p);
            p++;
        }
        int tabla = tabla_en(abbr_off);
        cus[ncus] = {cu_off, (uint32_t)(fin_cu - d_info.p), 0};
        int32_t pila[256];
        int prof = 0;
        int32_t ultimo[256];
        ultimo[0] = -1;
        while (p < fin_cu) {
            uint32_t off = (uint32_t)(p - d_info.p);
            uint64_t codigo = uleb(p);
            if (!codigo) {
                if (prof > 0) prof--;
                continue;
            }
            uint32_t a = abrev_en(tabla, codigo);
            if (a == ~0u) break;
            Die d{off, a, (uint32_t)(p - d_info.p), prof > 0 ? pila[prof - 1] : -1, -1, -1, (uint32_t)ncus};
            uint32_t yo = ndies++;
            dies[yo] = d;
            if (ultimo[prof] >= 0) dies[ultimo[prof]].hermano = (int32_t)yo;
            else if (prof > 0) dies[pila[prof - 1]].hijo = (int32_t)yo;
            ultimo[prof] = (int32_t)yo;
            const Abrev& ab = abrevs[a];
            for (uint32_t i = 0; i < ab.cuantos; i++) lee_forma(p, atrs[ab.primero + i].forma, atrs[ab.primero + i].constante, cu_off);
            if (ab.hijos && prof < 255) {
                pila[prof++] = (int32_t)yo;
                ultimo[prof] = -1;
            }
        }
        if (ndies && etiqueta(dies[0].off == cu_off ? 0 : 0) == DW_TAG_compile_unit) {}
        p = fin_cu;
        ncus++;
    }
    for (uint32_t i = 0; i < ndies; i++)
        if (etiqueta(i) == DW_TAG_compile_unit) {
            Valor b = atributo(i, DW_AT_low_pc);
            if (b.hay) cus[dies[i].cu].bajo = b.u;
        }
}

// los rangos de un DIE (low/high o DW_AT_ranges en .debug_rnglists)
struct Rango { uint64_t lo, hi; };
static int rangos(uint32_t d, Rango* out, int max) {
    Valor lo = atributo(d, DW_AT_low_pc);
    if (lo.hay) {
        Valor hi = atributo(d, DW_AT_high_pc);
        uint64_t h = hi.u;
        const Abrev& a = abrevs[dies[d].abrev];
        for (uint32_t i = 0; i < a.cuantos; i++)
            if (atrs[a.primero + i].nombre == DW_AT_high_pc && atrs[a.primero + i].forma != DW_FORM_addr) h += lo.u;
        out[0] = {lo.u, h};
        return 1;
    }
    Valor r = atributo(d, DW_AT_ranges);
    if (!r.hay || !d_rnglists.p) return 0;
    const unsigned char* p = d_rnglists.p + r.u;
    uint64_t base = cus[dies[d].cu].bajo;
    int n = 0;
    for (;;) {
        unsigned char k = *p++;
        if (k == 0) break;                                                  // end_of_list
        else if (k == 4) { uint64_t a = uleb(p), b = uleb(p); if (n < max) out[n++] = {base + a, base + b}; }   // offset_pair
        else if (k == 5) base = lee<uint64_t>(p);                           // base_address
        else if (k == 6) { uint64_t a = lee<uint64_t>(p), b = lee<uint64_t>(p); if (n < max) out[n++] = {a, b}; }
        else if (k == 7) { uint64_t a = lee<uint64_t>(p), b = uleb(p); if (n < max) out[n++] = {a, a + b}; }
        else if (k == 1) uleb(p);
        else if (k == 2) { uleb(p); uleb(p); }
        else if (k == 3) { uleb(p); uleb(p); }
        else break;
    }
    return n;
}

// ── los archivos del lector ──────────────────────────────────────────────────────────────────────────────
struct Archivo { char nombre[128]; int desp; };
static Archivo archivos[16];
static int narchivos;
static void lee_archivos() {
    const char* s = SONDA_ARCHIVOS;
    while (*s && narchivos < 16) {
        Archivo& a = archivos[narchivos++];
        int k = 0;
        while (*s && *s != ',' && *s != ':' && k < 127) a.nombre[k++] = *s++;
        a.nombre[k] = 0;
        a.desp = 0;
        if (*s == ':') { s++; a.desp = atoi(s); while (*s && *s != ',') s++; }
        if (*s == ',') s++;
    }
}
static const char* base_de(const char* ruta) {
    const char* b = strrchr(ruta, '/');
    return b ? b + 1 : ruta;
}
static int archivo_del_lector(const char* ruta) {        // −1 si no es suyo
    if (!ruta) return -1;
    const char* b = base_de(ruta);
    for (int i = 0; i < narchivos; i++)
        if (!strcmp(archivos[i].nombre, b)) return i;
    return -1;
}

// ── la tabla de líneas ───────────────────────────────────────────────────────────────────────────────────
struct Fila { uint64_t dir; int32_t linea; int16_t archivo; bool stmt, fin; };   // linea: ya combinada; archivo −1: ajeno
static Fila* filas;
static uint32_t nfilas;
static int16_t archivo_de_cu[64][512];       // índice de archivo de la tabla de líneas → archivo del lector (−1 ajeno)

static void lee_lineas() {
    filas = (Fila*)reserva(sizeof(Fila) * (d_line.n + 16));
    const unsigned char* p = d_line.p;
    const unsigned char* fin = d_line.p + d_line.n;
    int ncu = 0;
    while (p < fin && ncu < 64) {
        uint32_t largo = lee<uint32_t>(p);
        const unsigned char* fin_u = p + largo;
        uint16_t version = lee<uint16_t>(p);
        if (version >= 5) p += 2;               // address_size, seg_sel
        uint32_t largo_cab = lee<uint32_t>(p);
        const unsigned char* prog = p + largo_cab;
        uint8_t min_inst = *p++;
        if (version >= 4) p++;                  // max_ops
        bool stmt_def = *p++ != 0;
        int8_t line_base = (int8_t)*p++;
        uint8_t line_range = *p++;
        uint8_t opcode_base = *p++;
        const unsigned char* longitudes = p;
        p += opcode_base - 1;
        int16_t* mapa = archivo_de_cu[ncu];
        for (int i = 0; i < 512; i++) mapa[i] = -1;
        if (version >= 5) {
            // directorios
            uint8_t nf = *p++;
            uint64_t fmt[16][2];
            for (int i = 0; i < nf; i++) fmt[i][0] = uleb(p), fmt[i][1] = uleb(p);
            uint64_t ndir = uleb(p);
            for (uint64_t d = 0; d < ndir; d++)
                for (int i = 0; i < nf; i++) lee_forma(p, (uint16_t)fmt[i][1], 0, 0);
            nf = *p++;
            for (int i = 0; i < nf; i++) fmt[i][0] = uleb(p), fmt[i][1] = uleb(p);
            uint64_t nfich = uleb(p);
            for (uint64_t f = 0; f < nfich; f++) {
                const char* nombre = nullptr;
                for (int i = 0; i < nf; i++) {
                    Valor v = lee_forma(p, (uint16_t)fmt[i][1], 0, 0);
                    if (fmt[i][0] == DW_LNCT_path) {
                        if (fmt[i][1] == DW_FORM_line_strp) nombre = (const char*)d_line_str.p + v.u;
                        else if (fmt[i][1] == DW_FORM_strp) nombre = (const char*)d_str.p + v.u;
                        else nombre = (const char*)v.p;
                    }
                }
                if (f < 512) mapa[f] = (int16_t)archivo_del_lector(nombre);
            }
        } else {
            while (*p) p += strlen((const char*)p) + 1;
            p++;
            uint64_t f = 1;
            while (*p) {
                const char* nombre = (const char*)p;
                p += strlen(nombre) + 1;
                uleb(p); uleb(p); uleb(p);
                if (f < 512) mapa[f] = (int16_t)archivo_del_lector(nombre);
                f++;
            }
            p++;
        }
        p = prog;
        uint64_t dir = 0;
        int64_t linea = 1;
        uint64_t fich = 1;
        bool stmt = stmt_def;
        auto fila = [&](bool final) {
            int16_t a = fich < 512 ? mapa[fich] : -1;
            filas[nfilas++] = {dir, (int32_t)(a >= 0 ? linea + archivos[a].desp : linea), a, stmt, final};
        };
        while (p < fin_u) {
            uint8_t op = *p++;
            if (op >= opcode_base) {
                uint8_t aj = op - opcode_base;
                dir += (aj / line_range) * min_inst;
                linea += line_base + aj % line_range;
                fila(false);
            } else if (op == 0) {
                uint64_t n = uleb(p);
                const unsigned char* q = p + n;
                uint8_t sub = *p++;
                if (sub == DW_LNE_end_sequence) {
                    fila(true);
                    dir = 0, linea = 1, fich = 1, stmt = stmt_def;
                } else if (sub == DW_LNE_set_address) {
                    dir = lee<uint64_t>(p);
                }
                p = q;
            } else switch (op) {
                case DW_LNS_copy: fila(false); break;
                case DW_LNS_advance_pc: dir += uleb(p) * min_inst; break;
                case DW_LNS_advance_line: linea += sleb(p); break;
                case DW_LNS_set_file: fich = uleb(p); break;
                case DW_LNS_set_column: uleb(p); break;
                case DW_LNS_negate_stmt: stmt = !stmt; break;
                case DW_LNS_const_add_pc: dir += ((255 - opcode_base) / line_range) * min_inst; break;
                case DW_LNS_fixed_advance_pc: dir += lee<uint16_t>(p); break;
                default:
                    for (int i = 0; i < longitudes[op - 1]; i++) uleb(p);
            }
        }
        p = fin_u;
        ncu++;
    }
    // por dirección; con la misma dirección, el orden de la secuencia y el final de secuencia antes
    // (ordenación por inserción por tramos: las secuencias ya vienen ordenadas por dentro)
    for (uint32_t i = 1; i < nfilas; i++) {
        Fila x = filas[i];
        uint32_t j = i;
        while (j > 0 && (filas[j - 1].dir > x.dir || (filas[j - 1].dir == x.dir && !filas[j - 1].fin && x.fin))) { filas[j] = filas[j - 1]; j--; }
        filas[j] = x;
    }
}

// ── las funciones del programa y lo que hay dentro ───────────────────────────────────────────────────────
// para cada dirección del texto: la línea del lector (0 si la fila no es suya) y unas marcas
static int32_t* linea_de;        // línea combinada de la fila que contiene la dirección (0 si es ajena)
static int32_t* llamada_de;      // dentro de código de una cabecera metido en una línea del lector: esa línea
static uint8_t* marca;           // 1: principio de línea (como gdb) · 2: principio de una función del programa
static uint64_t tam_texto;
enum { INICIO = 1, FUNCION = 2, PROGRAMA = 4 };   // PROGRAMA: código de una función del lector (también de las que no se entra)
static uint64_t sin_lo[512], sin_hi[512];
static uint32_t nsin;

struct Funcion {
    uint64_t lo, hi, entrada;    // en memoria
    int32_t die;                 // el DIE concreto (con low_pc)
    char nombre[1024];           // como lo da gdb: sin el tipo de retorno
    bool es_main;
};
static Funcion* funcs;
static uint32_t nfuncs;
static int32_t* func_en;         // por dirección de principio de función: índice en funcs (−1)

static uint64_t en_memoria(uint64_t d) { return d + sesgo; }

static void sin_retorno(const char* d, char* out, std::size_t n) {
    int prof = 0;
    std::size_t ult = 0;
    for (std::size_t i = 0; d[i]; i++) {
        char c = d[i];
        if (c == '<' || c == '(' || c == '{' || c == '[') prof++;
        else if (c == '>' || c == ')' || c == '}' || c == ']') prof--;
        else if (c == ' ' && prof == 0) {
            if (!strncmp(d + i + 1, "const", 5) || d[i + 1] == '&' || !strncmp(d + i + 1, "volatile", 8)) continue;
            ult = i + 1;
        }
        if (c == '(' && prof == 1) break;
    }
    strncpy(out, d + ult, n - 1);
    out[n - 1] = 0;
}
static bool en_lista(const char* lista, const char* nombre, std::size_t largo) {
    const char* s = lista;
    while (*s) {
        const char* e = strchr(s, ',');
        std::size_t k = e ? (std::size_t)(e - s) : strlen(s);
        if (k == largo && !strncmp(s, nombre, k)) return true;
        if (!e) break;
        s = e + 1;
    }
    return false;
}
static const char* simbolo_en(uint64_t dir) {          // el nombre decorado del símbolo de esa dirección
    if (!symtab.p) return nullptr;
    auto* s = (const Elf64_Sym*)symtab.p;
    std::size_t n = symtab.n / sizeof(Elf64_Sym);
    const char* mejor = nullptr;
    for (std::size_t i = 0; i < n; i++)
        if (ELF64_ST_TYPE(s[i].st_info) == STT_FUNC && s[i].st_value == dir) {
            const char* nom = (const char*)strtab.p + s[i].st_name;
            if (!mejor || strstr(nom, "D0Ev")) mejor = nom;
        }
    return mejor;
}

static int32_t decl_archivo(uint32_t d) {
    // el operator() de una lambda no lo tiene: cuenta el de su clase, que está dentro de la función que la escribe
    int32_t x = (int32_t)d;
    for (int k = 0; k < 16 && x >= 0; k++) {
        Valor f = heredado((uint32_t)x, DW_AT_decl_file);
        if (f.hay) {
            int cu = (int)dies[x].cu;
            return f.u < 512 ? archivo_de_cu[cu][f.u] : -1;
        }
        x = dies[x].padre;
    }
    return -1;
}

static void lee_funciones() {
    funcs = (Funcion*)reserva(sizeof(Funcion) * 4096);
    struct Cand { uint32_t die; uint64_t lo, hi; int32_t linea; bool d0; char nombre[1024]; };
    Cand* cand = (Cand*)reserva(sizeof(Cand) * 4096);
    uint32_t ncand = 0;
    for (uint32_t i = 0; i < ndies && ncand < 4096; i++) {
        if (etiqueta(i) != DW_TAG_subprogram) continue;
        Rango r[1];
        if (!atributo(i, DW_AT_low_pc).hay || rangos(i, r, 1) != 1) continue;
        int32_t a = decl_archivo(i);
        if (a < 0) continue;
        Cand& c = cand[ncand];
        c.die = i, c.lo = r[0].lo, c.hi = r[0].hi;
        Valor dl = heredado(i, DW_AT_decl_line);
        c.linea = dl.hay ? (int32_t)dl.u + archivos[a].desp : 0;
        const char* sim = simbolo_en(c.lo);
        c.d0 = sim && strstr(sim, "D0Ev");
        const char* deco = sim ? sim : texto_heredado(i, DW_AT_linkage_name);
        int st = -1;
        char* dem = deco ? abi::__cxa_demangle(deco, nullptr, nullptr, &st) : nullptr;
        if (dem && st == 0) sin_retorno(dem, c.nombre, sizeof c.nombre);
        else {
            const char* n = texto_heredado(i, DW_AT_name);
            strncpy(c.nombre, n ? n : "?", sizeof c.nombre - 1);
            c.nombre[sizeof c.nombre - 1] = 0;
        }
        free(dem);
        // operator==, <=>… pedidos con = default: no se entra (comparacion_por_defecto de rastro)
        bool defecto = heredado(i, DW_AT_defaulted).hay && strstr(c.nombre, "operator") &&
                       (strstr(c.nombre, "operator==") || strstr(c.nombre, "operator!=") || strstr(c.nombre, "operator<") || strstr(c.nombre, "operator>"));
        bool de_std = (!strncmp(c.nombre, "std::", 5) || !strncmp(c.nombre, "__gnu_cxx::", 11)) && strncmp(c.nombre, "std::formatter<", 15);
        if (defecto || de_std) continue;
        ncand++;
    }
    // una por (nombre, línea): de un destructor con versión D0, solo la D0 (como funciones_del_programa)
    for (uint32_t i = 0; i < ncand; i++) {
        Cand& c = cand[i];
        bool hay_d0 = false, repetida = false;
        for (uint32_t j = 0; j < ncand; j++) {
            if (c.linea != cand[j].linea || strcmp(c.nombre, cand[j].nombre)) continue;
            if (cand[j].d0) hay_d0 = true;
            if (j < i && cand[j].lo == c.lo) repetida = true;
        }
        if (repetida || (hay_d0 && !c.d0)) continue;
        const char* paren = strchr(c.nombre, '(');
        std::size_t base = paren ? (std::size_t)(paren - c.nombre) : strlen(c.nombre);
        bool es_main = base == 4 && !strncmp(c.nombre, "main", 4);
        if (!es_main && en_lista(SONDA_SIN_ENTRAR, c.nombre, base)) {
            if (nsin < 512) sin_lo[nsin] = en_memoria(c.lo), sin_hi[nsin++] = en_memoria(c.hi);
            continue;
        }
        Funcion& f = funcs[nfuncs++];
        f.lo = en_memoria(c.lo), f.hi = en_memoria(c.hi), f.die = (int32_t)c.die, f.es_main = es_main;
        memcpy(f.nombre, c.nombre, sizeof f.nombre);
        // la entrada: donde empieza la fila siguiente a la del principio
        f.entrada = 0;
        for (uint32_t k = 0; k < nfilas; k++)
            if (filas[k].dir > c.lo) { f.entrada = en_memoria(filas[k].dir); break; }
    }
}

static void prepara_mapas() {
    tam_texto = fin_texto - ini_texto;
    linea_de = (int32_t*)reserva(sizeof(int32_t) * tam_texto);
    llamada_de = (int32_t*)reserva(sizeof(int32_t) * tam_texto);
    marca = (uint8_t*)reserva(tam_texto);
    func_en = (int32_t*)reserva(sizeof(int32_t) * tam_texto);
    // filas: cada una cubre hasta la siguiente
    const Fila* ant = nullptr;
    for (uint32_t i = 0; i < nfilas; i++) {
        const Fila& f = filas[i];
        if (f.fin) { ant = nullptr; continue; }
        uint64_t a = en_memoria(f.dir), b = i + 1 < nfilas ? en_memoria(filas[i + 1].dir) : a + 1;
        if (a < ini_texto || a >= fin_texto) { ant = &f; continue; }
        if (b > fin_texto) b = fin_texto;
        for (uint64_t x = a; x < b; x++) linea_de[x - ini_texto] = f.archivo >= 0 ? f.linea : 0;
        // principio de línea como lo ve gdb: las filas seguidas con la misma línea son una
        if (f.archivo >= 0 && f.stmt && (!ant || ant->linea != f.linea || ant->archivo != f.archivo) && b > a)
            marca[a - ini_texto] |= INICIO;
        ant = &f;
    }
    // código de cabeceras metido en líneas del lector
    Rango r[64];
    for (uint32_t i = 0; i < ndies; i++) {
        if (etiqueta(i) != DW_TAG_inlined_subroutine) continue;
        Valor cf = atributo(i, DW_AT_call_file), cl = atributo(i, DW_AT_call_line);
        if (!cf.hay || !cl.hay) continue;
        int cu = (int)dies[i].cu;
        int a = cf.u < 512 ? archivo_de_cu[cu][cf.u] : -1;
        if (a < 0) continue;
        int n = rangos(i, r, 64);
        for (int k = 0; k < n; k++)
            for (uint64_t x = en_memoria(r[k].lo); x < en_memoria(r[k].hi) && x < fin_texto; x++)
                if (x >= ini_texto && !llamada_de[x - ini_texto]) llamada_de[x - ini_texto] = (int32_t)cl.u + archivos[a].desp;
    }
    // el código del lector, para ver sus llamadas a constructores y destructores (como vigila_vidas de rastro)
    for (uint32_t i = 0; i < nfuncs + nsin; i++) {
        uint64_t lo = i < nfuncs ? funcs[i].lo : sin_lo[i - nfuncs], hi = i < nfuncs ? funcs[i].hi : sin_hi[i - nfuncs];
        for (uint64_t x = lo; x < hi; x++) if (x >= ini_texto && x < fin_texto) marca[x - ini_texto] |= PROGRAMA;
    }
    for (uint64_t x = 0; x < tam_texto; x++) func_en[x] = -1;
    for (uint32_t i = 0; i < nfuncs; i++)
        if (funcs[i].lo >= ini_texto && funcs[i].lo < fin_texto) {
            marca[funcs[i].lo - ini_texto] |= FUNCION;
            func_en[funcs[i].lo - ini_texto] = (int32_t)i;
        }
}


// ── constructores y destructores: a quién llama el programa (vigila_vidas de rastro) ──────────────────────
struct Vida { uint64_t dir; uint8_t que; uint8_t especial; char clase[200]; };   // que: 1 nace, 2 muere · especial: 1 copia, 2 movimiento
static Vida* vidas;
static uint32_t nvidas;

static void quita_plantilla(const char* t, const char* p, char* out, std::size_t n);
static void limpio(const char* t, char* out, std::size_t n);

// «std::vector<int, std::allocator<int> >::~vector()» → clase y método, como partes_de()
static bool partes_de(const char* nombre, char* clase, std::size_t nc, char* metodo, std::size_t nm) {
    char n[1024];
    std::size_t k = 0;
    for (const char* c = nombre; *c && k < sizeof n - 1; c++) {
        if (!strncmp(c, "[abi:", 5)) { while (*c && *c != ']') c++; continue; }
        n[k++] = *c;
    }
    n[k] = 0;
    // desde el primer paréntesis, como rastro_gdb (re.sub(r"\(.*$", "")): un constructor con un paréntesis en sus
    // argumentos de plantilla («variant<char const (&) [11]>») se queda sin reconocer, también allí
    char* paren = strchr(n, '(');
    if (paren && paren != n) *paren = 0;
    int nivel = 0;
    int corte = -1;
    for (int i = 0; n[i]; i++) {
        if (n[i] == '<') nivel++;
        else if (n[i] == '>') nivel--;
        else if (nivel == 0 && n[i] == ':' && n[i + 1] == ':') corte = i;
    }
    if (corte < 0) return false;
    std::size_t lc = (std::size_t)corte < nc - 1 ? (std::size_t)corte : nc - 1;
    memcpy(clase, n, lc);
    clase[lc] = 0;
    strncpy(metodo, n + corte + 2, nm - 1);
    metodo[nm - 1] = 0;
    return true;
}
static void sin_plantilla(const char* t, char* out, std::size_t n) {     // quita lo que va entre <>
    std::size_t k = 0;
    int nivel = 0;
    for (; *t && k < n - 1; t++) {
        if (*t == '<') nivel++;
        else if (*t == '>') nivel--;
        else if (!nivel) out[k++] = *t;
    }
    out[k] = 0;
}
// copia o movimiento: «Clase::Clase(Clase const&)», «Clase::operator=(Clase&&)»
static uint8_t especial_de(const char* nombre, const char* clase_base, const char* metodo) {
    char m[256];
    sin_plantilla(metodo, m, sizeof m);
    if (strcmp(m, clase_base) && strcmp(metodo, "operator=")) return 0;
    const char* a = strchr(nombre, '(');
    if (!a) return 0;
    char arg[512];
    std::size_t k = 0;
    int nivel = 0;
    for (const char* c = a + 1; *c && k < sizeof arg - 1; c++) {
        if (*c == '(') nivel++;
        if (*c == ')') { if (!nivel) break; nivel--; }
        if (*c != ' ') arg[k++] = *c;
    }
    arg[k] = 0;
    std::size_t lb = strlen(clase_base);
    // el argumento termina en Clase&& / Clase const& / empieza por const…Clase&
    auto acaba = [&](const char* suf) {
        std::size_t ls = strlen(suf);
        if (k < lb + ls) return false;
        if (strcmp(arg + k - ls, suf)) return false;
        if (strncmp(arg + k - ls - lb, clase_base, lb)) return false;
        return k - ls - lb == 0 || arg[k - ls - lb - 1] == ':' || arg[k - ls - lb - 1] == 't';   // «const» delante
    };
    if (acaba("&&")) return 2;
    if (acaba("const&")) return 1;
    if (!strncmp(arg, "const", 5) && acaba("&")) return 1;
    return 0;
}
static uint64_t vetos[4096];
static uint32_t nvetos;
static void apunta_vida(uint64_t dir, const char* decorado) {
    if (nvidas >= 16384) return;
    // un constructor con requires (C++20, «Q…» detrás del nombre decorado): el desenredador de gdb no lo
    // entiende y rastro_gdb no lo ve; aquí tampoco, para que las trazas cuenten lo mismo
    for (const char* c = decorado; *c; c++)
        if (c[0] == 'C' && (c[1] == '1' || c[1] == '2' || c[1] == '4') && (c[2] == 'E' || c[2] == 'I')) {
            for (const char* q = c + 3; *q; q++)
                if (q[0] == 'Q' && ((q[1] >= '0' && q[1] <= '9') || q[1] == 'X' || q[1] == 'L' || q[1] == 'N' || q[1] == 'S')) {
                    if (nvetos < 4096) vetos[nvetos++] = dir;     // gdb lo nombra así aunque tenga otro nombre sin requires
                    return;
                }
            break;
        }
    int st = -1;
    char* dem = abi::__cxa_demangle(decorado, nullptr, nullptr, &st);
    if (!dem || st) { free(dem); return; }
    char clase[512], metodo[256], base_[256], mb[256];
    if (!partes_de(dem, clase, sizeof clase, metodo, sizeof metodo)) { free(dem); return; }
    sin_plantilla(clase, base_, sizeof base_);
    const char* ult = base_;
    for (const char* c = base_; *c; c++) if (c[0] == ':' && c[1] == ':') ult = c + 2;
    {   // re.sub(r"<.*>", "", metodo): del primer < al último >
        const char* l = strchr(metodo, '<');
        const char* r = strrchr(metodo, '>');
        std::size_t k = 0;
        for (const char* c = metodo; *c && k < sizeof mb - 1; c++) {
            if (l && r && r > l && c >= l && c <= r) continue;
            mb[k++] = *c;
        }
        mb[k] = 0;
    }
    uint8_t que = metodo[0] == '~' ? 2 : (*ult && !strcmp(mb, ult) ? 1 : 0);
    if (!que || !strcmp(ult, "allocator") || !strcmp(ult, "new_allocator") || !strcmp(ult, "__new_allocator") ||
        !strcmp(ult, "basic_format_string") || !strcmp(ult, "initializer_list")) { free(dem); return; }
    Vida& v = vidas[nvidas++];
    v.dir = dir, v.que = que;
    v.especial = que == 1 ? especial_de(dem, ult, metodo) : 0;
    limpio(clase, v.clase, sizeof v.clase);
    free(dem);
}
static int cmp_vida(const void* a, const void* b) {
    uint64_t x = ((const Vida*)a)->dir, y = ((const Vida*)b)->dir;
    return x < y ? -1 : x > y;
}
static void lee_vidas() {
    vidas = (Vida*)reserva(sizeof(Vida) * 16384);
    auto* eh = (const Elf64_Ehdr*)elf;
    auto* sh = (const Elf64_Shdr*)(elf + eh->e_shoff);
    const char* nombres = (const char*)elf + sh[eh->e_shstrndx].sh_offset;
    // las funciones del ejecutable (constructores de las clases del programa y de plantillas metidas en él)
    if (symtab.p) {
        auto* sy = (const Elf64_Sym*)symtab.p;
        for (std::size_t i = 0; i < symtab.n / sizeof(Elf64_Sym); i++)
            if (ELF64_ST_TYPE(sy[i].st_info) == STT_FUNC && sy[i].st_value) {
                const char* n = (const char*)strtab.p + sy[i].st_name;
                if (!strncmp(n, "_Z", 2) && (strstr(n, "C1E") || strstr(n, "C2E") || strstr(n, "D1E") || strstr(n, "D2E") || strstr(n, "D0E") || strstr(n, "C4E") || strstr(n, "D4E") ||
                                          strstr(n, "C1I") || strstr(n, "C2I") || strstr(n, "C4I")))
                    apunta_vida(en_memoria(sy[i].st_value), n);
            }
    }
    // las de la biblioteca, por la PLT: cada entrada salta por una casilla de la GOT, que la reubicación nombra
    const Elf64_Rela* rela = nullptr;
    std::size_t nrela = 0;
    const Elf64_Sym* dynsym = nullptr;
    const char* dynstr = nullptr;
    for (int i = 0; i < eh->e_shnum; i++) {
        const char* n = nombres + sh[i].sh_name;
        if (!strcmp(n, ".rela.plt")) rela = (const Elf64_Rela*)(elf + sh[i].sh_offset), nrela = sh[i].sh_size / sizeof(Elf64_Rela);
        else if (!strcmp(n, ".dynsym")) dynsym = (const Elf64_Sym*)(elf + sh[i].sh_offset);
        else if (!strcmp(n, ".dynstr")) dynstr = (const char*)elf + sh[i].sh_offset;
    }
    if (rela && dynsym && dynstr)
        for (int i = 0; i < eh->e_shnum; i++) {
            const char* n = nombres + sh[i].sh_name;
            if (strcmp(n, ".plt") && strcmp(n, ".plt.sec")) continue;
            const unsigned char* c = elf + sh[i].sh_offset;
            for (uint64_t o = 0; o + 16 <= sh[i].sh_size; o += 16)
                for (int j = 0; j < 10; j++)
                    if (c[o + j] == 0xff && c[o + j + 1] == 0x25) {          // jmp *disp32(%rip)
                        int32_t disp;
                        memcpy(&disp, c + o + j + 2, 4);
                        uint64_t got = sh[i].sh_addr + o + j + 6 + (int64_t)disp;
                        for (std::size_t r = 0; r < nrela; r++)
                            if (rela[r].r_offset == got) {
                                const char* nm = dynstr + dynsym[ELF64_R_SYM(rela[r].r_info)].st_name;
                                if (!strncmp(nm, "_Z", 2)) apunta_vida(en_memoria(sh[i].sh_addr + o), nm);
                                break;
                            }
                        break;
                    }
        }
    uint32_t quedan = 0;
    for (uint32_t i = 0; i < nvidas; i++) {
        bool vetada = false;
        for (uint32_t k = 0; k < nvetos && !vetada; k++) vetada = vetos[k] == vidas[i].dir;
        if (!vetada) vidas[quedan++] = vidas[i];
    }
    nvidas = quedan;
    qsort(vidas, nvidas, sizeof(Vida), cmp_vida);
#ifdef SONDA_DEPURA
    for (uint32_t i = 0; i < nvidas; i++) { pon("@@D vida "); ponx(vidas[i].dir); pon(" "); pond(vidas[i].que); pon(" "); pon(vidas[i].clase); pon("\n"); }
#endif
}
static const Vida* vida_en(uint64_t dir) {
    uint32_t lo = 0, hi = nvidas;
    while (lo < hi) {
        uint32_t m = (lo + hi) / 2;
        if (vidas[m].dir < dir) lo = m + 1;
        else hi = m;
    }
    return lo < nvidas && vidas[lo].dir == dir ? &vidas[lo] : nullptr;
}

// los nombres de tipo como los escribiría una persona: limpio() de rastro
static void reemplaza(char* t, std::size_t n, const char* de, const char* a) {
    char tmp[1024];
    std::size_t ld = strlen(de), la = strlen(a);
    for (char* p = strstr(t, de); p; p = strstr(p + la, de)) {
        if (strlen(t) - ld + la >= n) return;
        strncpy(tmp, p + ld, sizeof tmp - 1);
        tmp[sizeof tmp - 1] = 0;
        memcpy(p, a, la);
        strcpy(p + la, tmp);
    }
}
static void quita_plantilla(const char* t, const char* p, char* out, std::size_t n) {
    // quita «, p<…>» (el último argumento de siempre)
    std::size_t k = 0;
    std::size_t lp = strlen(p);
    for (std::size_t i = 0; t[i] && k < n - 1;) {
        if (t[i] == ',') {
            std::size_t j = i + 1;
            while (t[j] == ' ') j++;
            if (!strncmp(t + j, p, lp) && t[j + lp] == '<') {
                int nivel = 1;
                j += lp + 1;
                while (t[j] && nivel) { if (t[j] == '<') nivel++; else if (t[j] == '>') nivel--; j++; }
                while (t[j] == ' ' || t[j] == '*' || t[j] == '&') j++;
                i = j;
                continue;
            }
        }
        out[k++] = t[i++];
    }
    out[k] = 0;
}
static void limpio(const char* t, char* out, std::size_t n) {
    char a[1024], b[1024];
    strncpy(a, t, sizeof a - 1);
    a[sizeof a - 1] = 0;
    reemplaza(a, sizeof a, "std::__cxx11::", "std::");
    reemplaza(a, sizeof a, "std::basic_string<char, std::char_traits<char>, std::allocator<char> >", "std::string");
    reemplaza(a, sizeof a, "std::basic_string<char, std::char_traits<char>, std::allocator<char>>", "std::string");
    reemplaza(a, sizeof a, "std::basic_string_view<char, std::char_traits<char> >", "std::string_view");
    reemplaza(a, sizeof a, "std::basic_string_view<char, std::char_traits<char>>", "std::string_view");
    const char* ps[] = {"std::allocator", "std::default_delete", "std::less", "std::hash", "std::equal_to"};
    for (const char* p : ps) {
        quita_plantilla(a, p, b, sizeof b);
        strcpy(a, b);
    }
    // espacios antes de >
    std::size_t k = 0;
    for (std::size_t i = 0; a[i] && k < n - 1; i++) {
        if (a[i] == ' ' && a[i + 1] == '>') continue;
        out[k++] = a[i];
    }
    out[k] = 0;
}

// ── la descripción para el laboratorio: funciones, variables y tipos (JSON) ──────────────────────────────
static uint8_t* tipo_puesto;     // por DIE: 1 si ya se ha escrito
static int32_t* cola;
static uint32_t ncola;
static void pide_tipo(int32_t t) {
    if (t < 0 || tipo_puesto[t]) return;
    tipo_puesto[t] = 1;
    cola[ncola++] = t;
}
static void nombre_calificado(uint32_t d, char* out, std::size_t n) {
    // los nombres de los ámbitos de fuera (namespace, clase) delante, como en gdb
    const char* partes[16];
    int k = 0;
    int32_t x = (int32_t)d;
    while (x >= 0 && k < 16) {
        uint16_t e = etiqueta((uint32_t)x);
        if (e == DW_TAG_compile_unit) break;
        const char* nm = texto((uint32_t)x, DW_AT_name);
        if (!nm) {
            int32_t s = ref((uint32_t)x, DW_AT_specification);
            if (s >= 0) { x = s; continue; }
        }
        if (e == DW_TAG_namespace || e == DW_TAG_structure_type || e == DW_TAG_class_type || e == DW_TAG_union_type || (uint32_t)x == d)
            partes[k++] = nm ? nm : (e == DW_TAG_namespace ? "(anonymous namespace)" : "");
        x = dies[x].padre;
    }
    out[0] = 0;
    std::size_t m = 0;
    for (int i = k - 1; i >= 0; i--) {
        std::size_t l = strlen(partes[i]);
        if (m + l + 3 >= n) break;
        memcpy(out + m, partes[i], l);
        m += l;
        if (i) { memcpy(out + m, "::", 2); m += 2; }
    }
    out[m] = 0;
}
// los tipos por su nombre: algunas clases de la biblioteca (vector) no traen sus argumentos de plantilla en el
// DWARF; se sacan de su nombre y se buscan aquí
static int32_t* indice_nombres;
static uint32_t nindice;
static uint32_t hash_de(const char* s) { uint32_t h = 2166136261u; for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u; return h; }
static bool es_tipo_con_nombre(uint32_t d) {
    uint16_t e = etiqueta(d);
    if (e != DW_TAG_class_type && e != DW_TAG_structure_type && e != DW_TAG_union_type && e != DW_TAG_enumeration_type &&
        e != DW_TAG_base_type && e != DW_TAG_typedef) return false;
    if (!texto(d, DW_AT_name)) return false;
    return e == DW_TAG_typedef || e == DW_TAG_base_type || !atributo(d, DW_AT_declaration).hay;
}
static void prepara_indice() {
    nindice = 1;
    while (nindice < 2 * ndies) nindice <<= 1;
    indice_nombres = (int32_t*)reserva(sizeof(int32_t) * nindice);
    for (uint32_t i = 0; i < nindice; i++) indice_nombres[i] = -1;
    char nombre[2048];
    for (uint32_t d = 0; d < ndies; d++) {
        if (!es_tipo_con_nombre(d)) continue;
        nombre_calificado(d, nombre, sizeof nombre);
        for (uint32_t h = hash_de(nombre) & (nindice - 1);; h = (h + 1) & (nindice - 1)) {
            if (indice_nombres[h] < 0) { indice_nombres[h] = (int32_t)d; break; }
            char otro[2048];
            nombre_calificado((uint32_t)indice_nombres[h], otro, sizeof otro);
            if (!strcmp(otro, nombre)) {
                // mejor una definición (con tamaño) que un typedef
                if (etiqueta((uint32_t)indice_nombres[h]) == DW_TAG_typedef && etiqueta(d) != DW_TAG_typedef) indice_nombres[h] = (int32_t)d;
                break;
            }
        }
    }
}
static int32_t tipo_llamado(const char* nombre) {
    if (!indice_nombres) prepara_indice();
    char otro[2048];
    for (uint32_t h = hash_de(nombre) & (nindice - 1); indice_nombres[h] >= 0; h = (h + 1) & (nindice - 1)) {
        nombre_calificado((uint32_t)indice_nombres[h], otro, sizeof otro);
        if (!strcmp(otro, nombre)) return indice_nombres[h];
    }
    return -1;
}
// los argumentos de plantilla de un nombre («std::vector<int, std::allocator<int> >»): [47,"modificador",-1,tipo,0]
static bool argumentos_del_nombre(const char* nombre, bool primero, bool todos) {
    const char* a = strchr(nombre, '<');
    std::size_t n = strlen(nombre);
    if (!a || n < 2 || nombre[n - 1] != '>') return primero;
    const char* fin = nombre + n - 1;
    int k = 0;
    for (const char* p = a + 1; p < fin;) {
        int prof = 0;
        const char* q = p;
        for (; q < fin; q++) {
            if (*q == '<' || *q == '(' || *q == '[') prof++;
            else if (*q == '>' || *q == ')' || *q == ']') prof--;
            else if (*q == ',' && prof == 0) break;
        }
        char arg[2048];
        while (p < q && *p == ' ') p++;
        std::size_t l = (std::size_t)(q - p);
        while (l && p[l - 1] == ' ') l--;
        if (l >= sizeof arg) l = sizeof arg - 1;
        memcpy(arg, p, l);
        arg[l] = 0;
        p = q < fin ? q + 1 : fin;
        if (!primero) pon(",");
        primero = false;
        if ((arg[0] >= '0' && arg[0] <= '9') || arg[0] == '-') { pon("[48,\"\","); pon(arg); pon(",0,0]"); continue; }
        const char* nm = arg;
        const char* modif = "";
        if (!strncmp(nm, "const ", 6)) { nm += 6; modif = "const"; }
        char limpio_[2048];
        std::size_t m = strlen(nm);
        memcpy(limpio_, nm, m + 1);
        if (m && limpio_[m - 1] == '*') { limpio_[--m] = 0; while (m && limpio_[m - 1] == ' ') limpio_[--m] = 0; modif = *modif ? "const*" : "*"; }
        int32_t d = tipo_llamado(limpio_);
        pon("[47,\"");
        pon(modif);
        pon("\",-1,");
        if (d >= 0) { pond(dies[d].off); if (todos || k < 2) pide_tipo(d); } else pon("0");
        pon(",0]");
        k++;
    }
    return primero;
}
static void pon_tipo(uint32_t t) {
    uint16_t e = etiqueta(t);
    char nombre[2048];
    nombre_calificado(t, nombre, sizeof nombre);
    // de los tipos de la biblioteca solo hacen falta el nombre, el tamaño y los argumentos de la plantilla (el
    // laboratorio conoce por dentro string, vector, map…); sus miembros harían la descripción enorme
    bool biblioteca = (!strncmp(nombre, "std::", 5) || !strncmp(nombre, "__gnu_cxx::", 11)) && strncmp(nombre, "std::pair<", 10);
    int argumentos = 0;
    bool todos = !strncmp(nombre, "std::variant<", 13);
    pon("[");
    pond(dies[t].off);
    pon(",");
    pond(e);
    pon(",");
    ponjson(nombre);
    pon(",");
    Valor tam = atributo(t, DW_AT_byte_size);
    pond(tam.hay ? tam.u : 0);
    pon(",");
    int32_t sub = ref(t, DW_AT_type);
    if (sub >= 0) { pond(dies[sub].off); pide_tipo(sub); } else pon("0");
    pon(",");
    Valor enc = atributo(t, DW_AT_encoding);
    pond(enc.hay ? enc.u : 0);
    pon(",[");
    // miembros, bases, parámetros de plantilla, enumeradores, dimensiones
    bool primero = true;
    int32_t paquete = -1;           // los argumentos de una plantilla variádica van dentro de un paquete (0x4107)
    for (int32_t h = dies[t].hijo; h >= 0 || paquete >= 0; h = h >= 0 ? dies[h].hermano : -1) {
        if (h < 0) { h = dies[paquete].hermano; paquete = -1; if (h < 0) break; }
        uint16_t eh = etiqueta((uint32_t)h);
        if (eh == DW_TAG_GNU_template_parameter_pack && dies[h].hijo >= 0 && paquete < 0) { paquete = h; h = dies[h].hijo; eh = etiqueta((uint32_t)h); }
        if (eh != DW_TAG_member && eh != DW_TAG_inheritance && eh != DW_TAG_template_type_param && eh != DW_TAG_template_value_param &&
            eh != DW_TAG_enumerator && eh != DW_TAG_subrange_type && eh != DW_TAG_variant_part)
            continue;
        if (biblioteca && eh != DW_TAG_template_type_param && eh != DW_TAG_template_value_param) continue;
        bool pide = !biblioteca || eh != DW_TAG_template_type_param || todos || argumentos < 2;
        if (eh == DW_TAG_template_type_param) argumentos++;
        if (eh == DW_TAG_member && atributo((uint32_t)h, DW_AT_external).hay) continue;        // static
        if (!primero) pon(",");
        primero = false;
        pon("[");
        pond(eh);
        pon(",");
        const char* nm = texto((uint32_t)h, DW_AT_name);
        ponjson(nm ? nm : "");
        pon(",");
        Valor loc = atributo((uint32_t)h, eh == DW_TAG_enumerator || eh == DW_TAG_template_value_param ? DW_AT_const_value : (eh == DW_TAG_subrange_type ? DW_AT_upper_bound : DW_AT_data_member_location));
        if (eh == DW_TAG_subrange_type && !loc.hay) {
            loc = atributo((uint32_t)h, DW_AT_count);
            if (loc.hay) loc.u -= 1;
        }
        if (loc.hay) { if (loc.p && !loc.n) pon("0"); else pond(loc.u); } else pon("-1");
        pon(",");
        int32_t ht = ref((uint32_t)h, DW_AT_type);
        if (ht >= 0 && pide) { pond(dies[ht].off); pide_tipo(ht); } else if (ht >= 0) pond(dies[ht].off); else pon("0");
        pon(",");
        pond(atributo((uint32_t)h, DW_AT_artificial).hay ? 1 : 0);
        pon("]");
    }
    if (biblioteca && !argumentos && e != DW_TAG_typedef) argumentos_del_nombre(nombre, primero, todos);
    pon("]]");
}
static void pon_variables(uint32_t d, bool& primero) {
    for (int32_t h = dies[d].hijo; h >= 0; h = dies[h].hermano) {
        uint16_t e = etiqueta((uint32_t)h);
        if (e == DW_TAG_lexical_block) {
            Rango r[16];
            int n = rangos((uint32_t)h, r, 16);
            if (!primero) pon(",");
            primero = false;
            pon("[\"{\",[");
            for (int k = 0; k < n; k++) {
                if (k) pon(",");
                pond(en_memoria(r[k].lo));
                pon(",");
                pond(en_memoria(r[k].hi));
            }
            pon("]]");
            pon_variables((uint32_t)h, primero);
            pon(",[\"}\"]");
            continue;
        }
        if (e != DW_TAG_variable && e != DW_TAG_formal_parameter) continue;
        Valor loc = atributo((uint32_t)h, DW_AT_location);
        if (!loc.hay || !loc.p || !loc.n) continue;
        const unsigned char* q = loc.p;
        int64_t fb = 0;
        bool deref = false;     // un objeto pasado por valor que en realidad llega por referencia (std::string…)
        if (*q == DW_OP_fbreg) { q++; fb = sleb(q); deref = q < loc.p + loc.n && *q == 0x06; }
        else continue;          // a -O0, todas en el marco
        int32_t t = ref((uint32_t)h, DW_AT_type);
        if (t < 0) { int32_t o = ref((uint32_t)h, DW_AT_abstract_origin); if (o >= 0) t = ref((uint32_t)o, DW_AT_type); }
        const char* nm = texto_heredado((uint32_t)h, DW_AT_name);
        Valor dl = heredado((uint32_t)h, DW_AT_decl_line);
        int a = decl_archivo((uint32_t)h);
        if (!primero) pon(",");
        primero = false;
        pon("[");
        ponjson(nm ? nm : "");
        pon(",");
        pon(fb < 0 ? "-" : "");
        pond((uint64_t)(fb < 0 ? -fb : fb));
        pon(",");
        if (t >= 0) { pond(dies[t].off); pide_tipo(t); } else pon("0");
        pon(",");
        pond(dl.hay ? dl.u + (a >= 0 ? archivos[a].desp : 0) : 0);
        pon(",");
        pond(e == DW_TAG_formal_parameter ? 1 : 0);
        pon(",");
        pond(atributo((uint32_t)h, DW_AT_artificial).hay ? 1 : 0);
        pon(deref ? ",1]" : ",0]");
    }
}
static void pon_descripcion() {
    tipo_puesto = (uint8_t*)reserva(ndies + 1);
    cola = (int32_t*)reserva(sizeof(int32_t) * (ndies + 1));
    pon("@@T {\"funciones\":[");
    for (uint32_t i = 0; i < nfuncs; i++) {
        if (i) pon(",");
        const Funcion& f = funcs[i];
        pon("[");
        ponjson(f.nombre);
        pon(",");
        pond(f.lo);
        pon(",");
        pond(f.hi);
        pon(",[");
        bool primero = true;
        pon_variables((uint32_t)f.die, primero);
        pon("],");
        // lo que devuelve (su tipo), para leer rax o xmm0 al volver
        int32_t rt = -1;
        for (int32_t x = f.die, k = 0; x >= 0 && rt < 0 && k < 8; k++) {
            rt = ref((uint32_t)x, DW_AT_type);
            int32_t s2 = ref((uint32_t)x, DW_AT_specification);
            if (s2 < 0) s2 = ref((uint32_t)x, DW_AT_abstract_origin);
            x = s2;
        }
        if (rt >= 0) { pond(dies[rt].off); pide_tipo(rt); } else pon("0");
        // la línea de su llave final (la de su última instrucción) y la de su declaración
        int32_t fin = 0;
        for (uint32_t k = 0; k < nfilas; k++)
            if (filas[k].archivo >= 0 && filas[k].linea > 0 && en_memoria(filas[k].dir) <= f.hi - 1 && en_memoria(filas[k].dir) >= f.lo) fin = filas[k].linea;
        pon(",");
        pond((uint64_t)fin);
        pon(",");
        Valor dl = heredado((uint32_t)f.die, DW_AT_decl_line);
        int ad = decl_archivo((uint32_t)f.die);
        pond(dl.hay ? dl.u + (ad >= 0 ? archivos[ad].desp : 0) : 0);
        pon("]");
    }
    // las líneas del lector que tienen código
    pon("],\"lineas\":[");
    int32_t maxl = 0;
    for (uint32_t k = 0; k < nfilas; k++) if (filas[k].archivo >= 0 && filas[k].linea > maxl) maxl = filas[k].linea;
    uint8_t* hay = (uint8_t*)reserva((std::size_t)maxl + 1);
    for (uint32_t k = 0; k < nfilas; k++) if (filas[k].archivo >= 0 && filas[k].linea > 0) hay[filas[k].linea] = 1;
    bool pl = true;
    for (int32_t l = 1; l <= maxl; l++) if (hay[l]) { if (!pl) pon(","); pl = false; pond((uint64_t)l); }
    pon("],\"tipos\":[");
    for (uint32_t i = 0; i < ncola; i++) {
        if (i) pon(",");
        pon_tipo((uint32_t)cola[i]);
    }
    pon("]}\n");
}

// ── el montón: operator new y delete del programa ────────────────────────────────────────────────────────
struct Bloque { uint64_t dir, tam; bool vivo, contado, avisado; unsigned char* copia; };
static Bloque* bloques;
static uint32_t nbloques;
static unsigned char* almacen_copias;
static std::size_t usado_copias, tam_copias;
static bool vigilando;           // desde que empieza main
static bool dentro;              // el manejador o la sonda están trabajando: lo suyo no cuenta

// cada petición y cada liberación se escribe al momento, en orden con los constructores y destructores
static void* nuevo(std::size_t n) {
    bool antes = dentro;
    dentro = true;                 // el manejador no mira lo que hace la sonda
    void* p = std::malloc(n ? n : 1);
    if (p && vigilando && !antes && nbloques < 65536) {
        bloques[nbloques++] = {(uint64_t)p, n, true, false, false, nullptr};
        pon("@@N ");
        ponx((uint64_t)p);
        pon(" ");
        pond(n);
        pon("\n");
    }
    dentro = antes;
    if (!p) throw std::bad_alloc{};
    return p;
}
static void libera(void* p) {
    if (!p) return;
    bool antes = dentro;
    dentro = true;
    int32_t suelto = -1;
    if (vigilando && !antes)
        for (uint32_t i = nbloques; i-- > 0;)
            if (bloques[i].dir == (uint64_t)p && bloques[i].vivo) {
                bloques[i].vivo = false;
                pon("@@L ");
                ponx((uint64_t)p);
                pon("\n");
                suelto = (int32_t)i;
                break;
            }
    std::free(p);
    // lo que deja free en el bloque (el enlace de su lista, revuelto): un puntero a ninguna parte que gdb no
    // puede seguir, y que el laboratorio necesita para fallar donde falla gdb
    if (suelto >= 0 && bloques[suelto].tam >= 16) {
        pon("@@M ");
        ponx((uint64_t)p);
        pon(" ");
        ponb64((const unsigned char*)p, 16);
        pon("\n");
    }
    dentro = antes;
}

// ── el seguimiento ───────────────────────────────────────────────────────────────────────────────────────
struct Marco {
    uint64_t cfa, lo, hi, entrada;
    uint64_t pc;           // la última instrucción suya que se ha ejecutado (en los de fuera, la llamada)
    int32_t func;
    int32_t ref;           // la línea de la última parada en él (−1: todavía ninguna)
    int32_t linea;         // la línea de la última instrucción suya que se ha ejecutado
    uint64_t rsp;          // el rsp de esa instrucción: su marco va de ahí al cfa
    bool nuevo, vuelta;    // nació mientras volaba una excepción · ha vuelto pasando por la biblioteca
    uint32_t llamada;
    unsigned char* copia;  // lo que se escribió de él la última vez
    uint64_t copia_lo, copia_n;
};
static Marco marcos[512];
static int nmarcos;
static uint64_t dir_lanza, dir_recoge;
static bool vuelo, salio;
static int64_t pend_catch = -1;
static int32_t ultima_linea = -1;
static uint32_t npasos, nllamadas;
static int32_t ultima_pila[512];
static int nultima_pila = -1;
static unsigned char escrito[1 << 16];
static std::size_t nescrito;

struct Pendiente { uint64_t vuelta, rbp, dir, desde; const Vida* v; };
static Pendiente pendientes[256];
static int npendientes;

static int32_t linea_en(uint64_t rip) { return rip >= ini_texto && rip < fin_texto ? linea_de[rip - ini_texto] : 0; }

// los bytes de [a, a+n) que han cambiado respecto a la copia, en tramos
static void diferencias(uint64_t a, const unsigned char* ahora, unsigned char* copia, std::size_t n, bool todo) {
    std::size_t i = 0;
    while (i < n) {
        if (!todo && ahora[i] == copia[i]) { i++; continue; }
        std::size_t j = i, igual = 0;
        while (j < n && (todo || igual < 8)) {
            if (!todo && ahora[j] == copia[j]) igual++;
            else igual = 0;
            j++;
        }
        std::size_t fin = todo ? n : j - igual;
        pon("@@M ");
        ponx(a + i);
        pon(" ");
        ponb64(ahora + i, fin - i);
        pon("\n");
        i = j;
    }
    memcpy(copia, ahora, n);
}
static unsigned char* copia_de(std::size_t n) {
    if (usado_copias + n > tam_copias) return nullptr;
    unsigned char* p = almacen_copias + usado_copias;
    usado_copias += n;
    return p;
}

// las cadenas fijas a las que señala algo (const char*, string_view): el laboratorio no tiene esa memoria
static uint64_t ini_ro, fin_ro, ini_datos, fin_datos;
static uint64_t cadenas_puestas[4096];
static uint32_t ncadenas;
static void mira_punteros(const unsigned char* p, std::size_t n, int hondo = 0) {
    for (std::size_t i = 0; i + 8 <= n; i += 8) {
        uint64_t x;
        memcpy(&x, p + i, 8);
        // un objeto fijo del programa (en .data.rel.ro, .data o .bss: el de std::source_location, un global):
        // sus primeros bytes, una vez, y las cadenas a las que señalan
        if (hondo == 0 && x >= ini_datos && x < fin_datos) {
            bool ya = false;
            for (uint32_t k = 0; k < ncadenas; k++) if (cadenas_puestas[k] == x) { ya = true; break; }
            if (ya || ncadenas >= 4096) continue;
            cadenas_puestas[ncadenas++] = x;
            std::size_t l = fin_datos - x < 64 ? fin_datos - x : 64;
            pon("@@C ");
            ponx(x);
            pon(" ");
            ponb64((const unsigned char*)x, l);
            pon("\n");
            mira_punteros((const unsigned char*)x, l & ~(std::size_t)7, 1);
            continue;
        }
        if (x < ini_ro || x >= fin_ro) continue;
        bool ya = false;
        for (uint32_t k = 0; k < ncadenas; k++) if (cadenas_puestas[k] == x) { ya = true; break; }
        if (ya || ncadenas >= 4096) continue;
        cadenas_puestas[ncadenas++] = x;
        const unsigned char* s = (const unsigned char*)x;
        std::size_t l = 0;
        while (x + l < fin_ro && l < 512 && s[l]) l++;
        std::size_t m = l + (x + l < fin_ro ? 1 : 0);
        // al menos 32 bytes: también puede ser un objeto fijo (std::source_location en un ejecutable sin PIE)
        if (m < 32) m = fin_ro - x < 32 ? fin_ro - x : 32;
        pon("@@C ");
        ponx(x);
        pon(" ");
        ponb64(s, m);
        pon("\n");
        if (hondo == 0) mira_punteros(s, m & ~(std::size_t)7, 1);
    }
}

static void para(int32_t linea) {
    if (npasos >= SONDA_MAX_PASOS || totsal > SONDA_MAX_BYTES) {
        if (!cortado) { pon("@@K\n"); cortado = true; }
        return;
    }
    npasos++;
    if (nescrito) {
        pon("@@W ");
        ponb64(escrito, nescrito);
        pon("\n");
        nescrito = 0;
    }
    pon("@@P ");
    pond((uint64_t)linea);
    pon(" ");
    ponx(nmarcos ? marcos[nmarcos - 1].rsp : 0);
    for (int i = nmarcos - 1; i >= 0; i--) {
        const Marco& m = marcos[i];
        pon(" ");
        pond((uint64_t)m.func);
        pon(":");
        ponx(m.cfa);
        pon(":");
        pond((uint64_t)(m.linea > 0 ? m.linea : 0));
        pon(":");
        pond(m.llamada);
        pon(":");
        ponx(m.pc - m.lo);
    }
    pon("\n");
    // el montón: los bytes de los bloques nuevos y lo que ha cambiado en los vivos
    for (uint32_t i = 0; i < nbloques; i++) {
        Bloque& b = bloques[i];
        if (!b.vivo) { b.copia = nullptr; continue; }
        if (!b.contado) {
            b.contado = true;
            if ((b.copia = copia_de(b.tam))) diferencias(b.dir, (const unsigned char*)b.dir, b.copia, b.tam, true);
        } else if (b.copia) {
            diferencias(b.dir, (const unsigned char*)b.dir, b.copia, b.tam, false);
        }
        mira_punteros((const unsigned char*)b.dir, b.tam);
    }
    // la pila entera, de la parada a main (también los marcos de la biblioteca que hay entre medias: un objeto
    // pasado por valor puede vivir en uno de ellos), con la zona roja de la función de dentro. Se compara con
    // lo último que se contó: en [conocido, hi) la sombra es lo que ya sabe el laboratorio
    if (nmarcos) {
        static unsigned char* sombra;
        static uint64_t hi, conocido;
        const std::size_t CAP = 1u << 20;
        if (!sombra) { sombra = (unsigned char*)reserva(CAP); hi = marcos[0].cfa; conocido = hi; }
        if (sombra && marcos[0].cfa == hi) {
            uint64_t lo = marcos[nmarcos - 1].rsp ? marcos[nmarcos - 1].rsp - 128 : marcos[nmarcos - 1].cfa;
            if (lo < hi - CAP) lo = hi - CAP;
            if (lo < conocido) {
                diferencias(lo, (const unsigned char*)lo, sombra + (lo - (hi - CAP)), conocido - lo, true);
                mira_punteros((const unsigned char*)lo, conocido - lo);
                conocido = lo;
            }
            uint64_t desde = lo;
            diferencias(desde, (const unsigned char*)desde, sombra + (desde - (hi - CAP)), hi - desde, false);
            mira_punteros((const unsigned char*)desde, hi - desde);
        }
    }
}

static void para_aqui(Marco& m, int32_t linea) {
    m.ref = linea;
    m.linea = linea;
    nultima_pila = nmarcos;
    for (int i = 0; i < nmarcos; i++) ultima_pila[i] = marcos[i].func;
    para(linea);
}

static void cada_instruccion(uint64_t rip, uint64_t rsp, const ucontext_t* uc) {
    if (rip == dir_lanza) {
        vuelo = true;
        uint64_t obj = (uint64_t)uc->uc_mcontext.gregs[REG_RDI], ti = (uint64_t)uc->uc_mcontext.gregs[REG_RSI];
        const char* n = *(const char* const*)(ti + 8);
        pon("@@X lanza ");
        ponx(obj);
        pon(" ");
        ponx(*(const uint64_t*)(obj + 8));       // las de la biblioteca: el texto del mensaje, con su cabecera delante
        pon(" ");
        pond(nmarcos ? (uint64_t)marcos[nmarcos - 1].func : 0);
        pon(" ");
        pond(nmarcos && marcos[nmarcos - 1].linea > 0 ? (uint64_t)marcos[nmarcos - 1].linea : 0);
        // el mensaje de las de la biblioteca (runtime_error…): una cadena con su cabecera delante (longitud,
        // capacidad, cuenta), en un bloque del montón que sigue vivo; solo se lee si el bloque es del programa
        uint64_t msj = *(const uint64_t*)(obj + 8);
        bool hay_texto = false;
        for (uint32_t i = 0; i < nbloques; i++) {
            const Bloque& b = bloques[i];
            if (!b.vivo || msj < b.dir + 24 || msj >= b.dir + b.tam) continue;
            uint64_t k = *(const uint64_t*)(msj - 24);
            if (k < 4096 && msj + k < b.dir + b.tam && ((const char*)msj)[k] == 0) { hay_texto = true; pon(" "); ponb64((const unsigned char*)msj, (std::size_t)k); }
            break;
        }
        // la clase, desenredada (como c++filt -t): al final, porque puede llevar espacios
        if (!hay_texto) pon(" -");
        pon(" ");
        const char* crudo = n ? (*n == '*' ? n + 1 : n) : "?";
        int st = -1;
        propia = true;
        char* dem = abi::__cxa_demangle(crudo, nullptr, nullptr, &st);
        propia = false;
        pon(st == 0 && dem ? dem : crudo);
        if (dem) std::free(dem);
        pon("\n");
        return;
    }
    if (rip == dir_recoge) {
        if (vuelo) { vuelo = false; pend_catch = (int64_t)*(const uint64_t*)rsp; pon("@@X recoge\n"); }
        return;
    }
    if (rip < ini_texto || rip >= fin_texto) {
        salio = true;
        // lo que escribe el programa por stdout o stderr (juntos, como en un terminal): write(1 o 2, …) justo antes de la instrucción syscall
        const unsigned char* c = (const unsigned char*)rip;
        if (c[0] == 0x0f && c[1] == 0x05 && uc->uc_mcontext.gregs[REG_RAX] == 1 && (uc->uc_mcontext.gregs[REG_RDI] == 1 || uc->uc_mcontext.gregs[REG_RDI] == 2)) {
            const unsigned char* b = (const unsigned char*)uc->uc_mcontext.gregs[REG_RSI];
            std::size_t n = (std::size_t)uc->uc_mcontext.gregs[REG_RDX];
            if (n > sizeof escrito - nescrito) n = sizeof escrito - nescrito;
            memcpy(escrito + nescrito, b, n);
            nescrito += n;
        }
        return;
    }
    // ¿han vuelto funciones?
    bool quitado = false;
    while (nmarcos && marcos[nmarcos - 1].cfa <= rsp) { nmarcos--; quitado = true; }
    if (quitado && nmarcos && (salio || !(marcos[nmarcos - 1].lo <= rip && rip < marcos[nmarcos - 1].hi)))
        marcos[nmarcos - 1].vuelta = true;
    salio = false;
    uint64_t k = rip - ini_texto;
    // las llamadas a constructores y destructores en el código del lector, también en las funciones en las
    // que no se entra: el evento al volver
    if ((marca[k] & PROGRAMA) && vigilando) {
        const unsigned char* ins = (const unsigned char*)rip;
        uint64_t rbp = (uint64_t)uc->uc_mcontext.gregs[REG_RBP];
        // la vuelta de una llamada a un constructor o un destructor: el evento
        for (int i = npendientes - 1; i >= 0; i--)
            if (pendientes[i].vuelta == rip && pendientes[i].rbp == rbp) {
                const Pendiente& p = pendientes[i];
                pon("@@V ");
                pon(p.v->que == 1 ? "nace " : "muere ");
                ponx(p.dir);
                pon(" ");
                ponx(rbp);
                pon(" ");
                pond(p.v->especial);
                pon(" ");
                ponx(p.desde);
                pon(" ");
                pon(p.v->clase);
                pon("\n");
                for (int j = i; j + 1 < npendientes; j++) pendientes[j] = pendientes[j + 1];
                npendientes--;
                break;
            }
        // una llamada directa (call rel32) a un constructor o un destructor
        if (ins[0] == 0xe8) {
            int32_t rel;
            memcpy(&rel, ins + 1, 4);
            const Vida* v = vida_en(rip + 5 + (int64_t)rel);
#ifdef SONDA_DEPURA
            if (v) { pon("@@D llamada "); ponx(rip); pon(" "); pon(v->clase); pon("\n"); }
#endif
            if (v && npendientes < 256)
                pendientes[npendientes++] = {rip + 5, rbp, (uint64_t)uc->uc_mcontext.gregs[REG_RDI], v->especial ? (uint64_t)uc->uc_mcontext.gregs[REG_RSI] : 0, v};
        }
    }
    if ((marca[k] & FUNCION) && nmarcos < 512) {
        const Funcion& f = funcs[func_en[k]];
        if (!f.es_main || nmarcos == 0) {
            Marco& m = marcos[nmarcos++];
            m = Marco{};
            m.cfa = rsp + 8, m.lo = f.lo, m.hi = f.hi, m.entrada = f.entrada, m.func = func_en[k];
            m.ref = -1, m.linea = -1, m.nuevo = vuelo, m.llamada = ++nllamadas;
            if (f.es_main) vigilando = true;
        }
    }
    if (!nmarcos) return;
    Marco& m = marcos[nmarcos - 1];
    if (!(m.lo <= rip && rip < m.hi)) return;
    m.rsp = rsp;
    m.pc = rip;
    const unsigned char* ins = (const unsigned char*)rip;
    uint64_t rbp = (uint64_t)uc->uc_mcontext.gregs[REG_RBP];
    // ret de una función en la que se ha entrado: lo que devuelve (rax y xmm0)
    if (ins[0] == 0xc3 && m.ref >= 0 && !funcs[m.func].es_main && rsp + 8 == m.cfa) {
        uint64_t x0 = 0;
        if (uc->uc_mcontext.fpregs) memcpy(&x0, &uc->uc_mcontext.fpregs->_xmm[0], 8);
        pon("@@R ");
        pond((uint64_t)m.func);
        pon(" ");
        ponx((uint64_t)uc->uc_mcontext.gregs[REG_RAX]);
        pon(" ");
        ponx(x0);
        pon("\n");
    }
    int32_t linea = linea_de[k];
    if (m.vuelta && !linea && llamada_de[k]) { m.vuelta = false; m.ref = llamada_de[k]; m.linea = llamada_de[k]; }
    if (!linea) return;
    ultima_linea = linea;
    m.linea = linea;
    if (pend_catch >= 0) {
        int32_t l = linea_en((uint64_t)pend_catch);
        if (l) m.ref = l;
        pend_catch = -1;
        for (int i = 0; i < nmarcos; i++) marcos[i].nuevo = false;
    }
    if (m.ref < 0) {
        if (rip == m.entrada) para_aqui(m, linea);
        return;
    }
    if (vuelo && !m.nuevo) return;
    if (m.vuelta) {
        m.vuelta = false;
        if (llamada_de[k]) m.ref = llamada_de[k];
        else if (marca[k] & INICIO) para_aqui(m, linea);
        else m.ref = linea;
        return;
    }
    if ((marca[k] & INICIO) && linea != m.ref) para_aqui(m, linea);
}

static void trampa(int, siginfo_t*, void* c) {
    if (dentro) return;
    auto* uc = static_cast<ucontext_t*>(c);
    dentro = true;
    cada_instruccion((uint64_t)uc->uc_mcontext.gregs[REG_RIP], (uint64_t)uc->uc_mcontext.gregs[REG_RSP], uc);
    dentro = false;
}

static void apaga() { asm volatile("pushfq; andq $~0x100, (%%rsp); popfq" ::: "memory", "cc"); }
static void enciende() { asm volatile("pushfq; orq $0x100, (%%rsp); popfq" ::: "memory", "cc"); }

static void al_terminar() {
    std::fflush(stdout);          // lo que quede en el búfer, todavía con la trampa encendida
    apaga();
    dentro = true;
    if (nescrito) { pon("@@W "); ponb64(escrito, nescrito); pon("\n"); nescrito = 0; }
    pon("@@F\n");
    vacia();
}
static void mortal(int s) {
    apaga();
    dentro = true;
    // si la señal llega dentro de una función que aún no se ha enseñado, se enseña ese momento
    if (nmarcos && ultima_linea > 0) {
        bool igual = nultima_pila == nmarcos;
        for (int i = 0; igual && i < nmarcos; i++) igual = ultima_pila[i] == marcos[i].func;
        if (!igual) {
            Marco& m = marcos[nmarcos - 1];
            m.linea = ultima_linea;
            para(ultima_linea);
        }
    }
    if (nescrito) { pon("@@W "); ponb64(escrito, nescrito); pon("\n"); nescrito = 0; }
    pon("@@S ");
    pond((uint64_t)s);
    pon("\n");
    vacia();
    signal(s, SIG_DFL);
    raise(s);
}

// las zonas de memoria que se pueden leer (para saber, como gdb, qué puntero señala a ninguna parte)
static void pon_mapa() {
    int fd = open("/proc/self/maps", O_RDONLY);
    if (fd < 0) return;
    const std::size_t TAM = 1u << 20;
    char* b = (char*)reserva(TAM);
    std::size_t n = 0;
    for (ssize_t k; b && n < TAM - 1 && (k = read(fd, b + n, TAM - 1 - n)) > 0;) n += (std::size_t)k;
    close(fd);
    if (!b) return;
    b[n] = 0;
    pon("@@A");
    uint64_t fin_zona = 0;     // las zonas seguidas van juntas
    for (char* l = b; *l;) {
        char* fin = strchr(l, '\n');
        if (fin) *fin = 0;
        char* g = strchr(l, '-');
        char* e = g ? strchr(g, ' ') : nullptr;
        if (g && e && e[1] == 'r') {
            *g = 0;
            *e = 0;
            uint64_t lo = strtoull(l, nullptr, 16), hi = strtoull(g + 1, nullptr, 16);
            if (lo != fin_zona) { if (fin_zona) { ponx(fin_zona); } pon(" "); ponx(lo); pon(" "); }
            fin_zona = hi;
        }
        if (!fin) break;
        l = fin + 1;
    }
    if (fin_zona) ponx(fin_zona);
    pon("\n");
}
// el trabajo de leer el ejecutable, en una pila aparte: así la pila del programa queda como la dejaría él solo
// (con los mismos restos debajo de main que con gdb)
static bool preparada;
static void prepara() {
    sal = (char*)reserva(TAM_SAL);
    if (!sal) return;
    lee_archivos();
    if (!lee_ejecutable()) { pon("@@E no se puede leer el ejecutable\n"); vacia(); return; }
    lee_abreviaturas();
    lee_dies();
    lee_lineas();
    lee_funciones();
    prepara_mapas();
    lee_vidas();
    // las cadenas fijas: .rodata
    {
        auto* eh = (const Elf64_Ehdr*)elf;
        auto* sh = (const Elf64_Shdr*)(elf + eh->e_shoff);
        const char* nombres = (const char*)elf + sh[eh->e_shstrndx].sh_offset;
        for (int i = 0; i < eh->e_shnum; i++)
        {
            const char* nm = nombres + sh[i].sh_name;
            if (!strcmp(nm, ".rodata")) { ini_ro = en_memoria(sh[i].sh_addr); fin_ro = ini_ro + sh[i].sh_size; }
            if (!strcmp(nm, ".data.rel.ro") || !strcmp(nm, ".data") || !strcmp(nm, ".bss")) {
                uint64_t a = en_memoria(sh[i].sh_addr), z = a + sh[i].sh_size;
                if (!ini_datos || a < ini_datos) ini_datos = a;
                if (z > fin_datos) fin_datos = z;
            }
        }
    }
    bloques = (Bloque*)reserva(sizeof(Bloque) * 65536);
    tam_copias = 1u << 28;
    almacen_copias = (unsigned char*)reserva(tam_copias);
    pon_descripcion();
    pon_mapa();
    dir_lanza = (uint64_t)dlsym(RTLD_DEFAULT, "__cxa_throw");
    dir_recoge = (uint64_t)dlsym(RTLD_DEFAULT, "__cxa_begin_catch");
    preparada = true;
}
__attribute__((constructor(101))) static void empieza() {
    propia = true;
    static ucontext_t aqui, alli;
    const std::size_t tam_pila = 8u << 20;
    void* pila = reserva(tam_pila);
    if (pila && getcontext(&alli) == 0) {
        alli.uc_stack.ss_sp = pila;
        alli.uc_stack.ss_size = tam_pila;
        alli.uc_link = &aqui;
        makecontext(&alli, prepara, 0);
        swapcontext(&aqui, &alli);
    }
    propia = false;
    if (!preparada) return;
    // el manejador, en su propia pila
    static char pila_alt[1 << 16];
    stack_t ss{};
    ss.ss_sp = pila_alt;
    ss.ss_size = sizeof pila_alt;
    sigaltstack(&ss, nullptr);
    struct sigaction sa{};
    sa.sa_sigaction = trampa;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigaction(SIGTRAP, &sa, nullptr);
    for (int s : {SIGSEGV, SIGFPE, SIGABRT, SIGBUS, SIGILL}) {
        struct sigaction m{};
        m.sa_handler = mortal;
        m.sa_flags = SA_ONSTACK;
        sigaction(s, &m, nullptr);
    }
    atexit(al_terminar);
    std::setvbuf(stdout, nullptr, _IONBF, 0);       // sin búfer, como vigia.cpp con gdb: ni malloc de búfer ni retrasos
    vacia();
    enciende();
}

}  // namespace sonda_

void* operator new(std::size_t n) { return sonda_::nuevo(n); }
void* operator new[](std::size_t n) { return sonda_::nuevo(n); }
void operator delete(void* p) noexcept { sonda_::libera(p); }
void operator delete[](void* p) noexcept { sonda_::libera(p); }
void operator delete(void* p, std::size_t) noexcept { sonda_::libera(p); }
void operator delete[](void* p, std::size_t) noexcept { sonda_::libera(p); }

// malloc, calloc, realloc y free del programa: los de glibc, salvo mientras trabaja la sonda
extern "C" void* malloc(std::size_t n) { return sonda_::propia ? sonda_::de_arena(n) : __libc_malloc(n); }
extern "C" void free(void* p) { if (!sonda_::en_arena(p)) __libc_free(p); }
extern "C" void* calloc(std::size_t a, std::size_t b) {
    if (!sonda_::propia) return __libc_calloc(a, b);
    void* p = sonda_::de_arena(a * b);
    if (p) memset(p, 0, a * b);
    return p;
}
extern "C" void* realloc(void* p, std::size_t n) {
    if (sonda_::en_arena(p) || (sonda_::propia && !p)) {
        void* q = sonda_::de_arena(n);
        if (q && p) { std::size_t v = *((const std::size_t*)p - 2); memcpy(q, p, v < n ? v : n); }
        return q;
    }
    return __libc_realloc(p, n);
}
