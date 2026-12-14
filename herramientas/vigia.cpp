// vigia.cpp · avisa a gdb de cada bloque que el programa pide o devuelve al montón.
// C++ pide memoria con operator new y la devuelve con operator delete, y deja que cualquier programa
// ponga los suyos. Estos hacen lo mismo que los de la biblioteca y además llaman a rastro_evento,
// donde gdb escucha. La salida, sin búfer: cada texto llega a la terminal en cuanto se escribe.
#include <cstdio>
#include <cstdlib>
#include <new>
extern "C" __attribute__((noinline)) void rastro_evento(int tipo, void *p, std::size_t tam) { __asm__ volatile("" : : "r"(tipo), "r"(p), "r"(tam) : "memory"); }
__attribute__((constructor)) static void sin_bufer() { std::setvbuf(stdout, nullptr, _IONBF, 0); }
// malloc, calloc, realloc y free del programa: se enlaza con -Wl,--wrap=malloc,--wrap=free,--wrap=calloc,--wrap=realloc,
// que cambia sus llamadas (las del programa, no las de las bibliotecas) por las de aquí; __real_ son las de verdad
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
static void *pide(std::size_t n) { void *p = __real_malloc(n ? n : 1); if (!p) throw std::bad_alloc{}; rastro_evento(1, p, n); return p; }
static void suelta(void *p) noexcept { if (p) rastro_evento(2, p, 0); __real_free(p); }
void *operator new(std::size_t n) { return pide(n); }
void *operator new[](std::size_t n) { return pide(n); }
void operator delete(void *p) noexcept { suelta(p); }
void operator delete[](void *p) noexcept { suelta(p); }
void operator delete(void *p, std::size_t) noexcept { suelta(p); }
void operator delete[](void *p, std::size_t) noexcept { suelta(p); }
