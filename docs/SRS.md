# Software Requirements Specification (SRS)

**System:** CODECOURT (`codecourt-engine` / `codecourt`)  
**Standard Alignment:** IEEE 830 / ISO/IEC/IEEE 29148 style structured specification

---

## 1. Purpose & Scope

This SRS defines the software system boundaries, external interfaces, data models, functional behaviors, and quality attributes for **CODECOURT**, a local-first C++20 automated bug investigation engine and Digital Courtroom desktop application.

Detailed requirements are decomposed across:
- [FUNCTIONAL_REQUIREMENTS.md](FUNCTIONAL_REQUIREMENTS.md)
- [NON_FUNCTIONAL_REQUIREMENTS.md](NON_FUNCTIONAL_REQUIREMENTS.md)
- [ACCEPTANCE_CRITERIA.md](ACCEPTANCE_CRITERIA.md)
- [CLI_SPECIFICATION.md](CLI_SPECIFICATION.md)
- [CASE_FORMAT.md](CASE_FORMAT.md)
- [EVIDENCE_MODEL.md](EVIDENCE_MODEL.md)
- [RANKING_ALGORITHM.md](RANKING_ALGORITHM.md)

---

## 2. System Context & External Interfaces

```mermaid
flowchart TB
    User[Developer / QA / CI Script]
    Repo[Local Git + C++20 Project]
    Build[CMake + compile_commands.json + llvm-cov]
    Tests[CTest / Catch2 / GoogleTest + LLDB Traces]
    Core[CODECOURT Shared Core Library - C++20]
    CLI[codecourt CLI - CLI11]
    GUI[Digital Courtroom GUI - Qt6 / QML]
    Store[Local Case Directories - JSON / Logs]
    Reports[HTML / Markdown / JSON Reports]

    User --> CLI
    User --> GUI
    CLI --> Core
    GUI --> Core
    Repo --> Core
    Build --> Core
    Tests --> Core
    Core <--> Store
    Core --> Reports
```

### 2.1 User Interfaces
1. **CLI (`apps/cli`):** 18 subcommands, 13 global/command flags, deterministic `--json` output, optional interactive TUI, shell completions.
2. **Digital Courtroom GUI (`apps/desktop`):** 15 Qt6/QML pages with dark theme (graphite backgrounds, amber highlights, green verified, red failure) and optional light theme.

### 2.2 Software & Toolchain Interfaces
- **Clang LibTooling / Clang AST / LLVM:** C++ source AST extraction and symbol mapping via `compile_commands.json`.
- **LLDB / Stack Traces:** Crash/failure frame extraction and local debugging bridge.
- **libgit2:** Local Git repository traversal, commit diffs, blame, and regression bisect.
- **llvm-cov:** Line/branch/function coverage ingestion for failing vs. passing tests.
- **Graphviz:** Dependency, evidence, and Bug Relationship Graph layout generation.
- **Optional Local Telemetry/Profiling:** LLVM ORC, Perfetto, and local OpenTelemetry trace ingestion.

### 2.3 Storage Interface
- Purely filesystem-based local case directories (no external RDBMS/NoSQL server).
- Atomic write protocol (temporary file → flush → rename) with JSON Schema validation (`schemas/`).

---

## 3. System Modes & Case State Machine

CODECOURT manages investigations through **10 explicit case statuses**:

```mermaid
stateDiagram-v2
    [*] --> CREATED
    CREATED --> COLLECTING_EVIDENCE
    COLLECTING_EVIDENCE --> ANALYSING
    ANALYSING --> INCONCLUSIVE: Insufficient / Conflicting Evidence
    ANALYSING --> AWAITING_REPRODUCTION: Suspects Ranked
    AWAITING_REPRODUCTION --> REPRODUCED: Isolated Failure Confirmed
    AWAITING_REPRODUCTION --> INCONCLUSIVE: Cannot Reproduce
    REPRODUCED --> AWAITING_FIX
    AWAITING_FIX --> FIX_VERIFIED: Regression & Target Tests Pass
    FIX_VERIFIED --> CLOSED
    INCONCLUSIVE --> REOPENED: Appeal / New Evidence
    CLOSED --> REOPENED: Regression / Appeal
    REOPENED --> COLLECTING_EVIDENCE
```

---

## 4. Constraints Summary

1. **Language Standard:** C++20 across core and apps.
2. **Cross-Platform:** Windows, Linux, macOS parity via `PlatformAbstraction`.
3. **Zero Network in Core:** No outbound HTTP/RPC calls during investigation.
4. **Heuristic Integrity:** Deterministic 0–100 weights (`25/20/15/15/20/5`), Defence penalties, shared-evidence deduplication across the 5 Parallel Juries, explicit `INCONCLUSIVE` fallback.
5. **Resource Bounds:** Configurable timeout, worker thread count, memory limit, and `--dry-run` safety mode.
