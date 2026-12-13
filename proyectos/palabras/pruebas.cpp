#include <catch2/catch_test_macros.hpp>

#include <string>
#include <string_view>
#include <vector>

#include "palabras.h"

TEST_CASE("letra mira los bytes de UTF-8") {
    const std::string s = "SEÑOR, ¿×?";
    CHECK(letra(s, 0) == 1);   // S
    CHECK(letra(s, 2) == 2);   // Ñ, dos bytes: 0xC3 0x91
    CHECK(letra(s, 3) == 0);   // el segundo byte de la Ñ, solo, no es una letra
    CHECK(letra(s, 6) == 0);   // la coma
    CHECK(letra(s, 8) == 0);   // ¿, dos bytes que no son una letra
    CHECK(letra(s, 10) == 0);  // ×, el signo de multiplicar
}

TEST_CASE("minusculas conserva las tildes") {
    std::string s = "ÁNIMO, SEÑOR";
    minusculas(s);
    CHECK(s == "ánimo, señor");
}

TEST_CASE("palabras corta en todo lo que no es una letra") {
    const std::string s = "don Quijote—el de la Mancha—, 1605";
    const std::vector<std::string_view> esperadas = {"don", "Quijote", "el", "de", "la", "Mancha"};
    CHECK(palabras(s) == esperadas);
}

TEST_CASE("cuenta ordena por veces y, si empatan, por bytes") {
    const std::vector<std::string_view> todas = {"y", "de", "que", "de", "y", "que", "que"};
    const std::vector<Cuenta> lista = cuenta(todas);
    REQUIRE(lista.size() == 3);
    CHECK(lista[0].palabra == "que");
    CHECK(lista[1].palabra == "de");
    CHECK(lista[2].palabra == "y");
    CHECK(lista[2].veces == 2);
}
