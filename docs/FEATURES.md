# Features & Specification Matrix

This document specifies **all planned features** of **CODECOURT** (`codecourt-engine`):
- **15 Core Features**
- **4 Unique Differentiating Features** (including the 15-page Digital Courtroom GUI)
- **1 Flagship Addition** (Parallel Jury Engine)
- **20 Additional Advanced Features**

> **Status Notice:** Every feature below is currently **`Planned` / `Not Started`**. No C++ implementation exists yet.

---

## Feature Completion Matrix

### Core Features (15)

| ID | Feature | Priority | Planned Phase | Status |
| :--- | :--- | :---: | :---: | :--- |
| `CF-01` | Automatic Case Creation | `P0` | Phase 2 | Planned / Not Started |
| `CF-02` | Git History Analysis | `P0` | Phase 4 | Planned / Not Started |
| `CF-03` | Stack Trace Analysis | `P0` | Phase 3 | Planned / Not Started |
| `CF-04` | AST Analysis | `P1` | Phase 5 | Planned / Not Started |
| `CF-05` | Execution Timeline | `P1` | Phase 5 | Planned / Not Started |
| `CF-06` | Suspect Ranking | `P1` | Phase 6 | Planned / Not Started |
| `CF-07` | Evidence Graph | `P1` | Phase 6 | Planned / Not Started |
| `CF-08` | Regression Investigation | `P1` | Phase 4–7 | Planned / Not Started |
| `CF-09` | Failure Reproduction | `P1` | Phase 7 | Planned / Not Started |
| `CF-10` | Contradiction Detection | `P1` | Phase 6 | Planned / Not Started |
| `CF-11` | Case History | `P0` | Phase 2 | Planned / Not Started |
| `CF-12` | Case Comparison | `P2` | Phase 6 | Planned / Not Started |
| `CF-13` | Fix Verification | `P1` | Phase 7 | Planned / Not Started |
| `CF-14` | Report Generation (HTML, Markdown, JSON) | `P2` | Phase 8 | Planned / Not Started |
| `CF-15` | Offline Operation | `P0` | Phase 1–9 | Planned / Not Started |

### Unique Differentiating Features (4) + Flagship Engine (1)

| ID | Feature | Priority | Planned Phase | Status |
| :--- | :--- | :---: | :---: | :--- |
| `DF-01` | Digital Courtroom (15-page Qt6/QML GUI) | `P2` | Phase 8 | Planned / Not Started |
| `DF-02` | Counterfactual Debugging (4 modes) | `P1` | Phase 7 | Planned / Not Started |
| `DF-03` | Bug Family Tree | `P3` | Phase 8 | Planned / Not Started |
| `DF-04` | Evidence-Based Ranking (25/20/15/15/20/5) | `P1` | Phase 6 | Planned / Not Started |
| `FL-01` | Parallel Jury Engine (5 Juries) | `P1` | Phase 6 | Planned / Not Started |

### Additional Advanced Features (20)

| ID | Feature | Priority | Planned Phase | Status |
| :--- | :--- | :---: | :---: | :--- |
| `AF-01` | Bug DNA | `P3` | Phase 5–6 | Planned / Not Started |
| `AF-02` | Automated Regression Bisect | `P3` | Phase 7 | Planned / Not Started |
| `AF-03` | Execution Replay | `P3` | Phase 8 | Planned / Not Started |
| `AF-04` | Code Witness | `P3` | Phase 6 | Planned / Not Started |
| `AF-05` | Evidence Heatmap | `P3` | Phase 8 | Planned / Not Started |
| `AF-06` | Bug Relationship Graph | `P3` | Phase 8 | Planned / Not Started |
| `AF-07` | Flaky Test Detector | `P3` | Phase 7 | Planned / Not Started |
| `AF-08` | Memory Timeline | `P3` | Phase 8 | Planned / Not Started |
| `AF-09` | Thread Timeline | `P3` | Phase 8 | Planned / Not Started |
| `AF-10` | Performance Regression Court | `P3` | Phase 7 | Planned / Not Started |
| `AF-11` | Duplicate Case Detection | `P3` | Phase 6 | Planned / Not Started |
| `AF-12` | Minimal Reproduction | `P3` | Phase 7 | Planned / Not Started |
| `AF-13` | Fix Impact Analysis | `P3` | Phase 7 | Planned / Not Started |
| `AF-14` | Case Export | `P3` | Phase 8 | Planned / Not Started |
| `AF-15` | Interactive Debugging | `P3` | Phase 8 | Planned / Not Started |
| `AF-16` | Bug Lifecycle Analytics | `P3` | Phase 8 | Planned / Not Started |
| `AF-17` | Configuration Investigation | `P3` | Phase 7 | Planned / Not Started |
| `AF-18` | Test Recommendation | `P3` | Phase 7 | Planned / Not Started |
| `AF-19` | Evidence Confidence Breakdown | `P1` | Phase 6 | Planned / Not Started |
| `AF-20` | Offline Investigation Assistant | `P3` | Phase 8 | Planned / Not Started |

---

## Part 1: 15 Core Features (Detailed Specifications)

### CF-01: Automatic Case Creation
- **Purpose:** Automatically instantiate a persistent investigation case whenever a test failure, crash signal, or imported failure log is detected.
- **Architecture:** `CaseManager` coordinates `TestResultAnalyzer`, `StackTraceParser`, and `LocalStorage` to generate a unique Case ID (e.g., `CC-2026-00142`), initial crime scene metadata, and status `CREATED`.
- **Dependencies:** Case Management, Test Result Analysis, Stack Trace Parsing, Local Storage.
- **Inputs and outputs:** Inputs: failing test command/output, crash log, or `--input` file. Outputs: `.codecourt/cases/<id>/case.json` initialized at `CREATED`.
- **Error handling:** Rejects missing project roots; if crime scene location cannot be parsed, creates case with `crime_scene: unknown` and logs a warning without aborting.
- **Acceptance criteria:** Case directory and valid `case.json` created atomically in `< 100 ms`; duplicate rapid invocations do not corrupt the index.
- **Test cases:** Create case from Catch2 failure; create case from GoogleTest assertion; create case from segfault stack trace; recover cleanly on interrupted write.
- **Performance considerations:** Atomic write-temp + rename avoids full index rewrite on every update.
- **Known limitations:** Cannot auto-detect external test frameworks without an adapter or `codecourt import`.

