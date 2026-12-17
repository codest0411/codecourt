#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <string_view>
#include <vector>

#include "codecourt/evidence/EvidenceItem.hpp"
#include "codecourt/ranking/ScoreBreakdown.hpp"

namespace codecourt::reasoning {

/// @brief Stance emitted by an individual analytical jury.
enum class JuryStance { SUPPORT, CONFLICT, ABSTAINED };

/// @brief Converts JuryStance to canonical uppercase string.
[[nodiscard]] std::string toString(JuryStance stance);

/// @brief Verdict returned by a single independent Jury for a target suspect.
struct JuryVerdict {
    std::string jury_id;
    std::string jury_name;
    JuryStance stance{JuryStance::ABSTAINED};
    std::string rationale;
    std::vector<std::string> cited_artifact_ids;
};

/// @brief Aggregated Parallel Jury report preserving conflicts and deduplication audit.
struct JuryReport {
    std::string target_suspect;
    int consensus_supporting{0};
    int total_juries{5};
    int deduplicated_score{0};
    bool is_statistical_probability{false};
    int merged_duplicate_citations{0};
    std::vector<JuryVerdict> verdicts;
};

/// @brief Runs the 5 independent analytical juries in parallel and deduplicates shared artifacts.
class ParallelJuryEngine {
public:
    /// @brief Evaluates target_suspect across Git History, Execution, Source Code, Test Coverage,
    /// and Regression juries.
    [[nodiscard]] static JuryReport evaluate(
        const ranking::RankedSuspect& target_suspect,
        const std::vector<evidence::EvidenceItem>& evidence_items, bool has_git_history,
        int worker_threads = 0);

    /// @brief Serializes JuryReport matching schemas/jury_report.schema.json.
    [[nodiscard]] static nlohmann::json toJson(std::string_view case_id, const JuryReport& report);
};

}  // namespace codecourt::reasoning
