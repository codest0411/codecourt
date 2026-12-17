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
    return std::vector<std::string>(neighbors.begin(), neighbors.end());
}

platform::Result<SourceAnalysisResult> SourceAnalyzer::analyze(
    const scanner::ProjectLayout& layout) {
    SourceAnalysisResult result;

    static const RE2 kTestMacroRe(
        R"(^\s*(?:TEST_CASE|TEST|TEST_F)\s*\(\s*\"?([A-Za-z0-9_.:/\- ]+)\"?)");
    static const RE2 kFuncHeaderRe(
        R"(^\s*(?:inline\s+|static\s+|virtual\s+|constexpr\s+|explicit\s+)*[A-Za-z_][A-Za-z0-9_:<>~*&,\s]*\s+([A-Za-z_][A-Za-z0-9_:~]*)\s*\([^;]*\)\s*(?:const\s*)?(?:noexcept\s*)?(?:override\s*)?\{?\s*$)");
    static const RE2 kNamespaceRe(R"(^\s*namespace\s+([A-Za-z_][A-Za-z0-9_:]*)\s*\{)");
    static const RE2 kClassRe(R"(^\s*(?:class|struct)\s+([A-Za-z_][A-Za-z0-9_]*)\b[^;]*\{)");
    static const RE2 kCallRe(R"(\b([A-Za-z_][A-Za-z0-9_:]*)\s*\()");
    static const RE2 kIntCastRe(R"(static_cast\s*<\s*int\s*>|\(\s*int\s*\))");
    static const RE2 kLoopBoundRe(
        R"(for\s*\([^;]*;\s*[A-Za-z_][A-Za-z0-9_]*\s*<=\s*[A-Za-z_][A-Za-z0-9_]*\.(?:size|length)\(\))");

    std::vector<std::pair<std::filesystem::path, bool>> files_to_scan;
    for (const auto& p : layout.source_files) {
        files_to_scan.emplace_back(p, false);
    }
    for (const auto& p : layout.header_files) {
        files_to_scan.emplace_back(p, false);
    }
    for (const auto& p : layout.test_files) {
        files_to_scan.emplace_back(p, true);
    }

    struct PendingCall {
        std::string caller;
        std::string callee_raw;
        std::string file;
        int line{0};
    };
    std::vector<PendingCall> pending_calls;

    for (const auto& [rel_path, is_test_file] : files_to_scan) {
        const auto abs_path = layout.project_root / rel_path;
        auto content_res = storage::AtomicFile::readText(abs_path);
        if (!content_res) {
            continue;
        }
        const std::string norm_rel = platform::PlatformAbstraction::normalizePathString(rel_path);
        const auto lines = splitLines(content_res.value());

        struct ScopeEntry {
            std::string name;
            int brace_depth{0};
            bool is_function{false};
            std::size_t fn_index{0};
        };
        std::vector<ScopeEntry> scopes;
        int brace_depth = 0;

        for (std::size_t i = 0; i < lines.size(); ++i) {
            const int line_num = static_cast<int>(i + 1);
            const std::string& line = lines[i];

            std::string matched_name;
            const int delta = countBraceDelta(line);

            std::string ns_name;
            std::string cls_name;
            std::string test_name;
            std::string fn_name;

            if (RE2::PartialMatch(line, kNamespaceRe, &ns_name)) {
                if (!(delta == 0 && line.find('}') != std::string::npos)) {
                    scopes.push_back(ScopeEntry{ns_name, brace_depth + delta, false, 0});
                }
            } else if (RE2::PartialMatch(line, kClassRe, &cls_name)) {
                if (!(delta == 0 && line.find('}') != std::string::npos)) {
                    scopes.push_back(ScopeEntry{cls_name, brace_depth + delta, false, 0});
                }
            } else if (is_test_file && RE2::PartialMatch(line, kTestMacroRe, &test_name)) {
                if (line.find('{') != std::string::npos ||
                    (i + 1 < lines.size() && lines[i + 1].find('{') != std::string::npos)) {
                    FunctionSymbol sym;
                    sym.qualified_name = test_name;
                    sym.file = norm_rel;
                    sym.start_line = line_num;
                    sym.end_line = line_num;
                    sym.signature = line;
                    sym.is_test_function = true;
                    const std::size_t idx = result.functions.size();
                    result.functions.push_back(std::move(sym));
                    if (!(delta == 0 && line.find('{') != std::string::npos &&
                          line.find('}') != std::string::npos)) {
                        scopes.push_back(ScopeEntry{
                            test_name, brace_depth + (delta > 0 ? delta : 1), true, idx});
                    }
                }
            } else if (RE2::FullMatch(line, kFuncHeaderRe, &fn_name) &&
                       !isControlKeyword(fn_name)) {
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
                    FunctionSymbol sym;
                    sym.qualified_name = prefix.empty() ? fn_name : (prefix + "::" + fn_name);
                    sym.file = norm_rel;
                    sym.start_line = line_num;
                    sym.end_line = line_num;
                    sym.signature = line;
                    sym.is_test_function = is_test_file;
                    const std::size_t idx = result.functions.size();
                    result.functions.push_back(std::move(sym));
                    const bool closed_on_same_line =
                        (delta == 0 && line.find('{') != std::string::npos &&
                         line.find('}') != std::string::npos);
                    if (!closed_on_same_line) {
                        const int target_depth =
                            brace_depth + (line.find('{') != std::string::npos ? delta : 1);
                        scopes.push_back(ScopeEntry{sym.qualified_name, target_depth, true, idx});
                    }
                }
            }

            // Record active enclosing function for calls and static patterns.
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
                        pending_calls.push_back(PendingCall{active_fn, callee, norm_rel, line_num});
                    }
                }

                if (!is_test_file) {
                    if (RE2::PartialMatch(line, kIntCastRe)) {
                        result.issues.push_back(
                            SourceIssue{active_fn, norm_rel, line_num, "narrowing_cast",
                                        "Explicit or narrowing integer cast detected at " +
                                            norm_rel + ":" + std::to_string(line_num)});
                    }
                    if (RE2::PartialMatch(line, kLoopBoundRe)) {
                        result.issues.push_back(
                            SourceIssue{active_fn, norm_rel, line_num, "boundary_condition",
                                        "Inclusive '<= size()' loop boundary detected at " +
                                            norm_rel + ":" + std::to_string(line_num)});
                    }
                    if (line.find('/') != std::string::npos &&
                        (line.find("return ") != std::string::npos ||
                         line.find('=') != std::string::npos) &&
                        line.find("//") != line.find('/')) {
                        if (line.find("100") != std::string::npos ||
                            line.find("total") != std::string::npos ||
                            line.find("count") != std::string::npos) {
                            result.issues.push_back(SourceIssue{
                                active_fn, norm_rel, line_num, "arithmetic_division",
                                "Arithmetic division expression in " + active_fn + " at " +
                                    norm_rel + ":" + std::to_string(line_num)});
                        }
                    }
                }
            }

            brace_depth += delta;
            if (brace_depth < 0) {
                brace_depth = 0;
            }
            while (!scopes.empty() && brace_depth < scopes.back().brace_depth) {
                if (scopes.back().is_function) {
                    result.functions[scopes.back().fn_index].end_line = line_num;
                }
                scopes.pop_back();
            }
        }
    }

    // Resolve pending calls to known project FunctionSymbols deterministically.
    std::set<std::string> seen_edges;
    for (const auto& call : pending_calls) {
        auto resolved = result.findByName(call.callee_raw);
        if (resolved.has_value()) {
            const std::string key = call.caller + "->" + resolved->qualified_name;
            if (seen_edges.insert(key).second) {
                result.call_edges.push_back(
                    CallEdge{call.caller, resolved->qualified_name, call.file, call.line});
            }
        }
    }

    std::sort(result.functions.begin(), result.functions.end(),
              [](const FunctionSymbol& a, const FunctionSymbol& b) {
                  if (a.file != b.file)
                      return a.file < b.file;
                  if (a.start_line != b.start_line)
                      return a.start_line < b.start_line;
                  return a.qualified_name < b.qualified_name;
              });

    return platform::Result<SourceAnalysisResult>::ok(std::move(result));
}

}  // namespace codecourt::ast
