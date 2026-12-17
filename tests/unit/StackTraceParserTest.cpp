#include <catch2/catch_test_macros.hpp>

#include "codecourt/traces/StackTraceParser.hpp"

using namespace codecourt::traces;

TEST_CASE("StackTraceParser extracts GCC/LLDB and MSVC frames and preserves unparsed lines",
          "[unit][traces]") {
    const std::string raw =
        "#0 0x004012a0 in BillingEngine::calculateTotal() at /repo/src/billing.cpp:184\n"
        "#1 0x00401500 in main at /repo/src/main.cpp:22\n"
        "corrupted binary garbage ^^^\n"
        "[2] InvoiceBuilder::build() at src\\invoice.cpp(45)\n";

    const auto parsed = StackTraceParser::parse(raw, "/repo");
    REQUIRE(parsed.frames.size() == 3);
    REQUIRE(parsed.frames[0].file == "src/billing.cpp");
    REQUIRE(parsed.frames[0].line == 184);
    REQUIRE(parsed.frames[0].is_user_code);
    REQUIRE(parsed.frames[1].function == "main");
    REQUIRE_FALSE(parsed.frames[1].is_user_code);
    REQUIRE(parsed.frames[2].file == "src/invoice.cpp");
    REQUIRE(parsed.frames[2].line == 45);
    REQUIRE(parsed.unparsed_lines.size() == 1);
}

TEST_CASE("StackTraceParser does not treat GoogleTest/Catch2 assertion lines as stack frames",
          "[unit][traces]") {
    const std::string raw =
        "tests/billing_test.cpp(24): error: Expected equality of these values: Expected 85\n"
        "#0 0x00401000 in BillingEngine::calculateTotal at src/billing.cpp:12\n";

    const auto parsed = StackTraceParser::parse(raw);
    REQUIRE(parsed.frames.size() == 1);
    REQUIRE(parsed.frames.front().function == "BillingEngine::calculateTotal");
    REQUIRE(parsed.frames.front().file == "src/billing.cpp");
    REQUIRE(parsed.unparsed_lines.size() == 1);
}
