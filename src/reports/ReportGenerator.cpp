#include "codecourt/reports/ReportGenerator.hpp"

#include <sstream>

#include "codecourt/storage/AtomicFile.hpp"

namespace codecourt::reports {

namespace {

std::string escapeHtml(std::string_view input) {
    std::string out;
    out.reserve(input.size());
    for (char ch : input) {
        switch (ch) {
            case '&':
                out += "&amp;";
                break;
            case '<':
                out += "&lt;";
                break;
            case '>':
                out += "&gt;";
                break;
            case '"':
                out += "&quot;";
                break;
            case '\'':
                out += "&#39;";
                break;
            default:
                out.push_back(ch);
                break;
        }
    }
    return out;
}

std::string renderMarkdown(const InvestigationArtifacts& a) {
    std::ostringstream oss;
    oss << "# CODECOURT Investigation Report — " << a.case_record.case_id << "\n\n";
    oss << "> *\"Every Bug Leaves Evidence.\"*\n\n";
    oss << "- **Title:** " << a.case_record.title << "\n";
    oss << "- **Status:** `" << cases::toString(a.case_record.status) << "`\n";
    oss << "- **Verdict Outcome:** `" << a.case_record.verdict.outcome << "`\n";
    oss << "- **Crime Scene:** `" << a.case_record.crime_scene.file << ":"
        << a.case_record.crime_scene.line << "` (`" << a.case_record.crime_scene.function << "`)\n";
    if (!a.case_record.crime_scene.test_name.empty()) {
        oss << "- **Failing Test:** `" << a.case_record.crime_scene.test_name << "`\n";
    }
    if (!a.case_record.crime_scene.failure_summary.empty()) {
        oss << "- **Failure Summary:** " << a.case_record.crime_scene.failure_summary << "\n";
    }
    if (!a.case_record.bug_dna.fingerprint.empty()) {
        oss << "- **Bug DNA:** `" << a.case_record.bug_dna.fingerprint << "`\n";
    }
    oss << "\n> **Scoring Notice:** All scores (`0-100`) are deterministic heuristic evidence "
           "scores, **never** statistical probabilities.\n\n";

    oss << "## Suspect Ranking\n\n";
    if (a.ranking.is_inconclusive) {
        oss << "**VERDICT: `INCONCLUSIVE`** — " << a.ranking.inconclusive_reason << "\n\n";
    }
    for (const auto& s : a.ranking.suspects) {
        oss << "### Rank #" << s.rank << ": `" << s.suspect_id << "` — " << s.heuristic_score
            << " / 100\n\n";
        oss << "- **Location:** `" << s.file << ":" << s.start_line << "-" << s.end_line << "`\n";
        oss << "- **Factor Breakdown:**\n";
        oss << "  - Stack trace involvement: `" << s.breakdown.stack_trace_involvement << "/25`\n";
        oss << "  - Failed test coverage: `" << s.breakdown.failed_test_coverage << "/20`\n";
        oss << "  - Relevant Git changes: `" << s.breakdown.relevant_git_changes << "/15`\n";
        oss << "  - Dependency proximity: `" << s.breakdown.dependency_proximity << "/15`\n";
        oss << "  - Reproduction evidence: `" << s.breakdown.reproduction_evidence << "/20`\n";
        oss << "  - Similar previous failures: `" << s.breakdown.similar_previous_failures
            << "/5`\n";
        oss << "  - Defence penalty deduction: `-" << s.breakdown.defence_penalty << "`\n\n";
    }

    oss << "## Parallel Jury Report\n\n";
    oss << "- **Target Suspect:** `" << a.jury_report.target_suspect << "`\n";
    oss << "- **Consensus:** `" << a.jury_report.consensus_supporting << "/"
        << a.jury_report.total_juries << "` supporting | **Deduplicated Score:** `"
        << a.jury_report.deduplicated_score << "/100`\n";
    oss << "- **Deduplication Audit:** `" << a.jury_report.merged_duplicate_citations
        << "` overlapping citation(s) merged (zero double-counted points)\n\n";
    oss << "| Jury | Stance | Rationale |\n";
    oss << "| :--- | :--- | :--- |\n";
    for (const auto& v : a.jury_report.verdicts) {
        oss << "| " << v.jury_name << " | `" << reasoning::toString(v.stance) << "` | "
            << v.rationale << " |\n";
    }

    oss << "\n## Evidence Items (" << a.evidence_items.size() << ")\n\n";
    oss << "| ID | Polarity | Factor | Suspect | Weight | Summary |\n";
    oss << "| :--- | :--- | :--- | :--- | :---: | :--- |\n";
    for (const auto& ev : a.evidence_items) {
        oss << "| `" << ev.evidence_id << "` | `" << evidence::toString(ev.polarity) << "` | `"
            << evidence::toString(ev.factor) << "` | `" << ev.suspect_id << "` | " << ev.raw_weight
            << " | " << ev.summary << " |\n";
    }

    oss << "\n## Execution Timeline\n\n";
    for (const auto& ev : a.timeline) {
        oss << ev.sequence << ". `[" << ev.category << "]` **" << ev.actor << "** — "
            << ev.description << "\n";
    }
    return oss.str();
}

std::string renderHtml(const InvestigationArtifacts& a) {
    std::ostringstream oss;
    oss << "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n";
    oss << "<title>CODECOURT Report — " << escapeHtml(a.case_record.case_id) << "</title>\n";
    oss << "<style>\n"
           ":root{--bg:#16181d;--card:#1f232b;--border:#303642;--text:#e6e9ef;--muted:#9aa4b2;"
           "--amber:#f59e0b;--green:#22c55e;--red:#ef4444;}\n"
           "body{margin:0;padding:24px;font-family:system-ui,-apple-system,Segoe UI,sans-serif;"
           "background:var(--bg);color:var(--text);line-height:1.5;}\n"
           ".container{max-width:1080px;margin:0 auto;}\n"
           ".card{background:var(--card);border:1px solid var(--border);border-radius:10px;"
           "padding:18px 22px;margin-bottom:18px;}\n"
           "h1,h2,h3{margin-top:0;} h1{color:var(--amber);}\n"
           ".badge{display:inline-block;padding:2px 10px;border-radius:999px;font-size:12px;"
           "font-weight:700;border:1px solid var(--border);}\n"
           ".badge-amber{color:var(--amber);border-color:var(--amber);}\n"
           ".badge-green{color:var(--green);border-color:var(--green);}\n"
           ".badge-red{color:var(--red);border-color:var(--red);}\n"
           "table{width:100%;border-collapse:collapse;margin-top:10px;font-size:14px;}\n"
           "th,td{padding:8px 10px;border-bottom:1px solid var(--border);text-align:left;}\n"
           "th{color:var(--muted);} code{color:#93c5fd;}\n"
           ".note{color:var(--muted);font-size:13px;}\n"
           "</style>\n</head>\n<body>\n<div class=\"container\">\n";

    oss << "<div class=\"card\"><h1>CODECOURT Investigation Report</h1>\n";
    oss << "<p><strong>Case:</strong> <code>" << escapeHtml(a.case_record.case_id)
        << "</code> &nbsp; <span class=\"badge badge-amber\">"
        << escapeHtml(cases::toString(a.case_record.status)) << "</span></p>\n";
    oss << "<p><strong>Title:</strong> " << escapeHtml(a.case_record.title) << "</p>\n";
    oss << "<p><strong>Crime Scene:</strong> <code>" << escapeHtml(a.case_record.crime_scene.file)
        << ":" << a.case_record.crime_scene.line << "</code> &mdash; <code>"
        << escapeHtml(a.case_record.crime_scene.function) << "</code></p>\n";
    if (!a.case_record.crime_scene.failure_summary.empty()) {
        oss << "<p><strong>Failure Summary:</strong> "
            << escapeHtml(a.case_record.crime_scene.failure_summary) << "</p>\n";
    }
    oss << "<p class=\"note\">Scores (0&ndash;100) are deterministic heuristic evidence scores, "
           "never statistical probabilities.</p></div>\n";

    oss << "<div class=\"card\"><h2>Suspect Ranking</h2>\n";
    if (a.ranking.is_inconclusive) {
        oss << "<p><span class=\"badge badge-red\">INCONCLUSIVE</span> "
            << escapeHtml(a.ranking.inconclusive_reason) << "</p>\n";
    }
    for (const auto& s : a.ranking.suspects) {
        oss << "<h3>#" << s.rank << " <code>" << escapeHtml(s.suspect_id) << "</code> &mdash; "
            << s.heuristic_score << "/100</h3>\n";
        oss << "<table><tr><th>Factor</th><th>Score</th></tr>\n";
        oss << "<tr><td>Stack trace involvement</td><td>" << s.breakdown.stack_trace_involvement
            << " / 25</td></tr>\n";
        oss << "<tr><td>Failed test coverage</td><td>" << s.breakdown.failed_test_coverage
            << " / 20</td></tr>\n";
        oss << "<tr><td>Relevant Git changes</td><td>" << s.breakdown.relevant_git_changes
            << " / 15</td></tr>\n";
        oss << "<tr><td>Dependency proximity</td><td>" << s.breakdown.dependency_proximity
            << " / 15</td></tr>\n";
        oss << "<tr><td>Reproduction evidence</td><td>" << s.breakdown.reproduction_evidence
            << " / 20</td></tr>\n";
        oss << "<tr><td>Similar previous failures</td><td>" << s.breakdown.similar_previous_failures
            << " / 5</td></tr>\n";
        oss << "<tr><td>Defence deduction</td><td>-" << s.breakdown.defence_penalty
            << "</td></tr>\n</table>\n";
    }
    oss << "</div>\n";

    oss << "<div class=\"card\"><h2>Parallel Jury Engine</h2>\n";
    oss << "<p><strong>Target:</strong> <code>" << escapeHtml(a.jury_report.target_suspect)
        << "</code> | <strong>Consensus:</strong> " << a.jury_report.consensus_supporting << "/"
        << a.jury_report.total_juries << " | <strong>Merged Duplicate Citations:</strong> "
        << a.jury_report.merged_duplicate_citations << "</p>\n";
    oss << "<table><tr><th>Jury</th><th>Stance</th><th>Rationale</th></tr>\n";
    for (const auto& v : a.jury_report.verdicts) {
        const std::string cls =
            v.stance == reasoning::JuryStance::SUPPORT
                ? "badge-green"
                : (v.stance == reasoning::JuryStance::CONFLICT ? "badge-red" : "badge-amber");
        oss << "<tr><td>" << escapeHtml(v.jury_name) << "</td><td><span class=\"badge " << cls
            << "\">" << escapeHtml(reasoning::toString(v.stance)) << "</span></td><td>"
            << escapeHtml(v.rationale) << "</td></tr>\n";
    }
    oss << "</table></div>\n";

    oss << "<div class=\"card\"><h2>Evidence Ledger</h2>\n"
           "<table><tr><th>ID</th><th>Polarity</th><th>Factor</th><th>Suspect</th><th>Weight</"
           "th><th>Summary</th></tr>\n";
    for (const auto& ev : a.evidence_items) {
        oss << "<tr><td><code>" << escapeHtml(ev.evidence_id) << "</code></td><td>"
            << escapeHtml(evidence::toString(ev.polarity)) << "</td><td><code>"
            << escapeHtml(evidence::toString(ev.factor)) << "</code></td><td><code>"
            << escapeHtml(ev.suspect_id) << "</code></td><td>" << ev.raw_weight << "</td><td>"
            << escapeHtml(ev.summary) << "</td></tr>\n";
    }
    oss << "</table></div>\n</div>\n</body>\n</html>\n";
    return oss.str();
}

}  // namespace

std::string ReportGenerator::render(const InvestigationArtifacts& artifacts, ReportFormat format) {
    switch (format) {
        case ReportFormat::HTML:
            return renderHtml(artifacts);
        case ReportFormat::MARKDOWN:
            return renderMarkdown(artifacts);
        case ReportFormat::JSON: {
            nlohmann::json doc = {
                {"schema_version", "1.0.0"},
                {"case", cases::toJson(artifacts.case_record)},
                {"ranking", ranking::toJson(artifacts.case_record.case_id, artifacts.ranking)},
                {"jury_report", reasoning::ParallelJuryEngine::toJson(artifacts.case_record.case_id,
                                                                      artifacts.jury_report)},
                {"evidence",
                 evidence::toJson(artifacts.case_record.case_id, artifacts.evidence_items)},
                {"timeline", timeline::ExecutionTimeline::toJson(artifacts.case_record.case_id,
                                                                 artifacts.timeline)}};
            return doc.dump(2) + "\n";
        }
    }
    return renderMarkdown(artifacts);
}

platform::Result<void> ReportGenerator::write(const InvestigationArtifacts& artifacts,
                                              ReportFormat format,
                                              const std::filesystem::path& output_path) {
    return storage::AtomicFile::writeText(output_path, render(artifacts, format));
}

}  // namespace codecourt::reports
