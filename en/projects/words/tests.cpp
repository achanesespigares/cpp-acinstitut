#include <catch2/catch_test_macros.hpp>

#include <string>
#include <string_view>
#include <vector>

#include "words.h"

TEST_CASE("letter looks at the bytes of UTF-8") {
    const std::string s = "SEÑOR, ¿×?";
    CHECK(letter(s, 0) == 1);   // S
    CHECK(letter(s, 2) == 2);   // Ñ, two bytes: 0xC3 0x91
    CHECK(letter(s, 3) == 0);   // the second byte of the Ñ, on its own, isn't a letter
    CHECK(letter(s, 6) == 0);   // the comma
    CHECK(letter(s, 8) == 0);   // ¿, two bytes that aren't a letter
    CHECK(letter(s, 10) == 0);  // ×, the multiplication sign
}

TEST_CASE("lowercase keeps the accents") {
    std::string s = "ÁNIMO, SEÑOR";
    lowercase(s);
    CHECK(s == "ánimo, señor");
}

TEST_CASE("words cuts at everything that isn't a letter") {
    const std::string s = "don Quijote—el de la Mancha—, 1605";
    const std::vector<std::string_view> expected = {"don", "Quijote", "el", "de", "la", "Mancha"};
    CHECK(words(s) == expected);
}

TEST_CASE("count sorts by times and, if tied, by bytes") {
    const std::vector<std::string_view> all = {"y", "de", "que", "de", "y", "que", "que"};
    const std::vector<Count> list = count(all);
    REQUIRE(list.size() == 3);
    CHECK(list[0].word == "que");
    CHECK(list[1].word == "de");
    CHECK(list[2].word == "y");
    CHECK(list[2].times == 2);
}