### CF-02: Git History Analysis
- **Purpose:** Inspect repository commit history, diffs, blame annotations, and file/function churn to identify recent or historically risky edits near a crime scene.
- **Architecture:** `GitHistoryAnalyzer` wraps `libgit2` in read-only mode, mapping diff hunks to AST function spans.
- **Dependencies:** `libgit2`, AST Processing (for symbol-level hunk mapping), Platform Abstraction.
- **Inputs and outputs:** Inputs: repository path, target file/symbol, revision window. Outputs: `GitEvidence[]` with commit SHA, author date, modified line ranges, and churn score.
- **Error handling:** Non-Git directories produce a structured non-fatal diagnostic (`GitUnavailable`) and set Git weight contribution to `0`.
- **Acceptance criteria:** Accurately maps renamed files and modified lines to enclosing C++ functions; zero external `git` CLI spawning required for core queries.
- **Test cases:** Recent commit modifying suspect function; commit renaming file; shallow clone handling; non-Git directory fallback.
- **Performance considerations:** Bounded commit traversal depth (configurable via `.codecourt.json`) prevents scanning 100k+ commits unnecessarily.
- **Known limitations:** Shallow clones limit historical bisect and churn accuracy.

### CF-03: Stack Trace Analysis
- **Purpose:** Parse, demangle, normalize, and symbolize crash and test-failure stack traces across platforms.
- **Architecture:** `StackTraceParser` uses RE2 regex profiles (GCC/Clang/MSVC/LLDB/AddressSanitizer) and LLDB symbolizers to build ordered `StackFrame` lists, separating user-project frames from standard library/runtime frames.
- **Dependencies:** RE2, LLDB (optional symbol enrichment), Project Scanner.
- **Inputs and outputs:** Inputs: raw trace text or crash dump path. Outputs: normalized `StackFrame[]` with file, line, function signature, and frame index.
- **Error handling:** Unrecognized lines are preserved as raw `unparsed_lines` rather than crashing; missing debug symbols fall back to mangled symbol names.
- **Acceptance criteria:** Extracts frame #0..#N file/line/function for Clang/GCC/MSVC traces and filters system frames accurately.
- **Test cases:** Clang ASan trace; MSVC PDB trace; LLDB backtrace; truncated/corrupted trace log.
- **Performance considerations:** Pre-compiled RE2 automata parse multi-megabyte crash logs in linear time.
- **Known limitations:** Heavily optimized (`-O3` without `-g` / `-fno-omit-frame-pointer`) binaries may omit intermediate frames.

### CF-04: AST Analysis
- **Purpose:** Extract precise C++ function boundaries, call expressions, control-flow branches, arithmetic/cast operations, and variable mutations.
- **Architecture:** `ASTProcessor` uses Clang LibTooling (`compile_commands.json`) and Clang AST visitors to index translation units relevant to the crime scene and witness files.
- **Dependencies:** Clang LibTooling, Clang AST, Project Scanner.
- **Inputs and outputs:** Inputs: `compile_commands.json`, target source files. Outputs: `FunctionSymbol[]`, call edges, and suspicious AST pattern annotations (e.g., narrowing conversions, unchecked bounds).
- **Error handling:** Missing `compile_commands.json` triggers fallback to `ProjectScanner` heuristics and logs a `doctor` recommendation; syntax errors in unrelated files do not halt target TU analysis.
- **Acceptance criteria:** Correctly resolves overloaded C++ methods, templates, and namespaces to exact file:line spans.
- **Test cases:** Template method resolution; implicit float-to-int narrowing detection; off-by-one loop bound AST detection.
- **Performance considerations:** Lazily parses only crime-scene and k-hop neighbor translation units unless full-project scan is requested.
- **Known limitations:** Initial support covers C++ only; requires valid compilation flags for full macro/template expansion.

### CF-05: Execution Timeline
- **Purpose:** Reconstruct a chronological timeline combining commit events, test invocations, recorded execution events, and failure termination.
- **Architecture:** `ExecutionTimeline` merges timestamped or sequence-ordered events from test runners, trace records, and Git history into a unified event stream.
- **Dependencies:** Stack Trace Parsing, Test Result Analysis, Git History Analysis, Local Storage.
- **Inputs and outputs:** Inputs: trace frames, test execution logs, optional Perfetto/local trace records, Git timestamps. Outputs: ordered `TimelineEvent[]`.
- **Error handling:** Missing wall-clock timestamps fall back to logical sequence numbers; out-of-order events are flagged with `clock_skew` metadata.
- **Acceptance criteria:** Displays ordered sequence from test start through intermediate witnesses to crime scene failure.
- **Test cases:** Multi-step function call sequence; interleaved Git edit + failing test run; missing timestamps fallback.
- **Performance considerations:** Streams timeline entries without loading multi-GB external trace files into RAM simultaneously.
- **Known limitations:** Fine-grained instruction ordering requires recorded execution events or debugger traces.

### CF-06: Suspect Ranking
- **Purpose:** Deterministically rank candidate suspect functions using the 6-factor evidence model and Defence deductions.
- **Architecture:** `EvidenceRanker` aggregates deduplicated `EvidenceItem`s per suspect, computes weighted sub-scores (`25+20+15+15+20+5 = 100`), subtracts Defence penalties, and applies `INCONCLUSIVE` thresholds.
- **Dependencies:** Evidence Collection, Contradiction Detection, Hypothesis Evaluation.
- **Inputs and outputs:** Inputs: candidate `Suspect[]`, `EvidenceItem[]`. Outputs: sorted `RankedSuspect[]` with full score breakdown or `INCONCLUSIVE` status.
- **Error handling:** Zero suspects or insufficient total evidence transitions case to `INCONCLUSIVE` cleanly.
- **Acceptance criteria:** Produces identical rankings given identical inputs across Windows, Linux, and macOS; `CC-2026-00142` style breakdown matches [RANKING_ALGORITHM.md](RANKING_ALGORITHM.md).
- **Test cases:** All 10 Controlled Testing Scenarios; tie-breaking determinism; `INCONCLUSIVE` on empty evidence.
- **Performance considerations:** O(S · E) in-memory scoring completes in milliseconds after evidence collection.
- **Known limitations:** Heuristic score is not a statistical probability.

