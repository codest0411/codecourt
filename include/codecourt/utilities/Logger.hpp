#pragma once

#include <string_view>

namespace codecourt::utilities {

/// @brief Logging verbosity options aligned with CLI --verbose and --quiet flags.
struct LogConfig {
    bool verbose{false};
    bool quiet{false};
};

/// @brief Configures the global stderr spdlog logger (keeps stdout clean for --json).
void configureLogging(const LogConfig& config);

/// @brief Logs an informational diagnostic message to stderr.
void logInfo(std::string_view message);

/// @brief Logs a debug message to stderr when verbose mode is active.
void logDebug(std::string_view message);

/// @brief Logs a warning message to stderr unless quiet mode is active.
void logWarn(std::string_view message);

/// @brief Logs an error message to stderr.
void logError(std::string_view message);

}  // namespace codecourt::utilities
