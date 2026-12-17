# START HERE — CODECOURT Developer & AI Onboarding Guide

> **CODECOURT — Automated Software Bug Investigation Engine**  
> **Tagline:** *"Every Bug Leaves Evidence."*  
> **Repository Name (Proposed):** `codecourt-engine` | **Executable:** `codecourt` | **License:** Apache 2.0  
> **Current Status:** Phase 0 Documentation Complete — Implementation `Not Started`

---

## 1. What Is CODECOURT?

**CODECOURT** is an open-source, cross-platform (`Windows`, `Linux`, `macOS`), local-first **automated software bug investigation platform** built in **C++20**. It correlates failed unit tests, stack traces, source code (via Clang LibTooling / Clang AST), Git commit history (via `libgit2`), execution records, and code coverage (`llvm-cov`) to identify and rank plausible root causes for ordinary software correctness failures—presenting each investigation as a structured **digital courtroom case**.

### Hard Operational Guarantees
- **100% Local-First & Offline:** Operates with zero paid AI APIs, zero mandatory cloud infrastructure, zero external databases, and zero user registration.
- **Deterministic & Honest Scoring:** Ranking produces a deterministic heuristic evidence score (`0–100`), **never** framed as a statistical probability. Returns `INCONCLUSIVE` whenever evidence is insufficient.
- **No Double-Counting or Blame:** Conflicting evidence remains visible, multiple analyzers citing the same underlying artifact never artificially inflate scores, and Git analysis focuses on code changes rather than personal contributor blame.
- **Safe Reproduction:** Never executes untrusted projects or arbitrary commands from logs, and never modifies the user's active working tree during reproduction or Git analysis.

---

## 2. How the Project Works (At a Glance)

```mermaid
flowchart LR
    A["Test Failure or Crash"] --> B["Case Creation"]
    B --> C["Evidence Collector"]
    C --> D1["Source Code Analysis"]
    C --> D2["Git History Analysis"]
    C --> D3["Execution Analysis"]
    D1 --> E["Evidence Correlation"]
    D2 --> E
    D3 --> E
    E --> F["Suspect Ranking"]
    F --> G["Reproduction Engine"]
    G --> H["Investigation Report"]
```

### Courtroom Metaphor & Core Capabilities
- **13 Courtroom Terms:** `Case` (failure), `Crime scene` (failure location), `Suspect` (candidate function), `Evidence` (logs/traces/tests/diffs), `Witness` (related function/test), `Investigator` (analysis engine), `Timeline` (execution sequence), `Prosecutor` (supporting evidence), `Defence` (contradictory evidence), `Judge` (ranking engine), `Verdict` (top explanation or `INCONCLUSIVE`), `Appeal` (re-investigation with new evidence), `Case closed` (reproduced failure with verified fix).
- **15 Core Features:** Automatic Case Creation (`10` lifecycle statuses), Git History Analysis, Stack Trace Analysis, Clang AST Analysis, Execution Timeline, Deterministic Suspect Ranking (`Stack 25 + Test Coverage 20 + Git Changes 15 + Dependency Proximity 15 + Reproduction 20 + Historical Similarity 5 = 100`, minus Defence deductions), Evidence Graph, Regression Investigation, Controlled Failure Reproduction, Contradiction Detection, Case History, Case Comparison, Fix Verification, Multi-Format Report Generation (HTML, Markdown, JSON), and Offline Operation.
- **4 Unique Differentiators:**
  - **Digital Courtroom:** 15-page Qt6/QML desktop UI (graphite dark theme, amber investigation highlights, green verified, red failure, optional light theme) backed by real engine outputs.
  - **Counterfactual Debugging:** Tests alternative explanations in isolated temporary copies (previous revision, modified input, supported configuration, reverted change).
  - **Bug Family Tree:** Groups related historical failures into family hierarchies.
  - **Evidence-Based Ranking:** Transparent heuristic scoring with full provenance and deterministic tie-breaking.
- **Flagship Addition — Parallel Jury Engine:** Independent analytical juries (**Git History Jury**, **Execution Jury**, **Source Code Jury**, **Test Coverage Jury**, **Regression Jury**) evaluate the failure in parallel, surface agreements and conflicts, and aggregate findings without double-counting shared evidence.
- **20 Advanced Features:** Bug DNA, Automated Regression Bisect, Execution Replay, Code Witness, Evidence Heatmap, Bug Relationship Graph, Flaky Test Detector, Memory Timeline, Thread Timeline, Performance Regression Court, Duplicate Case Detection, Minimal Reproduction, Fix Impact Analysis, Case Export, Interactive Debugging, Bug Lifecycle Analytics, Configuration Investigation, Test Recommendation, Evidence Confidence Breakdown, and Offline Investigation Assistant.

