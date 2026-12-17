#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "codecourt/ast/SourceAnalyzer.hpp"
#include "codecourt/traces/TestResultAnalyzer.hpp"

namespace codecourt::coverage {

/// @brief Coverage signal linking a function to failing vs. passing tests.
struct CoverageSlice {
    std::string function_name;
    std::string file;
    int covered_by_failing_tests{0};
    int covered_by_passing_tests{0};
    bool exclusive_to_failing{false};
    bool from_llvm_cov{false};
};

/// @brief Analyzes llvm-cov JSON exports or static test-to-function execution slices.
class CoverageAnalyzer {
public:
    /// @brief Parses llvm-cov JSON if available, or derives call-path test coverage slices.
    [[nodiscard]] static std::vector<CoverageSlice> analyze(
        const std::filesystem::path& project_root, const ast::SourceAnalysisResult& source_info,
        const traces::TestSuiteResult& test_results);
};

}  // namespace codecourt::coverage
