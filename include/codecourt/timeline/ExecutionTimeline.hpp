#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "codecourt/git/GitHistoryAnalyzer.hpp"
#include "codecourt/traces/StackFrame.hpp"
#include "codecourt/traces/TestResultAnalyzer.hpp"

namespace codecourt::timeline {

/// @brief Single chronological or sequence-ordered forensic event.
struct TimelineEvent {
    int sequence{0};
    std::string timestamp;
    std::string category;  // GIT_COMMIT | TEST_RUN | STACK_FRAME | FAILURE | REPRODUCTION
    std::string actor;
    std::string location;
    std::string description;
};

/// @brief Reconstructs a deterministic timeline from Git commits, test steps, and trace frames.
class ExecutionTimeline {
public:
    /// @brief Builds chronological/logical timeline events.
    [[nodiscard]] static std::vector<TimelineEvent> build(
        const git::GitAnalysisResult& git_info, const traces::TestSuiteResult& test_results,
        const traces::ParsedStackTrace& stack_trace);

    /// @brief Serializes timeline events to JSON.
    [[nodiscard]] static nlohmann::json toJson(std::string_view case_id,
                                               const std::vector<TimelineEvent>& events);
};

}  // namespace codecourt::timeline
