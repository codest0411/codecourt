#include "codecourt/ranking/EvidenceRanker.hpp"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

namespace codecourt::ranking {

int ScoreBreakdown::finalScore() const noexcept {
    const int raw_sum = stack_trace_involvement + failed_test_coverage + relevant_git_changes +
                        dependency_proximity + reproduction_evidence + similar_previous_failures;
    const int after_defence = raw_sum - defence_penalty;
    return std::clamp(after_defence, 0, 100);
}

nlohmann::json toJson(std::string_view case_id, const RankingResult& result) {
    nlohmann::json suspects_arr = nlohmann::json::array();
    for (const auto& s : result.suspects) {
        suspects_arr.push_back(
            {{"rank", s.rank},
             {"suspect_id", s.suspect_id},
             {"file", s.file},
             {"start_line", s.start_line},
             {"end_line", s.end_line},
             {"heuristic_score", s.heuristic_score},
             {"max_score", 100},
             {"is_statistical_probability", false},
             {"factor_scores",
              {{"stack_trace_involvement", s.breakdown.stack_trace_involvement},
               {"failed_test_coverage", s.breakdown.failed_test_coverage},
               {"relevant_git_changes", s.breakdown.relevant_git_changes},
               {"dependency_proximity", s.breakdown.dependency_proximity},
               {"reproduction_evidence", s.breakdown.reproduction_evidence},
               {"similar_previous_failures", s.breakdown.similar_previous_failures}}},
             {"defence_penalty", s.breakdown.defence_penalty},
             {"contributing_factors", s.breakdown.contributing_factors},
             {"cited_evidence_ids", s.cited_evidence_ids},
             {"defence_notes", s.defence_notes}});
    }
    return nlohmann::json{{"schema_version", "1.0.0"},
                          {"case_id", std::string(case_id)},
                          {"is_inconclusive", result.is_inconclusive},
                          {"inconclusive_reason", result.inconclusive_reason},
                          {"deduplicated_artifact_count", result.deduplicated_artifact_count},
                          {"suspects", std::move(suspects_arr)}};
}

RankingResult EvidenceRanker::rank(const std::vector<suspects::SuspectCandidate>& candidates,
                                   const std::vector<evidence::EvidenceItem>& evidence_items) {
    RankingResult result;
    if (candidates.empty()) {
        result.is_inconclusive = true;
        result.inconclusive_reason =
            "Zero suspect functions could be mapped from available artifacts.";
        return result;
    }

    // Deduplicate strictly on (suspect_id, factor, artifact_id) so multiple analyzers/juries
    // referencing the exact same evidence artifact never double-count points.
    std::set<std::tuple<std::string, int, std::string>> seen_factor_artifacts;

    std::vector<RankedSuspect> ranked;
    ranked.reserve(candidates.size());

    for (const auto& cand : candidates) {
        RankedSuspect s;
        s.suspect_id = cand.suspect_id;
        s.file = cand.file;
        s.start_line = cand.start_line;
        s.end_line = cand.end_line;

        std::map<evidence::RankingFactor, int> factor_totals;
        int defence_total = 0;

        for (const auto& ev : evidence_items) {
            if (ev.suspect_id != cand.suspect_id) {
                continue;
            }
            if (ev.polarity == evidence::EvidencePolarity::CONTEXT) {
                s.cited_evidence_ids.push_back(ev.evidence_id);
                continue;
            }

            const auto dedup_key =
                std::make_tuple(ev.suspect_id, static_cast<int>(ev.factor), ev.artifact_id);
            if (!seen_factor_artifacts.insert(dedup_key).second) {
                ++result.deduplicated_artifact_count;
                continue;
            }

            s.cited_evidence_ids.push_back(ev.evidence_id);

            if (ev.polarity == evidence::EvidencePolarity::DEFENCE ||
                ev.factor == evidence::RankingFactor::CONTRADICTION_PENALTY) {
                defence_total += std::max(0, ev.raw_weight);
                s.defence_notes.push_back(ev.summary);
                continue;
            }

            factor_totals[ev.factor] += std::max(0, ev.raw_weight);
        }

        auto capped = [&](evidence::RankingFactor f) {
            const auto it = factor_totals.find(f);
            if (it == factor_totals.end()) {
                return 0;
            }
            return std::min(it->second, evidence::factorMaxWeight(f));
        };

        s.breakdown.stack_trace_involvement =
            capped(evidence::RankingFactor::STACK_TRACE_INVOLVEMENT);
        s.breakdown.failed_test_coverage = capped(evidence::RankingFactor::FAILED_TEST_COVERAGE);
        s.breakdown.relevant_git_changes = capped(evidence::RankingFactor::RELEVANT_GIT_CHANGES);
        s.breakdown.dependency_proximity = capped(evidence::RankingFactor::DEPENDENCY_PROXIMITY);
        s.breakdown.reproduction_evidence = capped(evidence::RankingFactor::REPRODUCTION_EVIDENCE);
        s.breakdown.similar_previous_failures =
            capped(evidence::RankingFactor::SIMILAR_PREVIOUS_FAILURES);
        s.breakdown.defence_penalty = defence_total;

        int non_zero = 0;
        if (s.breakdown.stack_trace_involvement > 0)
            ++non_zero;
        if (s.breakdown.failed_test_coverage > 0)
            ++non_zero;
        if (s.breakdown.relevant_git_changes > 0)
            ++non_zero;
        if (s.breakdown.dependency_proximity > 0)
            ++non_zero;
        if (s.breakdown.reproduction_evidence > 0)
            ++non_zero;
        if (s.breakdown.similar_previous_failures > 0)
            ++non_zero;
        s.breakdown.contributing_factors = non_zero;

        s.heuristic_score = s.breakdown.finalScore();
        s.is_statistical_probability = false;
        ranked.push_back(std::move(s));
    }

    // Deterministic sorting: score desc -> contributing_factors desc -> suspect_id asc.
    std::sort(ranked.begin(), ranked.end(), [](const RankedSuspect& a, const RankedSuspect& b) {
        if (a.heuristic_score != b.heuristic_score) {
            return a.heuristic_score > b.heuristic_score;
        }
        if (a.breakdown.contributing_factors != b.breakdown.contributing_factors) {
            return a.breakdown.contributing_factors > b.breakdown.contributing_factors;
        }
        return a.suspect_id < b.suspect_id;
    });

    for (std::size_t i = 0; i < ranked.size(); ++i) {
        ranked[i].rank = static_cast<int>(i + 1);
    }

    // Apply INCONCLUSIVE threshold rules from docs/RANKING_ALGORITHM.md.
    const auto& top = ranked.front();
    if (top.heuristic_score < kInconclusiveScoreThreshold) {
        result.is_inconclusive = true;
        result.inconclusive_reason = "Top suspect heuristic score (" +
                                     std::to_string(top.heuristic_score) +
                                     "/100) is below the minimum threshold (" +
                                     std::to_string(kInconclusiveScoreThreshold) + ").";
    } else if (top.breakdown.contributing_factors <= 1) {
        result.is_inconclusive = true;
        result.inconclusive_reason =
            "Single-signal isolation: only 1 of 6 evidence factors contributed points.";
    } else if (ranked.size() >= 2 && (top.heuristic_score - ranked[1].heuristic_score) <= 3 &&
               top.breakdown.reproduction_evidence == 0 &&
               ranked[1].breakdown.reproduction_evidence == 0) {
        result.is_inconclusive = true;
        result.inconclusive_reason =
            "Ambiguity deadlock: top two suspects (" + top.suspect_id + " and " +
            ranked[1].suspect_id + ") tie within <= 3 points without distinguishing reproduction.";
    }

    result.suspects = std::move(ranked);
    return result;
}

}  // namespace codecourt::ranking
