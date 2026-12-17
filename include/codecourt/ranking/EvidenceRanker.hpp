#pragma once

#include <vector>

#include "codecourt/evidence/EvidenceItem.hpp"
#include "codecourt/ranking/ScoreBreakdown.hpp"
#include "codecourt/suspects/Suspect.hpp"

namespace codecourt::ranking {

/// @brief Deterministic 6-factor Judge ranking engine with strict artifact deduplication and
/// INCONCLUSIVE guard.
class EvidenceRanker {
public:
    /// @brief Minimum heuristic score required to avoid INCONCLUSIVE status.
    static constexpr int kInconclusiveScoreThreshold = 40;

    /// @brief Ranks suspects deterministically from deduplicated EvidenceItems.
    [[nodiscard]] static RankingResult rank(
        const std::vector<suspects::SuspectCandidate>& candidates,
        const std::vector<evidence::EvidenceItem>& evidence_items);
};

}  // namespace codecourt::ranking
