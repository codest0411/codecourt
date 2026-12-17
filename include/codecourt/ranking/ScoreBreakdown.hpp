#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace codecourt::ranking {

/// @brief Exact 6-factor integer weights summing to 100 plus Defence penalty deductions.
struct ScoreBreakdown {
    int stack_trace_involvement{0};    // max 25
    int failed_test_coverage{0};       // max 20
    int relevant_git_changes{0};       // max 15
    int dependency_proximity{0};       // max 15
    int reproduction_evidence{0};      // max 20
    int similar_previous_failures{0};  // max 5
    int defence_penalty{0};            // subtracted from raw sum
    int contributing_factors{0};       // count of non-zero positive factors (0..6)

    /// @brief Computes clamped [0, 100] deterministic heuristic score.
    [[nodiscard]] int finalScore() const noexcept;
};

/// @brief Ranked suspect output with deterministic breakdown and cited evidence IDs.
struct RankedSuspect {
    int rank{1};
    std::string suspect_id;
    std::string file;
    int start_line{0};
    int end_line{0};
    ScoreBreakdown breakdown;
    int heuristic_score{0};
    int max_score{100};
    bool is_statistical_probability{false};
    std::vector<std::string> cited_evidence_ids;
    std::vector<std::string> defence_notes;
};

/// @brief Complete ranking outcome including INCONCLUSIVE guard status.
struct RankingResult {
    bool is_inconclusive{false};
    std::string inconclusive_reason;
    std::vector<RankedSuspect> suspects;
    int deduplicated_artifact_count{0};
};

/// @brief Serializes RankingResult matching schemas/suspects.schema.json.
[[nodiscard]] nlohmann::json toJson(std::string_view case_id, const RankingResult& result);

}  // namespace codecourt::ranking
