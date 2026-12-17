#include "codecourt/ast/SourceAnalyzer.hpp"

#include <re2/re2.h>

#include <algorithm>
#include <set>
#include <sstream>

#include "codecourt/platform/PlatformAbstraction.hpp"
#include "codecourt/storage/AtomicFile.hpp"

namespace codecourt::ast {

namespace {

std::vector<std::string> splitLines(std::string_view text) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (start <= text.size()) {
        const auto pos = text.find('\n', start);
        if (pos == std::string_view::npos) {
            lines.emplace_back(text.substr(start));
            break;
        }
        auto line = text.substr(start, pos - start);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        lines.emplace_back(line);
        start = pos + 1;
    }
    return lines;
}

int countBraceDelta(std::string_view line) {
    int delta = 0;
    bool in_string = false;
    bool in_char = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (!in_string && !in_char && ch == '/' && i + 1 < line.size() && line[i + 1] == '/') {
            break;
        }
        if (ch == '"' && !in_char && (i == 0 || line[i - 1] != '\\')) {
            in_string = !in_string;
            continue;
        }
        if (ch == '\'' && !in_string && (i == 0 || line[i - 1] != '\\')) {
            in_char = !in_char;
            continue;
        }
        if (in_string || in_char) {
            continue;
        }
        if (ch == '{')
            ++delta;
        if (ch == '}')
            --delta;
    }
    return delta;
}

bool isControlKeyword(std::string_view ident) {
    return ident == "if" || ident == "for" || ident == "while" || ident == "switch" ||
           ident == "catch" || ident == "return" || ident == "sizeof" || ident == "static_cast" ||
           ident == "dynamic_cast" || ident == "reinterpret_cast" || ident == "const_cast" ||
           ident == "decltype" || ident == "alignof" || ident == "noexcept";
}

std::string normalizeRelative(std::string_view file) {
    return platform::PlatformAbstraction::normalizePathString(std::filesystem::path(file));
}

}  // namespace

std::optional<FunctionSymbol> SourceAnalysisResult::findFunctionAt(std::string_view file,
                                                                   int line) const {
    const std::string target = normalizeRelative(file);
    std::optional<FunctionSymbol> best;
    for (const auto& fn : functions) {
        if (fn.file == target ||
            (fn.file.size() < target.size() && target.ends_with("/" + fn.file)) ||
            (target.size() < fn.file.size() && fn.file.ends_with("/" + target))) {
            if (line >= fn.start_line && line <= fn.end_line) {
                if (!best.has_value() ||
                    (fn.end_line - fn.start_line) < (best->end_line - best->start_line)) {
                    best = fn;
                }
            }
        }
    }
    return best;
}

std::optional<FunctionSymbol> SourceAnalysisResult::findByName(std::string_view name) const {
    for (const auto& fn : functions) {
        if (fn.qualified_name == name) {
            return fn;
        }
    }
    const std::string suffix = "::" + std::string(name);
    for (const auto& fn : functions) {
        if (fn.qualified_name.ends_with(suffix) || name.ends_with("::" + fn.qualified_name)) {
            return fn;
        }
    }
    return std::nullopt;
}

std::vector<std::string> SourceAnalysisResult::directNeighbors(
    std::string_view target_function) const {
    std::set<std::string> neighbors;
    for (const auto& edge : call_edges) {
        if (edge.caller == target_function && edge.callee != target_function) {
            neighbors.insert(edge.callee);
        }
        if (edge.callee == target_function && edge.caller != target_function) {
            neighbors.insert(edge.caller);
        }
    }
    return {neighbors.begin(), neighbors.end()};
}

