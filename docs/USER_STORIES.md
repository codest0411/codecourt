# User Stories

User stories for **CODECOURT** (`codecourt-engine`), organized by persona and mapped to priorities (`P0`–`P5`).

---

## Persona 1: C++ Application / Systems Developer

- **`US-001` (`P0`):** As a C++ developer, I want to run `codecourt investigate --test BillingTest.DiscountRounding` when a unit test fails so that a Case is automatically created and candidate suspect functions are ranked locally without leaving my terminal.
- **`US-002` (`P0`):** As a C++ developer, I want demangled, source-mapped stack traces correlated with Clang AST function boundaries so that I do not waste time decoding C++ template noise.
- **`US-003` (`P1`):** As a C++ developer, I want to see both **Prosecutor** (supporting) and **Defence** (contradictory) evidence for each suspect so that I know why a function is ranked high—or why another suspect was cleared.
- **`US-004` (`P1`):** As a C++ developer, I want CODECOURT to run **Counterfactual Debugging** in an isolated copy of my repo (e.g., reverting a recent commit or changing inputs) so I have concrete experimental proof before editing my working tree.
- **`US-005` (`P1`):** As a C++ developer, I want `codecourt verify-fix --case <id>` to check my fix against the original failure and impacted regression tests before transitioning the case to `FIX_VERIFIED` and `CLOSED`.
- **`US-006` (`P2`):** As a C++ developer, I want to launch `codecourt gui` and explore the **Digital Courtroom** (dark graphite theme with amber highlights, Evidence Heatmap, and Execution Timeline) when a multi-file bug is hard to follow in plain terminal text.

---

## Persona 2: QA / Release Engineer

- **`US-007` (`P0`):** As a QA engineer, I want `codecourt import` to ingest CTest, Catch2, GoogleTest, and crash logs into structured local cases so failures from CI or local runs share one audit trail.
- **`US-008` (`P1`):** As a QA engineer, I want the **Parallel Jury Engine** to expose disagreements across Git History, Execution, Source Code, Test Coverage, and Regression juries without artificially inflating scores from shared evidence.
- **`US-009` (`P2`):** As a QA engineer, I want to export standalone HTML, Markdown, and JSON reports (`codecourt report`) so I can attach clear forensic summaries to bug tickets.
- **`US-010` (`P3`):** As a QA engineer, I want **Flaky Test Detection** and **Automated Regression Bisect** so intermittent tests are separated from deterministic regressions before bisecting commits.
- **`US-011` (`P3`):** As a QA engineer, I want **Minimal Reproduction** to shrink large failing input files down to the smallest failing case.

---

## Persona 3: Air-Gapped / Security-Conscious Engineer

- **`US-012` (`P0`):** As an engineer in a restricted environment, I want CODECOURT to run 100% offline with zero paid AI APIs, zero external databases, and zero registration so proprietary C++ source code never leaves my workstation.
- **`US-013` (`P1`):** As an engineer running untrusted or crashing binaries, I want isolated reproduction workspaces with strict `--timeout`, memory, and `--dry-run` controls so investigations cannot hang or corrupt my primary repo.

---

## Persona 4: Tech Lead / Engineering Manager

- **`US-014` (`P3`):** As a tech lead, I want the **Bug Family Tree** and **Bug Lifecycle Analytics** to group recurring failures (e.g., `Calculation Error` → `Decimal Precision` / `Incorrect Discount`) so our team can eliminate systemic root causes.
- **`US-015` (`P4`):** As a tech lead, I want `--json` output, shell autocompletion, `.codecourt.json` profiles, and a Plugin SDK so we can integrate CODECOURT cleanly into internal C++ workflows.