---

## 3. Complete Documentation Map

Everything in this repository is organized into root project-management files and detailed specifications under `docs/`.

### A. Start, Strategy & Tracking (Root)
| Document | Purpose |
| :--- | :--- |
| [README.md](README.md) | Project overview, pipeline, courtroom terms, illustrative outputs, CLI summary, and documentation index |
| [PROMPT.md](PROMPT.md) | Canonical standalone AI engineering & specification prompt for CODECOURT |
| [ROADMAP.md](ROADMAP.md) | 19-week, 9-phase delivery plan, `P0–P5` priorities, team scaling, and business model |
| [BACKLOG.md](BACKLOG.md) | Prioritized `P0–P5` backlog (`BL-001` through `BL-050`) |
| [TASKS.md](TASKS.md) | Phase 1–9 implementation checklist |
| [PROGRESS.md](PROGRESS.md) | Honest status tracker (Phase 0 documentation complete; Phases 1–9 unstarted) |
| [KNOWN_ISSUES.md](KNOWN_ISSUES.md) | Known gaps and pre-implementation tracking template |
| [LIMITATIONS.md](LIMITATIONS.md) | Technical scope boundaries (initial C++ focus, heuristic scoring vs. statistical probability) |

### B. Product & Requirements (`docs/`)
| Document | Purpose |
| :--- | :--- |
| [docs/PRODUCT_VISION.md](docs/PRODUCT_VISION.md) | Long-term vision, Digital Courtroom, Parallel Jury Engine, Counterfactual Debugging, Bug Family Tree |
| [docs/PRD.md](docs/PRD.md) | Product Requirements Document: personas, `P0–P5` scope, 15 Desktop GUI pages |
| [docs/BRD.md](docs/BRD.md) | Business Requirements Document: open-source CLI/desktop vs. enterprise team features |
| [docs/SRS.md](docs/SRS.md) | Software Requirements Specification including the 10-state case lifecycle |
| [docs/PROBLEM_STATEMENT.md](docs/PROBLEM_STATEMENT.md) | Detailed breakdown of the 8 core debugging pain points |
| [docs/FEATURES.md](docs/FEATURES.md) | Full 9-section specs for all 15 Core, 4 Differentiator, Flagship Parallel Jury, and 20 Advanced features + Feature Completion Matrix |
| [docs/USER_STORIES.md](docs/USER_STORIES.md) | Developer and QA user stories across `P0–P5` |
| [docs/USE_CASES.md](docs/USE_CASES.md) | Detailed investigation, reproduction, and fix-verification use cases |
| [docs/FUNCTIONAL_REQUIREMENTS.md](docs/FUNCTIONAL_REQUIREMENTS.md) | Traceable functional requirement specifications |
| [docs/NON_FUNCTIONAL_REQUIREMENTS.md](docs/NON_FUNCTIONAL_REQUIREMENTS.md) | Performance, determinism, privacy, and reliability requirements |
| [docs/ACCEPTANCE_CRITERIA.md](docs/ACCEPTANCE_CRITERIA.md) | Objective pass/fail acceptance checks per module and phase |

