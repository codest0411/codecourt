#include <catch2/catch_test_macros.hpp>

#include "codecourt/traces/TestResultAnalyzer.hpp"

using namespace codecourt::traces;

TEST_CASE("TestResultAnalyzer parses Catch2, GoogleTest, and CTest outputs safely",
          "[unit][traces]") {
    SECTION("Catch2 text failure") {
        const std::string output =
            "-------------------------------------------------------------------------------\n"
            "Discount calculation applies percentage\n"
            "-------------------------------------------------------------------------------\n"
            "tests/test_calc.cpp(19): FAILED:\n"
            "  REQUIRE( calculateDiscountedTotal(100.0, 15) == 85.0 )\n"
            "with expansion:\n"
            "  100.0 == 85.0\n";
        const auto res = TestResultAnalyzer::parseOutput(output);
        REQUIRE(res.failed_tests == 1);
        REQUIRE(res.failures.front().test_name == "Discount calculation applies percentage");
        REQUIRE(res.failures.front().file == "tests/test_calc.cpp");
        REQUIRE(res.failures.front().line == 19);
    }

    SECTION("GoogleTest failure") {
        const std::string output =
            "src/billing_test.cpp(42): error: Expected equality of these values:\n"
            "[  FAILED  ] BillingTest.DiscountRounding (2 ms)\n"
            "[       OK ] BillingTest.TaxRate (1 ms)\n";
        const auto res = TestResultAnalyzer::parseOutput(output);
        REQUIRE(res.total_tests == 2);
        REQUIRE(res.passed_tests == 1);
        REQUIRE(res.failed_tests == 1);
        REQUIRE(res.failures.front().test_name == "BillingTest.DiscountRounding");
        REQUIRE(res.failures.front().line == 42);
    }

    SECTION("CTest summary") {
        const std::string output =
            "1/2 Test #1: CalcTests ........................***Failed    0.02 sec\n"
            "2/2 Test #2: SmokeTests .......................   Passed    0.01 sec\n";
        const auto res = TestResultAnalyzer::parseOutput(output);
        REQUIRE(res.total_tests == 2);
        REQUIRE(res.passed_tests == 1);
        REQUIRE(res.failed_tests == 1);
    }

    SECTION("Combined CTest and GoogleTest output deduplicates by test_name") {
        const std::string output =
            "tests/billing_test.cpp(24): error: Expected 85.0, observed 100.0\n"
            "[  FAILED  ] BillingTest.DiscountRounding (1 ms)\n"
            "1/2 Test #1: BillingTest.DiscountRounding .....***Failed    0.01 sec\n"
            "[       OK ] BillingTest.TaxRate (1 ms)\n"
            "2/2 Test #2: BillingTest.TaxRate ..............   Passed    0.01 sec\n";
        const auto res = TestResultAnalyzer::parseOutput(output);
        REQUIRE(res.total_tests == 2);
        REQUIRE(res.passed_tests == 1);
        REQUIRE(res.failed_tests == 1);
        REQUIRE(res.failures.front().framework == "googletest");
        REQUIRE(res.failures.front().file == "tests/billing_test.cpp");
        REQUIRE(res.failures.front().line == 24);
    }
}
