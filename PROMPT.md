# CODECOURT — Complete Standalone AI Engineering & Development Prompt

> **"Every Bug Leaves Evidence."**

This document is the canonical standalone prompt for designing, implementing, testing, packaging, and documenting **CODECOURT** (`codecourt-engine` / `codecourt`). Any engineer or AI coding assistant working on CODECOURT must treat this specification as the authoritative blueprint.

---

## 1. Identity, Mission, and Non-Negotiables

- **Project Name:** CODECOURT — Automated Software Bug Investigation Engine
- **Tagline:** "Every Bug Leaves Evidence."
- **Proposed GitHub Repository:** `codecourt-engine`
- **CLI & Core Executable:** `codecourt`
- **Core License:** Apache 2.0
- **Implementation Language:** C++20
- **Target Platforms:** Windows, Linux, macOS (cross-platform, local-first)
- **Initial Supported Target Language:** C++
- **Hard Operational Constraints:**
  - **100% Local-First & Offline:** Must operate without paid AI APIs, mandatory cloud infrastructure, external databases, or user registration.
  - **Deterministic & Transparent:** Evidence scoring is a deterministic heuristic evidence score (0–100), **never** presented as a statistical probability. Must return `INCONCLUSIVE` when evidence is insufficient.
  - **Evidence Integrity:** Conflicting findings across analyzers or juries must remain visible. Multiple engines citing the same underlying evidence must **not** double-count or artificially inflate scores.
  - **Truthfulness:** Never fabricate test results, benchmarks, commit hashes, or file paths. Keep all unimplemented features clearly marked `Planned` / `Not Started` until verified in code.

---

## 2. Problem Statement

Address ordinary software correctness failures where root causes are obscured across multiple artifacts:
1. Unexpected crashes
2. Failed unit tests
3. Incorrect calculation results
4. Regression bugs
5. Hard-to-read stack traces
6. Unclear code dependencies
7. Bugs introduced in previous commits
8. Hard-to-reproduce problems

---

## 3. Investigation Pipeline & Courtroom Metaphor

### Pipeline
`Test Failure or Crash` → `Case Creation` → `Evidence Collector` → (`Source Code Analysis`, `Git History Analysis`, `Execution Analysis`) → `Evidence Correlation` → `Suspect Ranking` → `Reproduction Engine` → `Investigation Report`

### Mandatory Courtroom Terminology (13 Terms)
1. **Case:** Individual software failure
2. **Crime scene:** Failure location
3. **Suspect:** Potentially responsible function
4. **Evidence:** Logs, traces, test results
5. **Witness:** Related function/test
6. **Investigator:** Analysis engine
7. **Timeline:** Execution sequence
8. **Prosecutor:** Supporting evidence
9. **Defence:** Contradictory evidence
10. **Judge:** Ranking & evaluation engine
11. **Verdict:** Most supported explanation
12. **Appeal:** Investigation with additional evidence
13. **Case closed:** Reproduced failure and verified fix

### Mandatory Case Lifecycle Statuses (10 States)
`CREATED`, `COLLECTING_EVIDENCE`, `ANALYSING`, `AWAITING_REPRODUCTION`, `REPRODUCED`, `INCONCLUSIVE`, `AWAITING_FIX`, `FIX_VERIFIED`, `CLOSED`, `REOPENED`

---

## 4. Feature Scope

### 15 Core Features
1. Automatic Case Creation
2. Git History Analysis
3. Stack Trace Analysis
4. AST Analysis
5. Execution Timeline
6. Suspect Ranking
7. Evidence Graph
8. Regression Investigation
9. Failure Reproduction
10. Contradiction Detection
11. Case History
12. Case Comparison
13. Fix Verification
14. Report Generation (HTML, Markdown, JSON)
15. Offline Operation