### CF-07: Evidence Graph
- **Purpose:** Model and visualize relationships linking the Case, Crime Scene, Suspects, Witnesses, Prosecutor/Defence evidence, and commits.
- **Architecture:** `Graph` module builds a typed directed graph serialized to JSON and exported via Graphviz DOT/SVG for CLI and Digital Courtroom rendering.
- **Dependencies:** Evidence Collection, Function Dependency Graph, Graphviz.
- **Inputs and outputs:** Inputs: `Case`, `EvidenceItem[]`, `Suspect[]`. Outputs: `evidence_graph.json`, `.dot`, and rendered SVG/Qt scene model.
- **Error handling:** Disconnected nodes are retained as isolated subgraphs; missing Graphviz binary falls back to built-in Qt/JSON graph layout.
- **Acceptance criteria:** Every score factor in a Verdict traces back to at least one edge in the Evidence Graph.
- **Test cases:** Multi-suspect shared witness graph; Defence contradiction edge rendering; cyclic call graph safety.
- **Performance considerations:** Caps default graph expansion at configurable k-hop depth to keep large codebases readable.
- **Known limitations:** Extremely dense template call graphs require node collapsing in UI view.

### CF-08: Regression Investigation
- **Purpose:** Identify whether a failure was absent in earlier revisions and isolate the commit(s) that introduced it.
- **Architecture:** Combines `GitHistoryAnalyzer` diffs with `ReproductionEngine` revision checkouts inside isolated copies.
- **Dependencies:** Git History Analysis, Failure Reproduction, Code Coverage Analysis.
- **Inputs and outputs:** Inputs: failing test, revision range (`--revision` or auto-window). Outputs: candidate introducing commit(s) and diff evidence.
- **Error handling:** Build failures on historical commits mark revisions `untestable/skipped` rather than misattributing failure.
- **Acceptance criteria:** Pinpoints the exact breaking commit in the "Regression in a calculator function" controlled scenario.
- **Test cases:** Single-commit regression; multi-commit refactor with build break in middle; no-regression baseline.
- **Performance considerations:** Uses binary search (Automated Regression Bisect) and incremental build reuse where safe.
- **Known limitations:** Cannot test revisions whose external dependencies are no longer buildable locally.

### CF-09: Failure Reproduction
- **Purpose:** Verify that an observed failure can be deterministically triggered in an isolated copy of the project.
- **Architecture:** `ReproductionEngine` clones/copies the workspace to a sandbox directory, executes the build/test command with `--timeout` and resource limits, and captures exit codes, stdout/stderr, and crash signals.
- **Dependencies:** Platform Abstraction, Project Scanner, Test Result Analysis.
- **Inputs and outputs:** Inputs: `Case`, build/test command, optional `--input` or `--revision`. Outputs: `ReproductionResult` (reproduced/passed/timed_out/build_failed) updating case status to `REPRODUCED` or `INCONCLUSIVE`.
- **Error handling:** Enforces hard timeouts and memory caps; cleans up sandbox directories safely on cancellation or failure.
- **Acceptance criteria:** Isolated reproduction never mutates the user's active working tree.
- **Test cases:** Deterministic crash reproduction; failing unit test reproduction; timeout termination; `--dry-run` plan preview.
- **Performance considerations:** Uses shallow local file copies / hardlink-safe staging and parallel `std::thread` limits.
- **Known limitations:** Hardware-dependent or live-network failures may fail local reproduction.

### CF-10: Contradiction Detection
- **Purpose:** Actively discover **Defence** evidence that undermines a suspect's culpability and keep conflicting jury findings visible.
- **Architecture:** `ContradictionDetector` checks whether a suspect was uncovered by failing tests, covered exclusively by passing tests, unchanged across the regression window, or unaffected under counterfactual revert.
- **Dependencies:** Code Coverage Analysis, Git History Analysis, Failure Reproduction.
- **Inputs and outputs:** Inputs: `Suspect`, `EvidenceItem[]`. Outputs: `DefenceEvidence[]` and negative score adjustments.
- **Error handling:** Missing coverage or Git data never counts as Defence—only positive contradictory evidence triggers penalties.
- **Acceptance criteria:** Suspects proven unexecuted during the failing test receive Defence deductions and drop in rank.
- **Test cases:** Passing test covers suspect identically; suspect untouched since last known-good commit; conflicting jury outputs preserved.
- **Performance considerations:** Evaluates Defence rules in parallel with Prosecutor collection.
- **Known limitations:** Partial coverage instrumentation can limit visibility into inlined helper functions.

### CF-11: Case History
- **Purpose:** Persist, index, query, and audit all historical investigations and status transitions across a project.
- **Architecture:** `CaseManager` + `LocalStorage` maintain an atomic case index and immutable append-only audit events (`CREATED`..`CLOSED`/`REOPENED`).
- **Dependencies:** Case Management, Local Storage.
- **Inputs and outputs:** Inputs: CLI `codecourt cases` / GUI filters (status, date, file, Bug DNA). Outputs: case list table or JSON array.
- **Error handling:** Corrupted individual case files are quarantined with diagnostics without breaking listing of healthy cases.
- **Acceptance criteria:** Preserves full case timeline across restarts, crashes, `close`, and `reopen` appeals.
- **Test cases:** List 100+ historical cases; filter by `INCONCLUSIVE`; reopen `CLOSED` case.
- **Performance considerations:** Uses lightweight `index.json` summary cache to avoid parsing every full evidence graph on list operations.
- **Known limitations:** Local-only index (shared team histories require Case Export or post-1.0 enterprise sync).

### CF-12: Case Comparison
- **Purpose:** Diff two investigations (`codecourt compare`) to surface shared suspects, overlapping evidence, differing timelines, and Bug DNA similarity.
- **Architecture:** Loads two `Case` records, aligns `EvidenceItem`s, `StackFrame`s, and `RankedSuspect`s, and computes structural and commit overlap.
- **Dependencies:** Case Management, Evidence Graph, Bug DNA.
- **Inputs and outputs:** Inputs: two Case IDs. Outputs: structured comparison diff (CLI table, `--json`, or GUI side-by-side).
- **Error handling:** Missing or incompatible schema versions trigger explicit migration or validation errors.
- **Acceptance criteria:** Clearly highlights identical root-cause suspects vs. divergent failure triggers.
- **Test cases:** Compare two discount bugs; compare pre-fix vs. post-fix appeal; compare unrelated cases.
- **Performance considerations:** Compares indexed hashes before loading full AST payloads.
- **Known limitations:** Meaningful comparison requires both cases to have completed at least evidence collection.