namespace {

struct PendingCall {
    std::string caller;
    std::string callee_raw;
    std::string file;
    int line{0};
};

struct ScopeEntry {
    std::string name;
    int brace_depth{0};
    bool is_function{false};
    std::size_t fn_index{0};
};

void detectStaticIssues(const std::string& line, std::string_view active_fn,
                        const std::string& norm_rel, int line_num,
                        std::vector<SourceIssue>& issues) {
    static const RE2 kIntCastRe(R"(static_cast\s*<\s*int\s*>|\(\s*int\s*\))");
    static const RE2 kLoopBoundRe(
        R"(for\s*\([^;]*;\s*[A-Za-z_][A-Za-z0-9_]*\s*<=\s*[A-Za-z_][A-Za-z0-9_]*\.(?:size|length)\(\))");

    if (RE2::PartialMatch(line, kIntCastRe)) {
        std::string desc = "Explicit or narrowing integer cast detected at ";
        desc += norm_rel;
        desc += ':';
        desc += std::to_string(line_num);
        issues.push_back(SourceIssue{.function_name = std::string(active_fn),
                                     .file = norm_rel,
                                     .line = line_num,
                                     .pattern_kind = "narrowing_cast",
                                     .description = std::move(desc)});
    }
    if (RE2::PartialMatch(line, kLoopBoundRe)) {
        std::string desc = "Inclusive '<= size()' loop boundary detected at ";
        desc += norm_rel;
        desc += ':';
        desc += std::to_string(line_num);
        issues.push_back(SourceIssue{.function_name = std::string(active_fn),
                                     .file = norm_rel,
                                     .line = line_num,
                                     .pattern_kind = "boundary_condition",
                                     .description = std::move(desc)});
    }
    const auto slash_pos = line.find('/');
    const bool has_assign_or_ret =
        line.find("return ") != std::string_view::npos || line.find('=') != std::string_view::npos;
    if (slash_pos != std::string_view::npos && has_assign_or_ret && line.find("//") != slash_pos) {
        if (line.find("100") != std::string_view::npos ||
            line.find("total") != std::string_view::npos ||
            line.find("count") != std::string_view::npos) {
            std::string desc = "Arithmetic division expression in ";
            desc += active_fn;
            desc += " at ";
            desc += norm_rel;
            desc += ':';
            desc += std::to_string(line_num);
            issues.push_back(SourceIssue{.function_name = std::string(active_fn),
                                         .file = norm_rel,
                                         .line = line_num,
                                         .pattern_kind = "arithmetic_division",
                                         .description = std::move(desc)});
        }
    }
}

void analyzeSingleFile(const std::filesystem::path& abs_path, const std::string& norm_rel,
                       bool is_test_file, SourceAnalysisResult& result,
                       std::vector<PendingCall>& pending_calls) {
    static const RE2 kTestMacroRe(
        R"(^\s*(?:TEST_CASE|TEST|TEST_F)\s*\(\s*\"?([A-Za-z0-9_.:/\- ]+)\"?)");
    static const RE2 kFuncHeaderRe(
        R"(^\s*(?:inline\s+|static\s+|virtual\s+|constexpr\s+|explicit\s+)*[A-Za-z_][A-Za-z0-9_:<>~*&,\s]*\s+([A-Za-z_][A-Za-z0-9_:~]*)\s*\([^;]*\)\s*(?:const\s*)?(?:noexcept\s*)?(?:override\s*)?\{?\s*$)");
    static const RE2 kNamespaceRe(R"(^\s*namespace\s+([A-Za-z_][A-Za-z0-9_:]*)\s*\{)");
    static const RE2 kClassRe(R"(^\s*(?:class|struct)\s+([A-Za-z_][A-Za-z0-9_]*)\b[^;]*\{)");
    static const RE2 kCallRe(R"(\b([A-Za-z_][A-Za-z0-9_:]*)\s*\()");

    auto content_res = storage::AtomicFile::readText(abs_path);
    if (!content_res) {
        return;
    }

    const auto lines = splitLines(content_res.value());
    std::vector<ScopeEntry> scopes;
    int brace_depth = 0;

    for (std::size_t i = 0; i < lines.size(); ++i) {
        const int line_num = static_cast<int>(i + 1);
        const std::string& line = lines[i];
        const int delta = countBraceDelta(line);
        const bool same_line_close = delta == 0 && line.find('{') != std::string::npos &&
                                     line.find('}') != std::string::npos;

        std::string ns_name;
        std::string cls_name;
        std::string test_name;
        std::string fn_name;

        if (RE2::PartialMatch(line, kNamespaceRe, &ns_name)) {
            if (delta != 0 || line.find('}') == std::string::npos) {
                scopes.push_back(ScopeEntry{.name = ns_name,
                                            .brace_depth = brace_depth + delta,
                                            .is_function = false,
                                            .fn_index = 0});
            }
        } else if (RE2::PartialMatch(line, kClassRe, &cls_name)) {
            if (delta != 0 || line.find('}') == std::string::npos) {
                scopes.push_back(ScopeEntry{.name = cls_name,
                                            .brace_depth = brace_depth + delta,
                                            .is_function = false,
                                            .fn_index = 0});
            }
        } else if (is_test_file && RE2::PartialMatch(line, kTestMacroRe, &test_name)) {
            const bool has_brace =
                line.find('{') != std::string::npos ||
                (i + 1 < lines.size() && lines[i + 1].find('{') != std::string::npos);
            if (has_brace) {
                const std::size_t idx = result.functions.size();
                result.functions.push_back(FunctionSymbol{.qualified_name = test_name,
                                                          .file = norm_rel,
                                                          .start_line = line_num,
                                                          .end_line = line_num,
                                                          .signature = line,
                                                          .is_test_function = true});
                if (!same_line_close) {
                    scopes.push_back(
                        ScopeEntry{.name = test_name,
                                   .brace_depth = brace_depth + (delta > 0 ? delta : 1),
                                   .is_function = true,
                                   .fn_index = idx});
                }
            }
        } else if (RE2::FullMatch(line, kFuncHeaderRe, &fn_name) && !isControlKeyword(fn_name)) {
            const bool has_open_brace =
                line.find('{') != std::string::npos ||
                (i + 1 < lines.size() && lines[i + 1].find('{') != std::string::npos &&
                 lines[i + 1].find(';') == std::string::npos);
            if (has_open_brace) {
                std::string prefix;
                for (const auto& s : scopes) {
                    if (!s.is_function && !fn_name.starts_with(s.name + "::")) {
                        if (!prefix.empty()) {
                            prefix += "::";
                        }
                        prefix += s.name;
                    }
                }
                std::string qualified = prefix;
                if (!qualified.empty()) {
                    qualified += "::";
                }
                qualified += fn_name;

                const std::size_t idx = result.functions.size();
                result.functions.push_back(FunctionSymbol{.qualified_name = qualified,
                                                          .file = norm_rel,
                                                          .start_line = line_num,
                                                          .end_line = line_num,
                                                          .signature = line,
                                                          .is_test_function = is_test_file});
                if (!same_line_close) {
                    const int target_depth =
                        brace_depth + (line.find('{') != std::string::npos ? delta : 1);
                    scopes.push_back(ScopeEntry{.name = std::move(qualified),
                                                .brace_depth = target_depth,
                                                .is_function = true,
                                                .fn_index = idx});
                }
            }
        }

        std::string active_fn;
        for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
            if (it->is_function) {
                active_fn = result.functions[it->fn_index].qualified_name;
                break;
            }
        }

        if (!active_fn.empty()) {
            re2::StringPiece input(line);
            std::string callee;
            while (RE2::FindAndConsume(&input, kCallRe, &callee)) {
                if (!isControlKeyword(callee) && callee != active_fn) {
                    pending_calls.push_back(PendingCall{.caller = active_fn,
                                                        .callee_raw = callee,
                                                        .file = norm_rel,
                                                        .line = line_num});
                }
            }
            if (!is_test_file) {
                detectStaticIssues(line, active_fn, norm_rel, line_num, result.issues);
            }
        }

        brace_depth = std::max(0, brace_depth + delta);
        while (!scopes.empty() && brace_depth < scopes.back().brace_depth) {
            if (scopes.back().is_function) {
                result.functions[scopes.back().fn_index].end_line = line_num;
            }
            scopes.pop_back();
        }
    }
}

}  // namespace

