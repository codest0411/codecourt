#pragma once

#include <filesystem>
#include <nlohmann/json.hpp>
#include <string>
#include <string_view>

#include "codecourt/platform/Result.hpp"

namespace codecourt::storage {

/// @brief Project-level configuration loaded from .codecourt.json or .codecourt/config.json.
struct ProjectConfig {
    std::string schema_version{"1.0.0"};
    int default_timeout_sec{60};
    int max_git_commits{200};
    int worker_threads{0};  // 0 = hardware_concurrency bounded
    std::string preferred_test_runner{"auto"};
    std::string build_dir;
};

/// @brief Manages local .codecourt/ case directories, index.json, checkpoints, and config.
class LocalStorage {
public:
    explicit LocalStorage(std::filesystem::path project_root);

    /// @brief Initializes .codecourt/ structure and default config/index files.
    [[nodiscard]] platform::Result<void> initialize(bool dry_run = false) const;

    /// @brief Returns true if .codecourt/ exists under project_root.
    [[nodiscard]] bool isInitialized() const;

    /// @brief Returns the .codecourt root directory path.
    [[nodiscard]] const std::filesystem::path& storeRoot() const noexcept { return store_root_; }

    /// @brief Returns the path to .codecourt/cases/<case_id>, rejecting path traversal.
    [[nodiscard]] platform::Result<std::filesystem::path> caseDir(std::string_view case_id) const;

    /// @brief Writes a JSON document atomically inside the store or case directory.
    [[nodiscard]] platform::Result<void> writeJson(const std::filesystem::path& path,
                                                   const nlohmann::json& doc) const;

    /// @brief Reads and parses a JSON document from disk.
    [[nodiscard]] platform::Result<nlohmann::json> readJson(
        const std::filesystem::path& path) const;

    /// @brief Saves a stage checkpoint for crash recovery inside
    /// .codecourt/cases/<id>/checkpoints/.
    [[nodiscard]] platform::Result<void> saveCheckpoint(std::string_view case_id,
                                                        std::string_view stage_name,
                                                        const nlohmann::json& payload) const;

    /// @brief Loads ProjectConfig from .codecourt.json or .codecourt/config.json if present.
    [[nodiscard]] ProjectConfig loadConfig() const;

private:
    std::filesystem::path project_root_;
    std::filesystem::path store_root_;
};

}  // namespace codecourt::storage