### CF-13: Fix Verification
- **Purpose:** Independently verify that a developer's code fix resolves the reproduced failure without breaking related tests.
- **Architecture:** `FixVerifier` (`codecourt verify-fix`) re-runs the original failing test, minimal reproduction inputs, and Fix Impact Analysis recommended regression tests, transitioning status from `AWAITING_FIX` → `FIX_VERIFIED` → `CLOSED`.
- **Dependencies:** Failure Reproduction, Test Result Analysis, Fix Impact Analysis.
- **Inputs and outputs:** Inputs: Case ID, updated working tree. Outputs: `VerificationResult` (pass/fail per test, regression check summary).
- **Error handling:** If the target test still fails or a regression test breaks, case remains `AWAITING_FIX` (or transitions to `REOPENED` if previously closed) with new failure evidence attached.
- **Acceptance criteria:** Never marks `FIX_VERIFIED` unless the exact failing scenario now passes deterministically.
- **Test cases:** Valid fix passes target + impact tests; incomplete fix fails; fix passes target but introduces regression.
- **Performance considerations:** Runs targeted impact tests first before optional full-suite confirmation.
- **Known limitations:** Verification strength depends on available test coverage around the modified function.

### CF-14: Report Generation (HTML, Markdown, JSON)
- **Purpose:** Export human-readable and machine-parseable investigation reports summarizing crime scene, suspects, Prosecutor/Defence evidence, Parallel Jury verdicts, and counterfactual results.
- **Architecture:** `ReportGenerator` renders templates from canonical `Case` + `JuryReport` data models into standalone HTML (self-contained CSS, offline-viewable), GitHub-flavored Markdown, and schema-validated JSON.
- **Dependencies:** Case Management, Evidence Ranking, Report Generation.
- **Inputs and outputs:** Inputs: Case ID, `--format html|md|json`, `--output` path. Outputs: written report file (or stdout).
- **Error handling:** Atomic file writes; invalid output paths return non-zero exit code with clear message.
- **Acceptance criteria:** HTML report renders cleanly offline with zero external CDN links; JSON passes `schemas/report.schema.json`.
- **Test cases:** Generate HTML, Markdown, and JSON for `CC-2026-00142` sample; handle `INCONCLUSIVE` report gracefully.
- **Performance considerations:** Streaming serialization handles large evidence sets in `< 200 ms`.
- **Known limitations:** Static HTML/Markdown reports omit interactive Qt timeline scrubbing (link to Case Export for re-opening in GUI).

### CF-15: Offline Operation
- **Purpose:** Guarantee every core investigation, ranking, reproduction, GUI, and documentation workflow runs without network access.
- **Architecture:** Compile-time and runtime isolation: zero HTTP clients in `codecourt_core`, local vcpkg/CMake dependencies, offline HTML/SVG assets, and local MkDocs/Doxygen bundle.
- **Dependencies:** All 20 modules.
- **Inputs and outputs:** Inputs: local files only. Outputs: local case files and reports only.
- **Error handling:** Any attempted network access in core tests fails CI via threat-model checks.
- **Acceptance criteria:** Full end-to-end investigation succeeds inside a network-disabled container/sandbox.
- **Test cases:** Run all 10 Controlled Testing Scenarios with network interface disabled.
- **Performance considerations:** Zero network latency yields predictable local execution times.
- **Known limitations:** Remote issue-tracker links or remote Git fetches must be performed externally by the user before `codecourt` runs.

---

## Part 2: Unique Differentiating Features (4) & Flagship Engine (1)

### DF-01: Digital Courtroom (15-Page Qt6/QML Desktop GUI)
- **Purpose:** Provide an interactive forensic workbench presenting cases as a Digital Courtroom—showing accused functions, Prosecutor/Defence evidence, execution timeline, Git history, dependencies, counterfactual experiments, and verdicts.
- **Architecture:** `apps/desktop` binds Qt6/QML view-models directly to `codecourt_core` via a non-blocking worker thread bridge. Features a modern dark theme (graphite backgrounds `#181A1F`/`#21242B`, amber highlights `#F59E0B`, green verified `#10B981`, red failure `#EF4444`) and an optional high-contrast light theme.
- **15 Required Pages:**
  1. `Dashboard` — Active cases, recent verdicts, quick failure import, Bug Family Tree summary
  2. `New Investigation` — Guided case creation (project, test target, trace/log import, `--dry-run` preview)
  3. `All Cases` — Searchable/filterable table across all 10 case statuses
  4. `Digital Courtroom` — Central courtroom view (Crime Scene, Judge Verdict, Prosecutor vs. Defence columns, Parallel Jury panel)
  5. `Suspect Ranking` — 6-factor score breakdown bars (`25/20/15/15/20/5`), Defence penalties, confidence details
  6. `Evidence Explorer` — Inspect raw logs, AST matches, diffs, and coverage slices
  7. `Source Code Viewer` — Syntax-highlighted C++ viewer with Evidence Heatmap & crime-scene line markers
  8. `Git History` — Commit timeline, line blame, churn, and regression bisect results
  9. `Execution Timeline` — Interactive chronological trace, witness calls, Memory & Thread timelines
  10. `Dependency Graph` — Interactive Graphviz/QML caller-callee and Bug Relationship Graphs
  11. `Reproduction Lab` — Run and inspect the 4 Counterfactual Debugging experiments and Minimal Reproduction
  12. `Fix Verification` — Test proposed working-tree fixes, view Fix Impact Analysis, and close cases
  13. `Reports` — Live preview and export to HTML, Markdown, JSON, and Case Export bundles
  14. `Settings` — Theme toggle (Dark/Light), resource limits, tool paths, `.codecourt.json` editor, Plugin manager
  15. `About` — Version, Apache 2.0 license, offline docs launcher, environment `doctor` status
