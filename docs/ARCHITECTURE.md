# System Architecture — CODECOURT

**CODECOURT** (`codecourt-engine`) is structured around a **single shared C++20 core library** (`codecourt_core`) consumed identically by both the scriptable CLI (`apps/cli`) and the 15-page Qt6/QML **Digital Courtroom** desktop application (`apps/desktop`).

---

## 1. Architectural Principles

1. **Shared Core Library:** CLI and Desktop GUI never duplicate investigation, ranking, or reproduction logic.
2. **20 Cleanly Decoupled Modules:** Each domain (AST, Git, Traces, Coverage, Ranking, Reproduction, Storage, etc.) exposes narrow C++20 interfaces in `include/codecourt/`.
3. **100% Local & Offline:** Zero network sockets, zero external databases, zero cloud AI calls.
4. **Deterministic Concurrency:** Bounded `std::thread` worker pool executes independent analyzers and the 5 Parallel Juries concurrently, merging results deterministically by canonical ID.
5. **Isolated Counterfactual Sandboxing:** All reproduction and fix verification runs execute in isolated project copies with resource caps.

---

## 2. High-Level Architecture Diagram

```mermaid
flowchart TB
    subgraph Presentation["Presentation Layer"]
        CLI["codecourt CLI (apps/cli - CLI11 / TUI)"]
        GUI["Digital Courtroom GUI (apps/desktop - Qt6 / QML 15 Pages)"]
    end

    subgraph Core["Shared Core Library (codecourt_core - C++20)"]
        CE["Core Engine & Worker Pool (std::thread)"]
        CM["Case Management (10-State Lifecycle)"]
        EC["Evidence Collection & Contradiction Detection"]
        subgraph Analyzers["Forensic Analyzers"]
            PS["Project Scanner"]
            TR["Test Result Analysis (CTest/Catch2/GTest)"]
            ST["Stack Trace Parsing (RE2/LLDB)"]
            AST["Source & AST Processing (Clang LibTooling)"]
            GIT["Git History Analysis (libgit2)"]
            COV["Code Coverage (llvm-cov)"]
            TL["Execution Timeline"]
            DG["Function Dependency Graph (Graphviz)"]
        end
        subgraph Judge["Judge & Parallel Jury"]
            SI["Suspect Identification"]
            PJ["Parallel Jury Engine (5 Juries)"]
            ER["Evidence Ranking (25/20/15/15/20/5)"]
            DNA["Bug DNA & Family Tree"]
        end
        subgraph Lab["Counterfactual & Verification"]
            REP["Failure Reproduction (Isolated Copies)"]
            VER["Fix Verification & Bisect"]
        end
        RPT["Report Generation (HTML / MD / JSON)"]
    end

    subgraph Storage["Local Storage & Platform Layer"]
        LS["Local Storage (Atomic JSON / Checkpoints)"]
        PA["Platform Abstraction (Win / Linux / macOS)"]
        PL["Plugin SDK Loader"]
    end

    CLI --> CE
    GUI --> CE
    CE --> CM
    CE --> EC
    EC --> Analyzers
    Analyzers --> Judge
    Judge --> Lab
    CE --> RPT
    CM --> LS
    CE --> PA
    EC --> PL
```

---

## 3. The 20 Core Modules

