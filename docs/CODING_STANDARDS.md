# Coding Standards (C++20 & QML)

Standards governing all source code in **CODECOURT** (`codecourt-engine`).

---

## 1. Language & Compiler Baseline

- **Standard:** Strict **C++20** (`CMAKE_CXX_STANDARD 20`, `CMAKE_CXX_EXTENSIONS OFF`).
- **Warnings:** Treat warnings as errors in CI (`-Wall -Wextra -Wpedantic -Werror` on GCC/Clang; `/W4 /WX` on MSVC).
- **Formatting & Linting:** Enforced via `.clang-format` and `.clang-tidy` (modernize, bugprone, performance, readability checks).

---

## 2. Architecture & Error-Handling Rules

1. **No Raw `new` / `delete`:** Use `std::unique_ptr`, `std::shared_ptr`, and RAII guards (`WorkspaceGuard`) everywhere.
2. **No Shell Execution:** Never use `std::system()` or shell string concatenation; use `PlatformAbstraction::runProcess(argv, ...)`.
3. **Explicit Error Returns:** Use `Result<T, DiagnosticError>` across module boundaries instead of throwing uncaught exceptions across C++/Qt/Plugin borders.
4. **Deterministic Containers & Sorting:** Never iterate `std::unordered_map` in output/scoring paths without sorting keys (`std::map` or explicit sort by `artifact_id` / `symbol_id`) to guarantee cross-platform determinism.
5. **Linear-Time Regex:** Use **RE2** for all log, stack trace, and user-provided pattern parsing.
6. **Atomic Disk Persistence:** All writes to `.codecourt/` must use `AtomicFile` (write temp → flush → atomic rename).
7. **Zero Network in Core:** Never include networking libraries or socket calls inside `codecourt_core`.

---

## 3. Naming & Style Conventions

- **Namespaces:** `codecourt::<module>` (lowercase, e.g., `codecourt::ranking`).
- **Types (`class`, `struct`, `enum class`):** `PascalCase` (`EvidenceRanker`, `CaseStatus`).
- **Functions & Methods:** `camelCase` (`computeScore()`, `verifyFix()`).
- **Member Variables:** `snake_case_` with trailing underscore (`max_timeout_`).
- **Local Variables & Parameters:** `snake_case` (`artifact_id`).
- **Constants / Enumerators:** `UPPER_SNAKE_CASE` for enum values (`INCONCLUSIVE`, `FIX_VERIFIED`).
- **Include Guards:** `#pragma once` in all headers under `include/codecourt/` and `src/`.

---

## 4. Documentation & Comments

- Every public class, struct, and method in `include/codecourt/` must have **Doxygen** docstrings (`/// @brief`, `@param`, `@return`).
- Comments explain *why* an invariant exists (e.g., deduplication order, heuristic threshold rationale), not *what* obvious syntax does.
- Qt6/QML components under `apps/desktop/` use semantic theme tokens (`Theme.backgroundGraphite`, `Theme.accentAmber`, `Theme.statusVerifiedGreen`, `Theme.statusFailureRed`) rather than hardcoded hex colors in pages.
