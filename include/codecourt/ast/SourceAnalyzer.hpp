#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "codecourt/platform/Result.hpp"
#include "codecourt/scanner/ProjectScanner.hpp"

namespace codecourt::ast {

/// @brief Extracted C++ function or method boundary.
struct FunctionSymbol {
    std::string qualified_name;
    std::string file;  // normalized path relative to project_root
    int start_line{0};
    int end_line{0};
    std::string signature;
    bool is_test_function{false};
};

/// @brief Directed caller -> callee edge discovered in source analysis.
struct CallEdge {
    std::string caller;
    std::string callee;
    std::string file;
    int line{0};
};

/// @brief Static fault signal observed in source code (narrowing cast, integer division, loop
/// boundary).
struct SourceIssue {
    std::string function_name;
    std::string file;
    int line{0};
    std::string pattern_kind;
    std::string description;
};

/// @brief Combined source symbol table, call graph, and static pattern observations.
struct SourceAnalysisResult {
    std::vector<FunctionSymbol> functions;
    std::vector<CallEdge> call_edges;
    std::vector<SourceIssue> issues;

    /// @brief Finds the enclosing function for a normalized file path and 1-based line number.
    [[nodiscard]] std::optional<FunctionSymbol> findFunctionAt(std::string_view file,
                                                               int line) const;

    /// @brief Finds a function symbol by exact or suffix match.
    [[nodiscard]] std::optional<FunctionSymbol> findByName(std::string_view name) const;

    /// @brief Returns 1-hop callers and callees of target_function.
    [[nodiscard]] std::vector<std::string> directNeighbors(std::string_view target_function) const;
};

/// @brief Indexes C++ functions, call relationships, and suspicious patterns across a scanned
/// project.
class SourceAnalyzer {
public:
    /// @brief Analyzes C++ source and test files in layout deterministically.
    [[nodiscard]] static platform::Result<SourceAnalysisResult> analyze(
        const scanner::ProjectLayout& layout);
};

}  // namespace codecourt::ast
