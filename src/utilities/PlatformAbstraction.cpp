#include "codecourt/platform/PlatformAbstraction.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <thread>
#include <utility>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace codecourt::platform {

namespace {

#ifdef _WIN32
std::wstring utf8ToWide(std::string_view input) {
    if (input.empty()) {
        return {};
    }
    const int size =
        MultiByteToWideChar(CP_UTF8, 0, input.data(), static_cast<int>(input.size()), nullptr, 0);
    if (size <= 0) {
        return std::wstring(input.begin(), input.end());
    }
    std::wstring wide(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, input.data(), static_cast<int>(input.size()), wide.data(),
                        size);
    return wide;
}

std::wstring quoteWindowsArg(const std::wstring& arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
        return arg;
    }
    std::wstring quoted = L"\"";
    for (auto it = arg.begin();; ++it) {
        std::size_t num_backslashes = 0;
        while (it != arg.end() && *it == L'\\') {
            ++it;
            ++num_backslashes;
        }
        if (it == arg.end()) {
            quoted.append(num_backslashes * 2U, L'\\');
            break;
        }
        if (*it == L'"') {
            quoted.append(num_backslashes * 2U + 1U, L'\\');
            quoted.push_back(L'"');
        } else {
            quoted.append(num_backslashes, L'\\');
            quoted.push_back(*it);
        }
    }
    quoted.push_back(L'"');
    return quoted;
}

void readPipeAvailable(HANDLE pipe, std::string& out) {
    DWORD available = 0;
    while (PeekNamedPipe(pipe, nullptr, 0, nullptr, &available, nullptr) && available > 0) {
        std::array<char, 4096> buffer{};
        DWORD bytes_read = 0;
        const DWORD to_read = (std::min)(available, static_cast<DWORD>(buffer.size()));
        if (!ReadFile(pipe, buffer.data(), to_read, &bytes_read, nullptr) || bytes_read == 0) {
            break;
        }
        out.append(buffer.data(), bytes_read);
    }
}
#endif

}  // namespace

WorkspaceGuard::WorkspaceGuard(std::filesystem::path root, bool keep_on_exit)
    : root_(std::move(root)), keep_on_exit_(keep_on_exit) {}

WorkspaceGuard::~WorkspaceGuard() {
    if (!keep_on_exit_ && !root_.empty()) {
        std::error_code ec;
        std::filesystem::remove_all(root_, ec);
    }
}

WorkspaceGuard::WorkspaceGuard(WorkspaceGuard&& other) noexcept
    : root_(std::move(other.root_)), keep_on_exit_(other.keep_on_exit_) {
    other.root_.clear();
    other.keep_on_exit_ = true;
}

WorkspaceGuard& WorkspaceGuard::operator=(WorkspaceGuard&& other) noexcept {
    if (this != &other) {
        if (!keep_on_exit_ && !root_.empty()) {
            std::error_code ec;
            std::filesystem::remove_all(root_, ec);
        }
        root_ = std::move(other.root_);
        keep_on_exit_ = other.keep_on_exit_;
        other.root_.clear();
        other.keep_on_exit_ = true;
    }
    return *this;
}

