#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "codecourt/cases/Case.hpp"
#include "codecourt/evidence/EvidenceItem.hpp"
#include "codecourt/platform/Result.hpp"
#include "codecourt/ranking/ScoreBreakdown.hpp"
#include "codecourt/reasoning/ParallelJury.hpp"
#include "codecourt/timeline/ExecutionTimeline.hpp"

namespace codecourt::reports {

/// @brief Supported offline investigation report formats.
enum class ReportFormat { HTML, MARKDOWN, JSON };

/// @brief Full bundle of artifacts rendered into an investigation report.
struct InvestigationArtifacts {
    cases::Case case_record;
    ranking::RankingResult ranking;
    std::vector<evidence::EvidenceItem> evidence_items;
    reasoning::JuryReport jury_report;
    std::vector<timeline::TimelineEvent> timeline;
};

/// @brief Generates standalone offline HTML, Markdown, and JSON investigation reports.
class ReportGenerator {
public:
    /// @brief Renders the report to a string in the requested format.
    [[nodiscard]] static std::string render(const InvestigationArtifacts& artifacts,
                                            ReportFormat format);

    /// @brief Renders and atomically writes the report to output_path.
    [[nodiscard]] static platform::Result<void> write(const InvestigationArtifacts& artifacts,
                                                      ReportFormat format,
                                                      const std::filesystem::path& output_path);
};

}  // namespace codecourt::reports
