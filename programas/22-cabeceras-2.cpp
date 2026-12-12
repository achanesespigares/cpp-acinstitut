// ── sala.h ──
#pragma once

int butacas(int filas, int por_fila);

// ── sala.cpp ──
#include "sala.h"

int butacas(int filas, long por_fila) {
    return filas * por_fila;
}

// ── main.cpp ──
#include <print>

#include "sala.h"

int main() {
    const int aforo = butacas(20, 12);
    std::println("Caben {}", aforo);
}
