#pragma once

#include <string>
#include <vector>

#include "codecourt/ast/SourceAnalyzer.hpp"
#include "codecourt/cases/Case.hpp"

namespace codecourt::reasoning {

/// @brief Computes deterministic Bug DNA fingerprint and Bug Family Tree classification.
class BugDNA {
public:
    /// @brief Computes deterministic BugDNAInfo from crime scene and static AST issues.
    [[nodiscard]] static cases::BugDNAInfo compute(const cases::CrimeScene& crime_scene,
                                                   const std::vector<ast::SourceIssue>& issues);
};

}  // namespace codecourt::reasoning
