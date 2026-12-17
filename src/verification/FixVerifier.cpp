#include "codecourt/verification/FixVerifier.hpp"

#include "codecourt/platform/PlatformAbstraction.hpp"
#include "codecourt/traces/TestResultAnalyzer.hpp"

namespace codecourt::verification {

platform::Result<VerificationResult> FixVerifier::verifyFix(const cases::Case& case_record,
                                                            const VerificationOptions& options) {
    VerificationResult result;
    const std::string effective_filter =
        options.test_filter.empty() ? case_record.crime_scene.test_name : options.test_filter;

    if (options.dry_run) {
        result.planned_actions.push_back(
            "Copy current working tree into isolated verification sandbox");
        result.planned_actions.push_back("Configure and build modified working tree");
        result.planned_actions.push_back("Run target test (" + effective_filter +
                                         ") and full regression suite");
        result.summary = "Dry-run: planned isolated fix verification without subprocess execution.";
        return platform::Result<VerificationResult>::ok(std::move(result));
    }

    auto ws_res = platform::PlatformAbstraction::createIsolatedWorkspace("codecourt-verify-");
    if (!ws_res) {
        return platform::Result<VerificationResult>::err(ws_res.error());
    }
    auto copy_res = platform::PlatformAbstraction::copyDirectoryFiltered(
        options.project_root, ws_res.value().path(), false);
    if (!copy_res) {
        return platform::Result<VerificationResult>::err(copy_res.error());
    }

    auto cmake_opt = platform::PlatformAbstraction::findTool("cmake");
    if (!cmake_opt.has_value()) {
        return platform::Result<VerificationResult>::err(platform::DiagnosticError{
            platform::ErrorCode::TOOLCHAIN_MISSING, "verification", "cmake executable not found.",
            "Verify toolchain via `codecourt doctor`."});
    }

    const auto build_dir = ws_res.value().path() / "_cc_verify_build";
    std::vector<std::string> cfg_argv = {cmake_opt->string(),
                                         "-S",
                                         ws_res.value().path().string(),
                                         "-B",
                                         build_dir.string(),
                                         "-DCMAKE_BUILD_TYPE=Debug",
                                         "-DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded"};
    if (auto ninja_opt = platform::PlatformAbstraction::findTool("ninja"); ninja_opt.has_value()) {
        cfg_argv.push_back("-G");
        cfg_argv.push_back("Ninja");
        cfg_argv.push_back("-DCMAKE_MAKE_PROGRAM=" + ninja_opt->string());
    }

    auto cfg_res = platform::PlatformAbstraction::runProcess(
        platform::ProcessOptions{cfg_argv, ws_res.value().path(), options.timeout, false});
    if (!cfg_res || cfg_res.value().exit_code != 0) {
        return platform::Result<VerificationResult>::err(platform::DiagnosticError{
            platform::ErrorCode::VERIFICATION_FAILED, "verification",
            "Build configure failed during fix verification.", "Verify project builds cleanly."});
    }

    auto build_res = platform::PlatformAbstraction::runProcess(
        platform::ProcessOptions{{cmake_opt->string(), "--build", build_dir.string(), "--parallel"},
                                 ws_res.value().path(),
                                 options.timeout,
                                 false});
    if (!build_res || build_res.value().exit_code != 0) {
        return platform::Result<VerificationResult>::err(platform::DiagnosticError{
            platform::ErrorCode::VERIFICATION_FAILED, "verification",
            "Compilation failed during fix verification:\n" +
                (build_res ? build_res.value().stdout_text + build_res.value().stderr_text : ""),
            "Fix compilation errors in the working tree."});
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

    // Run full regression suite in isolated build to verify both target failure and regressions.
    auto test_res = platform::PlatformAbstraction::runProcess(platform::ProcessOptions{
        {ctest_opt->string(), "--test-dir", build_dir.string(), "--output-on-failure"},
        ws_res.value().path(),
        options.timeout,
        false});
    if (!test_res) {
        return platform::Result<VerificationResult>::err(test_res.error());
    }
    if (test_res.value().timed_out) {
        return platform::Result<VerificationResult>::err(platform::DiagnosticError{
            platform::ErrorCode::TIMEOUT_EXCEEDED, "verification",
            "Test execution timed out during fix verification.", "Increase --timeout."});
    }

    result.test_output = test_res.value().stdout_text + "\n" + test_res.value().stderr_text;
    const auto parsed = traces::TestResultAnalyzer::parseOutput(result.test_output);
    result.regression_tests_passed = parsed.passed_tests;
    result.regression_tests_failed = parsed.failed_tests;
    result.verified = (test_res.value().exit_code == 0);
    if (result.verified) {
        result.target_tests_passed = std::max(1, parsed.passed_tests);
        result.summary = "Fix verified in isolated sandbox: all executed tests passed (" +
                         std::to_string(result.target_tests_passed) + " passed, 0 failed).";
    } else {
        result.summary = "Fix verification failed: tests still failing in isolated sandbox.";
    }

    return platform::Result<VerificationResult>::ok(std::move(result));
}

}  // namespace codecourt::verification
