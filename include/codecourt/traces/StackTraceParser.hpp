#pragma once

#include <string>
#include <string_view>

#include "codecourt/traces/StackFrame.hpp"

namespace codecourt::traces {

/// @brief Linear-time RE2 stack trace parser supporting Clang/GCC/ASan/MSVC/LLDB/test outputs.
class StackTraceParser {
public:
    /// @brief Parses raw trace text into normalized StackFrames without backtracking risk.
    [[nodiscard]] static ParsedStackTrace parse(std::string_view raw_trace,
                                                std::string_view project_root_hint = "");
};

}  // namespace codecourt::traces
