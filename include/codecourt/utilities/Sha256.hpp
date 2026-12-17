#pragma once

#include <string>
#include <string_view>

namespace codecourt::utilities {

/// @brief Computes deterministic lowercase hexadecimal SHA-256 digest of input bytes.
[[nodiscard]] std::string sha256Hex(std::string_view data);

}  // namespace codecourt::utilities
