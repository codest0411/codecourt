# Functional Requirements

Numbered functional requirements (`FR-*`) derived from [PRD.md](PRD.md) and [SRS.md](SRS.md).

---

## 1. Case Management & Lifecycle (`FR-CASE`)

- **`FR-CASE-01`:** The system shall automatically create a persistent local Case upon test failure, crash ingestion, or explicit `codecourt investigate` / `codecourt import` invocation.
- **`FR-CASE-02`:** Every Case shall enforce valid transitions across the 10 lifecycle statuses: `CREATED`, `COLLECTING_EVIDENCE`, `ANALYSING`, `AWAITING_REPRODUCTION`, `REPRODUCED`, `INCONCLUSIVE`, `AWAITING_FIX`, `FIX_VERIFIED`, `CLOSED`, `REOPENED`.
- **`FR-CASE-03`:** Users shall be able to list, inspect, compare (`codecourt compare`), close (`codecourt close`), reopen/appeal (`codecourt reopen`), and export Cases.
- **`FR-CASE-04`:** Case state updates shall persist checkpoints atomically so interrupted or crashed investigations can resume cleanly.

## 2. Evidence Collection & Analysis (`FR-EVID`)

- **`FR-EVID-01`:** The system shall ingest and normalize test results from CTest, Catch2, and GoogleTest.
- **`FR-EVID-02`:** The system shall parse C++ stack traces (GCC, Clang, MSVC, LLDB, ASan) using RE2 and optional LLDB symbolization, mapping frames to project source locations.
- **`FR-EVID-03`:** The system shall analyze C++ source files via Clang LibTooling / Clang AST (`compile_commands.json`) to extract function boundaries, call graphs, and fault-relevant AST patterns.
- **`FR-EVID-04`:** The system shall query local Git history via `libgit2` (commits, diffs, line blame, churn) without spawning external shells.
- **`FR-EVID-05`:** The system shall ingest `llvm-cov` coverage data to distinguish code covered by failing vs. passing tests.
- **`FR-EVID-06`:** The system shall construct an ordered Execution Timeline and Function Dependency Graph (with Graphviz DOT export).
- **`FR-EVID-07`:** Every collected `EvidenceItem` shall be classified as **Prosecutor** (supporting), **Defence** (contradictory), or **Context**, with immutable provenance (`artifact_id`, source path, line range).

## 3. Ranking, Contradiction & Parallel Jury (`FR-RANK`)

- **`FR-RANK-01`:** Suspect Ranking shall compute a deterministic `0–100` heuristic evidence score using exact maximum weights: Stack trace involvement (`25`), Failed test coverage (`20`), Relevant Git changes (`15`), Dependency proximity (`15`), Reproduction evidence (`20`), Similar previous failures (`5`).
- **`FR-RANK-02`:** Contradiction Detection shall identify Defence evidence and deduct points transparently from implicated suspects.
- **`FR-RANK-03`:** The system shall classify a Case as `INCONCLUSIVE` whenever evidence is insufficient or contradictory below minimum thresholds, rather than forcing a suspect.
- **`FR-RANK-04`:** All outputs shall clearly state that the score is a **heuristic evidence score, not a statistical probability**.
- **`FR-RANK-05`:** The **Parallel Jury Engine** shall execute 5 independent juries (Git History, Execution, Source Code, Test Coverage, Regression) concurrently, preserve conflicting findings visibly, and deduplicate shared evidence artifacts so scores are never inflated.

## 4. Counterfactual Reproduction & Fix Verification (`FR-REPRO`)

- **`FR-REPRO-01`:** Failure Reproduction shall run inside isolated project copies and never modify the primary working tree.
- **`FR-REPRO-02`:** Counterfactual Debugging shall support 4 experiment modes: previous implementation check, input change reproduction, supported configuration comparison, and targeted change revert.
- **`FR-REPRO-03`:** The engine shall support Minimal Reproduction (input shrinking), Automated Regression Bisect, and Flaky Test Detection.
- **`FR-REPRO-04`:** `codecourt verify-fix` shall re-run the failing scenario and Fix Impact Analysis recommended regression tests before allowing `FIX_VERIFIED`.

## 5. CLI, Digital Courtroom GUI & Reporting (`FR-UI`)

- **`FR-UI-01`:** The CLI (`codecourt`) shall implement all 18 commands and 13 standard flags (`--help`, `--version`, `--json`, `--verbose`, `--quiet`, `--project`, `--test`, `--input`, `--output`, `--format`, `--revision`, `--timeout`, `--dry-run`).
- **`FR-UI-02`:** The Qt6/QML Digital Courtroom GUI (`codecourt gui`) shall implement all 15 pages with dark theme (graphite backgrounds, amber highlights, green verified, red failure) and optional light theme.
- **`FR-UI-03`:** `codecourt report` shall generate offline-ready HTML, Markdown, and schema-validated JSON reports.
- **`FR-UI-04`:** The system shall compute Bug DNA fingerprints, Duplicate Case links, and Bug Family Tree hierarchies locally.

## 6. Offline & DX Capabilities (`FR-SYS`)

- **`FR-SYS-01`:** Core investigation workflows shall execute 100% offline with zero external network calls, paid AI APIs, external databases, or registration.
- **`FR-SYS-02`:** The system shall provide `codecourt doctor`, `.codecourt.json` configuration profiles, shell autocompletion, TUI mode, offline documentation, and a C++ Plugin SDK.
