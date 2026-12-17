#pragma once

#include <chrono>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "codecourt/platform/Result.hpp"

namespace codecourt::platform {

/// @brief Output captured from direct argv subprocess execution.
struct ProcessResult {
    int exit_code{0};
    std::string stdout_text;
    std::string stderr_text;
    bool timed_out{false};
    std::chrono::milliseconds elapsed{0};
};

/// @brief Options for direct argv subprocess execution without shell interpolation.
struct ProcessOptions {
    std::vector<std::string> argv;
    std::filesystem::path working_directory;
    std::chrono::seconds timeout{60};
    bool dry_run{false};
};

/// @brief RAII guard managing an isolated temporary directory cleaned up on destruction.
class WorkspaceGuard {
public:
    WorkspaceGuard() = default;
    explicit WorkspaceGuard(std::filesystem::path root, bool keep_on_exit = false);
    ~WorkspaceGuard();

    WorkspaceGuard(const WorkspaceGuard&) = delete;
    WorkspaceGuard& operator=(const WorkspaceGuard&) = delete;
    WorkspaceGuard(WorkspaceGuard&& other) noexcept;
    WorkspaceGuard& operator=(WorkspaceGuard&& other) noexcept;

    /// @brief Returns the isolated directory path.
    [[nodiscard]] const std::filesystem::path& path() const noexcept { return root_; }

    /// @brief Returns true if this guard holds an active workspace path.
    [[nodiscard]] bool valid() const noexcept { return !root_.empty(); }

    /// @brief Disables automatic deletion on destruction.
    void release() noexcept { keep_on_exit_ = true; }

private:
    std::filesystem::path root_;
    bool keep_on_exit_{false};
};

/// @brief Cross-platform process, filesystem, path safety, and tool discovery helpers.
class PlatformAbstraction {
public:
    /// @brief Executes a program directly via OS APIs (never std::system / shell).
    [[nodiscard]] static Result<ProcessResult> runProcess(const ProcessOptions& options);

    /// @brief Creates an isolated temporary workspace directory with unique naming.
    [[nodiscard]] static Result<WorkspaceGuard> createIsolatedWorkspace(
        std::string_view prefix = "codecourt-sandbox-");

    /// @brief Recursively copies a project directory while skipping build/.codecourt/.git-heavy
    /// bloat if requested.
    [[nodiscard]] static Result<void> copyDirectoryFiltered(
        const std::filesystem::path& source, const std::filesystem::path& destination,
        bool include_git = true);

    /// @brief Locates an executable on PATH or standard platform install locations.
    [[nodiscard]] static std::optional<std::filesystem::path> findTool(std::string_view tool_name);

    /// @brief Returns current UTC timestamp in ISO-8601 format (YYYY-MM-DDTHH:MM:SSZ).
    [[nodiscard]] static std::string currentUtcIso8601();

    /// @brief Returns the current OS process ID.
    [[nodiscard]] static unsigned long currentProcessId();

    /// @brief Normalizes a path to forward-slash lexical form for cross-platform determinism.
    [[nodiscard]] static std::string normalizePathString(const std::filesystem::path& path);

    /// @brief Verifies that target resolves strictly inside base_dir (prevents ../ traversal).
    [[nodiscard]] static bool isSafeSubpath(const std::filesystem::path& base_dir,
                                            const std::filesystem::path& target);
};

}  // namespace codecourt::platform