### 4 Unique Differentiating Features
- **A. Digital Courtroom (Qt6/QML Desktop GUI):**
  - 15 pages: `Dashboard`, `New Investigation`, `All Cases`, `Digital Courtroom`, `Suspect Ranking`, `Evidence Explorer`, `Source Code Viewer`, `Git History`, `Execution Timeline`, `Dependency Graph`, `Reproduction Lab`, `Fix Verification`, `Reports`, `Settings`, `About`.
  - Theme: Modern dark theme with graphite backgrounds, amber highlights, green verified, red failure, plus optional light theme.
- **B. Counterfactual Debugging:**
  - Isolated project copies testing: (1) test pass with previous implementation, (2) input change reproduction, (3) supported configuration differences, (4) reverting a specific change.
- **C. Bug Family Tree:**
  - Groups related historical failures (e.g., `Calculation Error` → `Decimal Precision` / `Incorrect Discount` → `Invoice Failure` / `Checkout Failure` → `Payment Test Failure`).
- **D. Evidence-Based Ranking:**
  - Exact deterministic weights summing to 100:
    - Stack trace involvement: `25`
    - Failed test coverage: `20`
    - Relevant Git changes: `15`
    - Dependency proximity: `15`
    - Reproduction evidence: `20`
    - Similar previous failures: `5`
  - Contradictory evidence (Defence) reduces the score.
  - Heuristic evidence score, NOT statistical probability.
  - Returns `INCONCLUSIVE` when evidence is insufficient.
  - Canonical illustrative example: Case `CC-2026-00142`, `BillingEngine`, `calculateTotal()`, `src/billing.cpp:184`, `89/100`.

### Flagship Addition — Parallel Jury Engine
- Five independent analytical engines:
  1. **Git History Jury**
  2. **Execution Jury**
  3. **Source Code Jury**
  4. **Test Coverage Jury**
  5. **Regression Jury**
- Flow: Five Juries → Evidence Evaluation → Final Investigation Report.
- Conflicting findings remain visible; shared evidence deduplication prevents score inflation.
- Canonical illustrative example: `calculateTotal()` Jury Report (`4/5` supporting, `87/100`).

### 20 Additional Advanced Features
1. Bug DNA (fingerprints for recurring failures)
2. Automated Regression Bisect (earliest failing revision in tested history)
3. Execution Replay (replay supported recorded execution events)
4. Code Witness (identify functions involved before failure)
5. Evidence Heatmap (highlight source locations with strong evidence)
6. Bug Relationship Graph (connect related historical failures)
7. Flaky Test Detector (identify inconsistent test results)
8. Memory Timeline (visualise recorded object allocations/lifetimes)
9. Thread Timeline (visualise recorded concurrent execution)
10. Performance Regression Court (investigate unexpected slowdowns)
11. Duplicate Case Detection (identify previously investigated failures)
12. Minimal Reproduction (reduce failing inputs while preserving failure)
13. Fix Impact Analysis (identify tests potentially affected by proposed fix)
14. Case Export (share investigation bundles)
15. Interactive Debugging (navigate recorded execution & source relationships)
16. Bug Lifecycle Analytics (recurring failure patterns & resolution time)
17. Configuration Investigation (compare failures across supported configs)
18. Test Recommendation (recommend relevant regression tests)
19. Evidence Confidence Breakdown (explain every ranking decision)
20. Offline Investigation Assistant (deterministic readable explanations)

---

## 5. Architecture, Modules, and Tech Stack

### 20-Module Architecture (Shared Core Library for CLI & Desktop)
1. Core engine
2. Project scanner
3. Case management
4. Evidence collection
5. Test result analysis
6. Stack trace parsing
7. Source code analysis
8. AST processing
9. Git history analysis
10. Code coverage analysis
11. Execution timeline
12. Function dependency graph
13. Suspect identification
14. Evidence ranking
15. Hypothesis evaluation
16. Failure reproduction
17. Fix verification
18. Report generation
19. Local storage
20. Platform abstraction