- **Dependencies:** Qt6, QML, `codecourt_core`, Graphviz.
- **Inputs and outputs:** Inputs: local case store and user actions. Outputs: live UI state, case updates, exported reports.
- **Error handling:** Long analyses run asynchronously with cancel button and crash-safe state reload.
- **Acceptance criteria:** All 15 pages navigate cleanly, render both dark and light themes, and stay responsive during background investigations.
- **Test cases:** QML component tests, theme contrast checks, background cancellation test, headless smoke launch (`codecourt gui`).
- **Performance considerations:** Virtualized list models handle 10,000+ timeline/evidence rows without UI frame drops.
- **Known limitations:** Requires Qt6 runtime libraries on desktop platforms (not needed for headless CLI usage).

### DF-02: Counterfactual Debugging
- **Purpose:** Test causal hypotheses in isolated project copies rather than relying solely on static correlation.
- **Architecture:** `ReproductionEngine` creates lightweight isolated project copies and executes 4 counterfactual probes:
  1. **Previous implementation pass check:** Re-run failing test against an earlier commit/function body.
  2. **Input perturbation check:** Vary inputs (or shrink inputs) to verify sensitivity boundary.
  3. **Configuration difference check:** Compare supported build/runtime configs (e.g., Debug vs. Release, float/currency flags).
  4. **Targeted revert check:** Revert a single candidate commit or hunk and test whether failure disappears.
- **Dependencies:** Failure Reproduction, Git History Analysis, Platform Abstraction.
- **Inputs and outputs:** Inputs: Case, Suspect, candidate commit/input/config. Outputs: `CounterfactualResult[]` feeding the `20`-point Reproduction Evidence factor.
- **Error handling:** Timeouts, build errors, or disk limits abort only the isolated experiment and log `COUNTERFACTUAL_INCONCLUSIVE`.
- **Acceptance criteria:** Reverting the breaking commit in Scenario 9 ("Regression in a calculator function") passes the test in isolation and awards reproduction evidence.
- **Test cases:** 4 counterfactual modes across `examples/`; sandbox cleanup on `SIGINT`.
- **Performance considerations:** Reuses build artifacts cautiously only when ABI/flags match; otherwise performs clean isolated build.
- **Known limitations:** Multi-hour full-project rebuilds may exceed interactive budgets without ccache/incremental presets.

### DF-03: Bug Family Tree
- **Purpose:** Cluster recurring historical failures into an interpretable hierarchical taxonomy of bug patterns.
- **Architecture:** Uses Bug DNA fingerprints, AST failure signatures, and crime-scene categories to organize cases into parent-child family trees (e.g., `Calculation Error` → `Decimal Precision` / `Incorrect Discount` → `Invoice Failure` / `Checkout Failure` → `Payment Test Failure`).
- **Dependencies:** Bug DNA, Case History, Graph module.
- **Inputs and outputs:** Inputs: historical `Case[]` in local store. Outputs: hierarchical `FamilyTreeNode` JSON + interactive GUI tree view.
- **Error handling:** Unclassified cases group under `Uncategorized` until sufficient DNA attributes exist.
- **Acceptance criteria:** Groups related calculation and regression cases deterministically without external ML APIs.
- **Test cases:** Cluster 10 controlled scenarios into Calculation, Boundary/Loop, Formatting, and Regression families.
- **Performance considerations:** Incremental tree update upon `Case` completion.
- **Known limitations:** Meaningful clusters require multiple historical cases in the local store.

### DF-04: Evidence-Based Ranking
- **Purpose:** Compute an auditable, deterministic `0–100` heuristic evidence score for each suspect using fixed weights and explicit contradiction deductions.
- **Architecture:**
  - **Stack trace involvement:** `25`
  - **Failed test coverage:** `20`
  - **Relevant Git changes:** `15`
  - **Dependency proximity:** `15`
  - **Reproduction evidence:** `20`
  - **Similar previous failures:** `5`
  - **Total max raw score:** `100`
  - **Contradictory (Defence) evidence:** subtracts penalty points.
  - **Insufficient evidence guard:** returns `INCONCLUSIVE` when top score or evidence coverage falls below threshold.
- **Dependencies:** All evidence analyzers and Contradiction Detection.
- **Inputs and outputs:** Inputs: deduplicated `EvidenceItem[]`. Outputs: `RankedSuspect[]` (e.g., `CC-2026-00142`: `BillingEngine::calculateTotal()` at `src/billing.cpp:184` → `89/100`).
- **Error handling:** Explicitly labels output as *Heuristic Evidence Score (not statistical probability)*.
- **Acceptance criteria:** Exact weight math verified by unit tests; `INCONCLUSIVE` returned when evidence is sparse.
- **Test cases:** Full-evidence `89/100` case; Defence penalty demotion; `INCONCLUSIVE` low-evidence case.
- **Performance considerations:** Deterministic floating-free or fixed-precision integer arithmetic prevents cross-platform rounding drift.
- **Known limitations:** Weights are domain-tuned heuristics, not probabilistic posteriors.

### FL-01: Parallel Jury Engine (Flagship Addition)
- **Purpose:** Evaluate every suspect through five independent analytical juries running concurrently while preventing shared-evidence score inflation and keeping disagreements visible.
- **Architecture:**
  1. **Git History Jury** (commit diffs, churn, blame)
  2. **Execution Jury** (stack frames, crash signals, execution sequence)
  3. **Source Code Jury** (Clang AST patterns, arithmetic/casts, bounds)
  4. **Test Coverage Jury** (`llvm-cov` failing vs. passing slice exclusivity)
  5. **Regression Jury** (historical baseline & counterfactual bisect checks)
  All five feed an **Evidence Evaluation** arbiter that deduplicates shared underlying `EvidenceArtifactId`s and emits a **Final Investigation Report** (e.g., `calculateTotal()` Jury Report: `4/5` supporting, `87/100`, with any dissenting jury preserved visibly).
