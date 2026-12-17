#include "codecourt/utilities/Logger.hpp"

#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <memory>

namespace codecourt::utilities {

namespace {

std::shared_ptr<spdlog::logger> getLogger() {
    auto existing = spdlog::get("codecourt");
    if (existing) {
        return existing;
    }
    auto sink = std::make_shared<spdlog::sinks::stderr_color_sink_mt>();
    auto logger = std::make_shared<spdlog::logger>("codecourt", sink);
    logger->set_pattern("[%Y-%m-%d %H:%M:%S] [%^%l%$] %v");
    logger->set_level(spdlog::level::warn);
    spdlog::register_logger(logger);
    return logger;
}

}  // namespace

void configureLogging(const LogConfig& config) {
    auto logger = getLogger();
    if (config.quiet) {
        logger->set_level(spdlog::level::err);
    } else if (config.verbose) {
        logger->set_level(spdlog::level::debug);
    } else {
        logger->set_level(spdlog::level::info);
    }
}

void logInfo(std::string_view message) {
    getLogger()->info("{}", message);
}

void logDebug(std::string_view message) {
    getLogger()->debug("{}", message);
}

void logWarn(std::string_view message) {
    getLogger()->warn("{}", message);
}

void logError(std::string_view message) {
    getLogger()->error("{}", message);
}

}  // namespace codecourt::utilities
