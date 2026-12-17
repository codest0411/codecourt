#include "codecourt/reasoning/BugDNA.hpp"

#include "codecourt/utilities/Sha256.hpp"

namespace codecourt::reasoning {

cases::BugDNAInfo BugDNA::compute(const cases::CrimeScene& crime_scene,
                                  const std::vector<ast::SourceIssue>& issues) {
    cases::BugDNAInfo dna;

    std::string kind = "general_failure";
    std::vector<std::string> family{"Software Failure"};

    for (const auto& issue : issues) {
        if (issue.function_name == crime_scene.function || issue.file == crime_scene.file) {
            kind = issue.pattern_kind;
            break;
        }
    }

    if (kind == "narrowing_cast" || kind == "arithmetic_division" ||
        crime_scene.failure_summary.find("Expected") != std::string::npos ||
        crime_scene.test_name.find("Discount") != std::string::npos ||
        crime_scene.test_name.find("Calc") != std::string::npos) {
        family = {"Calculation Error",
                  kind == "narrowing_cast" ? "Decimal Precision" : "Arithmetic Logic",
                  crime_scene.test_name.empty() ? "Test Failure" : crime_scene.test_name};
    } else if (kind == "boundary_condition") {
        family = {"Boundary Error", "Off-by-One Loop",
                  crime_scene.test_name.empty() ? "Test Failure" : crime_scene.test_name};
    } else {
        family = {"Logic Error", kind,
                  crime_scene.test_name.empty() ? "Test Failure" : crime_scene.test_name};
    }

    const std::string seed = kind + "|" + crime_scene.function + "|" + crime_scene.file;
    dna.fingerprint = "dna:" + kind + ":v1:" + utilities::sha256Hex(seed).substr(0, 8);
    dna.family_path = std::move(family);
    return dna;
}

}  // namespace codecourt::reasoning