- **Dependencies:** `std::thread` worker pool, all 5 analyzer domains, Evidence Ranking.
- **Inputs and outputs:** Inputs: `Case` + collected artifacts. Outputs: `JuryReport` containing 5 `JuryVerdict`s, conflict list, deduplicated score.
- **Error handling:** If a jury lacks input (e.g., no Git repo), it returns `ABSTAINED` rather than `AGAINST` or `FOR`.
- **Acceptance criteria:** Two juries citing the exact same stack frame or commit contribute its weight only once; conflicting jury verdicts appear verbatim in CLI/GUI/Report outputs.
- **Test cases:** 4/5 supporting + 1 conflicting scenario; deduplication unit test proving identical evidence cited by 2 juries does not double-count; thread-safety stress test.
- **Performance considerations:** Runs all 5 juries in parallel on the bounded worker pool.
- **Known limitations:** Requires multi-core CPU for peak speedup (degrades gracefully to sequential execution when `--threads 1` or single-core).

---

## Part 3: 20 Additional Advanced Features

### AF-01: Bug DNA
- **Purpose:** Generate deterministic structural + behavioral fingerprints for recurring failures.
- **Architecture:** Hashes normalized stack signature, AST fault pattern, and failure symptom category into a stable `BugDNA` token.
- **Dependencies:** AST Processing, Stack Trace Parsing, Case History.
- **Inputs and outputs:** Inputs: `Case` evidence. Outputs: `bug_dna` hash + attribute vector.
- **Error handling:** Partial evidence generates a partial DNA tag marked `low_specificity`.
- **Acceptance criteria:** Identical bug shapes across renamed variables/files yield high DNA similarity.
- **Test cases:** Two decimal precision bugs produce matching family DNA prefix.
- **Performance considerations:** O(1) hash comparison against case index.
- **Known limitations:** Completely novel crash without AST/stack context yields weak DNA.

### AF-02: Automated Regression Bisect
- **Purpose:** Automatically locate the earliest failing revision in tested Git history.
- **Architecture:** Binary-searches commit ranges in isolated project copies using `libgit2` + `ReproductionEngine`.
- **Dependencies:** Git History Analysis, Failure Reproduction.
- **Inputs and outputs:** Inputs: good/bad commit bounds or window size, test target. Outputs: culprit commit SHA + bisect trace.
- **Error handling:** Unbuildable commits are skipped (`git bisect skip` semantics) without aborting bisect.
- **Acceptance criteria:** Finds exact culprit commit in `O(log N)` isolated runs.
- **Test cases:** Linear history bisect; skip unbuildable intermediate commit.
- **Performance considerations:** Capped by `--timeout` and max bisect steps.
- **Known limitations:** Non-monotonic flaky tests must be filtered by Flaky Test Detector first.

### AF-03: Execution Replay
- **Purpose:** Step through supported recorded execution events leading up to a failure.
- **Architecture:** Reads recorded event logs (LLDB trace checkpoints / Perfetto / local instrumentation) into `ExecutionTimeline`.
- **Dependencies:** Execution Timeline, Local Storage.
- **Inputs and outputs:** Inputs: recorded execution log. Outputs: step-by-step state/call sequence in CLI/GUI.
- **Error handling:** Missing payload fields render structural call order without inventing variable values.
- **Acceptance criteria:** Users can step forward/backward across recorded events in `Execution Timeline` UI page.
- **Test cases:** Replay 50-event recorded trace; handle truncated tail event.
- **Performance considerations:** Indexed random-access file offsets keep memory flat.
- **Known limitations:** Does not provide full reverse-debugging unless recorded execution data was captured.

### AF-04: Code Witness
- **Purpose:** Identify functions invoked immediately before the failure that acted as innocent or contributory witnesses.
- **Architecture:** Intersects `ExecutionTimeline` and `FunctionDependencyGraph` callers/callees of the crime scene.
- **Dependencies:** Execution Timeline, Function Dependency Graph.
- **Inputs and outputs:** Inputs: crime scene function, timeline. Outputs: `Witness[]` with role (`caller`, `data_provider`, `sibling_test`).
- **Error handling:** Excluded system/STL boilerplate functions are hidden by default unless `--verbose`.
- **Acceptance criteria:** Lists immediate callers and sibling tests in Digital Courtroom.
- **Test cases:** Caller transforms input before crime scene; witness test confirms partial invariant.
- **Performance considerations:** Bounded 2-hop graph query.
- **Known limitations:** Dynamic function pointers/virtual dispatch without runtime traces rely on conservative AST call-graph edges.

### AF-05: Evidence Heatmap
- **Purpose:** Visually highlight source lines and files with concentrated Prosecutor vs. Defence evidence weight.
- **Architecture:** Aggregates per-line evidence contributions onto source ranges for the `Source Code Viewer` and HTML report.
- **Dependencies:** AST Processing, Evidence Collection, Desktop UI / Reports.
- **Inputs and outputs:** Inputs: `Case` evidence + source file. Outputs: line-level intensity map (`[0.0..1.0]`, Prosecutor/Defence polarity).
- **Error handling:** Unmapped lines default to neutral intensity `0`.
- **Acceptance criteria:** `src/billing.cpp:184` displays peak amber/red intensity in `CC-2026-00142`.
- **Test cases:** Multi-line diff + stack frame overlap scoring.
- **Performance considerations:** Computed per viewed file on demand.
- **Known limitations:** Requires line-accurate source mapping (`-g` / AST).

### AF-06: Bug Relationship Graph
- **Purpose:** Connect related historical cases sharing suspects, files, commits, or Bug DNA.
- **Architecture:** Builds cross-case graph edges stored in local index and rendered via Graphviz / QML.
- **Dependencies:** Case History, Bug DNA, Graph module.
- **Inputs and outputs:** Inputs: local case store. Outputs: cross-case relationship graph.
- **Error handling:** Isolated singletons remain valid graph nodes.
- **Acceptance criteria:** Links recurring failures in the same module into visible clusters.
- **Test cases:** 5 related checkout/invoice cases linked by shared `BillingEngine` suspect.
- **Performance considerations:** Cached adjacency list updated on case close/update.
- **Known limitations:** Cross-repository graphs require consolidated local case store.

