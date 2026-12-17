# Definition of Done (DoD)

A feature, module, bug fix, or pull request in **CODECOURT** (`codecourt-engine`) is considered **Done** only when every applicable criterion below is met.

---

## 1. Code & Architecture
- [ ] Follows the 20-module boundaries in [ARCHITECTURE.md](ARCHITECTURE.md) and [LLD.md](LLD.md) (no UI code in `codecourt_core`, no duplicated logic between CLI and GUI).
- [ ] Complies with [CODING_STANDARDS.md](CODING_STANDARDS.md) (`clang-format` and `clang-tidy` zero errors/warnings).
- [ ] Uses atomic file operations for any `.codecourt/` persistence and RAII cleanup for any isolated sandbox work.
- [ ] Introduces zero network dependencies or external database requirements in `codecourt_core`.

## 2. Determinism, Security & Offline Compliance
- [ ] Heuristic ranking changes preserve exact weights (`25/20/15/15/20/5`), Defence penalties, `INCONCLUSIVE` guard, and Parallel Jury artifact deduplication.
- [ ] Subprocess execution uses direct `argv` launch (no shell interpolation) and honors `--timeout` and `--dry-run`.
- [ ] External/untrusted inputs (logs, XML, JSON, archives) are parsed safely with RE2 and schema/path validation.

## 3. Testing & Verification
- [ ] Unit tests (Catch2 / GoogleTest) added for new behavior and edge cases, including failure/error paths.
- [ ] Integration / CTest checks pass on target platforms without skipping or relaxing assertions.
- [ ] Ranking or analyzer changes are verified against the **10 Controlled Testing Scenarios** ([TEST_STRATEGY.md](TEST_STRATEGY.md)) with no unreviewed accuracy regression.

## 4. Documentation & Tracking
- [ ] Public C++20 APIs documented with Doxygen comments.
- [ ] User-facing CLI flags, schemas, or UI pages updated in `docs/` (`CLI_SPECIFICATION.md`, `FEATURES.md`, `CASE_FORMAT.md`, etc.).
- [ ] [PROGRESS.md](../PROGRESS.md), [TASKS.md](../TASKS.md), and [CHANGELOG.md](../CHANGELOG.md) updated truthfully to reflect verified completion.
