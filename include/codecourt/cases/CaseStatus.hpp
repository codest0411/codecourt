#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace codecourt::cases {

/// @brief Mandatory 10-state case lifecycle defined in docs/CASE_FORMAT.md.
enum class CaseStatus {
    CREATED,
    COLLECTING_EVIDENCE,
    ANALYSING,
    AWAITING_REPRODUCTION,
    REPRODUCED,
    INCONCLUSIVE,
    AWAITING_FIX,
    FIX_VERIFIED,
    CLOSED,
    REOPENED
};

/// @brief Converts CaseStatus to its canonical uppercase string.
[[nodiscard]] std::string toString(CaseStatus status);

/// @brief Parses a canonical uppercase status string into CaseStatus.
[[nodiscard]] std::optional<CaseStatus> parseCaseStatus(std::string_view text);

/// @brief Validates whether a transition from -> to obeys the 10-state lifecycle table.
[[nodiscard]] bool isValidTransition(CaseStatus from, CaseStatus to) noexcept;

}  // namespace codecourt::cases
