#include "codecourt/suspects/SuspectIdentifier.hpp"

#include <algorithm>
#include <map>
#include <set>

namespace codecourt::suspects {

SuspectDiscoveryResult SuspectIdentifier::identify(const cases::CrimeScene& crime_scene,
                                                   const ast::SourceAnalysisResult& source_info,
                                                   const traces::ParsedStackTrace& stack_trace,
                                                   const traces::TestSuiteResult& test_results,
                                                   const git::GitAnalysisResult& git_info) {
    SuspectDiscoveryResult out;
    std::map<std::string, SuspectCandidate> by_name;

    auto nominate = [&](const ast::FunctionSymbol& fn, const std::string& reason) {
        if (fn.is_test_function) {
            return;
        }
        auto it = by_name.find(fn.qualified_name);
        if (it == by_name.end()) {
            by_name.emplace(
                fn.qualified_name,
                SuspectCandidate{fn.qualified_name, fn.file, fn.start_line, fn.end_line, reason});
        }
    };

    // 1. Crime scene location.
    if (!crime_scene.function.empty()) {
        if (auto fn = source_info.findByName(crime_scene.function); fn.has_value()) {
            nominate(*fn, "Crime scene function");
        }
    }
    if (!crime_scene.file.empty() && crime_scene.line > 0) {
        if (auto fn = source_info.findFunctionAt(crime_scene.file, crime_scene.line);
            fn.has_value()) {
            if (fn->is_test_function) {
                for (const auto& edge : source_info.call_edges) {
                    if (edge.caller == fn->qualified_name) {
                        if (auto callee_fn = source_info.findByName(edge.callee);
                            callee_fn.has_value()) {
                            nominate(*callee_fn, "Called by failing test " + fn->qualified_name);
                        }
                    }
                }
            } else {
                nominate(*fn, "Crime scene source location");
            }
        }
    }

    // 2. Stack frames.
    for (const auto& frame : stack_trace.frames) {
        if (!frame.is_user_code) {
            continue;
        }
        if (auto fn = source_info.findFunctionAt(frame.file, frame.line); fn.has_value()) {
            nominate(*fn, "Present in stack frame #" + std::to_string(frame.frame_index));
        } else if (!frame.function.empty()) {
            if (auto by_fn = source_info.findByName(frame.function); by_fn.has_value()) {
                nominate(*by_fn, "Present in stack frame #" + std::to_string(frame.frame_index));
            }
        }
    }

    // 3. Failing test callees (when tests live in separate files from production code).
    for (const auto& fail : test_results.failures) {
        for (const auto& fn : source_info.functions) {
            if (fn.is_test_function &&
                (fn.qualified_name == fail.test_name ||
                 fail.test_name.find(fn.qualified_name) != std::string::npos ||
                 fn.qualified_name.find(fail.test_name) != std::string::npos ||
                 (!fail.file.empty() &&
                  (fail.file.ends_with(fn.file) || fn.file.ends_with(fail.file))))) {
                for (const auto& edge : source_info.call_edges) {
                    if (edge.caller == fn.qualified_name) {
                        if (auto callee_fn = source_info.findByName(edge.callee);
                            callee_fn.has_value()) {
                            nominate(*callee_fn, "Invoked by failing test " + fail.test_name);
                        }
                    }
                }
            }
        }
    }

    // 4. Recently modified functions from Git history.
    for (const auto& commit : git_info.commits) {
        if (commit.commits_ago > 10) {
            continue;
        }
        for (const auto& hunk : commit.hunks) {
            for (const auto& fn_name : hunk.matched_functions) {
                if (auto fn = source_info.findByName(fn_name); fn.has_value()) {
                    nominate(*fn, "Modified in Git commit " + commit.short_sha);
                }
            }
        }
    }

    // 5. Fallback: if no suspects nominated yet, include non-test functions with static issues.
    if (by_name.empty()) {
        for (const auto& issue : source_info.issues) {
            if (auto fn = source_info.findByName(issue.function_name); fn.has_value()) {
                nominate(*fn, "Static pattern: " + issue.pattern_kind);
            }
        }
    }

    for (auto& [name, cand] : by_name) {
        out.candidates.push_back(std::move(cand));
    }

    // Discover Witnesses (neighbor callers/callees/tests).
    std::set<std::string> seen_witnesses;
    for (const auto& cand : out.candidates) {
        for (const auto& edge : source_info.call_edges) {
            if (edge.caller == cand.suspect_id) {
                const std::string key = edge.callee + "|" + cand.suspect_id;
                if (seen_witnesses.insert(key).second) {
                    out.witnesses.push_back(
                        Witness{edge.callee, "CALLEE", edge.file, edge.line, cand.suspect_id});
                }
            } else if (edge.callee == cand.suspect_id) {
                auto caller_fn = source_info.findByName(edge.caller);
                const std::string kind =
                    (caller_fn.has_value() && caller_fn->is_test_function) ? "TEST" : "CALLER";
                const std::string key = edge.caller + "|" + cand.suspect_id;
                if (seen_witnesses.insert(key).second) {
                    out.witnesses.push_back(
                        Witness{edge.caller, kind, edge.file, edge.line, cand.suspect_id});
                }
            }
        }
    }

    return out;
}

}  // namespace codecourt::suspects
