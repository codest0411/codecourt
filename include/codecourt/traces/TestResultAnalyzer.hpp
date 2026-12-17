#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace codecourt::traces {

/// @brief Outcome of a single parsed unit test case.
struct TestCaseOutcome {
    std::string test_name;
    std::string framework;  // catch2 | googletest | ctest | generic
    bool passed{false};
    std::string file;
    int line{0};
    std::string failure_summary;
    std::string raw_excerpt;
};

/// @brief Aggregated parsed test execution suite result.
struct TestSuiteResult {
    int total_tests{0};
    int passed_tests{0};
    int failed_tests{0};
    std::vector<TestCaseOutcome> outcomes;
    std::vector<TestCaseOutcome> failures;
};

/// @brief Parses CTest, Catch2, GoogleTest, and generic assertion outputs using RE2.
class TestResultAnalyzer {
public:
    /// @brief Parses stdout/stderr/XML test output deterministically.
    [[nodiscard]] static TestSuiteResult parseOutput(std::string_view raw_output,
                                                     std::string_view test_filter = "");
};

}  // namespace codecourt::traces
