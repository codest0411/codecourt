#include "codecourt/evidence/EvidenceCollector.hpp"

#include <algorithm>
#include <iomanip>
#include <set>
#include <sstream>

#include "codecourt/evidence/EvidenceItem.hpp"
#include "codecourt/utilities/Sha256.hpp"

namespace codecourt::evidence {

std::string toString(EvidencePolarity polarity) {
    switch (polarity) {
        case EvidencePolarity::PROSECUTOR:
            return "PROSECUTOR";
        case EvidencePolarity::DEFENCE:
            return "DEFENCE";
        case EvidencePolarity::CONTEXT:
            return "CONTEXT";
    }
    return "CONTEXT";
}

std::string toString(RankingFactor factor) {
    switch (factor) {
        case RankingFactor::STACK_TRACE_INVOLVEMENT:
            return "STACK_TRACE_INVOLVEMENT";
        case RankingFactor::FAILED_TEST_COVERAGE:
            return "FAILED_TEST_COVERAGE";
        case RankingFactor::RELEVANT_GIT_CHANGES:
            return "RELEVANT_GIT_CHANGES";
        case RankingFactor::DEPENDENCY_PROXIMITY:
            return "DEPENDENCY_PROXIMITY";
        case RankingFactor::REPRODUCTION_EVIDENCE:
            return "REPRODUCTION_EVIDENCE";
        case RankingFactor::SIMILAR_PREVIOUS_FAILURES:
            return "SIMILAR_PREVIOUS_FAILURES";
        case RankingFactor::CONTRADICTION_PENALTY:
            return "CONTRADICTION_PENALTY";
        case RankingFactor::CONTEXT:
            return "CONTEXT";
    }
    return "CONTEXT";
}

int factorMaxWeight(RankingFactor factor) noexcept {
    switch (factor) {
        case RankingFactor::STACK_TRACE_INVOLVEMENT:
            return 25;
        case RankingFactor::FAILED_TEST_COVERAGE:
            return 20;
        case RankingFactor::RELEVANT_GIT_CHANGES:
            return 15;
        case RankingFactor::DEPENDENCY_PROXIMITY:
            return 15;
        case RankingFactor::REPRODUCTION_EVIDENCE:
            return 20;
        case RankingFactor::SIMILAR_PREVIOUS_FAILURES:
            return 5;
        case RankingFactor::CONTRADICTION_PENALTY:
        case RankingFactor::CONTEXT:
            return 0;
    }
    return 0;
}

std::string computeArtifactId(std::string_view source_type, std::string_view canonical_path,
                              int start_line, int end_line, std::string_view detail) {
    std::ostringstream payload;
    payload << source_type << "|" << canonical_path << "|" << start_line << "|" << end_line << "|"
            << detail;
    return "art:" + utilities::sha256Hex(payload.str()).substr(0, 16);
}

nlohmann::json toJson(std::string_view case_id, const std::vector<EvidenceItem>& items) {
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& item : items) {
        arr.push_back({{"evidence_id", item.evidence_id},
                       {"artifact_id", item.artifact_id},
                       {"suspect_id", item.suspect_id},
                       {"polarity", toString(item.polarity)},
                       {"factor", toString(item.factor)},
                       {"source_analyzer", item.source_analyzer},
                       {"location",
                        {{"file", item.location.file},
                         {"start_line", item.location.start_line},
                         {"end_line", item.location.end_line},
                         {"commit_sha", item.location.commit_sha}}},
                       {"summary", item.summary},
                       {"raw_weight", item.raw_weight}});
    }
    return nlohmann::json{
        {"schema_version", "1.0.0"}, {"case_id", std::string(case_id)}, {"items", std::move(arr)}};
}

void EvidenceCollector::addItem(EvidenceItem item) {
    std::ostringstream oss;
    oss << "EV-" << std::setw(4) << std::setfill('0') << (items_.size() + 1);
    item.evidence_id = oss.str();
    items_.push_back(std::move(item));
}

void EvidenceCollector::addItems(const std::vector<EvidenceItem>& items) {
    for (const auto& item : items) {
        addItem(item);
    }
}

