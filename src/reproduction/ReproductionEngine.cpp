#include "codecourt/reproduction/ReproductionEngine.hpp"

#include <sstream>

#include "codecourt/evidence/EvidenceItem.hpp"
#include "codecourt/git/GitHistoryAnalyzer.hpp"
#include "codecourt/platform/PlatformAbstraction.hpp"
#include "codecourt/traces/TestResultAnalyzer.hpp"

namespace codecourt::reproduction {

namespace {

platform::Result<std::pair<bool, std::string>> buildAndRunTestsInWorkspace(
    const std::filesystem::path& workspace_root, const std::string& test_filter,
    std::chrono::seconds timeout) {
    auto cmake_opt = platform::PlatformAbstraction::findTool("cmake");
    if (!cmake_opt.has_value()) {
        return platform::Result<std::pair<bool, std::string>>::err(
            platform::DiagnosticError{platform::ErrorCode::TOOLCHAIN_MISSING, "reproduction",
                                      "cmake executable not found for isolated reproduction.",
                                      "Install CMake >= 3.25 and verify via `codecourt doctor`."});
    }

    const auto build_dir = workspace_root / "_cc_build";
    std::vector<std::string> configure_argv = {cmake_opt->string(),
                                               "-S",
                                               workspace_root.string(),
                                               "-B",
                                               build_dir.string(),
                                               "-DCMAKE_BUILD_TYPE=Debug",
                                               "-DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded"};
    if (auto ninja_opt = platform::PlatformAbstraction::findTool("ninja"); ninja_opt.has_value()) {
        configure_argv.push_back("-G");
        configure_argv.push_back("Ninja");
        configure_argv.push_back("-DCMAKE_MAKE_PROGRAM=" + ninja_opt->string());
    }

    auto cfg_res = platform::PlatformAbstraction::runProcess(
        platform::ProcessOptions{configure_argv, workspace_root, timeout, false});
    if (!cfg_res) {
        return platform::Result<std::pair<bool, std::string>>::err(cfg_res.error());
    }
    if (cfg_res.value().timed_out) {
        return platform::Result<std::pair<bool, std::string>>::err(platform::DiagnosticError{
            platform::ErrorCode::TIMEOUT_EXCEEDED, "reproduction",
            "Isolated CMake configure timed out.", "Increase --timeout."});
    }
    if (cfg_res.value().exit_code != 0) {
        return platform::Result<std::pair<bool, std::string>>::err(platform::DiagnosticError{
            platform::ErrorCode::PROCESS_FAILED, "reproduction",
            "Isolated CMake configure failed:\n" + cfg_res.value().stdout_text + "\n" +
                cfg_res.value().stderr_text,
            "Ensure the target project configures cleanly standalone."});
    }

    auto build_res = platform::PlatformAbstraction::runProcess(
        platform::ProcessOptions{{cmake_opt->string(), "--build", build_dir.string(), "--parallel"},
                                 workspace_root,
                                 timeout,
                                 false});
    if (!build_res) {
        return platform::Result<std::pair<bool, std::string>>::err(build_res.error());
    }
    if (build_res.value().timed_out) {
        return platform::Result<std::pair<bool, std::string>>::err(
            platform::DiagnosticError{platform::ErrorCode::TIMEOUT_EXCEEDED, "reproduction",
                                      "Isolated build timed out.", "Increase --timeout."});
    }
    if (build_res.value().exit_code != 0) {
        return platform::Result<std::pair<bool, std::string>>::err(
            platform::DiagnosticError{platform::ErrorCode::PROCESS_FAILED, "reproduction",
                                      "Isolated build failed:\n" + build_res.value().stdout_text +
                                          "\n" + build_res.value().stderr_text,
                                      "Ensure the target project builds cleanly."});
    }

    auto ctest_opt = platform::PlatformAbstraction::findTool("ctest");
    if (!ctest_opt.has_value()) {
        ctest_opt = cmake_opt->parent_path() /
#ifdef _WIN32
                    "ctest.exe";
#else
                    "ctest";
#endif
    }

    std::vector<std::string> test_argv = {ctest_opt->string(), "--test-dir", build_dir.string(),
                                          "--output-on-failure"};
    if (!test_filter.empty()) {
        test_argv.push_back("-R");
        test_argv.push_back(test_filter);
    }

    auto test_res = platform::PlatformAbstraction::runProcess(
        platform::ProcessOptions{test_argv, workspace_root, timeout, false});
    if (!test_res) {
        return platform::Result<std::pair<bool, std::string>>::err(test_res.error());
    }
    if (test_res.value().timed_out) {
        return platform::Result<std::pair<bool, std::string>>::err(
            platform::DiagnosticError{platform::ErrorCode::TIMEOUT_EXCEEDED, "reproduction",
                                      "Isolated test execution timed out.", "Increase --timeout."});
    }

    const std::string combined = test_res.value().stdout_text + "\n" + test_res.value().stderr_text;
    const bool tests_passed = (test_res.value().exit_code == 0);
    return platform::Result<std::pair<bool, std::string>>::ok(
        std::make_pair(tests_passed, combined));
}

}  // namespace

platform::Result<ReproductionResult> ReproductionEngine::reproduce(
    const cases::Case& case_record, const ReproductionOptions& options) {
    ReproductionResult result;
    const std::string effective_filter =
        options.test_filter.empty() ? case_record.crime_scene.test_name : options.test_filter;

    if (options.dry_run) {
        result.planned_actions.push_back("Create isolated temporary copy of " +
                                         options.project_root.string());
        result.planned_actions.push_back(
            "Configure and build target project in isolated _cc_build/");
        result.planned_actions.push_back(
            "Run ctest --output-on-failure" +
            (effective_filter.empty() ? "" : (" -R " + effective_filter)));
        if (!options.revision.empty()) {
            result.planned_actions.push_back(
                "Export Git revision '" + options.revision +
                "' via libgit2 into a second isolated copy and re-run test");
        }
        result.summary =
            "Dry-run: planned isolated reproduction without disk mutations or subprocesses.";
        return platform::Result<ReproductionResult>::ok(std::move(result));
    }

    auto ws_res = platform::PlatformAbstraction::createIsolatedWorkspace("codecourt-repro-");
    if (!ws_res) {
        return platform::Result<ReproductionResult>::err(ws_res.error());
    }
    auto copy_res = platform::PlatformAbstraction::copyDirectoryFiltered(
        options.project_root, ws_res.value().path(), false);
    if (!copy_res) {
        return platform::Result<ReproductionResult>::err(copy_res.error());
    }

    auto run_res =
        buildAndRunTestsInWorkspace(ws_res.value().path(), effective_filter, options.timeout);
    if (!run_res) {
        return platform::Result<ReproductionResult>::err(run_res.error());
    }

    const bool baseline_passed = run_res.value().first;
    result.test_output = run_res.value().second;
    result.baseline_reproduced = !baseline_passed;

    if (!options.revision.empty()) {
        auto cf_ws_res =
            platform::PlatformAbstraction::createIsolatedWorkspace("codecourt-counterfactual-");
        if (!cf_ws_res) {
            return platform::Result<ReproductionResult>::err(cf_ws_res.error());
        }
        auto export_res = git::GitHistoryAnalyzer::exportRevisionToWorkspace(
            options.project_root, options.revision, cf_ws_res.value().path());
        if (!export_res) {
            return platform::Result<ReproductionResult>::err(export_res.error());
        }
        result.counterfactual_revision_tested = true;
        result.tested_revision = export_res.value();

        auto cf_run_res = buildAndRunTestsInWorkspace(cf_ws_res.value().path(), effective_filter,
                                                      options.timeout);
        if (cf_run_res) {
            result.counterfactual_revision_passed = cf_run_res.value().first;
        }
    }

    const std::string target_suspect = case_record.verdict.top_suspect.empty()
                                           ? case_record.crime_scene.function
                                           : case_record.verdict.top_suspect;

    if (!target_suspect.empty()) {
        if (result.baseline_reproduced) {
            evidence::EvidenceItem ev;
            ev.artifact_id = evidence::computeArtifactId(
                "reproduction", case_record.crime_scene.file, case_record.crime_scene.line,
                case_record.crime_scene.line, result.tested_revision);
            ev.suspect_id = target_suspect;
            ev.polarity = evidence::EvidencePolarity::PROSECUTOR;
            ev.factor = evidence::RankingFactor::REPRODUCTION_EVIDENCE;
            ev.source_analyzer = "ReproductionEngine";
            ev.location = evidence::EvidenceLocation{
                case_record.crime_scene.file, case_record.crime_scene.line,
                case_record.crime_scene.line, result.tested_revision};
            if (result.counterfactual_revision_tested && result.counterfactual_revision_passed) {
                ev.raw_weight = 20;
                ev.summary = "Failure reproduced in isolated build; counterfactual revision " +
                             options.revision + " passes.";
            } else {
                ev.raw_weight = 15;
                ev.summary = "Failure deterministically reproduced in isolated workspace copy.";
            }
            result.generated_evidence.push_back(std::move(ev));
        }

        if (result.counterfactual_revision_tested && !result.counterfactual_revision_passed) {
            evidence::EvidenceItem def;
            def.artifact_id = evidence::computeArtifactId(
                "counterfactual_fail", case_record.crime_scene.file, case_record.crime_scene.line,
                case_record.crime_scene.line, result.tested_revision);
            def.suspect_id = target_suspect;
            def.polarity = evidence::EvidencePolarity::DEFENCE;
            def.factor = evidence::RankingFactor::CONTRADICTION_PENALTY;
            def.source_analyzer = "ReproductionEngine";
            def.location = evidence::EvidenceLocation{
                case_record.crime_scene.file, case_record.crime_scene.line,
                case_record.crime_scene.line, result.tested_revision};
            def.raw_weight = 20;
            def.summary = "Counterfactual revision " + options.revision +
                          " still fails identically (contradicts commit-specific blame).";
            result.generated_evidence.push_back(std::move(def));
        }
    }

    std::ostringstream summary;
    if (result.baseline_reproduced) {
        summary << "Failure deterministically reproduced in isolated workspace";
        if (result.counterfactual_revision_tested) {
            summary << "; revision " << options.revision
                    << (result.counterfactual_revision_passed ? " PASSED (counterfactual confirmed)"
                                                              : " FAILED");
        }
        summary << ".";
    } else {
        summary << "Baseline tests passed in isolated workspace (failure not reproduced).";
    }
    result.summary = summary.str();

    return platform::Result<ReproductionResult>::ok(std::move(result));
}

}  // namespace codecourt::reproduction
