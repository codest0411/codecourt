#include <algorithm>
#include <filesystem>

#include "codecourt/ast/SourceAnalyzer.hpp"
#include "codecourt/core/Engine.hpp"
#include "codecourt/coverage/CoverageAnalyzer.hpp"
#include "codecourt/evidence/EvidenceCollector.hpp"
#include "codecourt/git/GitHistoryAnalyzer.hpp"
#include "codecourt/graph/EvidenceGraph.hpp"
#include "codecourt/platform/PlatformAbstraction.hpp"
#include "codecourt/ranking/EvidenceRanker.hpp"
#include "codecourt/reasoning/BugDNA.hpp"
#include "codecourt/reasoning/ParallelJury.hpp"
#include "codecourt/scanner/ProjectScanner.hpp"
#include "codecourt/storage/AtomicFile.hpp"
#include "codecourt/storage/LocalStorage.hpp"
#include "codecourt/suspects/SuspectIdentifier.hpp"
#include "codecourt/timeline/ExecutionTimeline.hpp"
#include "codecourt/traces/StackTraceParser.hpp"
#include "codecourt/traces/TestResultAnalyzer.hpp"
#include "codecourt/utilities/Logger.hpp"

namespace codecourt::core {

namespace {

platform::Result<void> persistInvestigationArtifacts(
    const storage::LocalStorage& storage, const cases::CaseManager& case_mgr,
    const reports::InvestigationArtifacts& artifacts,
    const std::vector<suspects::Witness>& witnesses, const std::string& raw_log, bool dry_run) {
    if (dry_run) {
        return platform::Result<void>::ok();
    }

    auto dir_res = storage.caseDir(artifacts.case_record.case_id);
    if (!dir_res) {
        return platform::Result<void>::err(dir_res.error());
    }
    const auto& case_dir = dir_res.value();

    if (auto res = case_mgr.saveCase(artifacts.case_record, false); !res)
        return res;
    if (auto res = storage.writeJson(
            case_dir / "evidence.json",
            evidence::toJson(artifacts.case_record.case_id, artifacts.evidence_items));
        !res) {
        return res;
    }
    if (auto res =
            storage.writeJson(case_dir / "suspects.json",
                              ranking::toJson(artifacts.case_record.case_id, artifacts.ranking));
        !res) {
        return res;
    }
    if (auto res = storage.writeJson(case_dir / "jury_report.json",
                                     reasoning::ParallelJuryEngine::toJson(
                                         artifacts.case_record.case_id, artifacts.jury_report));
        !res) {
        return res;
    }
    if (auto res = storage.writeJson(
            case_dir / "timeline.json",
            timeline::ExecutionTimeline::toJson(artifacts.case_record.case_id, artifacts.timeline));
        !res) {
        return res;
    }

    const auto graph = graph::EvidenceGraph::build(
        artifacts.case_record, artifacts.ranking.suspects, witnesses, artifacts.evidence_items);
    if (auto res = storage::AtomicFile::writeText(case_dir / "graph.dot", graph.toDot()); !res) {
        return res;
    }
    if (!raw_log.empty()) {
        if (auto res =
                storage::AtomicFile::writeText(case_dir / "artifacts" / "raw_output.log", raw_log);
            !res) {
            return res;
        }
    }
    return platform::Result<void>::ok();
}

void finalizeVerdict(cases::Case& case_record, const ranking::RankingResult& ranking,
                     const reasoning::JuryReport& jury_report) {
    if (ranking.is_inconclusive || ranking.suspects.empty()) {
        case_record.verdict.outcome = "INCONCLUSIVE";
        case_record.verdict.top_suspect =
            ranking.suspects.empty() ? "" : ranking.suspects.front().suspect_id;
        case_record.verdict.heuristic_score =
            ranking.suspects.empty() ? 0 : ranking.suspects.front().heuristic_score;
        case_record.verdict.inconclusive_reason = ranking.inconclusive_reason;
    } else {
        const auto& top = ranking.suspects.front();
        case_record.verdict.outcome = "SUSPECT_RANKED";
        case_record.verdict.top_suspect = top.suspect_id;
        case_record.verdict.heuristic_score = top.heuristic_score;
        case_record.verdict.inconclusive_reason.clear();
    }
    case_record.verdict.max_score = 100;
    case_record.verdict.is_statistical_probability = false;
    case_record.verdict.jury_support = std::to_string(jury_report.consensus_supporting) + "/" +
                                       std::to_string(jury_report.total_juries);
    case_record.verdict.jury_combined_score = jury_report.deduplicated_score;
}

platform::Result<std::string> captureProjectTestFailure(const scanner::ProjectLayout& layout,
                                                        const std::string& test_filter,
                                                        std::chrono::seconds timeout,
                                                        bool dry_run) {
    if (dry_run) {
        return platform::Result<std::string>::ok("");
    }

    // If an existing build_dir has CTestTestfile.cmake, run ctest directly (read-only on sources).
    std::error_code ec;
    if (layout.build_dir.has_value() &&
        std::filesystem::exists(*layout.build_dir / "CTestTestfile.cmake", ec)) {
        auto ctest_opt = platform::PlatformAbstraction::findTool("ctest");
        if (ctest_opt.has_value()) {
            std::vector<std::string> argv = {ctest_opt->string(), "--test-dir",
                                             layout.build_dir->string(), "--output-on-failure"};
            if (!test_filter.empty()) {
                argv.emplace_back("-R");
                argv.push_back(test_filter);
            }
            auto proc_res = platform::PlatformAbstraction::runProcess(
                platform::ProcessOptions{.argv = argv,
                                         .working_directory = layout.project_root,
                                         .timeout = timeout,
                                         .dry_run = false});
            if (proc_res) {
                return platform::Result<std::string>::ok(proc_res.value().stdout_text + "\n" +
                                                         proc_res.value().stderr_text);
            }
        }
    }

    // Otherwise build and execute in an isolated temporary copy so user tree is untouched.
    cases::Case dummy;
    dummy.crime_scene.test_name = test_filter;
    auto repro_res = reproduction::ReproductionEngine::reproduce(
        dummy, reproduction::ReproductionOptions{.project_root = layout.project_root,
                                                 .test_filter = test_filter,
                                                 .revision = "",
                                                 .timeout = timeout,
                                                 .dry_run = false});
    if (!repro_res) {
        return platform::Result<std::string>::err(repro_res.error());
    }
    return platform::Result<std::string>::ok(repro_res.value().test_output);
}

reports::InvestigationArtifacts runAnalysisPipeline(
    const scanner::ProjectLayout& layout, const storage::LocalStorage& storage,
    const cases::CaseManager& case_mgr, cases::Case& case_record, const std::string& raw_output,
    const std::string& test_filter, int max_git_commits, bool run_repro,
    const std::string& revision, std::chrono::seconds timeout, bool dry_run,
    const CancellationToken* cancel_token) {
    auto check_cancel = [&]() { return cancel_token != nullptr && cancel_token->isCancelled(); };

    const auto test_results = traces::TestResultAnalyzer::parseOutput(raw_output, test_filter);
    const auto stack_trace = traces::StackTraceParser::parse(
        raw_output, platform::PlatformAbstraction::normalizePathString(layout.project_root));

    // Populate Crime Scene from parsed failures and stack trace, prioritizing production code
    // frames.
    if (!test_results.failures.empty()) {
        const auto& f = test_results.failures.front();
        if (case_record.crime_scene.test_name.empty()) {
            case_record.crime_scene.test_name = f.test_name;
        }
        if (case_record.crime_scene.failure_summary.empty()) {
            case_record.crime_scene.failure_summary = f.failure_summary;
        }
    }
    for (const auto& frame : stack_trace.frames) {
        if (frame.is_user_code) {
            case_record.crime_scene.file = frame.file;
            case_record.crime_scene.line = frame.line;
            if (case_record.crime_scene.function.empty()) {
                case_record.crime_scene.function = frame.function;
            }
            break;
        }
    }
    if (case_record.crime_scene.file.empty() && !test_results.failures.empty()) {
        const auto& f = test_results.failures.front();
        case_record.crime_scene.file = f.file;
        case_record.crime_scene.line = f.line;
    }

    auto src_res = ast::SourceAnalyzer::analyze(layout);
    const auto source_info = src_res ? src_res.value() : ast::SourceAnalysisResult{};

    // Prefer a production-code stack frame over a test-assertion file:line for the Crime Scene.
    for (const auto& frame : stack_trace.frames) {
        if (!frame.is_user_code) {
            continue;
        }
        auto fn = source_info.findFunctionAt(frame.file, frame.line);
        if (fn.has_value() && !fn->is_test_function) {
            case_record.crime_scene.file = frame.file;
            case_record.crime_scene.line = frame.line;
            case_record.crime_scene.function = fn->qualified_name;
            break;
        }
    }

    if (case_record.crime_scene.function.empty() && !case_record.crime_scene.file.empty() &&
        case_record.crime_scene.line > 0) {
        if (auto fn = source_info.findFunctionAt(case_record.crime_scene.file,
                                                 case_record.crime_scene.line);
            fn.has_value() && !fn->is_test_function) {
            case_record.crime_scene.function = fn->qualified_name;
        }
    }

    if (case_record.title.empty()) {
        case_record.title = !case_record.crime_scene.test_name.empty()
                                ? (case_record.crime_scene.test_name + " failure investigation")
                                : "Failure investigation";
    }

    auto git_res =
        git::GitHistoryAnalyzer::analyze(layout.project_root, source_info, max_git_commits);
    const auto git_info = git_res ? git_res.value() : git::GitAnalysisResult{};

    const auto cov_slices =
        coverage::CoverageAnalyzer::analyze(layout.project_root, source_info, test_results);
    const auto tl = timeline::ExecutionTimeline::build(git_info, test_results, stack_trace);

    const auto discovery = suspects::SuspectIdentifier::identify(
        case_record.crime_scene, source_info, stack_trace, test_results, git_info);

    // Narrow crime_scene.function to top identified suspect if crime_scene pointed to a test line.
    if (case_record.crime_scene.function.empty() && !discovery.candidates.empty()) {
        case_record.crime_scene.function = discovery.candidates.front().suspect_id;
    }

    case_record.bug_dna = reasoning::BugDNA::compute(case_record.crime_scene, source_info.issues);

    if (!dry_run && !check_cancel()) {
        (void)storage.saveCheckpoint(case_record.case_id, "collect_evidence",
                                     cases::toJson(case_record));
    }

    const auto hist_res = case_mgr.listCases();
    const auto historical = hist_res ? hist_res.value() : std::vector<cases::CaseIndexEntry>{};

    auto collector = evidence::EvidenceCollector::collectFromAnalyzers(
        case_record.crime_scene, discovery.candidates, discovery.witnesses, stack_trace,
        test_results, source_info, git_info, cov_slices, historical);

    if (case_record.status == cases::CaseStatus::COLLECTING_EVIDENCE) {
        (void)case_mgr.transition(case_record, cases::CaseStatus::ANALYSING,
                                  "Analyzing suspects and evidence", dry_run);
    }

    auto ranking = ranking::EvidenceRanker::rank(discovery.candidates, collector.items());
    if (!ranking.suspects.empty()) {
        case_record.verdict.top_suspect = ranking.suspects.front().suspect_id;
    }

    bool reproduced = false;
    if (run_repro && !dry_run && !check_cancel() && !ranking.suspects.empty()) {
        if (case_record.status == cases::CaseStatus::ANALYSING) {
            (void)case_mgr.transition(case_record, cases::CaseStatus::AWAITING_REPRODUCTION,
                                      "Running isolated counterfactual reproduction", dry_run);
        }
        auto repro_res = reproduction::ReproductionEngine::reproduce(
            case_record, reproduction::ReproductionOptions{.project_root = layout.project_root,
                                                           .test_filter = test_filter,
                                                           .revision = revision,
                                                           .timeout = timeout,
                                                           .dry_run = false});
        if (repro_res) {
            reproduced = repro_res.value().baseline_reproduced;
            if (!repro_res.value().generated_evidence.empty()) {
                collector.addItems(repro_res.value().generated_evidence);
                ranking = ranking::EvidenceRanker::rank(discovery.candidates, collector.items());
            }
        }
    }

    if (check_cancel()) {
        if (!dry_run) {
            (void)storage.saveCheckpoint(case_record.case_id, "cancelled",
                                         cases::toJson(case_record));
        }
        reports::InvestigationArtifacts partial;
        partial.case_record = case_record;
        partial.ranking = std::move(ranking);
        partial.evidence_items = collector.items();
        partial.timeline = tl;
        return partial;
    }

    reasoning::JuryReport jury_report;
    if (!ranking.suspects.empty()) {
        jury_report = reasoning::ParallelJuryEngine::evaluate(
            ranking.suspects.front(), collector.items(), git_info.is_git_repo);
    }

    finalizeVerdict(case_record, ranking, jury_report);

    if (ranking.is_inconclusive) {
        if (cases::isValidTransition(case_record.status, cases::CaseStatus::INCONCLUSIVE)) {
            (void)case_mgr.transition(case_record, cases::CaseStatus::INCONCLUSIVE,
                                      ranking.inconclusive_reason, dry_run);
        }
    } else if (reproduced) {
        if (cases::isValidTransition(case_record.status, cases::CaseStatus::REPRODUCED)) {
            (void)case_mgr.transition(case_record, cases::CaseStatus::REPRODUCED,
                                      "Failure reproduced in isolated workspace", dry_run);
        }
    } else if (cases::isValidTransition(case_record.status,
                                        cases::CaseStatus::AWAITING_REPRODUCTION)) {
        (void)case_mgr.transition(case_record, cases::CaseStatus::AWAITING_REPRODUCTION,
                                  "Suspects ranked; awaiting isolated reproduction", dry_run);
    }

    reports::InvestigationArtifacts artifacts;
    artifacts.case_record = case_record;
    artifacts.ranking = std::move(ranking);
    artifacts.evidence_items = collector.items();
    artifacts.jury_report = std::move(jury_report);
    artifacts.timeline = tl;

    (void)persistInvestigationArtifacts(storage, case_mgr, artifacts, discovery.witnesses,
                                        raw_output, dry_run);
    return artifacts;
}

}  // namespace

DoctorReport InvestigationEngine::runDoctor(const std::filesystem::path& project_root) {
    DoctorReport report;

    auto check_tool = [&](const std::string& name, const std::string& tool, bool required,
                          const std::string& remediation) {
        auto found = platform::PlatformAbstraction::findTool(tool);
        DoctorCheck chk;
        chk.name = name;
        if (found.has_value()) {
            chk.ok = true;
            chk.status = "ok";
            chk.detail = found->string();
        } else {
            chk.ok = !required;
            chk.status = required ? "missing" : "warn";
            chk.detail = tool + " not found on PATH";
            chk.remediation = remediation;
            if (required) {
                report.healthy = false;
            }
        }
        report.checks.push_back(std::move(chk));
    };

    check_tool("CMake", "cmake", true, "Install CMake >= 3.25");
    check_tool("Ninja", "ninja", false, "Install Ninja for fast CMake preset builds");
    check_tool("Git CLI", "git", false, "Install Git (libgit2 is embedded in codecourt_core)");
    check_tool("Clang-Format", "clang-format", false, "Install LLVM clang-format");
    check_tool("Clang-Tidy", "clang-tidy", false, "Install LLVM clang-tidy");

    // Compiler check (cl or clang++ or g++).
    auto cl_opt = platform::PlatformAbstraction::findTool("cl");
    auto clang_opt = platform::PlatformAbstraction::findTool("clang++");
    auto gcc_opt = platform::PlatformAbstraction::findTool("g++");
    DoctorCheck compiler_chk;
    compiler_chk.name = "C++20 Compiler";
    if (cl_opt.has_value()) {
        compiler_chk.ok = true;
        compiler_chk.status = "ok";
        compiler_chk.detail = cl_opt->string();
    } else if (clang_opt.has_value()) {
        compiler_chk.ok = true;
        compiler_chk.status = "ok";
        compiler_chk.detail = clang_opt->string();
    } else if (gcc_opt.has_value()) {
        compiler_chk.ok = true;
        compiler_chk.status = "ok";
        compiler_chk.detail = gcc_opt->string();
    } else {
        compiler_chk.ok = true;  // May run via VS Developer Prompt / cmake preset
        compiler_chk.status = "warn";
        compiler_chk.detail =
            "No C++ compiler directly on PATH (use VS Developer Prompt or preset)";
        compiler_chk.remediation = "Run from Developer PowerShell or add compiler to PATH";
    }
    report.checks.push_back(std::move(compiler_chk));

    report.checks.push_back(
        DoctorCheck{.name = "Embedded libgit2 + RE2",
                    .ok = true,
                    .status = "ok",
                    .detail = "Linked directly into codecourt_core (offline, ReDoS-safe)",
                    .remediation = ""});

    std::error_code ec;
    const bool root_ok = std::filesystem::exists(project_root, ec);
    report.checks.push_back(
        DoctorCheck{.name = "Project Directory",
                    .ok = root_ok,
                    .status = root_ok ? "ok" : "missing",
                    .detail = std::filesystem::weakly_canonical(project_root, ec).string(),
                    .remediation = root_ok ? "" : "Pass a valid --project directory"});
    if (!root_ok) {
        report.healthy = false;
    }

    return report;
}

platform::Result<reports::InvestigationArtifacts> InvestigationEngine::investigate(
    const InvestigationOptions& options, const CancellationToken* cancel_token) {
    auto scan_res = scanner::ProjectScanner::scan(options.project_root);
    if (!scan_res) {
        return platform::Result<reports::InvestigationArtifacts>::err(scan_res.error());
    }
    const auto& layout = scan_res.value();

    storage::LocalStorage storage(layout.project_root);
    const auto cfg = storage.loadConfig();
    const auto timeout = options.timeout.count() > 0
                             ? options.timeout
                             : std::chrono::seconds{cfg.default_timeout_sec};

    std::string raw_output;
    if (!options.input_file.empty()) {
        auto read_res = storage::AtomicFile::readText(options.input_file);
        if (!read_res) {
            return platform::Result<reports::InvestigationArtifacts>::err(read_res.error());
        }
        raw_output = std::move(read_res.value());
    } else {
        auto cap_res =
            captureProjectTestFailure(layout, options.test_filter, timeout, options.dry_run);
        if (!cap_res) {
            return platform::Result<reports::InvestigationArtifacts>::err(cap_res.error());
        }
        raw_output = std::move(cap_res.value());
    }

    cases::CaseManager case_mgr(storage);
    cases::CrimeScene cs;
    cs.test_name = options.test_filter;
    const std::string title = options.test_filter.empty() ? "Automated failure investigation"
                                                          : (options.test_filter + " failure");

    auto case_res = case_mgr.createCase(title, cs, options.dry_run);
    if (!case_res) {
        return platform::Result<reports::InvestigationArtifacts>::err(case_res.error());
    }
    auto case_record = std::move(case_res.value());
    (void)case_mgr.transition(case_record, cases::CaseStatus::COLLECTING_EVIDENCE,
                              "Starting forensic evidence collection", options.dry_run);

    auto artifacts =
        runAnalysisPipeline(layout, storage, case_mgr, case_record, raw_output, options.test_filter,
                            cfg.max_git_commits, options.run_reproduction, options.revision,
                            timeout, options.dry_run, cancel_token);

    if (cancel_token != nullptr && cancel_token->isCancelled()) {
        return platform::Result<reports::InvestigationArtifacts>::err(platform::DiagnosticError{
            .code = platform::ErrorCode::CANCELLED,
            .subsystem = "core",
            .message = "Investigation interrupted by SIGINT; checkpoint saved.",
            .remediation_hint = "Resume or inspect partial case state."});
    }

    return platform::Result<reports::InvestigationArtifacts>::ok(std::move(artifacts));
}

platform::Result<reports::InvestigationArtifacts> InvestigationEngine::analyze(
    const InvestigationOptions& options, const std::string& existing_case_id) {
    auto scan_res = scanner::ProjectScanner::scan(options.project_root);
    if (!scan_res) {
        return platform::Result<reports::InvestigationArtifacts>::err(scan_res.error());
    }
    const auto& layout = scan_res.value();
    storage::LocalStorage storage(layout.project_root);
    const auto cfg = storage.loadConfig();
    cases::CaseManager case_mgr(storage);

    std::string raw_output;
    if (!options.input_file.empty()) {
        auto read_res = storage::AtomicFile::readText(options.input_file);
        if (!read_res) {
            return platform::Result<reports::InvestigationArtifacts>::err(read_res.error());
        }
        raw_output = std::move(read_res.value());
    }

    cases::Case case_record;
    if (!existing_case_id.empty()) {
        auto load_res = case_mgr.loadCase(existing_case_id);
        if (!load_res) {
            return platform::Result<reports::InvestigationArtifacts>::err(load_res.error());
        }
        case_record = std::move(load_res.value());
        if (case_record.status == cases::CaseStatus::CREATED ||
            case_record.status == cases::CaseStatus::REOPENED) {
            (void)case_mgr.transition(case_record, cases::CaseStatus::COLLECTING_EVIDENCE,
                                      "Running static & Git analysis", options.dry_run);
        }
    } else {
        cases::CrimeScene cs;
        cs.test_name = options.test_filter;
        auto create_res = case_mgr.createCase(
            options.test_filter.empty() ? "Static project analysis" : options.test_filter, cs,
            options.dry_run);
        if (!create_res) {
            return platform::Result<reports::InvestigationArtifacts>::err(create_res.error());
        }
        case_record = std::move(create_res.value());
        (void)case_mgr.transition(case_record, cases::CaseStatus::COLLECTING_EVIDENCE,
                                  "Collecting static & Git evidence", options.dry_run);
    }

    auto artifacts = runAnalysisPipeline(
        layout, storage, case_mgr, case_record, raw_output, options.test_filter,
        cfg.max_git_commits, false, options.revision, options.timeout, options.dry_run, nullptr);
    return platform::Result<reports::InvestigationArtifacts>::ok(std::move(artifacts));
}

platform::Result<reports::InvestigationArtifacts> InvestigationEngine::importFailure(
    const std::filesystem::path& project_root, const std::filesystem::path& input_path,
    const std::string& test_filter, bool dry_run) {
    InvestigationOptions opts;
    opts.project_root = project_root;
    opts.input_file = input_path;
    opts.test_filter = test_filter;
    opts.dry_run = dry_run;
    opts.run_reproduction = false;
    return investigate(opts, nullptr);
}

platform::Result<reports::InvestigationArtifacts> InvestigationEngine::loadArtifacts(
    const std::filesystem::path& project_root, std::string_view case_id) {
    storage::LocalStorage storage(project_root);
    cases::CaseManager case_mgr(storage);
    auto case_res = case_mgr.loadCase(case_id);
    if (!case_res) {
        return platform::Result<reports::InvestigationArtifacts>::err(case_res.error());
    }
    auto dir_res = storage.caseDir(case_id);
    if (!dir_res) {
        return platform::Result<reports::InvestigationArtifacts>::err(dir_res.error());
    }
    const auto& case_dir = dir_res.value();

    reports::InvestigationArtifacts artifacts;
    artifacts.case_record = std::move(case_res.value());

    if (auto ev_res = storage.readJson(case_dir / "evidence.json");
        ev_res && ev_res.value().contains("items") && ev_res.value()["items"].is_array()) {
        for (const auto& j : ev_res.value()["items"]) {
            evidence::EvidenceItem item;
            item.evidence_id = j.value("evidence_id", "");
            item.artifact_id = j.value("artifact_id", "");
            item.suspect_id = j.value("suspect_id", "");
            const std::string pol = j.value("polarity", "CONTEXT");
            if (pol == "PROSECUTOR") {
                item.polarity = evidence::EvidencePolarity::PROSECUTOR;
            } else if (pol == "DEFENCE") {
                item.polarity = evidence::EvidencePolarity::DEFENCE;
            } else {
                item.polarity = evidence::EvidencePolarity::CONTEXT;
            }
            const std::string fac = j.value("factor", "CONTEXT");
            if (fac == "STACK_TRACE_INVOLVEMENT")
                item.factor = evidence::RankingFactor::STACK_TRACE_INVOLVEMENT;
            else if (fac == "FAILED_TEST_COVERAGE")
                item.factor = evidence::RankingFactor::FAILED_TEST_COVERAGE;
            else if (fac == "RELEVANT_GIT_CHANGES")
                item.factor = evidence::RankingFactor::RELEVANT_GIT_CHANGES;
            else if (fac == "DEPENDENCY_PROXIMITY")
                item.factor = evidence::RankingFactor::DEPENDENCY_PROXIMITY;
            else if (fac == "REPRODUCTION_EVIDENCE")
                item.factor = evidence::RankingFactor::REPRODUCTION_EVIDENCE;
            else if (fac == "SIMILAR_PREVIOUS_FAILURES")
                item.factor = evidence::RankingFactor::SIMILAR_PREVIOUS_FAILURES;
            else if (fac == "CONTRADICTION_PENALTY")
                item.factor = evidence::RankingFactor::CONTRADICTION_PENALTY;
            else
                item.factor = evidence::RankingFactor::CONTEXT;
            item.source_analyzer = j.value("source_analyzer", "");
            if (j.contains("location") && j["location"].is_object()) {
                item.location.file = j["location"].value("file", "");
                item.location.start_line = j["location"].value("start_line", 0);
                item.location.end_line = j["location"].value("end_line", 0);
                item.location.commit_sha = j["location"].value("commit_sha", "");
            }
            item.summary = j.value("summary", "");
            item.raw_weight = j.value("raw_weight", 0);
            artifacts.evidence_items.push_back(std::move(item));
        }
    }

    if (auto s_res = storage.readJson(case_dir / "suspects.json"); s_res) {
        const auto& sj = s_res.value();
        artifacts.ranking.is_inconclusive = sj.value("is_inconclusive", false);
        artifacts.ranking.inconclusive_reason = sj.value("inconclusive_reason", "");
        artifacts.ranking.deduplicated_artifact_count = sj.value("deduplicated_artifact_count", 0);
        if (sj.contains("suspects") && sj["suspects"].is_array()) {
            for (const auto& item : sj["suspects"]) {
                ranking::RankedSuspect rs;
                rs.rank = item.value("rank", 1);
                rs.suspect_id = item.value("suspect_id", "");
                rs.file = item.value("file", "");
                rs.start_line = item.value("start_line", 0);
                rs.end_line = item.value("end_line", 0);
                rs.heuristic_score = item.value("heuristic_score", 0);
                if (item.contains("factor_scores") && item["factor_scores"].is_object()) {
                    const auto& fs = item["factor_scores"];
                    rs.breakdown.stack_trace_involvement = fs.value("stack_trace_involvement", 0);
                    rs.breakdown.failed_test_coverage = fs.value("failed_test_coverage", 0);
                    rs.breakdown.relevant_git_changes = fs.value("relevant_git_changes", 0);
                    rs.breakdown.dependency_proximity = fs.value("dependency_proximity", 0);
                    rs.breakdown.reproduction_evidence = fs.value("reproduction_evidence", 0);
                    rs.breakdown.similar_previous_failures =
                        fs.value("similar_previous_failures", 0);
                }
                rs.breakdown.defence_penalty = item.value("defence_penalty", 0);
                rs.breakdown.contributing_factors = item.value("contributing_factors", 0);
                if (item.contains("cited_evidence_ids") && item["cited_evidence_ids"].is_array()) {
                    rs.cited_evidence_ids =
                        item["cited_evidence_ids"].get<std::vector<std::string>>();
                }
                if (item.contains("defence_notes") && item["defence_notes"].is_array()) {
                    rs.defence_notes = item["defence_notes"].get<std::vector<std::string>>();
                }
                artifacts.ranking.suspects.push_back(std::move(rs));
            }
        }
    }

    if (auto j_res = storage.readJson(case_dir / "jury_report.json"); j_res) {
        const auto& jj = j_res.value();
        artifacts.jury_report.target_suspect = jj.value("target_suspect", "");
        artifacts.jury_report.consensus_supporting = jj.value("consensus_supporting", 0);
        artifacts.jury_report.total_juries = jj.value("total_juries", 5);
        artifacts.jury_report.deduplicated_score = jj.value("deduplicated_score", 0);
        artifacts.jury_report.merged_duplicate_citations =
            jj.value("merged_duplicate_citations", 0);
        if (jj.contains("verdicts") && jj["verdicts"].is_array()) {
            for (const auto& v : jj["verdicts"]) {
                reasoning::JuryVerdict jv;
                jv.jury_id = v.value("jury_id", "");
                jv.jury_name = v.value("jury_name", "");
                const std::string st = v.value("stance", "ABSTAINED");
                if (st == "SUPPORT") {
                    jv.stance = reasoning::JuryStance::SUPPORT;
                } else if (st == "CONFLICT") {
                    jv.stance = reasoning::JuryStance::CONFLICT;
                } else {
                    jv.stance = reasoning::JuryStance::ABSTAINED;
                }
                jv.rationale = v.value("rationale", "");
                if (v.contains("cited_artifact_ids") && v["cited_artifact_ids"].is_array()) {
                    jv.cited_artifact_ids = v["cited_artifact_ids"].get<std::vector<std::string>>();
                }
                artifacts.jury_report.verdicts.push_back(std::move(jv));
            }
        }
    }

    if (auto t_res = storage.readJson(case_dir / "timeline.json");
        t_res && t_res.value().contains("events") && t_res.value()["events"].is_array()) {
        for (const auto& e : t_res.value()["events"]) {
            timeline::TimelineEvent ev;
            ev.sequence = e.value("sequence", 0);
            ev.timestamp = e.value("timestamp", "");
            ev.category = e.value("category", "");
            ev.actor = e.value("actor", "");
            ev.location = e.value("location", "");
            ev.description = e.value("description", "");
            artifacts.timeline.push_back(std::move(ev));
        }
    }

    return platform::Result<reports::InvestigationArtifacts>::ok(std::move(artifacts));
}

platform::Result<reproduction::ReproductionResult> InvestigationEngine::reproduceCase(
    const std::filesystem::path& project_root, std::string_view case_id,
    const std::string& revision, std::chrono::seconds timeout, bool dry_run) {
    auto art_res = loadArtifacts(project_root, case_id);
    if (!art_res) {
        return platform::Result<reproduction::ReproductionResult>::err(art_res.error());
    }
    auto artifacts = std::move(art_res.value());

    reproduction::ReproductionOptions opts;
    opts.project_root = project_root;
    opts.revision = revision;
    opts.timeout = timeout;
    opts.dry_run = dry_run;

    auto repro_res = reproduction::ReproductionEngine::reproduce(artifacts.case_record, opts);
    if (!repro_res) {
        return repro_res;
    }

    if (!dry_run && !repro_res.value().generated_evidence.empty()) {
        storage::LocalStorage storage(project_root);
        cases::CaseManager case_mgr(storage);

        evidence::EvidenceCollector collector;
        collector.addItems(artifacts.evidence_items);
        for (const auto& gen : repro_res.value().generated_evidence) {
            const bool already_present = std::ranges::any_of(
                artifacts.evidence_items, [&](const evidence::EvidenceItem& existing) {
                    return existing.suspect_id == gen.suspect_id && existing.factor == gen.factor &&
                           existing.artifact_id == gen.artifact_id;
                });
            if (!already_present) {
                collector.addItem(gen);
            }
        }

        std::vector<suspects::SuspectCandidate> cands;
        cands.reserve(artifacts.ranking.suspects.size());
        for (const auto& s : artifacts.ranking.suspects) {
            cands.push_back(suspects::SuspectCandidate{.suspect_id = s.suspect_id,
                                                       .file = s.file,
                                                       .start_line = s.start_line,
                                                       .end_line = s.end_line,
                                                       .nomination_reason = ""});
        }

        std::vector<suspects::Witness> preserved_witnesses;
        for (const auto& ev : artifacts.evidence_items) {
            if (ev.polarity == evidence::EvidencePolarity::CONTEXT &&
                ev.source_analyzer == "SuspectIdentifier") {
                preserved_witnesses.push_back(suspects::Witness{.witness_id = ev.summary,
                                                                .kind = "WITNESS",
                                                                .file = ev.location.file,
                                                                .line = ev.location.start_line,
                                                                .related_suspect = ev.suspect_id});
            }
        }

        std::error_code git_ec;
        const bool has_git = std::filesystem::exists(project_root / ".git", git_ec);

        artifacts.evidence_items = collector.items();
        artifacts.ranking = ranking::EvidenceRanker::rank(cands, artifacts.evidence_items);
        if (!artifacts.ranking.suspects.empty()) {
            artifacts.jury_report = reasoning::ParallelJuryEngine::evaluate(
                artifacts.ranking.suspects.front(), artifacts.evidence_items, has_git);
        }
        finalizeVerdict(artifacts.case_record, artifacts.ranking, artifacts.jury_report);
        if (repro_res.value().baseline_reproduced &&
            cases::isValidTransition(artifacts.case_record.status, cases::CaseStatus::REPRODUCED)) {
            (void)case_mgr.transition(artifacts.case_record, cases::CaseStatus::REPRODUCED,
                                      repro_res.value().summary, false);
        }
        (void)persistInvestigationArtifacts(storage, case_mgr, artifacts, preserved_witnesses, "",
                                            false);
    }

    return repro_res;
}

platform::Result<verification::VerificationResult> InvestigationEngine::verifyFix(
    const std::filesystem::path& project_root, std::string_view case_id,
    const std::string& test_filter, std::chrono::seconds timeout, bool dry_run) {
    storage::LocalStorage storage(project_root);
    cases::CaseManager case_mgr(storage);
    auto case_res = case_mgr.loadCase(case_id);
    if (!case_res) {
        return platform::Result<verification::VerificationResult>::err(case_res.error());
    }
    auto case_record = std::move(case_res.value());

    verification::VerificationOptions opts{.project_root = project_root,
                                           .test_filter = test_filter,
                                           .timeout = timeout,
                                           .dry_run = dry_run};
    auto ver_res = verification::FixVerifier::verifyFix(case_record, opts);
    if (!ver_res) {
        return ver_res;
    }

    if (!dry_run && ver_res.value().verified) {
        if (case_record.status == cases::CaseStatus::REPRODUCED ||
            case_record.status == cases::CaseStatus::AWAITING_REPRODUCTION) {
            (void)case_mgr.transition(case_record, cases::CaseStatus::AWAITING_FIX,
                                      "Evaluating working-tree fix", false);
        }
        if (cases::isValidTransition(case_record.status, cases::CaseStatus::FIX_VERIFIED)) {
            (void)case_mgr.transition(case_record, cases::CaseStatus::FIX_VERIFIED,
                                      ver_res.value().summary, false);
        }
    }

    return ver_res;
}

}  // namespace codecourt::core