### AF-07: Flaky Test Detector
- **Purpose:** Detect inconsistent pass/fail test behavior before misattributing a suspect.
- **Architecture:** Runs target test `N` times in isolation (or analyzes imported multi-run history) to compute pass/fail variance.
- **Dependencies:** Failure Reproduction, Test Result Analysis.
- **Inputs and outputs:** Inputs: test target, repeat count. Outputs: flakiness classification (`DETERMINISTIC_FAIL`, `FLAKY`, `DETERMINISTIC_PASS`).
- **Error handling:** Aborts early if resource timeout is reached, marking partial repeat count.
- **Acceptance criteria:** Flags intermittent test failures and adjusts `Reproduction` confidence downward.
- **Test cases:** 3/5 pass-fail test flagged `FLAKY`; 5/5 fail flagged `DETERMINISTIC_FAIL`.
- **Performance considerations:** Configurable repeat count (`N=3..10`) balances speed and detection.
- **Known limitations:** Extremely rare flakes (`<1%`) may escape small local repeat counts.

### AF-08: Memory Timeline
- **Purpose:** Visualize recorded object allocations, reallocations, and lifetimes leading to a failure.
- **Architecture:** Ingests recorded allocator/ASan/Perfetto memory events and aligns them with the `ExecutionTimeline`.
- **Dependencies:** Execution Timeline, Trace Parser, Perfetto (optional).
- **Inputs and outputs:** Inputs: recorded allocation trace. Outputs: object lifetime tracks.
- **Error handling:** Absent allocation traces hide the Memory Timeline track gracefully with a hint.
- **Acceptance criteria:** Highlights use-after-free or unexpected allocation spikes in supported traces.
- **Test cases:** Recorded ASan alloc/free pair rendered on timeline.
- **Performance considerations:** Aggregates small transient allocations by call site when event counts exceed threshold.
- **Known limitations:** Requires recorded memory trace instrumentation; not generated from static source alone.

### AF-09: Thread Timeline
- **Purpose:** Visualize recorded concurrent thread execution, lock waits, and cross-thread failure context.
- **Architecture:** Parses thread IDs and timestamps from recorded traces (LLDB/Perfetto/local OTel) into parallel swimlanes.
- **Dependencies:** Execution Timeline, Trace Parser.
- **Inputs and outputs:** Inputs: multi-thread trace log. Outputs: per-thread timeline swimlanes.
- **Error handling:** Single-threaded runs display a single unified lane.
- **Acceptance criteria:** Clearly distinguishes failing thread from background worker threads.
- **Test cases:** 4-thread trace with failure on worker #2.
- **Performance considerations:** Windowed viewport rendering in QML.
- **Known limitations:** Data-race causality requires recorded thread/TSan events.

### AF-10: Performance Regression Court
- **Purpose:** Investigate unexpected latency or throughput slowdowns as courtroom cases.
- **Architecture:** Compares baseline vs. regressed execution timing (CTest/Google Benchmark JSON) alongside Git churn and AST loop/allocation complexity.
- **Dependencies:** Git History, AST Processing, Benchmarks/Test Analysis.
- **Inputs and outputs:** Inputs: baseline & current timing metrics. Outputs: ranked slowdown suspects (commits/functions).
- **Error handling:** Noisy micro-deltas below configured variance threshold return `INCONCLUSIVE`.
- **Acceptance criteria:** Identifies commit adding `O(N^2)` loop or extra copy in benchmark fixture.
- **Test cases:** Google Benchmark JSON regression comparison.
- **Performance considerations:** Runs isolated timing checks single-threaded to reduce noise.
- **Known limitations:** Shared noisy host CPUs can obscure subtle (<5%) regressions.

### AF-11: Duplicate Case Detection
- **Purpose:** Detect when a newly created failure matches a previously investigated case.
- **Architecture:** Compares Bug DNA, top stack frames, and crime-scene symbol against `.codecourt/` history on case creation.
- **Dependencies:** Bug DNA, Case History, Stack Trace Analysis.
- **Inputs and outputs:** Inputs: new `Case`. Outputs: `similar_cases[]` with similarity score and previous Verdict.
- **Error handling:** Never suppresses creation of the new case; attaches links and awards `Similar previous failures` (`5` pts max).
- **Acceptance criteria:** Automatically links duplicate failure reports to prior closed/open cases.
- **Test cases:** Re-triggering identical failure links to prior case with match note.
- **Performance considerations:** Fast index lookup in `< 20 ms`.
- **Known limitations:** Completely different call paths to the same bug may score lower similarity.

### AF-12: Minimal Reproduction
- **Purpose:** Automatically shrink failing inputs while preserving the exact failure signature.
- **Architecture:** Implements deterministic delta debugging (ddmin) over structured test inputs or CLI argument payloads inside `ReproductionEngine`.
- **Dependencies:** Failure Reproduction, Stack Trace Analysis.
- **Inputs and outputs:** Inputs: failing `--input` file/args. Outputs: minimized failing input artifact + delta log.
- **Error handling:** Stops safely at timeout or when no smaller slice preserves the failure signature.
- **Acceptance criteria:** Reduces multi-line failing input to minimal triggering subset.
- **Test cases:** Shrink 100-item order array to 2-item discount boundary failure.
- **Performance considerations:** Bounded iteration budget respects `--timeout`.
- **Known limitations:** Requires an explicit replayable `--input` driver.

### AF-13: Fix Impact Analysis
- **Purpose:** Identify tests and downstream functions potentially affected by a proposed fix before closing a case.
- **Architecture:** Traverses `FunctionDependencyGraph` reverse edges from modified AST functions to reachable unit tests.
- **Dependencies:** Function Dependency Graph, AST Processing, Code Coverage Analysis.
- **Inputs and outputs:** Inputs: modified files/functions in working tree. Outputs: impacted symbol list + affected tests.
- **Error handling:** Unindexed dynamic calls warn user to run full test suite.
- **Acceptance criteria:** Surfaces all tests covering modified `calculateTotal()` paths.
- **Test cases:** Modify shared helper -> lists 3 downstream test suites.
- **Performance considerations:** Reverse BFS over local dependency graph in `< 50 ms`.
- **Known limitations:** Function-pointer / reflection dispatch may miss edges without coverage data.

### AF-14: Case Export
- **Purpose:** Package a complete, portable investigation bundle for offline sharing or archival.
- **Architecture:** Exports sanitized case JSON, evidence snapshots, graphs, and reports into a self-contained directory/archive.
- **Dependencies:** Local Storage, Report Generation.
- **Inputs and outputs:** Inputs: Case ID, export path, redaction options. Outputs: portable bundle loadable via `codecourt import`.
- **Error handling:** Validates archive integrity via SHA-256 manifest on import; rejects path traversal entries.
- **Acceptance criteria:** Exported bundle opens cleanly on another OS/machine offline.
- **Test cases:** Export on Linux, import and inspect on Windows.
- **Performance considerations:** Excludes large temporary reproduction build directories from bundles.
- **Known limitations:** Users remain responsible for reviewing proprietary code snippets before external sharing.

