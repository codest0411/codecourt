#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace codecourt::evidence {

/// @brief Courtroom polarity of an EvidenceItem.
enum class EvidencePolarity { PROSECUTOR, DEFENCE, CONTEXT };

/// @brief Ranking dimension or penalty category for an EvidenceItem.
enum class RankingFactor {
    STACK_TRACE_INVOLVEMENT,
    FAILED_TEST_COVERAGE,
    RELEVANT_GIT_CHANGES,
    DEPENDENCY_PROXIMITY,
    REPRODUCTION_EVIDENCE,
    SIMILAR_PREVIOUS_FAILURES,
    CONTRADICTION_PENALTY,
    CONTEXT
};

/// @brief Source location and optional Git commit reference for an EvidenceItem.
struct EvidenceLocation {
    std::string file;
    int start_line{0};
    int end_line{0};
    std::string commit_sha;
};

/// @brief Normalized, inspectable forensic evidence record with deterministic artifact_id.
struct EvidenceItem {
    std::string evidence_id;
    std::string artifact_id;
    std::string suspect_id;
    EvidencePolarity polarity{EvidencePolarity::CONTEXT};
    RankingFactor factor{RankingFactor::CONTEXT};
    std::string source_analyzer;
    EvidenceLocation location;
    std::string summary;
    int raw_weight{0};
};

/// @brief Converts EvidencePolarity to canonical uppercase string.
[[nodiscard]] std::string toString(EvidencePolarity polarity);

/// @brief Converts RankingFactor to canonical uppercase string.
[[nodiscard]] std::string toString(RankingFactor factor);

/// @brief Returns the strict maximum weight cap (25/20/15/15/20/5) for a factor.
[[nodiscard]] int factorMaxWeight(RankingFactor factor) noexcept;

/// @brief Computes deterministic artifact_id SHA-256 key for deduplication across juries.
[[nodiscard]] std::string computeArtifactId(std::string_view source_type,
                                            std::string_view canonical_path, int start_line,
                                            int end_line, std::string_view detail);

/// @brief Serializes a collection of EvidenceItems matching schemas/evidence.schema.json.
[[nodiscard]] nlohmann::json toJson(std::string_view case_id,
                                    const std::vector<EvidenceItem>& items);

}  // namespace codecourt::evidence