Result<ProcessResult> PlatformAbstraction::runProcess(const ProcessOptions& options) {
    if (options.argv.empty()) {
        return Result<ProcessResult>::err(DiagnosticError{
            ErrorCode::INVALID_ARGUMENT, "platform", "Cannot run process with empty argv",
            "Provide an executable path as argv[0]."});
    }
    if (options.dry_run) {
        return Result<ProcessResult>::ok(ProcessResult{});
    }

    const auto started_at = std::chrono::steady_clock::now();

#ifdef _WIN32
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE stdout_read = nullptr;
    HANDLE stdout_write = nullptr;
    HANDLE stderr_read = nullptr;
    HANDLE stderr_write = nullptr;
    if (!CreatePipe(&stdout_read, &stdout_write, &sa, 0) ||
        !CreatePipe(&stderr_read, &stderr_write, &sa, 0)) {
        if (stdout_read)
            CloseHandle(stdout_read);
        if (stdout_write)
            CloseHandle(stdout_write);
        if (stderr_read)
            CloseHandle(stderr_read);
        if (stderr_write)
            CloseHandle(stderr_write);
        return Result<ProcessResult>::err(DiagnosticError{ErrorCode::PROCESS_FAILED, "platform",
                                                          "Failed to create process pipes",
                                                          "Verify OS handle limits."});
    }
    SetHandleInformation(stdout_read, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(stderr_read, HANDLE_FLAG_INHERIT, 0);

    std::wstring cmdline;
    for (std::size_t i = 0; i < options.argv.size(); ++i) {
        if (i > 0) {
            cmdline.push_back(L' ');
        }
        cmdline += quoteWindowsArg(utf8ToWide(options.argv[i]));
    }

    std::wstring cwd_wide;
    const wchar_t* cwd_ptr = nullptr;
    if (!options.working_directory.empty()) {
        cwd_wide = options.working_directory.wstring();
        cwd_ptr = cwd_wide.c_str();
    }

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = stdout_write;
    si.hStdError = stderr_write;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    PROCESS_INFORMATION pi{};
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    if (job != nullptr) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit{};
        limit.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limit, sizeof(limit));
    }

    const BOOL created =
        CreateProcessW(nullptr, cmdline.data(), nullptr, nullptr, TRUE,
                       CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, cwd_ptr, &si, &pi);

    CloseHandle(stdout_write);
    CloseHandle(stderr_write);

    if (!created) {
        const DWORD last_err = GetLastError();
        CloseHandle(stdout_read);
        CloseHandle(stderr_read);
        if (job != nullptr) {
            CloseHandle(job);
        }
        return Result<ProcessResult>::err(
            DiagnosticError{ErrorCode::PROCESS_FAILED, "platform",
                            "Failed to launch executable '" + options.argv.front() +
                                "' (Win32 error " + std::to_string(last_err) + ")",
                            "Run `codecourt doctor` to verify tool availability."});
    }

    if (job != nullptr) {
        AssignProcessToJobObject(job, pi.hProcess);
    }
    ResumeThread(pi.hThread);

    ProcessResult result;
    const auto deadline = started_at + options.timeout;

    while (true) {
        readPipeAvailable(stdout_read, result.stdout_text);
        readPipeAvailable(stderr_read, result.stderr_text);

        const DWORD wait_rc = WaitForSingleObject(pi.hProcess, 25);
        if (wait_rc == WAIT_OBJECT_0) {
            break;
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            result.timed_out = true;
            if (job != nullptr) {
                TerminateJobObject(job, 1);
            } else {
                TerminateProcess(pi.hProcess, 1);
            }
            WaitForSingleObject(pi.hProcess, 1000);
            break;
        }
    }

    readPipeAvailable(stdout_read, result.stdout_text);
    readPipeAvailable(stderr_read, result.stderr_text);

    DWORD exit_code = 1;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    result.exit_code = result.timed_out ? static_cast<int>(ErrorCode::TIMEOUT_EXCEEDED)
                                        : static_cast<int>(exit_code);

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    CloseHandle(stdout_read);
    CloseHandle(stderr_read);
    if (job != nullptr) {
        CloseHandle(job);
    }

    result.elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - started_at);
    return Result<ProcessResult>::ok(std::move(result));
#else
    int stdout_pipe[2]{-1, -1};
    int stderr_pipe[2]{-1, -1};
    if (pipe(stdout_pipe) != 0 || pipe(stderr_pipe) != 0) {
        return Result<ProcessResult>::err(DiagnosticError{ErrorCode::PROCESS_FAILED, "platform",
                                                          "Failed to create POSIX pipes",
                                                          "Verify open file descriptor limits."});
    }

    const pid_t pid = fork();
    if (pid < 0) {
        close(stdout_pipe[0]);
        close(stdout_pipe[1]);
        close(stderr_pipe[0]);
        close(stderr_pipe[1]);
        return Result<ProcessResult>::err(DiagnosticError{
            ErrorCode::PROCESS_FAILED, "platform", "fork() failed", "Verify process limits."});
    }

    if (pid == 0) {
        setpgid(0, 0);
        if (!options.working_directory.empty()) {
            if (chdir(options.working_directory.c_str()) != 0) {
                _exit(127);
            }
        }
        dup2(stdout_pipe[1], STDOUT_FILENO);
        dup2(stderr_pipe[1], STDERR_FILENO);
        close(stdout_pipe[0]);
        close(stdout_pipe[1]);
        close(stderr_pipe[0]);
        close(stderr_pipe[1]);

        std::vector<char*> c_argv;
        c_argv.reserve(options.argv.size() + 1U);
        for (const auto& arg : options.argv) {
            c_argv.push_back(const_cast<char*>(arg.c_str()));
        }
        c_argv.push_back(nullptr);
        execvp(c_argv[0], c_argv.data());
        _exit(127);
    }

    close(stdout_pipe[1]);
    close(stderr_pipe[1]);
    fcntl(stdout_pipe[0], F_SETFL, O_NONBLOCK);
    fcntl(stderr_pipe[0], F_SETFL, O_NONBLOCK);

    ProcessResult result;
    const auto deadline = started_at + options.timeout;
    int status = 0;
    bool exited = false;

    auto drain = [](int fd, std::string& out) {
        std::array<char, 4096> buf{};
        while (true) {
            const ssize_t n = read(fd, buf.data(), buf.size());
            if (n > 0) {
                out.append(buf.data(), static_cast<std::size_t>(n));
            } else {
                break;
            }
        }
    };

    while (!exited) {
        drain(stdout_pipe[0], result.stdout_text);
        drain(stderr_pipe[0], result.stderr_text);

        const pid_t w = waitpid(pid, &status, WNOHANG);
        if (w == pid) {
            exited = true;
            break;
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            result.timed_out = true;
            kill(-pid, SIGKILL);
            waitpid(pid, &status, 0);
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }

    drain(stdout_pipe[0], result.stdout_text);
    drain(stderr_pipe[0], result.stderr_text);
    close(stdout_pipe[0]);
    close(stderr_pipe[0]);

    if (result.timed_out) {
        result.exit_code = static_cast<int>(ErrorCode::TIMEOUT_EXCEEDED);
    } else if (WIFEXITED(status)) {
        result.exit_code = WEXITSTATUS(status);
    } else {
        result.exit_code = 1;
    }

    result.elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - started_at);
    return Result<ProcessResult>::ok(std::move(result));
