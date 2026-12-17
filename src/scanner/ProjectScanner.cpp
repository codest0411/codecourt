#include "codecourt/scanner/ProjectScanner.hpp"

#include <algorithm>

#include "codecourt/platform/PlatformAbstraction.hpp"

namespace codecourt::scanner {

namespace {

bool isSourceExt(std::string_view ext) {
    return ext == ".cpp" || ext == ".cc" || ext == ".cxx" || ext == ".c";
}

bool isHeaderExt(std::string_view ext) {
    return ext == ".hpp" || ext == ".hh" || ext == ".hxx" || ext == ".h";
}

bool shouldSkipDir(const std::filesystem::path& p) {
    const auto name = p.filename().string();
    return name == ".git" || name == ".codecourt" || name == "build" || name == "out" ||
           name == "vcpkg_installed" || name == ".vs" || name == "cmake-build-debug" ||
           name == "cmake-build-release";
}

bool looksLikeTestPath(const std::filesystem::path& rel) {
    const auto s = platform::PlatformAbstraction::normalizePathString(rel);
    return s.find("tests/") != std::string::npos || s.find("test/") != std::string::npos ||
           s.find("Test.cpp") != std::string::npos || s.find("_test.cpp") != std::string::npos ||
           s.find("Tests.cpp") != std::string::npos;
}

}  // namespace

platform::Result<ProjectLayout> ProjectScanner::scan(
    const std::filesystem::path& project_root, const std::filesystem::path& configured_build_dir) {
    std::error_code ec;
    const auto root = std::filesystem::weakly_canonical(project_root, ec);
    if (ec || !std::filesystem::exists(root, ec) || !std::filesystem::is_directory(root, ec)) {
        return platform::Result<ProjectLayout>::err(platform::DiagnosticError{
            platform::ErrorCode::IO_ERROR, "scanner",
            "Project root is invalid or does not exist: " + project_root.string(),
            "Pass a valid directory with --project <path>."});
    }

    ProjectLayout layout;
    layout.project_root = root;

    if (std::filesystem::exists(root / "CMakeLists.txt", ec)) {
        layout.cmake_lists_path = root / "CMakeLists.txt";
    }
    if (std::filesystem::exists(root / "CMakePresets.json", ec)) {
        layout.cmake_presets_path = root / "CMakePresets.json";
    }
    layout.has_git_repo = std::filesystem::exists(root / ".git", ec);

    std::vector<std::filesystem::path> build_candidates;
    if (!configured_build_dir.empty()) {
        build_candidates.push_back(configured_build_dir.is_absolute()
                                       ? configured_build_dir
                                       : (root / configured_build_dir));
    }
    build_candidates.push_back(root / "build" / "win-debug");
    build_candidates.push_back(root / "build" / "dev-debug");
    build_candidates.push_back(root / "build");
    build_candidates.push_back(root / "out" / "build");

    for (const auto& candidate : build_candidates) {
        if (std::filesystem::exists(candidate, ec) &&
            std::filesystem::is_directory(candidate, ec)) {
            if (!layout.build_dir.has_value()) {
                layout.build_dir = candidate;
            }
            const auto cc = candidate / "compile_commands.json";
            if (std::filesystem::exists(cc, ec)) {
                layout.compile_commands_path = cc;
                layout.build_dir = candidate;
                break;
            }
        }
    }
    if (!layout.compile_commands_path.has_value() &&
        std::filesystem::exists(root / "compile_commands.json", ec)) {
        layout.compile_commands_path = root / "compile_commands.json";
    }

    for (auto it = std::filesystem::recursive_directory_iterator(
             root, std::filesystem::directory_options::skip_permission_denied, ec);
         it != std::filesystem::recursive_directory_iterator(); it.increment(ec)) {
        if (ec) {
            continue;
        }
        if (it->is_directory(ec)) {
            if (shouldSkipDir(it->path())) {
                it.disable_recursion_pending();
            }
            continue;
        }
        if (!it->is_regular_file(ec)) {
            continue;
        }
        const auto ext = it->path().extension().string();
        const auto rel = std::filesystem::relative(it->path(), root, ec);
        if (ec) {
            continue;
        }
        if (isSourceExt(ext)) {
            if (looksLikeTestPath(rel)) {
                layout.test_files.push_back(rel);
            } else {
                layout.source_files.push_back(rel);
            }
        } else if (isHeaderExt(ext)) {
            layout.header_files.push_back(rel);
        }
    }

    auto sort_paths = [](std::vector<std::filesystem::path>& vec) {
        std::sort(vec.begin(), vec.end(), [](const auto& a, const auto& b) {
            return platform::PlatformAbstraction::normalizePathString(a) <
                   platform::PlatformAbstraction::normalizePathString(b);
        });
    };
    sort_paths(layout.source_files);
    sort_paths(layout.header_files);
    sort_paths(layout.test_files);

    return platform::Result<ProjectLayout>::ok(std::move(layout));
}

}  // namespace codecourt::scanner
