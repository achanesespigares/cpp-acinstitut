// vigia.cpp · avisa a gdb de cada bloque que el programa pide o devuelve al montón.
// C++ pide memoria con operator new y la devuelve con operator delete, y deja que cualquier programa
// ponga los suyos. Estos hacen lo mismo que los de la biblioteca y además llaman a rastro_evento,
// donde gdb escucha. La salida, sin búfer: cada texto llega a la terminal en cuanto se escribe.
#include <cstdio>
#include <cstdlib>
#include <new>
extern "C" __attribute__((noinline)) void rastro_evento(int tipo, void *p, std::size_t tam) { __asm__ volatile("" : : "r"(tipo), "r"(p), "r"(tam) : "memory"); }
__attribute__((constructor)) static void sin_bufer() { std::setvbuf(stdout, nullptr, _IONBF, 0); }
static void *pide(std::size_t n) { void *p = std::malloc(n ? n : 1); if (!p) throw std::bad_alloc{}; rastro_evento(1, p, n); return p; }
static void suelta(void *p) noexcept { if (p) rastro_evento(2, p, 0); std::free(p); }
void *operator new(std::size_t n) { return pide(n); }
void *operator new[](std::size_t n) { return pide(n); }
void operator delete(void *p) noexcept { suelta(p); }
void operator delete[](void *p) noexcept { suelta(p); }
void operator delete(void *p, std::size_t) noexcept { suelta(p); }
void operator delete[](void *p, std::size_t) noexcept { suelta(p); }
