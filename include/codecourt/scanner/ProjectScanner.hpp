#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "codecourt/platform/Result.hpp"

namespace codecourt::scanner {

/// @brief Discovered C++ repository structure, build metadata, and source files.
struct ProjectLayout {
    std::filesystem::path project_root;
    std::optional<std::filesystem::path> cmake_lists_path;
    std::optional<std::filesystem::path> cmake_presets_path;
    std::optional<std::filesystem::path> build_dir;
    std::optional<std::filesystem::path> compile_commands_path;
    bool has_git_repo{false};
    std::vector<std::filesystem::path> source_files;
    std::vector<std::filesystem::path> header_files;
    std::vector<std::filesystem::path> test_files;
};

/// @brief Scans a local project directory to locate C++ sources, build outputs, and
/// compile_commands.json.
class ProjectScanner {
public:
    /// @brief Scans project_root safely while ignoring .git, .codecourt, and build trees for source
    /// enumeration.
    [[nodiscard]] static platform::Result<ProjectLayout> scan(
        const std::filesystem::path& project_root,
        const std::filesystem::path& configured_build_dir = {});
};

}  // namespace codecourt::scanner