| # | Module | Source Folder | Responsibility |
| :-: | :--- | :--- | :--- |
| 1 | **Core engine** | `src/core/` | Orchestrates investigation pipelines, bounded `std::thread` pool, cancellation, checkpoints |
| 2 | **Project scanner** | `src/scanner/` | Discovers CMake presets, `compile_commands.json`, build trees, source roots |
| 3 | **Case management** | `src/cases/` | Manages Case IDs, 10-state transitions, history, comparison, appeals |
| 4 | **Evidence collection** | `src/evidence/` | Normalizes Prosecutor & Defence `EvidenceItem`s, deduplicates artifact IDs |
| 5 | **Test result analysis** | `src/traces/` + `integrations/` | Parses CTest, Catch2, GoogleTest results and failure assertions |
| 6 | **Stack trace parsing** | `src/traces/` | RE2 patterns + LLDB symbol resolution into normalized `StackFrame`s |
| 7 | **Source code analysis** | `src/ast/` | Source span slicing, Evidence Heatmap mapping, static fault checks |
| 8 | **AST processing** | `src/ast/` | Clang LibTooling / Clang AST visitors for functions, calls, arithmetic, loops |
| 9 | **Git history analysis** | `src/git/` | `libgit2` commits, diffs, blame, churn, revision checkout for bisect |
| 10 | **Code coverage analysis** | `src/coverage/` | `llvm-cov` parsing, failing vs. passing test slice differentials |
| 11 | **Execution timeline** | `src/timeline/` | Chronological sequence, Memory & Thread timelines, Execution Replay |
| 12 | **Function dependency graph** | `src/graph/` | Caller/callee graph, witness discovery, Bug Relationship Graph, Graphviz DOT |
| 13 | **Suspect identification** | `src/suspects/` | Extracts candidate functions from crime scene, stack, coverage, diffs, and AST |
| 14 | **Evidence ranking** | `src/ranking/` | 6-factor deterministic weights (`25/20/15/15/20/5`), Defence penalties, `INCONCLUSIVE` |
| 15 | **Hypothesis evaluation** | `src/reasoning/` | Parallel Jury Engine (5 juries), Contradiction Detection, Bug DNA, Offline Assistant |
| 16 | **Failure reproduction** | `src/reproduction/` | Isolated project copies, Counterfactual Debugging (4 modes), Minimal Reproduction |
| 17 | **Fix verification** | `src/verification/` | `verify-fix`, Automated Regression Bisect, Fix Impact Analysis, Test Recommendation |
| 18 | **Report generation** | `src/reports/` | Standalone HTML, Markdown, and JSON exporters + Case Export |
| 19 | **Local storage** | `src/utilities/` + `src/cases/` | Atomic write-temp + fsync + rename, schema validation, index caching |
| 20 | **Platform abstraction** | `src/utilities/` | Cross-platform paths, process spawning, signals, temp dirs, symbolizers |

---

## 4. Planned Repository Directory Structure

```text
codecourt-engine/
├── .github/                  # CI workflows, issue/PR templates
├── apps/
│   ├── cli/                  # CLI11 executable (`codecourt`) + TUI
│   └── desktop/              # Qt6/QML Digital Courtroom (15 pages)
├── include/codecourt/        # Public C++20 headers & Plugin SDK ABI
├── src/
│   ├── core/
│   ├── cases/
│   ├── evidence/
│   ├── scanner/
│   ├── ast/
│   ├── git/
│   ├── traces/
│   ├── coverage/
│   ├── timeline/
│   ├── suspects/
│   ├── ranking/
│   ├── reasoning/
│   ├── reproduction/
│   ├── verification/
│   ├── reports/
│   ├── graph/
│   └── utilities/
├── integrations/
│   ├── ctest/
│   ├── catch2/
│   └── googletest/
├── schemas/                  # JSON Schemas for cases, evidence, reports, configs
├── examples/
│   ├── calculation-error/
│   ├── boundary-error/
│   └── regression-error/
├── tests/
│   ├── unit/
│   ├── integration/
│   └── fixtures/
├── benchmarks/               # Google Benchmark suites
├── scripts/                  # Packaging, completions, release helpers
├── docs/                     # Engineering & user documentation
└── [Root .md & build files]
```

---

## 5. Related Architecture Documents

- [HLD.md](HLD.md) — Subsystems, boundaries, concurrency, and UI architecture
- [LLD.md](LLD.md) — Detailed C++20 classes, interfaces, and module contracts
- [DATA_FLOW.md](DATA_FLOW.md) — End-to-end investigation & Parallel Jury pipelines
- [DECISIONS.md](DECISIONS.md) — Architecture Decision Records (ADRs)