#endif
}

Result<WorkspaceGuard> PlatformAbstraction::createIsolatedWorkspace(std::string_view prefix) {
    std::error_code ec;
    const auto base = std::filesystem::temp_directory_path(ec);
    if (ec) {
        return Result<WorkspaceGuard>::err(DiagnosticError{
            ErrorCode::IO_ERROR, "platform", "Cannot resolve OS temp directory: " + ec.message(),
            "Check TMP/TEMP environment variables."});
    }

    const auto now_ticks = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto pid = currentProcessId();
    for (int attempt = 0; attempt < 32; ++attempt) {
        const auto dir_name = std::string(prefix) + std::to_string(pid) + "-" +
                              std::to_string(now_ticks) + "-" + std::to_string(attempt);
        const auto candidate = base / dir_name;
        if (std::filesystem::create_directories(candidate, ec) && !ec) {
            return Result<WorkspaceGuard>::ok(WorkspaceGuard(candidate));
        }
    }

    return Result<WorkspaceGuard>::err(DiagnosticError{
        ErrorCode::IO_ERROR, "platform", "Failed to create isolated temporary workspace",
        "Ensure OS temp directory is writable."});
}

Result<void> PlatformAbstraction::copyDirectoryFiltered(const std::filesystem::path& source,
                                                        const std::filesystem::path& destination,
                                                        bool include_git) {
    std::error_code ec;
    if (!std::filesystem::exists(source, ec) || !std::filesystem::is_directory(source, ec)) {
        return Result<void>::err(DiagnosticError{
            ErrorCode::IO_ERROR, "platform", "Source directory does not exist: " + source.string(),
            "Verify --project points to a valid directory."});
    }

    std::filesystem::create_directories(destination, ec);
    if (ec) {
        return Result<void>::err(
            DiagnosticError{ErrorCode::IO_ERROR, "platform",
                            "Failed to create workspace destination: " + ec.message(),
                            "Check temp directory permissions."});
    }

    const auto should_skip = [include_git](const std::filesystem::path& rel) {
        for (const auto& part : rel) {
            const auto name = part.filename().string();
            if (name == ".codecourt" || name == "build" || name == "out" ||
                name == "vcpkg_installed" || name == ".vs") {
                return true;
            }
            if (!include_git && name == ".git") {
                return true;
            }
        }
        return false;
    };

    for (auto it = std::filesystem::recursive_directory_iterator(
             source, std::filesystem::directory_options::skip_permission_denied, ec);
         it != std::filesystem::recursive_directory_iterator(); it.increment(ec)) {
        if (ec) {
            continue;
        }
        const auto rel = std::filesystem::relative(it->path(), source, ec);
        if (ec || rel.empty()) {
            continue;
        }
        if (should_skip(rel)) {
            if (it->is_directory(ec)) {
                it.disable_recursion_pending();
            }
            continue;
        }
        const auto target = destination / rel;
        if (it->is_directory(ec)) {
            std::filesystem::create_directories(target, ec);
        } else if (it->is_regular_file(ec)) {
            std::filesystem::create_directories(target.parent_path(), ec);
            std::filesystem::copy_file(it->path(), target,
                                       std::filesystem::copy_options::overwrite_existing, ec);
            if (ec) {
                return Result<void>::err(
                    DiagnosticError{ErrorCode::IO_ERROR, "platform",
                                    "Failed to copy file '" + rel.string() + "': " + ec.message(),
                                    "Ensure source files are readable."});
            }
        }
    }

    return Result<void>::ok();
}

