#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "codecourt/ast/SourceAnalyzer.hpp"
#include "codecourt/platform/Result.hpp"

namespace codecourt::git {

/// @brief Single diff hunk inside a Git commit mapped to normalized file lines.
struct DiffHunk {
    std::string file;
    int old_start{0};
    int old_lines{0};
    int new_start{0};
    int new_lines{0};
    std::string header;
    std::vector<std::string> matched_functions;
};

/// @brief Metadata and diff hunks for a single Git commit.
struct CommitRecord {
    std::string sha;
    std::string short_sha;
    std::string summary;
    std::string timestamp_iso;
    std::int64_t commit_epoch{0};
    int commits_ago{0};
    std::vector<std::string> touched_files;
    std::vector<DiffHunk> hunks;
};

/// @brief Read-only Git history summary produced via libgit2.
struct GitAnalysisResult {
    bool is_git_repo{false};
    std::string head_sha;
    std::string head_branch;
    std::vector<CommitRecord> commits;
    std::string diagnostic_note;
};

/// @brief Read-only libgit2 forensic Git history analyzer and isolated revision exporter.
class GitHistoryAnalyzer {
public:
    /// @brief Walks up to max_commits from HEAD via libgit2 without modifying the working tree.
    [[nodiscard]] static platform::Result<GitAnalysisResult> analyze(
        const std::filesystem::path& repo_root, const ast::SourceAnalysisResult& source_info,
        int max_commits = 50);

    /// @brief Checks out revision_spec into an isolated workspace directory using libgit2 (never
    /// mutates user tree).
    [[nodiscard]] static platform::Result<std::string> exportRevisionToWorkspace(
        const std::filesystem::path& repo_root, std::string_view revision_spec,
        const std::filesystem::path& target_workspace);
};

}  // namespace codecourt::git
