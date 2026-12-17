#pragma once

#include <chrono>
#include <filesystem>
#include <string>
#include <vector>

#include "codecourt/cases/Case.hpp"
#include "codecourt/evidence/EvidenceItem.hpp"
#include "codecourt/platform/Result.hpp"

namespace codecourt::reproduction {

/// @brief Options controlling isolated Failure Reproduction and Counterfactual Debugging.
struct ReproductionOptions {
    std::filesystem::path project_root;
    std::string test_filter;
    std::string revision;  // optional Git revision / counterfactual baseline
    std::chrono::seconds timeout{120};
    bool dry_run{false};
};

/// @brief Outcome of baseline failure reproduction + counterfactual revision probe.
struct ReproductionResult {
    bool baseline_reproduced{false};
    bool counterfactual_revision_tested{false};
    bool counterfactual_revision_passed{false};
    std::string tested_revision;
    std::string build_output;
    std::string test_output;
    std::string summary;
    std::vector<std::string> planned_actions;
    std::vector<evidence::EvidenceItem> generated_evidence;
};

/// @brief Executes isolated Failure Reproduction and Counterfactual Debugging in temporary copies.
class ReproductionEngine {
public:
    /// @brief Runs baseline reproduction (and optional counterfactual revision check) without
    /// touching project_root.
    [[nodiscard]] static platform::Result<ReproductionResult> reproduce(
        const cases::Case& case_record, const ReproductionOptions& options);
};

}  // namespace codecourt::reproduction
