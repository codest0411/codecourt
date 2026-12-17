#pragma once

#include <filesystem>
#include <string>
#include <string_view>

#include "codecourt/platform/Result.hpp"

namespace codecourt::storage {

/// @brief Writes files atomically using temp-file + OS flush + atomic rename.
class AtomicFile {
public:
    /// @brief Atomically writes UTF-8 text content to target_path.
    /// @param target_path Destination file path (parent directories created if absent).
    /// @param content Exact bytes to persist.
    /// @return Result<void> indicating success or IO_ERROR.
    [[nodiscard]] static platform::Result<void> writeText(const std::filesystem::path& target_path,
                                                          std::string_view content);

    /// @brief Reads an entire UTF-8 text file safely.
    [[nodiscard]] static platform::Result<std::string> readText(
        const std::filesystem::path& target_path);
};

}  // namespace codecourt::storage
