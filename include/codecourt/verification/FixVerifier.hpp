#pragma once

#include <chrono>
#include <filesystem>
#include <string>
#include <vector>

#include "codecourt/cases/Case.hpp"
#include "codecourt/platform/Result.hpp"

namespace codecourt::verification {

/// @brief Options for `codecourt verify-fix`.
struct VerificationOptions {
    std::filesystem::path project_root;
    std::string test_filter;
    std::chrono::seconds timeout{120};
    bool dry_run{false};
};

/// @brief Outcome of isolated working-tree fix verification.
struct VerificationResult {
    bool verified{false};
    int target_tests_passed{0};
    int regression_tests_passed{0};
    int regression_tests_failed{0};
    std::string summary;
    std::string test_output;
    std::vector<std::string> planned_actions;
};

/// @brief Verifies working-tree fixes in an isolated copy against the original failure & regression
/// tests.
class FixVerifier {
public:
    /// @brief Copies the current working tree into an isolated sandbox, builds, and runs tests.
    [[nodiscard]] static platform::Result<VerificationResult> verifyFix(
        const cases::Case& case_record, const VerificationOptions& options);
};

}  // namespace codecourt::verification
