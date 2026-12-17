#pragma once

#include <string>
#include <vector>

#include "codecourt/cases/Case.hpp"
#include "codecourt/evidence/EvidenceItem.hpp"
#include "codecourt/ranking/ScoreBreakdown.hpp"
#include "codecourt/suspects/Suspect.hpp"

namespace codecourt::graph {

/// @brief Typed edge in the Evidence Graph connecting Case, Crime Scene, Suspects, Witnesses, and
/// Evidence.
struct EvidenceEdge {
    std::string from_id;
    std::string to_id;
    std::string label;
    std::string style;  // solid | dashed
};

/// @brief Builds and serializes the Evidence Graph to Graphviz DOT and JSON.
class EvidenceGraph {
public:
    /// @brief Constructs an Evidence Graph from a Case, ranked suspects, witnesses, and evidence.
    [[nodiscard]] static EvidenceGraph build(
        const cases::Case& case_record, const std::vector<ranking::RankedSuspect>& suspects,
        const std::vector<suspects::Witness>& witnesses,
        const std::vector<evidence::EvidenceItem>& evidence_items);

    /// @brief Exports Graphviz DOT representation for graph.dot.
    [[nodiscard]] std::string toDot() const;

    /// @brief Exports JSON node/edge representation.
    [[nodiscard]] nlohmann::json toJson() const;

private:
    std::string case_id_;
    std::string crime_scene_label_;
    std::vector<ranking::RankedSuspect> suspects_;
    std::vector<suspects::Witness> witnesses_;
    std::vector<evidence::EvidenceItem> evidence_items_;
    std::vector<EvidenceEdge> edges_;
};

}  // namespace codecourt::graph
