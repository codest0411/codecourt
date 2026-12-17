#include <catch2/catch_test_macros.hpp>

#include "codecourt/utilities/Sha256.hpp"

TEST_CASE("Sha256 matches standard NIST test vectors", "[unit][utilities]") {
    REQUIRE(codecourt::utilities::sha256Hex("") ==
            "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    REQUIRE(codecourt::utilities::sha256Hex("abc") ==
            "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}