std::vector<EvidenceItem> EvidenceCollector::forSuspect(std::string_view suspect_id) const {
    std::vector<EvidenceItem> filtered;
    for (const auto& item : items_) {
        if (item.suspect_id == suspect_id) {
            filtered.push_back(item);
        }
    }
    return filtered;
}

EvidenceCollector EvidenceCollector::collectFromAnalyzers(
    const cases::CrimeScene& crime_scene, const std::vector<suspects::SuspectCandidate>& candidates,
    const std::vector<suspects::Witness>& witnesses, const traces::ParsedStackTrace& stack_trace,
    const traces::TestSuiteResult& test_results, const ast::SourceAnalysisResult& source_info,
    const git::GitAnalysisResult& git_info,
    const std::vector<coverage::CoverageSlice>& coverage_slices,
    const std::vector<cases::CaseIndexEntry>& historical_cases) {
    EvidenceCollector collector;

    std::set<std::string> candidate_names;
    for (const auto& c : candidates) {
        candidate_names.insert(c.suspect_id);
    }

    // 1. Stack trace & Crime Scene involvement (max 25).
    for (const auto& frame : stack_trace.frames) {
        if (!frame.is_user_code) {
            continue;
        }
        auto fn_opt = source_info.findFunctionAt(frame.file, frame.line);
        const std::string suspect = fn_opt.has_value() ? fn_opt->qualified_name : frame.function;
        if (!candidate_names.contains(suspect)) {
            continue;
        }

        int weight = 10;
        if (frame.frame_index == 0) {
            weight = 25;
        } else if (frame.frame_index == 1) {
            weight = 18;
        }
        EvidenceItem item;
        item.artifact_id =
            computeArtifactId("stack_frame", frame.file, frame.line, frame.line, suspect);
        item.suspect_id = suspect;
        item.polarity = EvidencePolarity::PROSECUTOR;
        item.factor = RankingFactor::STACK_TRACE_INVOLVEMENT;
        item.source_analyzer = "StackTraceParser";
        item.location = EvidenceLocation{frame.file, frame.line, frame.line, ""};
        item.summary = "Stack frame #" + std::to_string(frame.frame_index) + " at " + frame.file +
                       ":" + std::to_string(frame.line);
        item.raw_weight = weight;
        collector.addItem(std::move(item));
    }

    // If crime scene directly identifies a suspect function (e.g., failing test assertion calling a
    // helper).
    if (!crime_scene.function.empty() && candidate_names.contains(crime_scene.function)) {
        EvidenceItem item;
        item.artifact_id = computeArtifactId("crime_scene", crime_scene.file, crime_scene.line,
                                             crime_scene.line, crime_scene.function);
        item.suspect_id = crime_scene.function;
        item.polarity = EvidencePolarity::PROSECUTOR;
        item.factor = RankingFactor::STACK_TRACE_INVOLVEMENT;
        item.source_analyzer = "ExecutionAnalyzer";
        item.location = EvidenceLocation{crime_scene.file, crime_scene.line, crime_scene.line, ""};
        item.summary = "Direct crime scene involvement at " + crime_scene.file + ":" +
                       std::to_string(crime_scene.line);
        item.raw_weight = 25;
        collector.addItem(std::move(item));
    }

    // 2. Failed test coverage & Defence passing-test checks (max 20 / Defence -15 or -25).
    for (const auto& slice : coverage_slices) {
        if (!candidate_names.contains(slice.function_name)) {
            continue;
        }
        if (slice.covered_by_failing_tests > 0) {
            EvidenceItem item;
            item.artifact_id = computeArtifactId("coverage", slice.file, 0, 0, slice.function_name);
            item.suspect_id = slice.function_name;
            item.polarity = EvidencePolarity::PROSECUTOR;
            item.factor = RankingFactor::FAILED_TEST_COVERAGE;
            item.source_analyzer = "CoverageAnalyzer";
            item.location = EvidenceLocation{slice.file, 0, 0, ""};
            item.raw_weight = slice.exclusive_to_failing ? 20 : 12;
            item.summary =
                slice.exclusive_to_failing
                    ? ("Executed exclusively by failing test(s) (" +
                       std::to_string(slice.covered_by_failing_tests) + " failing)")
                    : ("Executed by both failing (" +
                       std::to_string(slice.covered_by_failing_tests) + ") and passing (" +
                       std::to_string(slice.covered_by_passing_tests) + ") tests");
            collector.addItem(std::move(item));

            if (!slice.exclusive_to_failing && slice.covered_by_passing_tests >= 2) {
                EvidenceItem def;
                def.artifact_id =
                    computeArtifactId("defence_cov", slice.file, 0, 0, slice.function_name);
                def.suspect_id = slice.function_name;
                def.polarity = EvidencePolarity::DEFENCE;
                def.factor = RankingFactor::CONTRADICTION_PENALTY;
                def.source_analyzer = "CoverageAnalyzer";
                def.location = EvidenceLocation{slice.file, 0, 0, ""};
                def.raw_weight = 15;
                def.summary = "Covered by " + std::to_string(slice.covered_by_passing_tests) +
                              " passing sibling test(s) without failure";
                collector.addItem(std::move(def));
            }
        } else if (slice.from_llvm_cov && test_results.failed_tests > 0) {
            EvidenceItem def;
            def.artifact_id =
                computeArtifactId("defence_uncovered", slice.file, 0, 0, slice.function_name);
            def.suspect_id = slice.function_name;
            def.polarity = EvidencePolarity::DEFENCE;
            def.factor = RankingFactor::CONTRADICTION_PENALTY;
            def.source_analyzer = "CoverageAnalyzer";
            def.location = EvidenceLocation{slice.file, 0, 0, ""};
            def.raw_weight = 25;
            def.summary = "0% coverage in failing test execution (llvm-cov)";
            collector.addItem(std::move(def));
        }
    }

    // 3. Git history changes mapped to functions (max 15) + unchanged Defence (-15).
    std::set<std::string> git_modified_candidates;
    for (const auto& commit : git_info.commits) {
        for (const auto& hunk : commit.hunks) {
            for (const auto& fn_name : hunk.matched_functions) {
                if (!candidate_names.contains(fn_name)) {
                    continue;
                }
                git_modified_candidates.insert(fn_name);
                int weight = 8;
                if (commit.commits_ago <= 3) {
                    weight = 15;
                } else if (commit.commits_ago <= 10) {
                    weight = 12;
                }
                EvidenceItem item;
                item.artifact_id = computeArtifactId("git_hunk", hunk.file, hunk.new_start,
                                                     hunk.new_start + hunk.new_lines, commit.sha);
                item.suspect_id = fn_name;
                item.polarity = EvidencePolarity::PROSECUTOR;
                item.factor = RankingFactor::RELEVANT_GIT_CHANGES;
                item.source_analyzer = "GitHistoryAnalyzer";
                item.location = EvidenceLocation{hunk.file, hunk.new_start,
                                                 hunk.new_start + hunk.new_lines, commit.sha};
                item.raw_weight = weight;
                item.summary = "Modified " + std::to_string(commit.commits_ago) +
                               " commit(s) ago in " + commit.short_sha + " (" + commit.summary +
                               ")";
                collector.addItem(std::move(item));
            }
        }
    }
    if (git_info.is_git_repo && git_info.commits.size() > 1) {
        for (const auto& cand : candidates) {
            if (!git_modified_candidates.contains(cand.suspect_id)) {
                EvidenceItem def;
                def.artifact_id = computeArtifactId("git_unchanged", cand.file, cand.start_line,
                                                    cand.end_line, cand.suspect_id);
                def.suspect_id = cand.suspect_id;
                def.polarity = EvidencePolarity::DEFENCE;
                def.factor = RankingFactor::CONTRADICTION_PENALTY;
                def.source_analyzer = "GitHistoryAnalyzer";
                def.location = EvidenceLocation{cand.file, cand.start_line, cand.end_line, ""};
                def.raw_weight = 15;
                def.summary = "Function untouched across inspected commit history window";
                collector.addItem(std::move(def));
            }
        }
    }

    // 4. Dependency proximity & static source clues (max 15).
    for (const auto& cand : candidates) {
        const auto neighbors = source_info.directNeighbors(cand.suspect_id);
        int weight = 0;
        std::string reason;
        if (cand.suspect_id == crime_scene.function) {
            weight = 15;
            reason = "Suspect is the direct crime-scene function";
        } else if (!neighbors.empty()) {
            bool called_from_failing_test = false;
            for (const auto& edge : source_info.call_edges) {
                if (edge.callee == cand.suspect_id) {
                    for (const auto& fail : test_results.failures) {
                        if (fail.test_name.find(edge.caller) != std::string::npos ||
                            edge.caller.find(fail.test_name) != std::string::npos ||
                            (!fail.file.empty() && fail.file.ends_with(edge.file))) {
                            called_from_failing_test = true;
                        }
                    }
                }
            }
            weight = called_from_failing_test ? 14 : 10;
            reason = called_from_failing_test ? "Direct callee on failing test assertion path"
                                              : ("1-hop dependency neighbor (" +
                                                 std::to_string(neighbors.size()) + " edge(s))");
        }
        if (weight > 0) {
            EvidenceItem item;
            item.artifact_id = computeArtifactId("dep_prox", cand.file, cand.start_line,
                                                 cand.end_line, cand.suspect_id);
            item.suspect_id = cand.suspect_id;
            item.polarity = EvidencePolarity::PROSECUTOR;
            item.factor = RankingFactor::DEPENDENCY_PROXIMITY;
            item.source_analyzer = "SourceAnalyzer";
            item.location = EvidenceLocation{cand.file, cand.start_line, cand.end_line, ""};
            item.raw_weight = weight;
            item.summary = reason;
            collector.addItem(std::move(item));
        }
    }

    // Static AST pattern observations (Context / SourceCodeJury annotation without
    // double-counting).
    for (const auto& issue : source_info.issues) {
        if (!candidate_names.contains(issue.function_name)) {
            continue;
        }
        EvidenceItem item;
        item.artifact_id =
            computeArtifactId("ast_issue", issue.file, issue.line, issue.line, issue.pattern_kind);
        item.suspect_id = issue.function_name;
        item.polarity = EvidencePolarity::PROSECUTOR;
        item.factor = RankingFactor::DEPENDENCY_PROXIMITY;
        item.source_analyzer = "SourceCodeJury";
        item.location = EvidenceLocation{issue.file, issue.line, issue.line, ""};
        item.raw_weight = 12;
        item.summary = issue.description;
        collector.addItem(std::move(item));
    }

    // 5. Historical similar failures (max 5).
    for (const auto& cand : candidates) {
        for (const auto& hist : historical_cases) {
            if (hist.top_suspect == cand.suspect_id) {
                EvidenceItem item;
                item.artifact_id =
                    computeArtifactId("history_match", cand.file, 0, 0, hist.case_id);
                item.suspect_id = cand.suspect_id;
                item.polarity = EvidencePolarity::PROSECUTOR;
                item.factor = RankingFactor::SIMILAR_PREVIOUS_FAILURES;
                item.source_analyzer = "BugDNA";
                item.location = EvidenceLocation{cand.file, cand.start_line, cand.end_line, ""};
                item.raw_weight = 5;
                item.summary = "Matches prior investigated case " + hist.case_id;
                collector.addItem(std::move(item));
                break;
            }
        }
    }

    // 6. Witnesses recorded as CONTEXT evidence.
    for (const auto& w : witnesses) {
        EvidenceItem ctx;
        ctx.artifact_id = computeArtifactId("witness", w.file, w.line, w.line, w.witness_id);
        ctx.suspect_id = w.related_suspect;
        ctx.polarity = EvidencePolarity::CONTEXT;
        ctx.factor = RankingFactor::CONTEXT;
        ctx.source_analyzer = "SuspectIdentifier";
        ctx.location = EvidenceLocation{w.file, w.line, w.line, ""};
        ctx.raw_weight = 0;
        ctx.summary = "Witness (" + w.kind + "): " + w.witness_id;
        collector.addItem(std::move(ctx));
    }

    return collector;
}

}  // namespace codecourt::evidence
