// ── sala.h ──
#pragma once

#include <string>

class Sala {
public:
    Sala(std::string nombre, int filas, int por_fila);
    int aforo() const;

private:
    std::string nombre_;
    int filas_;
    int por_fila_;
};

template <typename T>
T mayor(const T& a, const T& b) {
    return a < b ? b : a;
}

// ── sala.cpp ──
#include "sala.h"

#include <utility>

Sala::Sala(std::string nombre, int filas, int por_fila)
    : nombre_{std::move(nombre)}, filas_{filas}, por_fila_{por_fila} {}

int Sala::aforo() const {
    return filas_ * por_fila_;
}

// ── main.cpp ──
#include <print>

#include "sala.h"

int main() {
    const Sala grande{"Grande", 20, 12};
    const Sala sotano{"Sótano", 8, 10};
    const int mas = mayor(grande.aforo(), sotano.aforo());
    std::println("La mayor tiene {} butacas", mas);
}
