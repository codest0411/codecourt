# Known Issues

This document tracks verified defects and open engineering caveats in **CODECOURT** (`codecourt-engine`).

> **Current Status:** CODECOURT is in the **pre-implementation specification phase** (`Not Started`). No compiled binaries or runtime executions exist yet, so there are **no runtime defects** recorded at this time.

---

## Pre-Implementation Design Risks Tracked Early

While not runtime bugs, the following engineering challenges are actively tracked for Phase 1–9 implementation (see [THREAT_MODEL.md](docs/THREAT_MODEL.md) and [LIMITATIONS.md](LIMITATIONS.md)):

| ID | Area | Risk Description | Planned Mitigation | Target Phase |
| :--- | :--- | :--- | :--- | :--- |
| `KI-001` | Clang AST / `compile_commands.json` | Projects using custom build systems without `compile_commands.json` cannot immediately run full Clang LibTooling AST passes. | Provide fallback project scanner heuristics and clear guidance in `codecourt doctor` (`CMAKE_EXPORT_COMPILE_COMMANDS=ON`). | Phase 5 |
| `KI-002` | Windows PDB vs. DWARF Stack Traces | Stack frame symbolization differs between MSVC PDB (`DbgHelp`) and Clang/GCC DWARF (`LLDB`). | Abstract symbolizers behind `PlatformAbstraction` and normalize frames into a unified `StackFrame` model. | Phase 3 |
| `KI-003` | Counterfactual Build Time | Copying and rebuilding large C++ repositories for counterfactual reproduction can exceed interactive timeouts. | Support incremental build cache reuse, `--timeout`, `--dry-run`, and targeted test binary execution. | Phase 7 |
| `KI-004` | Flaky / Non-Deterministic Tests | Timing-dependent or unseeded random tests can cause false attribution in bisect or counterfactual checks. | Integrate the **Flaky Test Detector** (repeated runs) before awarding reproduction points. | Phase 6–7 |

---

## Reporting New Issues

Once code is released, report issues following [SUPPORT.md](SUPPORT.md).
