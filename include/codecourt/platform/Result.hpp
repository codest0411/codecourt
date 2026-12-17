#pragma once

#include <optional>
#include <string>
#include <utility>
#include <variant>

namespace codecourt::platform {

/// @brief Structured error codes aligned with CLI exit codes and diagnostics.
enum class ErrorCode {
    NONE = 0,
    INVALID_ARGUMENT = 2,
    CASE_NOT_FOUND = 3,
    INVALID_STATE_TRANSITION = 3,
    TOOLCHAIN_MISSING = 4,
    TIMEOUT_EXCEEDED = 5,
    VERIFICATION_FAILED = 6,
    IO_ERROR = 10,
    PARSE_ERROR = 11,
    GIT_ERROR = 12,
    PROCESS_FAILED = 13,
    SECURITY_VIOLATION = 14,
    CANCELLED = 130
};

/// @brief Structured diagnostic error returned across module boundaries.
struct DiagnosticError {
    ErrorCode code{ErrorCode::IO_ERROR};
    std::string subsystem;
    std::string message;
    std::string remediation_hint;
};

/// @brief Value-or-error wrapper avoiding uncaught exceptions across core boundaries.
template <typename T>
class Result {
public:
    /// @brief Constructs a successful Result holding a value.
    static Result ok(T value) { return Result(std::move(value)); }

    /// @brief Constructs a failed Result holding a DiagnosticError.
    static Result err(DiagnosticError error) { return Result(std::move(error)); }

    /// @brief Returns true if the Result contains a value.
    [[nodiscard]] bool hasValue() const noexcept { return std::holds_alternative<T>(storage_); }

    /// @brief Returns true if the Result contains an error.
    [[nodiscard]] bool hasError() const noexcept {
        return std::holds_alternative<DiagnosticError>(storage_);
    }

    /// @brief Explicit bool conversion matching hasValue().
    [[nodiscard]] explicit operator bool() const noexcept { return hasValue(); }

    /// @brief Accesses the contained value (const).
    [[nodiscard]] const T& value() const& { return std::get<T>(storage_); }

    /// @brief Accesses the contained value (mutable).
    [[nodiscard]] T& value() & { return std::get<T>(storage_); }

    /// @brief Moves out the contained value.
    [[nodiscard]] T&& value() && { return std::get<T>(std::move(storage_)); }

    /// @brief Accesses the contained DiagnosticError.
    [[nodiscard]] const DiagnosticError& error() const& {
        return std::get<DiagnosticError>(storage_);
    }

private:
    explicit Result(T value) : storage_(std::move(value)) {}
    explicit Result(DiagnosticError error) : storage_(std::move(error)) {}

    std::variant<T, DiagnosticError> storage_;
};

/// @brief Void specialization of Result for operations returning only status.
template <>
class Result<void> {
public:
    /// @brief Constructs a successful void Result.
    static Result ok() { return Result(); }

    /// @brief Constructs a failed void Result.
    static Result err(DiagnosticError error) { return Result(std::move(error)); }

    /// @brief Returns true if operation succeeded.
    [[nodiscard]] bool hasValue() const noexcept { return !error_.has_value(); }

    /// @brief Returns true if operation failed.
    [[nodiscard]] bool hasError() const noexcept { return error_.has_value(); }

    /// @brief Explicit bool conversion matching hasValue().
    [[nodiscard]] explicit operator bool() const noexcept { return hasValue(); }

    /// @brief Accesses the contained DiagnosticError.
    [[nodiscard]] const DiagnosticError& error() const& { return *error_; }

private:
    Result() = default;
    explicit Result(DiagnosticError error) : error_(std::move(error)) {}

    std::optional<DiagnosticError> error_;
};

}  // namespace codecourt::platform
