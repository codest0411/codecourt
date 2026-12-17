#include "codecourt/coverage/CoverageAnalyzer.hpp"

#include <algorithm>
#include <map>
#include <nlohmann/json.hpp>
#include <set>

#include "codecourt/platform/PlatformAbstraction.hpp"
#include "codecourt/storage/AtomicFile.hpp"

namespace codecourt::coverage {

std::vector<CoverageSlice> CoverageAnalyzer::analyze(const std::filesystem::path& project_root,
                                                     const ast::SourceAnalysisResult& source_info,
                                                     const traces::TestSuiteResult& test_results) {
    std::map<std::string, CoverageSlice> slices;

    // 1. Check for genuine llvm-cov JSON export if present in standard locations.
    const std::vector<std::filesystem::path> cov_candidates = {
        project_root / "coverage.json", project_root / "build" / "coverage.json",
        project_root / ".codecourt" / "coverage.json"};
    for (const auto& cand : cov_candidates) {
        if (!std::filesystem::exists(cand)) {
            continue;
        }
        auto text_res = storage::AtomicFile::readText(cand);
        if (!text_res) {
            continue;
        }
        try {
            const auto doc = nlohmann::json::parse(text_res.value());
            if (doc.contains("data") && doc["data"].is_array()) {
                for (const auto& entry : doc["data"]) {
                    if (!entry.contains("functions") || !entry["functions"].is_array()) {
                        continue;
                    }
                    for (const auto& fn : entry["functions"]) {
                        const std::string name = fn.value("name", "");
                        const int count = fn.value("count", 0);
                        if (name.empty()) {
                            continue;
                        }
                        auto& s = slices[name];
                        s.function_name = name;
                        s.from_llvm_cov = true;
                        if (count > 0 && test_results.failed_tests > 0) {
                            s.covered_by_failing_tests += 1;
                            s.exclusive_to_failing = (test_results.passed_tests == 0);
                        } else if (count == 0) {
                            s.covered_by_failing_tests = 0;
                        }
                    }
                }
            }
        } catch (...) {
        }
    }

    if (!slices.empty()) {
        std::vector<CoverageSlice> out;
        out.reserve(slices.size());
        for (auto& [k, v] : slices) {
            out.push_back(std::move(v));
        }
        return out;
    }

    // 2. Derive test-to-function call-path coverage slices from TestSuiteResult + AST call edges.
    for (const auto& fn : source_info.functions) {
        if (fn.is_test_function) {
            continue;
        }
        CoverageSlice s;
        s.function_name = fn.qualified_name;
        s.file = fn.file;
        slices[fn.qualified_name] = std::move(s);
    }

    auto collect_callees = [&](std::string_view test_fn_name) {
        std::set<std::string> visited;
        std::vector<std::string> queue{std::string(test_fn_name)};
        while (!queue.empty()) {
            const std::string cur = queue.back();
            queue.pop_back();
            for (const auto& edge : source_info.call_edges) {
                if (edge.caller == cur && visited.insert(edge.callee).second) {
                    queue.push_back(edge.callee);
                }
            }
        }
        return visited;
    };

    for (const auto& outcome : test_results.outcomes) {
        std::set<std::string> hit_functions;
        for (const auto& fn : source_info.functions) {
            if (fn.is_test_function &&
                (fn.qualified_name == outcome.test_name ||
                 outcome.test_name.find(fn.qualified_name) != std::string::npos ||
                 fn.qualified_name.find(outcome.test_name) != std::string::npos)) {
                auto callees = collect_callees(fn.qualified_name);
                hit_functions.insert(callees.begin(), callees.end());
            }
        }
        // Fallback: resolve outcome.file:line to the enclosing test function (or calls in file).
        if (hit_functions.empty() && !outcome.file.empty()) {
            const std::string norm =
                platform::PlatformAbstraction::normalizePathString(outcome.file);
            if (outcome.line > 0) {
                if (auto test_fn = source_info.findFunctionAt(norm, outcome.line);
                    test_fn.has_value()) {
                    auto callees = collect_callees(test_fn->qualified_name);
                    hit_functions.insert(callees.begin(), callees.end());
                }
            }
            if (hit_functions.empty()) {
                for (const auto& edge : source_info.call_edges) {
                    if (norm.ends_with(edge.file) || edge.file.ends_with(norm)) {
                        hit_functions.insert(edge.callee);
                    }
                }
            }
        }

        for (const auto& callee : hit_functions) {
            auto it = slices.find(callee);
            if (it == slices.end()) {
                continue;
            }
            if (outcome.passed) {
                ++it->second.covered_by_passing_tests;
            } else {
                ++it->second.covered_by_failing_tests;
            }
        }
    }

    std::vector<CoverageSlice> out;
    out.reserve(slices.size());
    for (auto& [k, v] : slices) {
        v.exclusive_to_failing =
            (v.covered_by_failing_tests > 0 && v.covered_by_passing_tests == 0);
        out.push_back(std::move(v));
    }
    return out;
}

}  // namespace codecourt::coverage