### C. Architecture, Evidence Models & Interfaces (`docs/`)
| Document | Purpose |
| :--- | :--- |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | 20-module C++20 architecture sharing one core engine across CLI and Qt6/QML GUI |
| [docs/HLD.md](docs/HLD.md) | High-Level Design with pipeline, Parallel Jury, Bug Family Tree, and Counterfactual Mermaid diagrams |
| [docs/LLD.md](docs/LLD.md) | Low-Level Design: case engine, AST mapper, Git analyzer, thread pool, crash recovery |
| [docs/DATA_FLOW.md](docs/DATA_FLOW.md) | End-to-end investigation, reproduction, and verification data flows |
| [docs/CASE_FORMAT.md](docs/CASE_FORMAT.md) | Versioned local JSON case schema, atomic writes, and 10 case statuses |
| [docs/EVIDENCE_MODEL.md](docs/EVIDENCE_MODEL.md) | Evidence schema, Prosecutor/Defence/Context polarity, provenance, and artifact deduplication |
| [docs/RANKING_ALGORITHM.md](docs/RANKING_ALGORITHM.md) | Deterministic `25/20/15/15/20/5` weights, Defence penalties, `INCONCLUSIVE` guard, Jury aggregation |
| [docs/CLI_SPECIFICATION.md](docs/CLI_SPECIFICATION.md) | Full spec for all 18 CLI commands, 13 flags, exit codes, JSON schemas, and TUI |
| [docs/PLUGIN_SDK.md](docs/PLUGIN_SDK.md) | Plugin SDK and future language/test-runner adapter interfaces |
| [docs/API_REFERENCE.md](docs/API_REFERENCE.md) | Public C++20 core library namespaces and APIs |
| [docs/DECISIONS.md](docs/DECISIONS.md) | Architecture Decision Records (`ADR-001` to `ADR-006`) |

### D. Engineering, Security, Build & QA (`docs/`)
| Document | Purpose |
| :--- | :--- |
| [docs/BUILD.md](docs/BUILD.md) | Toolchain prerequisites (`C++20`, LLVM/Clang LibTooling, `vcpkg`, `Qt6`) and planned `CMakePresets.json` workflows |
| [docs/INSTALLATION.md](docs/INSTALLATION.md) | Planned installation and portable distribution guide |
| [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md) | Planned diagnostics and `codecourt doctor` guidance |
| [docs/TEST_STRATEGY.md](docs/TEST_STRATEGY.md) | 10 controlled C++ bug scenarios and 6 quality metrics (Top-1/Top-3 accuracy, inconclusive & false attribution rates) |
| [docs/TESTING.md](docs/TESTING.md) | Test execution workflow using Catch2, GoogleTest, and CTest |
| [docs/BENCHMARKS.md](docs/BENCHMARKS.md) | Google Benchmark suite plan for AST parsing, Git walking, and suspect ranking |
| [docs/THREAT_MODEL.md](docs/THREAT_MODEL.md) | Threats and mitigations (untrusted repo execution, log command injection, path/secret redaction) |
| [SECURITY.md](SECURITY.md) & [PRIVACY.md](PRIVACY.md) | Security policy, safe sandboxed reproduction, zero-telemetry guarantees |
| [docs/CODING_STANDARDS.md](docs/CODING_STANDARDS.md) | Modern C++20 standards (RAII, smart pointers, const correctness, `clang-format`, `clang-tidy`) |
| [docs/BRANCHING_STRATEGY.md](docs/BRANCHING_STRATEGY.md) | Branch protection, PR flow, and release branching |
| [docs/DEFINITION_OF_DONE.md](docs/DEFINITION_OF_DONE.md) | Criteria required before marking any task complete |
| [docs/RELEASE_PROCESS.md](docs/RELEASE_PROCESS.md), [docs/RELEASE.md](docs/RELEASE.md), [docs/VERSIONING.md](docs/VERSIONING.md) | SemVer, reproducible release builds, and release checklists |

### E. Open-Source Community Governance (Root)
- [GOVERNANCE.md](GOVERNANCE.md), [CONTRIBUTING.md](CONTRIBUTING.md), [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md), [MAINTAINERS.md](MAINTAINERS.md), [CONTRIBUTORS.md](CONTRIBUTORS.md), [SUPPORT.md](SUPPORT.md), [CHANGELOG.md](CHANGELOG.md)

---

## 4. Planned Technology Stack & Prerequisites

| Layer | Planned Technology |
| :--- | :--- |
| **Language & Build** | C++20 (Clang 16+ / GCC 12+ / MSVC 19.34+), CMake >= 3.25, `CMakePresets.json`, `vcpkg` + LLVM packages |
| **Program & Debug Analysis** | Clang LibTooling, Clang AST, LLVM, `llvm-cov`, `LLDB`, `libgit2`, `RE2`, optional LLVM ORC / Perfetto / OpenTelemetry |
| **CLI, Viz & Desktop** | `CLI11`, `nlohmann/json`, `spdlog`, `Graphviz`, `Qt6` + `QML` (optional headless builds via `-DCODECOURT_BUILD_DESKTOP=OFF`) |
| **Testing & Docs** | `Catch2`, `GoogleTest`, `CTest`, `Google Benchmark`, `clang-format`, `clang-tidy`, `Doxygen`, `MkDocs`, GitHub Actions |

