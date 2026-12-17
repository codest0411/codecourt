#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "codecourt/cases/CaseStatus.hpp"

namespace codecourt::cases {

/// @brief Failure location (Crime Scene) recorded on a Case.
struct CrimeScene {
    std::string test_name;
    std::string file;
    int line{0};
    std::string function;
    std::string failure_summary;
};

/// @brief Deterministic Bug DNA fingerprint and Bug Family Tree classification.
struct BugDNAInfo {
    std::string fingerprint;
    std::vector<std::string> family_path;
};

/// @brief Final Verdict record attached to a Case (heuristic score, never probability).
struct CaseVerdict {
    std::string outcome{"PENDING"};  // PENDING | SUSPECT_RANKED | INCONCLUSIVE
    std::string top_suspect;
    int heuristic_score{0};
    int max_score{100};
    bool is_statistical_probability{false};
    std::string jury_support;
    int jury_combined_score{0};
    std::string inconclusive_reason;
};

/// @brief Single lifecycle state transition entry in Case history.
struct CaseHistoryEntry {
    CaseStatus from{CaseStatus::CREATED};
    CaseStatus to{CaseStatus::CREATED};
    std::string at;
    std::string reason;
};

/// @brief Complete persistent Case record stored in .codecourt/cases/<id>/case.json.
struct Case {
    std::string schema_version{"1.0.0"};
    std::string case_id;
    std::string title;
    CaseStatus status{CaseStatus::CREATED};
    std::string created_at;
    std::string updated_at;
    CrimeScene crime_scene;
    BugDNAInfo bug_dna;
    CaseVerdict verdict;
    std::vector<CaseHistoryEntry> history;
};

/// @brief Summary entry stored in .codecourt/index.json.
struct CaseIndexEntry {
    std::string case_id;
    std::string title;
    CaseStatus status{CaseStatus::CREATED};
    std::string created_at;
    std::string updated_at;
    std::string top_suspect;
    int heuristic_score{0};
    std::string dna_fingerprint;
};

/// @brief Serializes a Case to canonical JSON matching schemas/case.schema.json.
[[nodiscard]] nlohmann::json toJson(const Case& c);

/// @brief Deserializes a Case from JSON.
[[nodiscard]] Case caseFromJson(const nlohmann::json& j);

}  // namespace codecourt::cases