### Required Technology Stack
- **Core:** C++20, CMake, CMakePresets, vcpkg + LLVM packages
- **Analysis:** Clang LibTooling, Clang AST, LLVM, LLDB, libgit2, `llvm-cov`, RE2
- **CLI & Desktop:** CLI11, Qt6, QML, Graphviz
- **Serialization & Logging:** `nlohmann/json`, `spdlog`, `std::thread`
- **Testing & Benchmarking:** Catch2, CTest, GoogleTest, Google Benchmark
- **Outputs & Storage:** HTML/Markdown/JSON reports, local case directories
- **Tooling & Docs:** GitHub Actions, Doxygen, MkDocs
- **Optional Local Extensions:** LLVM ORC, Perfetto, OpenTelemetry (local only)

### Repository Structure
`.github/`, `apps/{cli,desktop}`, `include/codecourt/`, `src/{core,cases,evidence,scanner,ast,git,traces,coverage,timeline,suspects,ranking,reasoning,reproduction,verification,reports,graph,utilities}`, `integrations/{ctest,catch2,googletest}`, `schemas/`, `examples/{calculation-error,boundary-error,regression-error}`, `tests/{unit,integration,fixtures}`, `benchmarks/`, `scripts/`, `docs/`, root documentation & build files.

---

## 6. CLI Contract

- **Commands (18):** `init`, `analyze`, `investigate`, `import`, `trace`, `cases`, `history`, `suspects`, `evidence`, `timeline`, `reproduce`, `compare`, `verify-fix`, `report`, `close`, `reopen`, `doctor`, `gui`.
- **Flags (13):** `--help`, `--version`, `--json`, `--verbose`, `--quiet`, `--project`, `--test`, `--input`, `--output`, `--format`, `--revision`, `--timeout`, `--dry-run`.

---

## 7. Production, DX, and OSS Engineering Standards

Build CODECOURT to production-grade open-source standards:
- **Distribution & Packaging:** Single-command install, portable distributions, Windows/Linux/macOS packaging (MSI/ZIP, DEB/RPM/AppImage, DMG/Homebrew).
- **Developer Experience:** Shell autocompletion (bash/zsh/fish/PowerShell), interactive TUI mode, deterministic `--json` output for scripting, offline docs bundle, configuration profiles (`.codecourt.json`), documented Plugin SDK, VS Code & GitHub Actions integrations.
- **Reliability & Concurrency:** Crash recovery with checkpointed case states, graceful cancellation and resume, bounded worker thread pool (`std::thread`), configurable CPU/memory/time resource limits, atomic file operations (write-temp + fsync + rename), structured logging via `spdlog`.
- **Quality Gates:** `clang-format`, `clang-tidy`, CTest + Catch2 + GoogleTest suites, code coverage enforcement, 10 controlled testing scenarios (incorrect discount calculation, decimal precision loss, wrong average calculation, incorrect date formatting, off-by-one loop output, incorrect sorting result, incorrect unit conversion, incorrect string formatting, regression in a calculator function, incorrect inventory total) evaluated on Top-1 ranking accuracy, Top-3 ranking accuracy, Inconclusive frequency, False attribution frequency, execution time, and memory consumption.

---

## 8. Roadmap & Delivery Plan

- **19-Week Core Plan (9 Phases):**
  1. Architecture & CLI (1w)
  2. Case Management (1w)
  3. Log & Test Parsing (2w)
  4. Git History (2w)
  5. Clang AST (3w)
  6. Evidence Ranking (2w)
  7. Reproduction Engine (3w)
  8. Desktop Dashboard (3w)
  9. Testing & Release (2w)
- **Team Model:** Recommended core team 6–12; scalable to large community (1,000 members); priorities `P0`–`P5`.
- **Future Extensions:** VS Code/JetBrains extensions, PR reports, GitHub Actions, team rooms, optional local LLM adapter, JS/Python adapters, interactive replay, collaborative annotations, historical analytics.

---

## 9. Documentation Map

Refer to [README.md](README.md) for the complete index of root governance/planning documents and `docs/` engineering specifications.
