#include <CLI/CLI.hpp>
#include <csignal>
#include <iostream>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "codecourt/cases/CaseManager.hpp"
#include "codecourt/core/Engine.hpp"
#include "codecourt/git/GitHistoryAnalyzer.hpp"
#include "codecourt/platform/PlatformAbstraction.hpp"
#include "codecourt/reports/ReportGenerator.hpp"
#include "codecourt/scanner/ProjectScanner.hpp"
#include "codecourt/storage/AtomicFile.hpp"
#include "codecourt/storage/LocalStorage.hpp"
#include "codecourt/traces/StackTraceParser.hpp"
#include "codecourt/utilities/Logger.hpp"

namespace {

codecourt::core::CancellationToken g_cancel_token;

void handleSigint(int /*sig*/) {
    g_cancel_token.requestCancel();
}

struct GlobalFlags {
    bool show_version{false};
    bool json_output{false};
    bool verbose{false};
    bool quiet{false};
    std::string project{"."};
    std::string test_filter;
    std::string input_path;
    std::string output_path;
    std::string format{"text"};
    std::string revision;
    int timeout_sec{120};
    bool dry_run{false};
};

int mapErrorExitCode(const codecourt::platform::DiagnosticError& err) {
    using codecourt::platform::ErrorCode;
    switch (err.code) {
        case ErrorCode::INVALID_ARGUMENT:
            return 2;
        case ErrorCode::CASE_NOT_FOUND:
            return 3;
        case ErrorCode::TOOLCHAIN_MISSING:
            return 4;
        case ErrorCode::TIMEOUT_EXCEEDED:
            return 5;
        case ErrorCode::VERIFICATION_FAILED:
            return 6;
        case ErrorCode::CANCELLED:
            return 130;
        default:
            return 1;
    }
}

void emitJsonResponse(const std::string& command, const std::string& status,
                      const nlohmann::json& data,
                      const nlohmann::json& errors = nlohmann::json::array()) {
    const nlohmann::json envelope = {{"schema_version", CODECOURT_SCHEMA_VERSION},
                                     {"command", command},
                                     {"status", status},
                                     {"data", data},
                                     {"errors", errors}};
    std::cout << envelope.dump(2) << "\n";
}

int emitError(const std::string& command, bool json_mode,
              const codecourt::platform::DiagnosticError& err) {
    if (json_mode) {
        const nlohmann::json errs =
            nlohmann::json::array({{{"code", static_cast<int>(err.code)},
                                    {"subsystem", err.subsystem},
                                    {"message", err.message},
                                    {"remediation", err.remediation_hint}}});
        emitJsonResponse(command, "error", nlohmann::json::object(), errs);
    } else {
        std::cerr << "Error [" << err.subsystem << "]: " << err.message << "\n";
        if (!err.remediation_hint.empty()) {
            std::cerr << "Hint: " << err.remediation_hint << "\n";
        }
    }
    return mapErrorExitCode(err);
}

void registerStandardFlags(CLI::App* cmd, GlobalFlags& f) {
    cmd->add_flag("--json", f.json_output, "Emit deterministic JSON to stdout");
    cmd->add_flag("--verbose", f.verbose, "Increase diagnostic verbosity");
    cmd->add_flag("-q,--quiet", f.quiet, "Suppress non-essential output");
    cmd->add_option("--project", f.project, "Path to target C++ repository root");
    cmd->add_option("--test", f.test_filter, "Target test name or filter pattern");
    cmd->add_option("--input", f.input_path, "Input file path or Case ID");
    cmd->add_option("--output", f.output_path, "Output file or directory path");
    cmd->add_option("--format", f.format, "Output format (text|json|md|html|dot)");
    cmd->add_option("--revision", f.revision, "Git revision, commit SHA, or range");
    cmd->add_option("--timeout", f.timeout_sec, "Timeout in seconds");
    cmd->add_flag("--dry-run", f.dry_run, "Preview actions without mutating disk or running tests");
}

void printInvestigationSummary(const codecourt::reports::InvestigationArtifacts& a) {
    std::cout << "CASE: " << a.case_record.case_id
              << " | STATUS: " << codecourt::cases::toString(a.case_record.status) << "\n";
    if (!a.case_record.crime_scene.file.empty()) {
        std::cout << "CRIME SCENE: " << a.case_record.crime_scene.function << " ("
                  << a.case_record.crime_scene.file << ":" << a.case_record.crime_scene.line
                  << ")\n";
    }
    if (a.ranking.is_inconclusive) {
        std::cout << "VERDICT: INCONCLUSIVE — " << a.ranking.inconclusive_reason << "\n";
    } else if (!a.ranking.suspects.empty()) {
        const auto& top = a.ranking.suspects.front();
        std::cout << "RANK #1: " << top.suspect_id << " (" << top.file << ":" << top.start_line
                  << ")\n";
        std::cout << "Heuristic Evidence Score: " << top.heuristic_score
                  << " / 100  [Heuristic Evidence Score — NOT a statistical probability]\n";
        std::cout << "  Stack: " << top.breakdown.stack_trace_involvement << "/25"
                  << " | Coverage: " << top.breakdown.failed_test_coverage << "/20"
                  << " | Git: " << top.breakdown.relevant_git_changes << "/15"
                  << " | Proximity: " << top.breakdown.dependency_proximity << "/15"
                  << " | Repro: " << top.breakdown.reproduction_evidence << "/20"
                  << " | History: " << top.breakdown.similar_previous_failures << "/5"
                  << " | Defence: -" << top.breakdown.defence_penalty << "\n";
        std::cout << "PARALLEL JURY: " << a.jury_report.consensus_supporting << "/"
                  << a.jury_report.total_juries
                  << " supporting | Deduplicated: " << a.jury_report.merged_duplicate_citations
                  << " merged citation(s)\n";
    }
}

}  // namespace

