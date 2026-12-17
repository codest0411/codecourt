#pragma once

#include <string>
#include <vector>

namespace codecourt::traces {

/// @brief Normalized cross-platform stack frame parsed from crash or test logs.
struct StackFrame {
    int frame_index{0};
    std::string function;
    std::string file;
    int line{0};
    bool is_user_code{true};
    std::string raw_line;
};

/// @brief Complete parsed stack trace with preserved unparsed lines.
struct ParsedStackTrace {
    std::vector<StackFrame> frames;
    std::vector<std::string> unparsed_lines;
};

}  // namespace codecourt::traces