---

## 5. Recommended Starting Order (P0 Vertical Slice)

Do **not** jump straight to advanced visualizations or the 15-page Qt6 GUI. Follow the priority ladder (`P0 -> P5`):
1. **P0 — Working Core Engine & Vertical Slice:**
   - Scaffold CMake + `CMakePresets.json` + `vcpkg.json` + Catch2/CTest + core library (`include/codecourt/`, `src/`) + CLI (`apps/cli/`).
   - Create a trusted sample C++ calculator project under `examples/` with a controlled calculation bug and failing test.
   - Run the test, import the failure into an atomic local JSON case (`codecourt init` / `codecourt import` / `codecourt investigate`).
   - Map failure locations to C++ functions and collect Git history via `libgit2` without touching the working tree.
   - Rank suspects deterministically (`25/20/15/15/20/5`, Defence penalties, `INCONCLUSIVE` guard, zero double-counting).
   - Export an investigation report (`codecourt report --format html` / markdown / json), apply the fix, and verify with `codecourt verify-fix`.
2. **P1 — Essential Production Features:** Full Clang LibTooling AST & `compile_commands.json` mapping, symbolised stack traces, `llvm-cov` integration, isolated Counterfactual Reproduction (`codecourt reproduce`), `codecourt compare`, `codecourt doctor`.
3. **P2 — Advanced Analytical Features:** **Parallel Jury Engine**, Bug DNA, Automated Regression Bisect, Flaky Test Detector, Evidence Heatmap, Minimal Reproduction, Fix Impact Analysis, Bug Family Tree.
4. **P3 — Desktop Application:** 15-page Qt6/QML **Digital Courtroom** (`codecourt gui`) wired to genuine investigation outputs.
5. **P4–P5 — Extensions & Ecosystem:** VS Code / JetBrains / GitHub Actions integrations, packaging, additional language adapters, community scale.

---

## 6. Copy-Paste Prompt to Start Implementing CODECOURT with an AI Agent

Open this folder (`D:\projects\CLI\codecourt`) in your coding agent and send this prompt:

```text
You are working exclusively in D:\projects\CLI\codecourt to implement CODECOURT — Automated Software Bug Investigation Engine ("Every Bug Leaves Evidence.").

Before writing any code, read:
1. START_HERE.md and PROMPT.md
2. README.md, ROADMAP.md, TASKS.md, PROGRESS.md
3. docs/ARCHITECTURE.md, docs/HLD.md, docs/LLD.md, docs/CASE_FORMAT.md, docs/EVIDENCE_MODEL.md, docs/RANKING_ALGORITHM.md
4. docs/FEATURES.md, docs/CLI_SPECIFICATION.md, docs/BUILD.md, docs/TEST_STRATEGY.md, docs/CODING_STANDARDS.md, docs/DEFINITION_OF_DONE.md

Execution Rules:
- Keep CODECOURT 100% independent; never reference any external sibling project.
- Follow P0 -> P5 strictly: build the deterministic C++20 core engine + CLI first before the Qt6/QML Digital Courtroom GUI.
- Start by verifying the installed C++20/CMake/vcpkg/LLVM/Clang/libgit2 toolchain, scaffolding CMakeLists.txt, CMakePresets.json, vcpkg.json, and Catch2/CTest, and implementing the P0 vertical slice end-to-end:
  1. Create a sample C++ calculator project under `examples/` with a controlled calculation error and failing test.
  2. Run the test and import the failure into an atomic versioned JSON case (`codecourt init` / `codecourt import` / `codecourt investigate`).
  3. Map failure locations to C++ functions and collect Git history via libgit2 without modifying the working tree.
  4. Rank suspect functions deterministically (25/20/15/15/20/5 weights, contradictory penalties, `INCONCLUSIVE` guard, zero double-counting).
  5. Generate an HTML/Markdown/JSON report (`codecourt report`), fix the bug, and verify with `codecourt verify-fix`.
- Compile and run Catch2 + CTest after every completed module.
- Update TASKS.md, PROGRESS.md, and docs/FEATURES.md honestly as work is verified.
- Never fabricate evidence, accuracy metrics, benchmarks, or contributors, and never push to GitHub or publish releases without explicit approval.
```
