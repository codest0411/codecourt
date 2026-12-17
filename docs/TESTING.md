# Testing Guide (Planned Developer Workflow)

This guide explains how unit tests, integration tests, coverage checks, and the 10 Controlled Testing Scenarios will be executed once Phase 1–9 code is implemented.

> **Status:** Test suites are `Planned` / `Not Started` (no CMake or C++ files exist yet).

---

## 1. Test Frameworks & Tooling

- **CTest:** Top-level test orchestrator across all modules
- **Catch2 & GoogleTest:** Unit and component tests under `tests/unit/`
- **Fixtures & Examples:** Sample broken C++ projects under `tests/fixtures/` and `examples/{calculation-error,boundary-error,regression-error}`
- **Static Quality Gates:** `clang-format --dry-run --Werror` and `clang-tidy`
- **Coverage:** `llvm-cov` (`profdata` + `report`/`export`)

---

## 2. Planned Test Commands

Once the CMake build tree is configured per [BUILD.md](BUILD.md):

```bash
# Run all unit and integration tests via CTest
ctest --preset dev-debug --output-on-failure

# Run only fast unit tests (exclude counterfactual sandbox builds)
ctest --preset dev-debug -L unit --output-on-failure

# Run the 10 Controlled Testing Scenarios
ctest --preset dev-debug -L controlled-scenarios --output-on-failure

# Run offline isolation verification (if supported locally)
ctest --preset dev-debug -L offline-check --output-on-failure
```

---

## 3. Writing New Tests

When contributing tests under `tests/`:
1. **Never fabricate pass results** or relax assertions (`EXPECT_TRUE(true)`) to hide a bug.
2. Place pure logic tests (e.g., `EvidenceRanker` weight arithmetic, `AtomicFile` crash recovery, `CaseManager` 10-state rules) in `tests/unit/` with zero external process spawning.
3. Place `libgit2` / `Clang AST` / `ReproductionEngine` tests in `tests/integration/` using disposable temporary directories (`std::filesystem::temp_directory_path()`).
4. Keep test helpers local to each test file or well-scoped fixture module so failures stay isolated.

See [DEFINITION_OF_DONE.md](DEFINITION_OF_DONE.md) for required CI checks before merging.
