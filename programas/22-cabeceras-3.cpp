// ── sala.h ──
#pragma once

int butacas(int filas, int por_fila) {
    return filas * por_fila;
}

// ── informe.cpp ──
#include <print>

#include "sala.h"

void informe() {
    std::println("Aforo: {}", butacas(20, 12));
}

// ── main.cpp ──
#include "sala.h"

void informe();

int main() {
    informe();
    return butacas(1, 1) - 1;
}
