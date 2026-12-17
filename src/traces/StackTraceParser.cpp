#include "codecourt/traces/StackTraceParser.hpp"

#include <re2/re2.h>

#include <sstream>

#include "codecourt/platform/PlatformAbstraction.hpp"

namespace codecourt::traces {

namespace {

bool isSystemOrRuntimeFrame(std::string_view fn, std::string_view file) {
    if (fn.starts_with("std::") || fn.starts_with("__") || fn == "main" ||
        fn.starts_with("Catch::") || fn.starts_with("testing::")) {
        return true;
    }
    if (file.find("/usr/include") != std::string_view::npos ||
        file.find("Catch2") != std::string_view::npos ||
        file.find("googletest") != std::string_view::npos ||
        file.find("Program Files") != std::string_view::npos) {
        return true;
    }
    return false;
}

std::string normalizeFrameFile(std::string_view raw_file, std::string_view project_root_hint) {
    std::string norm =
        platform::PlatformAbstraction::normalizePathString(std::filesystem::path(raw_file));
    if (!project_root_hint.empty()) {
        std::string hint = platform::PlatformAbstraction::normalizePathString(
            std::filesystem::path(project_root_hint));
        if (!hint.empty() && hint.back() != '/') {
            hint.push_back('/');
        }
        if (norm.starts_with(hint)) {
            norm = norm.substr(hint.size());
        }
    }
    return norm;
}

}  // namespace

ParsedStackTrace StackTraceParser::parse(std::string_view raw_trace,
                                         std::string_view project_root_hint) {
    ParsedStackTrace parsed;

    // Linear-time RE2 patterns covering GDB/LLDB, ASan, GCC/Clang, and MSVC/file:line traces.
    static const RE2 kGdbFrameRe(
        R"(^\s*#(\d+)\s+(?:0x[0-9a-fA-F]+\s+in\s+)?(.+?)\s+(?:at|from)\s+([^:\s][^:]*?):(\d+))");
    static const RE2 kMsvcFrameRe(
        R"(^\s*(?:\[(\d+)\]\s*)?([A-Za-z_][A-Za-z0-9_:~<> ]*?)\s*\(\)\s+at\s+([A-Za-z]:\\[^:(]+|[^:(\s]+)[(:](\d+)\)?)");
    static const RE2 kFileLineFnRe(
        R"(^\s*(?:at\s+)?([A-Za-z0-9_./\\:-]+?\.(?:cpp|cc|cxx|c|hpp|hh|h))[:(](\d+)(?:,\d+)?\)?:\s*(?:in\s+)?([A-Za-z_][A-Za-z0-9_:~<>() ]*)?)");
    static const RE2 kAssertionMessageRe(
        R"(^\s*(?:[A-Za-z0-9_./\\:-]+?\.(?:cpp|cc|cxx|c|hpp|hh|h))[:(]\d+(?:,\d+)?\)?:\s*(?:FAILED:|error:|Failure:|warning:|note:))");

    std::istringstream iss{std::string(raw_trace)};
    std::string line;
    int auto_idx = 0;

    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }

        int frame_idx = 0;
        std::string fn;
        std::string file;
        int line_num = 0;

        if (RE2::PartialMatch(line, kGdbFrameRe, &frame_idx, &fn, &file, &line_num)) {
            StackFrame sf;
            sf.frame_index = frame_idx;
            sf.function = fn;
            sf.file = normalizeFrameFile(file, project_root_hint);
            sf.line = line_num;
            sf.is_user_code = !isSystemOrRuntimeFrame(sf.function, sf.file);
            sf.raw_line = line;
            parsed.frames.push_back(std::move(sf));
            auto_idx = frame_idx + 1;
        } else if (RE2::PartialMatch(line, kMsvcFrameRe, &frame_idx, &fn, &file, &line_num)) {
            StackFrame sf;
            sf.frame_index = frame_idx > 0 ? frame_idx : auto_idx++;
            sf.function = fn;
            sf.file = normalizeFrameFile(file, project_root_hint);
            sf.line = line_num;
            sf.is_user_code = !isSystemOrRuntimeFrame(sf.function, sf.file);
            sf.raw_line = line;
            parsed.frames.push_back(std::move(sf));
        } else if (!RE2::PartialMatch(line, kAssertionMessageRe) &&
                   RE2::PartialMatch(line, kFileLineFnRe, &file, &line_num, &fn)) {
            StackFrame sf;
            sf.frame_index = auto_idx++;
            sf.function = fn;
            sf.file = normalizeFrameFile(file, project_root_hint);
            sf.line = line_num;
            sf.is_user_code = !isSystemOrRuntimeFrame(sf.function, sf.file);
            sf.raw_line = line;
            parsed.frames.push_back(std::move(sf));
        } else {
            parsed.unparsed_lines.push_back(line);
        }
    }

    return parsed;
}

}  // namespace codecourt::traces
