#include "codecourt/storage/LocalStorage.hpp"

#include <chrono>
#include <fstream>
#include <sstream>
#include <thread>

#include "codecourt/storage/AtomicFile.hpp"

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

#include "codecourt/platform/PlatformAbstraction.hpp"

namespace codecourt::storage {

namespace {

platform::Result<void> flushAndRename(const std::filesystem::path& temp_path,
                                      const std::filesystem::path& target_path,
                                      std::string_view content) {
#ifdef _WIN32
    const HANDLE handle = CreateFileW(temp_path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                      FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        return platform::Result<void>::err(platform::DiagnosticError{
            platform::ErrorCode::IO_ERROR, "storage",
            "Failed to open temp file for atomic write: " + temp_path.string(),
            "Verify directory permissions."});
    }

    std::size_t offset = 0;
    while (offset < content.size()) {
        const DWORD chunk = static_cast<DWORD>(
            (std::min)(content.size() - offset, static_cast<std::size_t>(1U << 20U)));
        DWORD written = 0;
        if (!WriteFile(handle, content.data() + offset, chunk, &written, nullptr)) {
            CloseHandle(handle);
            std::error_code ec;
            std::filesystem::remove(temp_path, ec);
            return platform::Result<void>::err(
                platform::DiagnosticError{platform::ErrorCode::IO_ERROR, "storage",
                                          "WriteFile failed on temp file: " + temp_path.string(),
                                          "Verify disk space and permissions."});
        }
        offset += written;
    }

    FlushFileBuffers(handle);
    CloseHandle(handle);

    if (!MoveFileExW(temp_path.c_str(), target_path.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        const DWORD err = GetLastError();
        std::error_code ec;
        std::filesystem::remove(temp_path, ec);
        return platform::Result<void>::err(
            platform::DiagnosticError{platform::ErrorCode::IO_ERROR, "storage",
                                      "Atomic rename failed (Win32 error " + std::to_string(err) +
                                          ") for " + target_path.string(),
                                      "Ensure target file is not locked by another process."});
    }
#else
    const int fd = open(temp_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) {
        return platform::Result<void>::err(platform::DiagnosticError{
            platform::ErrorCode::IO_ERROR, "storage",
            "Failed to open temp file: " + temp_path.string(), "Verify directory permissions."});
    }
    std::size_t offset = 0;
    while (offset < content.size()) {
        const ssize_t n = write(fd, content.data() + offset, content.size() - offset);
        if (n < 0) {
            close(fd);
            std::error_code ec;
            std::filesystem::remove(temp_path, ec);
            return platform::Result<void>::err(platform::DiagnosticError{
                platform::ErrorCode::IO_ERROR, "storage",
                "write() failed on temp file: " + temp_path.string(), "Verify disk space."});
        }
        offset += static_cast<std::size_t>(n);
    }
    fsync(fd);
    close(fd);

    std::error_code ec;
    std::filesystem::rename(temp_path, target_path, ec);
    if (ec) {
        std::filesystem::remove(temp_path, ec);
        return platform::Result<void>::err(platform::DiagnosticError{
            platform::ErrorCode::IO_ERROR, "storage", "Atomic rename failed: " + ec.message(),
            "Verify filesystem permissions."});
    }
#endif
    return platform::Result<void>::ok();
}

}  // namespace

platform::Result<void> AtomicFile::writeText(const std::filesystem::path& target_path,
                                             std::string_view content) {
    std::error_code ec;
    if (target_path.has_parent_path()) {
        std::filesystem::create_directories(target_path.parent_path(), ec);
        if (ec) {
            return platform::Result<void>::err(
                platform::DiagnosticError{platform::ErrorCode::IO_ERROR, "storage",
                                          "Failed to create parent directory: " + ec.message(),
                                          "Verify filesystem permissions."});
        }
    }

    const auto tid_hash = std::hash<std::thread::id>{}(std::this_thread::get_id());
    const auto temp_name = target_path.filename().string() + ".tmp." +
                           std::to_string(platform::PlatformAbstraction::currentProcessId()) + "." +
                           std::to_string(tid_hash);
    const auto temp_path = target_path.parent_path() / temp_name;

    return flushAndRename(temp_path, target_path, content);
}

platform::Result<std::string> AtomicFile::readText(const std::filesystem::path& target_path) {
    std::ifstream ifs(target_path, std::ios::in | std::ios::binary);
    if (!ifs.is_open()) {
        return platform::Result<std::string>::err(platform::DiagnosticError{
            platform::ErrorCode::IO_ERROR, "storage", "Cannot open file: " + target_path.string(),
            "Verify the file exists and is readable."});
    }
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return platform::Result<std::string>::ok(oss.str());
}

LocalStorage::LocalStorage(std::filesystem::path project_root) {
    std::error_code ec;
    const auto canonical = std::filesystem::weakly_canonical(project_root, ec);
    project_root_ = ec ? project_root.lexically_normal() : canonical;
    store_root_ = project_root_ / ".codecourt";
}

platform::Result<void> LocalStorage::initialize(bool dry_run) const {
    if (dry_run) {
        return platform::Result<void>::ok();
    }

    std::error_code ec;
    std::filesystem::create_directories(store_root_ / "cases", ec);
    if (ec) {
        return platform::Result<void>::err(
            platform::DiagnosticError{platform::ErrorCode::IO_ERROR, "storage",
                                      "Failed to create .codecourt/cases: " + ec.message(),
                                      "Ensure project root is writable."});
    }

    const auto config_path = store_root_ / "config.json";
    if (!std::filesystem::exists(config_path, ec)) {
        const nlohmann::json config_doc = {{"schema_version", "1.0.0"},
                                           {"default_timeout_sec", 60},
                                           {"max_git_commits", 200},
                                           {"worker_threads", 0},
                                           {"preferred_test_runner", "auto"}};
        auto res = writeJson(config_path, config_doc);
        if (!res) {
            return res;
        }
    }

    const auto index_path = store_root_ / "index.json";
    if (!std::filesystem::exists(index_path, ec)) {
        const nlohmann::json index_doc = {
            {"schema_version", "1.0.0"}, {"next_sequence", 1}, {"cases", nlohmann::json::array()}};
        auto res = writeJson(index_path, index_doc);
        if (!res) {
            return res;
        }
    }

    return platform::Result<void>::ok();
}

bool LocalStorage::isInitialized() const {
    std::error_code ec;
    return std::filesystem::exists(store_root_, ec) &&
           std::filesystem::is_directory(store_root_, ec);
}

platform::Result<std::filesystem::path> LocalStorage::caseDir(std::string_view case_id) const {
    if (case_id.empty() || case_id.find("..") != std::string_view::npos ||
        case_id.find('/') != std::string_view::npos ||
        case_id.find('\\') != std::string_view::npos) {
        return platform::Result<std::filesystem::path>::err(platform::DiagnosticError{
            platform::ErrorCode::SECURITY_VIOLATION, "storage",
            "Invalid Case ID path component: '" + std::string(case_id) + "'",
            "Provide a valid Case ID such as CC-2026-00001."});
    }
    const auto cases_root = store_root_ / "cases";
    const auto candidate = cases_root / std::string(case_id);
    if (!platform::PlatformAbstraction::isSafeSubpath(cases_root, candidate)) {
        return platform::Result<std::filesystem::path>::err(platform::DiagnosticError{
            platform::ErrorCode::SECURITY_VIOLATION, "storage",
            "Case path escapes .codecourt/cases store.", "Provide a canonical Case ID."});
    }
    return platform::Result<std::filesystem::path>::ok(candidate);
}

platform::Result<void> LocalStorage::writeJson(const std::filesystem::path& path,
                                               const nlohmann::json& doc) const {
    return AtomicFile::writeText(path, doc.dump(2) + "\n");
}

platform::Result<nlohmann::json> LocalStorage::readJson(const std::filesystem::path& path) const {
    auto text_res = AtomicFile::readText(path);
    if (!text_res) {
        return platform::Result<nlohmann::json>::err(text_res.error());
    }
    try {
        return platform::Result<nlohmann::json>::ok(nlohmann::json::parse(text_res.value()));
    } catch (const nlohmann::json::exception& ex) {
        return platform::Result<nlohmann::json>::err(
            platform::DiagnosticError{platform::ErrorCode::PARSE_ERROR, "storage",
                                      "Invalid JSON in '" + path.string() + "': " + ex.what(),
                                      "Verify JSON syntax or restore from checkpoint."});
    }
}

platform::Result<void> LocalStorage::saveCheckpoint(std::string_view case_id,
                                                    std::string_view stage_name,
                                                    const nlohmann::json& payload) const {
    auto dir_res = caseDir(case_id);
    if (!dir_res) {
        return platform::Result<void>::err(dir_res.error());
    }
    const auto cp_path = dir_res.value() / "checkpoints" / (std::string(stage_name) + ".json");
    return writeJson(cp_path, payload);
}

ProjectConfig LocalStorage::loadConfig() const {
    ProjectConfig cfg;
    const auto root_profile = project_root_ / ".codecourt.json";
    const auto store_profile = store_root_ / "config.json";
    const auto chosen = std::filesystem::exists(root_profile) ? root_profile : store_profile;

    if (!std::filesystem::exists(chosen)) {
        return cfg;
    }
    auto parsed = readJson(chosen);
    if (!parsed) {
        return cfg;
    }
    const auto& j = parsed.value();
    if (j.contains("default_timeout_sec") && j["default_timeout_sec"].is_number_integer()) {
        cfg.default_timeout_sec = j["default_timeout_sec"].get<int>();
    }
    if (j.contains("max_git_commits") && j["max_git_commits"].is_number_integer()) {
        cfg.max_git_commits = j["max_git_commits"].get<int>();
    }
    if (j.contains("worker_threads") && j["worker_threads"].is_number_integer()) {
        cfg.worker_threads = j["worker_threads"].get<int>();
    }
    if (j.contains("preferred_test_runner") && j["preferred_test_runner"].is_string()) {
        cfg.preferred_test_runner = j["preferred_test_runner"].get<std::string>();
    }
    if (j.contains("build_dir") && j["build_dir"].is_string()) {
        cfg.build_dir = j["build_dir"].get<std::string>();
    }
    return cfg;
}

}  // namespace codecourt::storage