### AF-15: Interactive Debugging
- **Purpose:** Allow engineers to navigate recorded execution frames, source lines, and symbol relationships seamlessly from Digital Courtroom or LLDB bridge.
- **Architecture:** Connects `Source Code Viewer`, `Execution Timeline`, and optional local `LLDB` session inspection.
- **Dependencies:** Desktop GUI, Execution Timeline, LLDB.
- **Inputs and outputs:** Inputs: selected frame/line/event. Outputs: synchronized variable/source/call context.
- **Error handling:** Gracefully degrades to static AST + trace inspection if `LLDB` is absent.
- **Acceptance criteria:** Clicking any timeline event or stack frame jumps directly to exact AST span and evidence panel.
- **Test cases:** Synchronized navigation across Courtroom, Timeline, and Source Viewer.
- **Performance considerations:** Lazy-loads AST symbol popovers on hover/click.
- **Known limitations:** Live process attach debugging is secondary to forensic post-failure analysis.

### AF-16: Bug Lifecycle Analytics
- **Purpose:** Compute local historical trends on recurring failure categories, time-to-reproduction, time-to-fix, and `INCONCLUSIVE` rates.
- **Architecture:** Aggregates timestamps, Bug Family Tree categories, and status durations from `CaseHistory`.
- **Dependencies:** Case History, Bug Family Tree.
- **Inputs and outputs:** Inputs: local case store. Outputs: analytics summary tables/charts in CLI `--json` and `Dashboard`.
- **Error handling:** Small sample sizes display raw counts without misleading percentages.
- **Acceptance criteria:** Reports accurate counts of open, reproduced, inconclusive, and closed cases.
- **Test cases:** 20-case synthetic history fixture analytics verification.
- **Performance considerations:** Computed from `index.json` metadata.
- **Known limitations:** Reflects only locally recorded cases.

### AF-17: Configuration Investigation
- **Purpose:** Compare test outcomes across supported build/runtime configurations (e.g., Debug vs. Release, compiler flags, locale/currency settings).
- **Architecture:** Runs `ReproductionEngine` across user-defined `.codecourt.json` configuration matrices and diffs pass/fail results.
- **Dependencies:** Failure Reproduction, Project Scanner.
- **Inputs and outputs:** Inputs: config matrix / CMakePresets. Outputs: pass/fail matrix and config-sensitive suspect notes.
- **Error handling:** Unavailable presets/compilers are reported as `SKIPPED` rather than failures.
- **Acceptance criteria:** Identifies failure reproducing under `-O2` or `Release` preset while passing under `Debug`.
- **Test cases:** Debug pass vs. Release fail comparison.
- **Performance considerations:** Parallelized across worker pool respecting memory limits.
- **Known limitations:** Cross-OS matrix checks require running on each target OS.

### AF-18: Test Recommendation
- **Purpose:** Suggest the most relevant existing regression tests (and missing boundary test suggestions) for a verified or proposed fix.
- **Architecture:** Ranks existing tests by coverage overlap and dependency distance to modified suspect functions.
- **Dependencies:** Code Coverage Analysis, Function Dependency Graph, Fix Impact Analysis.
- **Inputs and outputs:** Inputs: suspect function(s) / modified diff. Outputs: prioritized test execution list.
- **Error handling:** Falls back to directory/file naming proximity if coverage data is absent.
- **Acceptance criteria:** Recommends targeted tests before running entire multi-minute suites.
- **Test cases:** Fix in `src/billing.cpp` recommends `BillingTest.*` and `InvoiceTest.*`.
- **Performance considerations:** Pre-indexed coverage-to-test map.
- **Known limitations:** Cannot generate executable C++ test code automatically in v1.0.

### AF-19: Evidence Confidence Breakdown
- **Purpose:** Explain *why* every point in a suspect's score was awarded or deducted, and *why* a case was ruled `INCONCLUSIVE`.
- **Architecture:** Emits itemized factor weights (`25/20/15/15/20/5`), Defence deductions, shared-artifact deduplication notes, and missing-evidence gaps.
- **Dependencies:** Evidence Ranking, Parallel Jury Engine.
- **Inputs and outputs:** Inputs: `RankedSuspect`, `JuryReport`. Outputs: structured breakdown tree in CLI, GUI, and all 3 report formats.
- **Error handling:** Never hides zero-scoring or conflicting factors.
- **Acceptance criteria:** Every score sums exactly to its printed itemized factors and Defence deductions.
- **Test cases:** Audit `89/100` (`CC-2026-00142`) and `87/100` Jury Report arithmetic invariants.
- **Performance considerations:** Negligible overhead (emitted alongside ranking).
- **Known limitations:** Reflects deterministic rubric rules, not statistical confidence intervals.

### AF-20: Offline Investigation Assistant
- **Purpose:** Generate clear, deterministic, plain-language investigative summaries and next-step prompts locally without any AI API.
- **Architecture:** Template- and rule-driven narrative synthesizer translating `Case`, `EvidenceItem`s, `JuryReport`, and missing-evidence diagnostics into readable prose and suggested `codecourt` CLI commands.
- **Dependencies:** Evidence Confidence Breakdown, Report Generation.
- **Inputs and outputs:** Inputs: `Case`, `JuryReport`. Outputs: readable summary block and actionable next-step commands (e.g., "Run `codecourt reproduce --case ... --revision HEAD~2`").
- **Error handling:** Explicitly warns when evidence is insufficient (`INCONCLUSIVE`) and lists what additional artifact (coverage, Git history, debug symbols) would help.
- **Acceptance criteria:** Deterministic wording; 100% offline; zero hallucinated symbols or ungrounded claims.
- **Test cases:** Narrative output for `REPRODUCED` vs. `INCONCLUSIVE` cases.
- **Performance considerations:** Instantaneous string template assembly.
- **Known limitations:** Structured rule-based prose rather than conversational free-form chat.