int main(int argc, char** argv) {
    std::signal(SIGINT, handleSigint);

    CLI::App app{
        "CODECOURT — Automated Software Bug Investigation Engine (\"Every Bug Leaves Evidence.\")",
        "codecourt"};
    app.set_help_flag("-h,--help", "Show usage, options, and examples");

    GlobalFlags flags;
    app.add_flag("-v,--version", flags.show_version, "Print version and schema version");
    registerStandardFlags(&app, flags);

    // Register all 18 CLI commands specified in docs/CLI_SPECIFICATION.md.
    auto* cmd_init = app.add_subcommand("init", "Initialize .codecourt/ store in a project");
    auto* cmd_analyze =
        app.add_subcommand("analyze", "Run static AST, Git, and dependency analysis");
    auto* cmd_investigate =
        app.add_subcommand("investigate", "Run end-to-end failure investigation");
    auto* cmd_import = app.add_subcommand("import", "Import test failure log or stack trace");
    auto* cmd_trace = app.add_subcommand("trace", "Parse and inspect a stack trace");
    auto* cmd_cases = app.add_subcommand("cases", "List local investigation cases");
    auto* cmd_history = app.add_subcommand("history", "Inspect Git commit history via libgit2");
    auto* cmd_suspects = app.add_subcommand("suspects", "Display ranked suspects and Jury report");
    auto* cmd_evidence = app.add_subcommand("evidence", "Inspect Prosecutor and Defence evidence");
    auto* cmd_timeline = app.add_subcommand("timeline", "Display chronological execution timeline");
    auto* cmd_reproduce =
        app.add_subcommand("reproduce", "Run isolated counterfactual reproduction");
    auto* cmd_compare = app.add_subcommand("compare", "Compare two historical cases");
    auto* cmd_verify_fix = app.add_subcommand("verify-fix", "Verify working-tree fix in isolation");
    auto* cmd_report = app.add_subcommand("report", "Export HTML, Markdown, or JSON report");
    auto* cmd_close = app.add_subcommand("close", "Close a verified or inconclusive case");
    auto* cmd_reopen = app.add_subcommand("reopen", "Reopen a closed or inconclusive case");
    auto* cmd_doctor = app.add_subcommand("doctor", "Verify local C++20/CMake/Git toolchain");
    auto* cmd_gui = app.add_subcommand("gui", "Launch Digital Courtroom Qt6/QML desktop UI");

    for (auto* sub :
         {cmd_init, cmd_analyze, cmd_investigate, cmd_import, cmd_trace, cmd_cases, cmd_history,
          cmd_suspects, cmd_evidence, cmd_timeline, cmd_reproduce, cmd_compare, cmd_verify_fix,
          cmd_report, cmd_close, cmd_reopen, cmd_doctor, cmd_gui}) {
        registerStandardFlags(sub, flags);
    }

    std::string compare_a;
    std::string compare_b;
    cmd_compare->add_option("case_a", compare_a, "First Case ID");
    cmd_compare->add_option("case_b", compare_b, "Second Case ID");

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& e) {
        return app.exit(e);
    }

    codecourt::utilities::configureLogging(
        codecourt::utilities::LogConfig{flags.verbose, flags.quiet});

    if (flags.show_version) {
        if (flags.json_output) {
            emitJsonResponse("version", "ok",
                             {{"version", CODECOURT_VERSION_STRING},
                              {"schema_version", CODECOURT_SCHEMA_VERSION}});
        } else {
            std::cout << "codecourt " << CODECOURT_VERSION_STRING << " (schema "
                      << CODECOURT_SCHEMA_VERSION << ")\n";
        }
        return 0;
    }

    if (cmd_doctor->parsed()) {
        const auto rep = codecourt::core::InvestigationEngine::runDoctor(flags.project);
        if (flags.json_output) {
            nlohmann::json arr = nlohmann::json::array();
            for (const auto& c : rep.checks) {
                arr.push_back({{"name", c.name},
                               {"ok", c.ok},
                               {"status", c.status},
                               {"detail", c.detail},
                               {"remediation", c.remediation}});
            }
            emitJsonResponse("doctor", rep.healthy ? "ok" : "error",
                             {{"healthy", rep.healthy}, {"checks", arr}});
        } else if (!flags.quiet) {
            std::cout << "CODECOURT Environment Doctor\n";
            for (const auto& c : rep.checks) {
                std::cout << "  [" << c.status << "] " << c.name << ": " << c.detail << "\n";
            }
        }
        return rep.healthy ? 0 : 4;
    }

    if (cmd_init->parsed()) {
        codecourt::storage::LocalStorage storage(flags.project);
        auto res = storage.initialize(flags.dry_run);
        if (!res) {
            return emitError("init", flags.json_output, res.error());
        }
        if (flags.json_output) {
            emitJsonResponse(
                "init", "ok",
                {{"store_root", storage.storeRoot().string()}, {"dry_run", flags.dry_run}});
        } else if (!flags.quiet) {
            std::cout << (flags.dry_run ? "[dry-run] Would initialize " : "Initialized ")
                      << storage.storeRoot().string() << "\n";
        }
        return 0;
    }

    if (cmd_investigate->parsed()) {
        codecourt::core::InvestigationOptions opts;
        opts.project_root = flags.project;
        opts.test_filter = flags.test_filter;
        opts.input_file = flags.input_path;
        opts.revision = flags.revision;
        opts.timeout = std::chrono::seconds{flags.timeout_sec};
        opts.dry_run = flags.dry_run;
        opts.run_reproduction = !flags.dry_run;

        auto res = codecourt::core::InvestigationEngine::investigate(opts, &g_cancel_token);
        if (!res) {
            return emitError("investigate", flags.json_output, res.error());
        }
        const auto& a = res.value();
        if (flags.json_output || flags.format == "json") {
            const std::string status = a.ranking.is_inconclusive ? "inconclusive" : "ok";
            emitJsonResponse("investigate", status,
                             nlohmann::json::parse(codecourt::reports::ReportGenerator::render(
                                 a, codecourt::reports::ReportFormat::JSON)));
        } else if (!flags.quiet) {
            printInvestigationSummary(a);
        }
        return 0;
    }

    if (cmd_analyze->parsed()) {
        codecourt::core::InvestigationOptions opts;
        opts.project_root = flags.project;
        opts.test_filter = flags.test_filter;
        opts.revision = flags.revision;
        opts.timeout = std::chrono::seconds{flags.timeout_sec};
        opts.dry_run = flags.dry_run;
        opts.run_reproduction = false;
        auto res = codecourt::core::InvestigationEngine::analyze(opts, flags.input_path);
        if (!res) {
            return emitError("analyze", flags.json_output, res.error());
        }
        const auto& a = res.value();
        if (flags.json_output) {
            emitJsonResponse("analyze", a.ranking.is_inconclusive ? "inconclusive" : "ok",
                             codecourt::cases::toJson(a.case_record));
        } else if (!flags.quiet) {
            printInvestigationSummary(a);
        }
        return 0;
    }

    if (cmd_import->parsed()) {
        if (flags.input_path.empty()) {
            return emitError("import", flags.json_output,
                             {codecourt::platform::ErrorCode::INVALID_ARGUMENT, "cli",
                              "--input <file> is required for `codecourt import`",
                              "Pass --input path/to/failure.log"});
        }
        auto res = codecourt::core::InvestigationEngine::importFailure(
            flags.project, flags.input_path, flags.test_filter, flags.dry_run);
        if (!res) {
            return emitError("import", flags.json_output, res.error());
        }
        const auto& a = res.value();
        if (flags.json_output) {
            emitJsonResponse("import", a.ranking.is_inconclusive ? "inconclusive" : "ok",
                             codecourt::cases::toJson(a.case_record));
        } else if (!flags.quiet) {
            printInvestigationSummary(a);
        }
        return 0;
    }

    if (cmd_trace->parsed()) {
        if (flags.input_path.empty()) {
            return emitError("trace", flags.json_output,
                             {codecourt::platform::ErrorCode::INVALID_ARGUMENT, "cli",
                              "--input <trace-file> is required for `codecourt trace`",
                              "Pass --input path/to/trace.txt"});
        }
        auto text_res = codecourt::storage::AtomicFile::readText(flags.input_path);
        if (!text_res) {
            return emitError("trace", flags.json_output, text_res.error());
        }
        const auto parsed =
            codecourt::traces::StackTraceParser::parse(text_res.value(), flags.project);
        nlohmann::json frames_arr = nlohmann::json::array();
        for (const auto& fr : parsed.frames) {
            frames_arr.push_back({{"frame_index", fr.frame_index},
                                  {"function", fr.function},
                                  {"file", fr.file},
                                  {"line", fr.line},
                                  {"is_user_code", fr.is_user_code}});
        }
        if (flags.json_output) {
            emitJsonResponse("trace", "ok", {{"frames", frames_arr}});
        } else if (!flags.quiet) {
            for (const auto& fr : parsed.frames) {
                std::cout << "#" << fr.frame_index << " " << fr.function << " at " << fr.file << ":"
                          << fr.line << (fr.is_user_code ? " [user]" : " [runtime]") << "\n";
            }
        }
        return 0;
    }

    if (cmd_cases->parsed()) {
        codecourt::storage::LocalStorage storage(flags.project);
        codecourt::cases::CaseManager mgr(storage);
        auto res = mgr.listCases();
        if (!res) {
            return emitError("cases", flags.json_output, res.error());
        }
        if (flags.json_output) {
            nlohmann::json arr = nlohmann::json::array();
            for (const auto& c : res.value()) {
                arr.push_back({{"case_id", c.case_id},
                               {"title", c.title},
                               {"status", codecourt::cases::toString(c.status)},
                               {"top_suspect", c.top_suspect},
                               {"heuristic_score", c.heuristic_score}});
            }
            emitJsonResponse("cases", "ok", {{"cases", arr}});
        } else if (!flags.quiet) {
            if (res.value().empty()) {
                std::cout << "No cases found in .codecourt/.\n";
            } else {
                for (const auto& c : res.value()) {
                    std::cout << c.case_id << " | " << codecourt::cases::toString(c.status) << " | "
                              << c.top_suspect << " (" << c.heuristic_score << "/100) | " << c.title
                              << "\n";
                }
            }
        }
        return 0;
    }

    if (cmd_history->parsed()) {
        auto scan_res = codecourt::scanner::ProjectScanner::scan(flags.project);
        if (!scan_res) {
            return emitError("history", flags.json_output, scan_res.error());
        }
        const auto src_res = codecourt::ast::SourceAnalyzer::analyze(scan_res.value());
        const auto src_info = src_res ? src_res.value() : codecourt::ast::SourceAnalysisResult{};
        auto git_res = codecourt::git::GitHistoryAnalyzer::analyze(flags.project, src_info, 25);
        if (!git_res) {
            return emitError("history", flags.json_output, git_res.error());
        }
        if (flags.json_output) {
            nlohmann::json commits_arr = nlohmann::json::array();
            for (const auto& c : git_res.value().commits) {
                commits_arr.push_back({{"sha", c.sha},
                                       {"short_sha", c.short_sha},
                                       {"summary", c.summary},
                                       {"timestamp", c.timestamp_iso},
                                       {"touched_files", c.touched_files}});
            }
            emitJsonResponse("history", "ok",
                             {{"is_git_repo", git_res.value().is_git_repo},
                              {"branch", git_res.value().head_branch},
                              {"commits", commits_arr}});
        } else if (!flags.quiet) {
            for (const auto& c : git_res.value().commits) {
                std::cout << c.short_sha << " | " << c.timestamp_iso << " | " << c.summary << "\n";
            }
        }
        return 0;
    }

    if (cmd_suspects->parsed() || cmd_evidence->parsed() || cmd_timeline->parsed()) {
        const std::string cmd_name = cmd_suspects->parsed()
                                         ? "suspects"
                                         : (cmd_evidence->parsed() ? "evidence" : "timeline");
        if (flags.input_path.empty()) {
            return emitError(cmd_name, flags.json_output,
                             {codecourt::platform::ErrorCode::INVALID_ARGUMENT, "cli",
                              "--input <CASE_ID> is required", "Pass --input CC-2026-00001"});
        }
        auto res =
            codecourt::core::InvestigationEngine::loadArtifacts(flags.project, flags.input_path);
        if (!res) {
            return emitError(cmd_name, flags.json_output, res.error());
        }
        const auto& a = res.value();
        if (cmd_suspects->parsed()) {
            if (flags.json_output) {
                emitJsonResponse(
                    "suspects", a.ranking.is_inconclusive ? "inconclusive" : "ok",
                    {{"ranking", codecourt::ranking::toJson(a.case_record.case_id, a.ranking)},
                     {"jury_report", codecourt::reasoning::ParallelJuryEngine::toJson(
                                         a.case_record.case_id, a.jury_report)}});
            } else if (!flags.quiet) {
                printInvestigationSummary(a);
            }
        } else if (cmd_evidence->parsed()) {
            if (flags.json_output) {
                emitJsonResponse(
                    "evidence", "ok",
                    codecourt::evidence::toJson(a.case_record.case_id, a.evidence_items));
            } else if (!flags.quiet) {
                for (const auto& ev : a.evidence_items) {
                    std::cout << ev.evidence_id << " ["
                              << codecourt::evidence::toString(ev.polarity) << "] " << ev.suspect_id
                              << " (" << ev.raw_weight << "): " << ev.summary << "\n";
                }
            }
        } else {
            if (flags.json_output) {
                emitJsonResponse("timeline", "ok",
                                 codecourt::timeline::ExecutionTimeline::toJson(
                                     a.case_record.case_id, a.timeline));
            } else if (!flags.quiet) {
                for (const auto& ev : a.timeline) {
                    std::cout << ev.sequence << ". [" << ev.category << "] " << ev.actor << " — "
                              << ev.description << "\n";
                }
            }
        }
        return 0;
    }

    if (cmd_reproduce->parsed()) {
        if (flags.input_path.empty()) {
            return emitError("reproduce", flags.json_output,
                             {codecourt::platform::ErrorCode::INVALID_ARGUMENT, "cli",
                              "--input <CASE_ID> is required", "Pass --input CC-2026-00001"});
        }
        auto res = codecourt::core::InvestigationEngine::reproduceCase(
            flags.project, flags.input_path, flags.revision,
            std::chrono::seconds{flags.timeout_sec}, flags.dry_run);
        if (!res) {
            return emitError("reproduce", flags.json_output, res.error());
        }
        if (flags.json_output) {
            emitJsonResponse(
                "reproduce", "ok",
                {{"baseline_reproduced", res.value().baseline_reproduced},
                 {"counterfactual_revision_tested", res.value().counterfactual_revision_tested},
                 {"counterfactual_revision_passed", res.value().counterfactual_revision_passed},
                 {"summary", res.value().summary},
                 {"planned_actions", res.value().planned_actions}});
        } else if (!flags.quiet) {
            std::cout << res.value().summary << "\n";
        }
        return 0;
    }

    if (cmd_compare->parsed()) {
        if (compare_a.empty() || compare_b.empty()) {
            return emitError("compare", flags.json_output,
                             {codecourt::platform::ErrorCode::INVALID_ARGUMENT, "cli",
                              "Provide two Case IDs: `codecourt compare <CASE_A> <CASE_B>`", ""});
        }
        codecourt::storage::LocalStorage storage(flags.project);
        codecourt::cases::CaseManager mgr(storage);
        auto res = mgr.compareCases(compare_a, compare_b);
        if (!res) {
            return emitError("compare", flags.json_output, res.error());
        }
        if (flags.json_output) {
            emitJsonResponse("compare", "ok",
                             {{"case_a", res.value().case_a_id},
                              {"case_b", res.value().case_b_id},
                              {"same_bug_dna", res.value().same_bug_dna},
                              {"same_top_suspect", res.value().same_top_suspect},
                              {"shared_suspects", res.value().shared_suspects},
                              {"summary", res.value().summary}});
        } else if (!flags.quiet) {
            std::cout << res.value().summary << "\n";
        }
        return 0;
    }

    if (cmd_verify_fix->parsed()) {
        if (flags.input_path.empty()) {
            return emitError("verify-fix", flags.json_output,
                             {codecourt::platform::ErrorCode::INVALID_ARGUMENT, "cli",
                              "--input <CASE_ID> is required", "Pass --input CC-2026-00001"});
        }
        auto res = codecourt::core::InvestigationEngine::verifyFix(
            flags.project, flags.input_path, flags.test_filter,
            std::chrono::seconds{flags.timeout_sec}, flags.dry_run);
        if (!res) {
            return emitError("verify-fix", flags.json_output, res.error());
        }
        if (flags.json_output) {
            emitJsonResponse("verify-fix", (res.value().verified || flags.dry_run) ? "ok" : "error",
                             {{"verified", res.value().verified},
                              {"target_tests_passed", res.value().target_tests_passed},
                              {"regression_tests_passed", res.value().regression_tests_passed},
                              {"regression_tests_failed", res.value().regression_tests_failed},
                              {"summary", res.value().summary}});
        } else if (!flags.quiet) {
            std::cout << res.value().summary << "\n";
        }
        return (res.value().verified || flags.dry_run) ? 0 : 6;
    }

    if (cmd_report->parsed()) {
        if (flags.input_path.empty()) {
            return emitError("report", flags.json_output,
                             {codecourt::platform::ErrorCode::INVALID_ARGUMENT, "cli",
                              "--input <CASE_ID> is required", "Pass --input CC-2026-00001"});
        }
        auto res =
            codecourt::core::InvestigationEngine::loadArtifacts(flags.project, flags.input_path);
        if (!res) {
            return emitError("report", flags.json_output, res.error());
        }

        if (flags.format == "dot") {
            codecourt::storage::LocalStorage storage(flags.project);
            auto dir_res = storage.caseDir(res.value().case_record.case_id);
            if (!dir_res) {
                return emitError("report", flags.json_output, dir_res.error());
            }
            auto dot_res = codecourt::storage::AtomicFile::readText(dir_res.value() / "graph.dot");
            if (!dot_res) {
                return emitError("report", flags.json_output, dot_res.error());
            }
            if (!flags.output_path.empty() && !flags.dry_run) {
                auto w_res =
                    codecourt::storage::AtomicFile::writeText(flags.output_path, dot_res.value());
                if (!w_res) {
                    return emitError("report", flags.json_output, w_res.error());
                }
                if (flags.json_output) {
                    emitJsonResponse("report", "ok", {{"output", flags.output_path}});
                } else if (!flags.quiet) {
                    std::cout << "Graphviz DOT written to " << flags.output_path << "\n";
                }
            } else if (flags.json_output) {
                emitJsonResponse("report", "ok", {{"dot", dot_res.value()}});
            } else {
                std::cout << dot_res.value();
            }
            return 0;
        }

        auto fmt = codecourt::reports::ReportFormat::MARKDOWN;
        if (flags.format == "html") {
            fmt = codecourt::reports::ReportFormat::HTML;
        } else if (flags.format == "json" || (flags.json_output && flags.format == "text")) {
            fmt = codecourt::reports::ReportFormat::JSON;
        } else if (flags.format == "text" || flags.format == "md") {
            fmt = codecourt::reports::ReportFormat::MARKDOWN;
        } else {
            return emitError("report", flags.json_output,
                             {codecourt::platform::ErrorCode::INVALID_ARGUMENT, "cli",
                              "Unsupported --format '" + flags.format + "'",
                              "Use one of: text, md, html, json, dot"});
        }

        const std::string content = codecourt::reports::ReportGenerator::render(res.value(), fmt);
        if (!flags.output_path.empty() && !flags.dry_run) {
            auto w_res =
                codecourt::reports::ReportGenerator::write(res.value(), fmt, flags.output_path);
            if (!w_res) {
                return emitError("report", flags.json_output, w_res.error());
            }
            if (flags.json_output) {
                emitJsonResponse("report", "ok", {{"output", flags.output_path}});
            } else if (!flags.quiet) {
                std::cout << "Report written to " << flags.output_path << "\n";
            }
        } else if (flags.json_output && fmt == codecourt::reports::ReportFormat::JSON) {
            emitJsonResponse("report", "ok", nlohmann::json::parse(content));
        } else {
            std::cout << content;
        }
        return 0;
    }

    if (cmd_close->parsed() || cmd_reopen->parsed()) {
        const bool is_close = cmd_close->parsed();
        const std::string cmd_name = is_close ? "close" : "reopen";
        if (flags.input_path.empty()) {
            return emitError(cmd_name, flags.json_output,
                             {codecourt::platform::ErrorCode::INVALID_ARGUMENT, "cli",
                              "--input <CASE_ID> is required", "Pass --input CC-2026-00001"});
        }
        codecourt::storage::LocalStorage storage(flags.project);
        codecourt::cases::CaseManager mgr(storage);
        auto load_res = mgr.loadCase(flags.input_path);
        if (!load_res) {
            return emitError(cmd_name, flags.json_output, load_res.error());
        }
        auto c = std::move(load_res.value());
        const auto target_status = is_close ? codecourt::cases::CaseStatus::CLOSED
                                            : codecourt::cases::CaseStatus::REOPENED;
        auto tr_res = mgr.transition(
            c, target_status, is_close ? "Closed via CLI" : "Reopened via CLI", flags.dry_run);
        if (!tr_res) {
            return emitError(cmd_name, flags.json_output, tr_res.error());
        }
        if (flags.json_output) {
            emitJsonResponse(cmd_name, "ok", codecourt::cases::toJson(tr_res.value()));
        } else if (!flags.quiet) {
            std::cout << c.case_id << " -> " << codecourt::cases::toString(target_status) << "\n";
        }
        return 0;
    }

    if (cmd_gui->parsed()) {
        const codecourt::platform::DiagnosticError err{
            codecourt::platform::ErrorCode::TOOLCHAIN_MISSING, "gui",
            "Digital Courtroom Qt6/QML GUI is not enabled in this headless CLI build "
            "(CODECOURT_BUILD_DESKTOP=OFF).",
            "Desktop GUI is planned for Phase 8; use CLI commands and `codecourt report --format "
            "html`."};
        return emitError("gui", flags.json_output, err);
    }

    std::cout << app.help();
    return 0;
}
