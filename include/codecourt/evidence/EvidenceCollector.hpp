#pragma once

#include <string>
#include <vector>

#include "codecourt/ast/SourceAnalyzer.hpp"
#include "codecourt/cases/Case.hpp"
#include "codecourt/coverage/CoverageAnalyzer.hpp"
#include "codecourt/evidence/EvidenceItem.hpp"
#include "codecourt/git/GitHistoryAnalyzer.hpp"
#include "codecourt/suspects/Suspect.hpp"
#include "codecourt/traces/StackFrame.hpp"
#include "codecourt/traces/TestResultAnalyzer.hpp"

namespace codecourt::evidence {

/// @brief Aggregates normalized Prosecutor, Defence, and Context evidence deterministically.
class EvidenceCollector {
public:
    /// @brief Adds an item, assigning sequential deterministic evidence_id (EV-0001...).
    void addItem(EvidenceItem item);

    /// @brief Adds multiple items in order.
    void addItems(const std::vector<EvidenceItem>& items);

    /// @brief Returns all collected items in deterministic order.
    [[nodiscard]] const std::vector<EvidenceItem>& items() const noexcept { return items_; }

    /// @brief Filters items targeting a specific suspect_id.
    [[nodiscard]] std::vector<EvidenceItem> forSuspect(std::string_view suspect_id) const;

    /// @brief Collects normalized Prosecutor, Defence, and Context evidence from forensic
    /// analyzers.
    [[nodiscard]] static EvidenceCollector collectFromAnalyzers(
        const cases::CrimeScene& crime_scene,
        const std::vector<suspects::SuspectCandidate>& candidates,
        const std::vector<suspects::Witness>& witnesses,
        const traces::ParsedStackTrace& stack_trace, const traces::TestSuiteResult& test_results,
        const ast::SourceAnalysisResult& source_info, const git::GitAnalysisResult& git_info,
        const std::vector<coverage::CoverageSlice>& coverage_slices,
        const std::vector<cases::CaseIndexEntry>& historical_cases);

private:
    std::vector<EvidenceItem> items_;
};

}  // namespace codecourt::evidence
