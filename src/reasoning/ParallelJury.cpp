#include "codecourt/reasoning/ParallelJury.hpp"

#include <algorithm>
#include <array>
#include <future>
#include <map>
#include <set>
#include <sstream>

namespace codecourt::reasoning {

std::string toString(JuryStance stance) {
    switch (stance) {
        case JuryStance::SUPPORT:
            return "SUPPORT";
        case JuryStance::CONFLICT:
            return "CONFLICT";
        case JuryStance::ABSTAINED:
            return "ABSTAINED";
    }
    return "ABSTAINED";
}

namespace {

JuryVerdict evaluateGitJury(const ranking::RankedSuspect& suspect,
                            const std::vector<evidence::EvidenceItem>& items,
                            bool has_git_history) {
    JuryVerdict v{"J1", "Git History Jury", JuryStance::ABSTAINED, "", {}};
    if (!has_git_history) {
        v.rationale = "No Git history available in project directory.";
        return v;
    }
    std::vector<std::string> support_msgs;
    std::vector<std::string> conflict_msgs;
    for (const auto& ev : items) {
        if (ev.suspect_id != suspect.suspect_id)
            continue;
        if (ev.factor == evidence::RankingFactor::RELEVANT_GIT_CHANGES &&
            ev.polarity == evidence::EvidencePolarity::PROSECUTOR) {
            v.cited_artifact_ids.push_back(ev.artifact_id);
            support_msgs.push_back(ev.summary);
        } else if (ev.source_analyzer == "GitHistoryAnalyzer" &&
                   ev.polarity == evidence::EvidencePolarity::DEFENCE) {
            v.cited_artifact_ids.push_back(ev.artifact_id);
            conflict_msgs.push_back(ev.summary);
        }
    }
    if (!support_msgs.empty()) {
        v.stance = JuryStance::SUPPORT;
        v.rationale = support_msgs.front();
    } else if (!conflict_msgs.empty()) {
        v.stance = JuryStance::CONFLICT;
        v.rationale = conflict_msgs.front();
    } else {
        v.rationale = "No recent commit diffs matched this suspect.";
    }
    return v;
}

JuryVerdict evaluateExecutionJury(const ranking::RankedSuspect& suspect,
                                  const std::vector<evidence::EvidenceItem>& items) {
    JuryVerdict v{"J2", "Execution Jury", JuryStance::ABSTAINED, "", {}};
    for (const auto& ev : items) {
        if (ev.suspect_id != suspect.suspect_id)
            continue;
        if (ev.factor == evidence::RankingFactor::STACK_TRACE_INVOLVEMENT &&
            ev.polarity == evidence::EvidencePolarity::PROSECUTOR) {
            v.cited_artifact_ids.push_back(ev.artifact_id);
            if (v.rationale.empty()) {
                v.rationale = ev.summary;
            }
        }
    }
    if (!v.cited_artifact_ids.empty()) {
        v.stance = JuryStance::SUPPORT;
    } else {
        v.rationale = "Suspect not directly present in captured stack frames.";
    }
    return v;
}

JuryVerdict evaluateSourceCodeJury(const ranking::RankedSuspect& suspect,
                                   const std::vector<evidence::EvidenceItem>& items) {
    JuryVerdict v{"J3", "Source Code Jury", JuryStance::ABSTAINED, "", {}};
    for (const auto& ev : items) {
        if (ev.suspect_id != suspect.suspect_id)
            continue;
        if (ev.factor == evidence::RankingFactor::DEPENDENCY_PROXIMITY &&
            ev.polarity == evidence::EvidencePolarity::PROSECUTOR) {
            v.cited_artifact_ids.push_back(ev.artifact_id);
            if (ev.source_analyzer == "SourceCodeJury" || v.rationale.empty()) {
                v.rationale = ev.summary;
            }
        }
    }
    if (!v.cited_artifact_ids.empty()) {
        v.stance = JuryStance::SUPPORT;
    } else {
        v.rationale = "No AST dependency or fault pattern signal for this suspect.";
    }
    return v;
}

JuryVerdict evaluateCoverageJury(const ranking::RankedSuspect& suspect,
                                 const std::vector<evidence::EvidenceItem>& items) {
    JuryVerdict v{"J4", "Test Coverage Jury", JuryStance::ABSTAINED, "", {}};
    bool has_support = false;
    bool has_conflict = false;
    std::string support_msg;
    std::string conflict_msg;

    for (const auto& ev : items) {
        if (ev.suspect_id != suspect.suspect_id)
            continue;
        if (ev.factor == evidence::RankingFactor::FAILED_TEST_COVERAGE &&
            ev.polarity == evidence::EvidencePolarity::PROSECUTOR) {
            v.cited_artifact_ids.push_back(ev.artifact_id);
            has_support = true;
            if (support_msg.empty())
                support_msg = ev.summary;
        } else if (ev.source_analyzer == "CoverageAnalyzer" &&
                   ev.polarity == evidence::EvidencePolarity::DEFENCE) {
            v.cited_artifact_ids.push_back(ev.artifact_id);
            has_conflict = true;
            if (conflict_msg.empty())
                conflict_msg = ev.summary;
        }
    }
    if (has_support && !has_conflict) {
        v.stance = JuryStance::SUPPORT;
        v.rationale = support_msg;
    } else if (has_conflict && !has_support) {
        v.stance = JuryStance::CONFLICT;
        v.rationale = conflict_msg;
    } else if (has_support && has_conflict) {
        v.stance = JuryStance::CONFLICT;
        v.rationale = support_msg + " | Contradiction: " + conflict_msg;
    } else {
        v.rationale = "No failing test coverage slice recorded.";
    }
    return v;
}

JuryVerdict evaluateRegressionJury(const ranking::RankedSuspect& suspect,
                                   const std::vector<evidence::EvidenceItem>& items) {
    JuryVerdict v{"J5", "Regression Jury", JuryStance::ABSTAINED, "", {}};
    bool has_repro = false;
    bool has_conflict = false;
    std::string msg;
    for (const auto& ev : items) {
        if (ev.suspect_id != suspect.suspect_id)
            continue;
        if ((ev.factor == evidence::RankingFactor::REPRODUCTION_EVIDENCE ||
             ev.factor == evidence::RankingFactor::SIMILAR_PREVIOUS_FAILURES) &&
            ev.polarity == evidence::EvidencePolarity::PROSECUTOR) {
            v.cited_artifact_ids.push_back(ev.artifact_id);
            has_repro = true;
            if (msg.empty())
                msg = ev.summary;
        } else if (ev.source_analyzer == "ReproductionEngine" &&
                   ev.polarity == evidence::EvidencePolarity::DEFENCE) {
            v.cited_artifact_ids.push_back(ev.artifact_id);
            has_conflict = true;
            msg = ev.summary;
        }
    }
    if (has_conflict) {
        v.stance = JuryStance::CONFLICT;
        v.rationale = msg;
    } else if (has_repro) {
        v.stance = JuryStance::SUPPORT;
        v.rationale = msg;
    } else {
        v.rationale = "No counterfactual revision or prior regression evidence yet.";
    }
    return v;
}

}  // namespace

JuryReport ParallelJuryEngine::evaluate(const ranking::RankedSuspect& target_suspect,
                                        const std::vector<evidence::EvidenceItem>& evidence_items,
                                        bool has_git_history, int /*worker_threads*/) {
    // Launch all 5 independent analytical juries concurrently via std::async.
    auto f1 = std::async(std::launch::async, [&]() {
        return evaluateGitJury(target_suspect, evidence_items, has_git_history);
    });
    auto f2 = std::async(std::launch::async,
                         [&]() { return evaluateExecutionJury(target_suspect, evidence_items); });
    auto f3 = std::async(std::launch::async,
                         [&]() { return evaluateSourceCodeJury(target_suspect, evidence_items); });
    auto f4 = std::async(std::launch::async,
                         [&]() { return evaluateCoverageJury(target_suspect, evidence_items); });
    auto f5 = std::async(std::launch::async,
                         [&]() { return evaluateRegressionJury(target_suspect, evidence_items); });

    std::vector<JuryVerdict> verdicts;
    verdicts.push_back(f1.get());
    verdicts.push_back(f2.get());
    verdicts.push_back(f3.get());
    verdicts.push_back(f4.get());
    verdicts.push_back(f5.get());

    // Deterministic ordering by jury_id (J1..J5).
    std::sort(verdicts.begin(), verdicts.end(),
              [](const JuryVerdict& a, const JuryVerdict& b) { return a.jury_id < b.jury_id; });

    // Evidence Evaluation & Deduplication Arbiter:
    // Count how many cross-jury artifact citations overlap, without inflating score.
    std::set<std::string> unique_citations;
    int total_citations = 0;
    int supporting = 0;
    for (auto& v : verdicts) {
        std::sort(v.cited_artifact_ids.begin(), v.cited_artifact_ids.end());
        v.cited_artifact_ids.erase(
            std::unique(v.cited_artifact_ids.begin(), v.cited_artifact_ids.end()),
            v.cited_artifact_ids.end());
        for (const auto& art : v.cited_artifact_ids) {
            ++total_citations;
            unique_citations.insert(art);
        }
        if (v.stance == JuryStance::SUPPORT) {
            ++supporting;
        }
    }

    JuryReport report;
    report.target_suspect = target_suspect.suspect_id;
    report.consensus_supporting = supporting;
    report.total_juries = static_cast<int>(verdicts.size());
    report.deduplicated_score = target_suspect.heuristic_score;
    report.is_statistical_probability = false;
    report.merged_duplicate_citations =
        std::max(0, total_citations - static_cast<int>(unique_citations.size()));
    report.verdicts = std::move(verdicts);
    return report;
}

nlohmann::json ParallelJuryEngine::toJson(std::string_view case_id, const JuryReport& report) {
    nlohmann::json verdicts_arr = nlohmann::json::array();
    for (const auto& v : report.verdicts) {
        verdicts_arr.push_back({{"jury_id", v.jury_id},
                                {"jury_name", v.jury_name},
                                {"stance", toString(v.stance)},
                                {"rationale", v.rationale},
                                {"cited_artifact_ids", v.cited_artifact_ids}});
    }
    return nlohmann::json{{"schema_version", "1.0.0"},
                          {"case_id", std::string(case_id)},
                          {"target_suspect", report.target_suspect},
                          {"consensus_supporting", report.consensus_supporting},
                          {"total_juries", report.total_juries},
                          {"deduplicated_score", report.deduplicated_score},
                          {"is_statistical_probability", false},
                          {"merged_duplicate_citations", report.merged_duplicate_citations},
                          {"verdicts", std::move(verdicts_arr)}};
}

}  // namespace codecourt::reasoning