std::optional<std::filesystem::path> PlatformAbstraction::findTool(std::string_view tool_name) {
    std::vector<std::string> candidate_names{std::string(tool_name)};
#ifdef _WIN32
    if (tool_name.find(".exe") == std::string_view::npos) {
        candidate_names.push_back(std::string(tool_name) + ".exe");
    }
#endif

    const char* path_env = std::getenv("PATH");
    if (path_env != nullptr) {
#ifdef _WIN32
        constexpr char kSep = ';';
#else
        constexpr char kSep = ':';
#endif
        std::stringstream ss(path_env);
        std::string segment;
        while (std::getline(ss, segment, kSep)) {
            if (segment.empty()) {
                continue;
            }
            for (const auto& name : candidate_names) {
                const auto full = std::filesystem::path(segment) / name;
                std::error_code ec;
                if (std::filesystem::exists(full, ec) &&
                    std::filesystem::is_regular_file(full, ec)) {
                    return full;
                }
            }
        }
    }

#ifdef _WIN32
    const std::vector<std::filesystem::path> known_win_dirs = {
        "C:/Program Files/Microsoft Visual "
        "Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin",
        "C:/Program Files/Microsoft Visual "
        "Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja",
        "C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/Llvm/x64/bin",
        "C:/Program Files/Microsoft Visual Studio/18/Community/VC/vcpkg",
        "C:/Program Files/Microsoft Visual "
        "Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin",
        "C:/Program Files/Microsoft Visual "
        "Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja",
        "C:/Program Files/CMake/bin",
        "C:/Program Files/LLVM/bin",
        "C:/Program Files/Git/cmd"};
    for (const auto& dir : known_win_dirs) {
        for (const auto& name : candidate_names) {
            const auto full = dir / name;
            std::error_code ec;
            if (std::filesystem::exists(full, ec) && std::filesystem::is_regular_file(full, ec)) {
                return full;
            }
        }
    }
    if (tool_name == "cl") {
        const std::vector<std::filesystem::path> msvc_roots = {
            "C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC",
            "C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Tools/MSVC",
            "C:/Program Files/Microsoft Visual Studio/2022/Professional/VC/Tools/MSVC",
            "C:/Program Files/Microsoft Visual Studio/2022/Enterprise/VC/Tools/MSVC"};
        for (const auto& root : msvc_roots) {
            std::error_code ec;
            if (!std::filesystem::exists(root, ec) || !std::filesystem::is_directory(root, ec)) {
                continue;
            }
            for (const auto& ver : std::filesystem::directory_iterator(root, ec)) {
                const auto cl_exe = ver.path() / "bin" / "Hostx64" / "x64" / "cl.exe";
                if (std::filesystem::exists(cl_exe, ec) &&
                    std::filesystem::is_regular_file(cl_exe, ec)) {
                    return cl_exe;
                }
            }
        }
    }
#endif
    return std::nullopt;
}

std::string PlatformAbstraction::currentUtcIso8601() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm utc_tm{};
#ifdef _WIN32
    gmtime_s(&utc_tm, &tt);
#else
    gmtime_r(&tt, &utc_tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&utc_tm, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

unsigned long PlatformAbstraction::currentProcessId() {
#ifdef _WIN32
    return static_cast<unsigned long>(GetCurrentProcessId());
#else
    return static_cast<unsigned long>(getpid());
#endif
}

std::string PlatformAbstraction::normalizePathString(const std::filesystem::path& path) {
    std::string raw = path.generic_string();
    std::replace(raw.begin(), raw.end(), '\\', '/');
    return std::filesystem::path(raw).lexically_normal().generic_string();
}

bool PlatformAbstraction::isSafeSubpath(const std::filesystem::path& base_dir,
                                        const std::filesystem::path& target) {
    std::error_code ec;
    const auto base_abs = std::filesystem::weakly_canonical(base_dir, ec);
    if (ec) {
        return false;
    }
    const auto target_abs = std::filesystem::weakly_canonical(target, ec);
    if (ec) {
        return false;
    }

    auto base_it = base_abs.begin();
    auto target_it = target_abs.begin();
    for (; base_it != base_abs.end(); ++base_it, ++target_it) {
        if (target_it == target_abs.end() || *base_it != *target_it) {
            return false;
        }
    }
    return true;
}

}  // namespace codecourt::platform