platform::Result<SourceAnalysisResult> SourceAnalyzer::analyze(
    const scanner::ProjectLayout& layout) {
    SourceAnalysisResult result;

    std::vector<std::pair<std::filesystem::path, bool>> files_to_scan;
    files_to_scan.reserve(layout.source_files.size() + layout.header_files.size() +
                          layout.test_files.size());
    for (const auto& p : layout.source_files) {
        files_to_scan.emplace_back(p, false);
    }
    for (const auto& p : layout.header_files) {
        files_to_scan.emplace_back(p, false);
    }
    for (const auto& p : layout.test_files) {
        files_to_scan.emplace_back(p, true);
    }

    std::vector<PendingCall> pending_calls;
    for (const auto& [rel_path, is_test_file] : files_to_scan) {
        const std::string norm_rel = platform::PlatformAbstraction::normalizePathString(rel_path);
        analyzeSingleFile(layout.project_root / rel_path, norm_rel, is_test_file, result,
                          pending_calls);
    }

    // Resolve pending calls to known project FunctionSymbols deterministically.
    std::set<std::string> seen_edges;
    for (const auto& call : pending_calls) {
        auto resolved = result.findByName(call.callee_raw);
        if (resolved.has_value()) {
            const std::string key = call.caller + "->" + resolved->qualified_name;
            if (seen_edges.insert(key).second) {
                result.call_edges.push_back(CallEdge{.caller = call.caller,
                                                     .callee = resolved->qualified_name,
                                                     .file = call.file,
                                                     .line = call.line});
            }
        }
    }

    std::ranges::sort(result.functions, [](const FunctionSymbol& a, const FunctionSymbol& b) {
        if (a.file != b.file)
            return a.file < b.file;
        if (a.start_line != b.start_line)
            return a.start_line < b.start_line;
        return a.qualified_name < b.qualified_name;
    });

    return platform::Result<SourceAnalysisResult>::ok(std::move(result));
}

}  // namespace codecourt::ast
