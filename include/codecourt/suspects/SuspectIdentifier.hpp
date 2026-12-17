#pragma once

#include <vector>

#include "codecourt/ast/SourceAnalyzer.hpp"
#include "codecourt/cases/Case.hpp"
#include "codecourt/git/GitHistoryAnalyzer.hpp"
#include "codecourt/suspects/Suspect.hpp"
#include "codecourt/traces/StackFrame.hpp"
#include "codecourt/traces/TestResultAnalyzer.hpp"

namespace codecourt::suspects {

/// @brief Result of suspect nomination and witness discovery.
struct SuspectDiscoveryResult {
    std::vector<SuspectCandidate> candidates;
    std::vector<Witness> witnesses;
};

/// @brief Nominates suspect functions from crime scene, stack frames, diffs, and dependencies.
class SuspectIdentifier {
public:
    /// @brief Identifies candidate suspects and neighboring witnesses deterministically.
    [[nodiscard]] static SuspectDiscoveryResult identify(
        const cases::CrimeScene& crime_scene, const ast::SourceAnalysisResult& source_info,
        const traces::ParsedStackTrace& stack_trace, const traces::TestSuiteResult& test_results,
        const git::GitAnalysisResult& git_info);
};

}  // namespace codecourt::suspects
