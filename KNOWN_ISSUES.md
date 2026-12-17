# Known Issues

This document tracks verified defects, environment blockers, and open engineering caveats in **CODECOURT** (`codecourt-engine`).

> **Current Status:** Initial P0–P1 C++20 core engine, CLI, Catch2 tests, and `examples/calculation-error` compile cleanly (`win-debug`), but runtime test execution is currently blocked on the local Windows 11 development host by **Windows Smart App Control**.

---

## Active Environment / Build Issues

| ID | Area | Description | Workaround / Mitigation | Status |
| :--- | :--- | :--- | :--- | :--- |
| `KI-000` | Windows Smart App Control (Host) | On Windows hosts with `SmartAppControlState = On`, running newly compiled unsigned local executables (`codecourt.exe`, `codecourt_unit_tests.exe`, `CatchAddTests.cmake`) fails with `"An Application Control policy has blocked this file"`. | Run `ctest` on GitHub Actions CI (`.github/workflows/ci.yml`), Linux/macOS, or a Windows host with signed release binaries / Smart App Control disabled. | Open (Host Policy) |

---

## Engineering Caveats & Tracked Risks

| ID | Area | Risk Description | Planned Mitigation | Target Phase |
| :--- | :--- | :--- | :--- | :--- |
| `KI-001` | Clang AST / `compile_commands.json` | Current `SourceAnalyzer` uses deterministic RE2/brace scanning; full Clang LibTooling AST passes require LLVM/Clang dev libraries. | Integrate `clang::tooling::CompilationDatabase` and AST visitors in Phase 5 while keeping fallback scanner. | Phase 5 |
| `KI-002` | Windows PDB vs. DWARF Stack Traces | Stack frame symbolization differs between MSVC PDB (`DbgHelp`) and Clang/GCC DWARF (`LLDB`). | Abstract symbolizers behind `PlatformAbstraction` and normalize frames into a unified `StackFrame` model. | Phase 3 |
| `KI-003` | Counterfactual Build Time | Copying and rebuilding large C++ repositories for counterfactual reproduction can exceed interactive timeouts. | Support incremental build cache reuse, `--timeout`, `--dry-run`, and targeted test binary execution. | Phase 7 |
| `KI-004` | Flaky / Non-Deterministic Tests | Timing-dependent or unseeded random tests can cause false attribution in bisect or counterfactual checks. | Integrate the **Flaky Test Detector** (repeated runs) before awarding reproduction points. | Phase 6–7 |

---

## Reporting New Issues

Report issues following [SUPPORT.md](SUPPORT.md).
