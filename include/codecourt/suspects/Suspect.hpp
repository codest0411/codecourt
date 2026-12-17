#pragma once

#include <string>
#include <vector>

namespace codecourt::suspects {

/// @brief Candidate function investigated as a potential root cause.
struct SuspectCandidate {
    std::string suspect_id;
    std::string file;
    int start_line{0};
    int end_line{0};
    std::string nomination_reason;
};

/// @brief Related caller, callee, or sibling test providing courtroom Witness context.
struct Witness {
    std::string witness_id;
    std::string kind;  // CALLER | CALLEE | TEST
    std::string file;
    int line{0};
    std::string related_suspect;
};

}  // namespace codecourt::suspects
