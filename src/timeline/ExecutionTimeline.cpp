#include "codecourt/timeline/ExecutionTimeline.hpp"

#include <algorithm>

namespace codecourt::timeline {

std::vector<TimelineEvent> ExecutionTimeline::build(const git::GitAnalysisResult& git_info,
                                                    const traces::TestSuiteResult& test_results,
                                                    const traces::ParsedStackTrace& stack_trace) {
    std::vector<TimelineEvent> events;
    int seq = 1;

    // Older-to-newer commits first so chronological order leads into the test failure.
    std::vector<git::CommitRecord> chrono_commits = git_info.commits;
    std::reverse(chrono_commits.begin(), chrono_commits.end());
    for (const auto& c : chrono_commits) {
        if (c.commits_ago > 10) {
            continue;
        }
        TimelineEvent ev;
        ev.sequence = seq++;
        ev.timestamp = c.timestamp_iso;
        ev.category = "GIT_COMMIT";
        ev.actor = c.short_sha;
        ev.location = c.touched_files.empty() ? "" : c.touched_files.front();
        ev.description = "Commit " + c.short_sha + ": " + c.summary;
        events.push_back(std::move(ev));
    }

    for (const auto& outcome : test_results.outcomes) {
        TimelineEvent ev;
        ev.sequence = seq++;
        ev.category = outcome.passed ? "TEST_RUN" : "FAILURE";
        ev.actor = outcome.test_name;
        ev.location =
            outcome.file.empty() ? "" : (outcome.file + ":" + std::to_string(outcome.line));
        ev.description =
            outcome.passed
                ? ("Test passed: " + outcome.test_name)
                : ("Test failed: " + outcome.test_name + " (" + outcome.failure_summary + ")");
        events.push_back(std::move(ev));
    }

    // Call stack ordered outer-caller -> inner crime scene.
    std::vector<traces::StackFrame> ordered_frames = stack_trace.frames;
    std::reverse(ordered_frames.begin(), ordered_frames.end());
    for (const auto& frame : ordered_frames) {
        if (!frame.is_user_code) {
            continue;
        }
        TimelineEvent ev;
        ev.sequence = seq++;
        ev.category = "STACK_FRAME";
        ev.actor = frame.function;
        ev.location = frame.file + ":" + std::to_string(frame.line);
        ev.description =
            "Stack frame #" + std::to_string(frame.frame_index) + " in " + frame.function;
        events.push_back(std::move(ev));
    }

    return events;
}

nlohmann::json ExecutionTimeline::toJson(std::string_view case_id,
                                         const std::vector<TimelineEvent>& events) {
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& ev : events) {
        arr.push_back({{"sequence", ev.sequence},
                       {"timestamp", ev.timestamp},
                       {"category", ev.category},
                       {"actor", ev.actor},
                       {"location", ev.location},
                       {"description", ev.description}});
    }
    return nlohmann::json{
        {"schema_version", "1.0.0"}, {"case_id", std::string(case_id)}, {"events", std::move(arr)}};
}

}  // namespace codecourt::timeline
