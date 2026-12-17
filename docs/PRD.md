# Product Requirements Document (PRD)

**Product:** CODECOURT — Automated Software Bug Investigation Engine (`codecourt-engine` / `codecourt`)  
**Version:** 1.0 Specification Baseline (`Planned`)  
**License:** Apache 2.0 (Core)

---

## 1. Executive Summary

CODECOURT is a local-first, cross-platform (Windows, Linux, macOS) C++20 debugging and failure investigation platform. It automates the collection and correlation of failed tests, stack traces, Clang AST structures, Git history (`libgit2`), execution timelines, and code coverage (`llvm-cov`) to rank candidate suspect functions, test counterfactual hypotheses in isolated copies, and verify fixes—presenting results in both a scriptable CLI and a 15-page Qt6/QML **Digital Courtroom** GUI.

---

## 2. Goals & Non-Goals

### Goals
- Reduce time-to-root-cause for ordinary C++ software correctness failures (crashes, failed unit tests, calculation errors, regressions).
- Provide transparent, deterministic **Heuristic Evidence Scores (0–100)** with explicit Prosecutor and Defence evidence attribution.
- Verify explanations using **Counterfactual Debugging** in isolated project copies.
- Operate **100% offline** with local case directories, no external databases, no paid AI APIs, and no registration.
- Deliver a shared C++20 core library backing 18 CLI commands and a 15-page Digital Courtroom desktop app.

### Non-Goals (v1.0)
- Autonomous code editing or silent auto-patching of user repositories.
- Cloud-hosted multi-tenant SaaS requirements for core debugging.
- Non-C++ language analysis in v1.0 (deferred to post-1.0 Plugin SDK adapters).
- Presenting heuristic scores as statistical probabilities.

---

## 3. Target Personas

1. **Systems / Application C++ Developer:** Wants rapid root-cause ranking when a Catch2/GoogleTest/CTest suite fails after recent commits.
2. **Release / QA Engineer:** Wants deterministic regression bisect, flaky test detection, and shareable HTML/Markdown/JSON investigation reports.
3. **Security / Air-Gapped Engineer:** Requires zero-network local diagnostics with verifiable atomic storage and resource-bounded sandboxes.
4. **Tooling / CI Maintainer:** Wants `--json` CLI outputs, exit codes, and `codecourt doctor` integration in local or self-hosted CI runners.

---

## 4. Product Scope Summary

| Category | Scope | Reference |
| :--- | :--- | :--- |
| **Core Features (15)** | Case creation, Git history, stack trace, AST, timeline, suspect ranking, evidence graph, regression, reproduction, contradiction detection, case history, comparison, fix verification, reports (HTML/MD/JSON), offline mode | [FEATURES.md](FEATURES.md) |
| **Differentiators (4)** | Digital Courtroom (15 Qt6/QML pages, dark graphite/amber/green/red + light theme), Counterfactual Debugging (4 modes), Bug Family Tree, Evidence-Based Ranking (25/20/15/15/20/5) | [FEATURES.md](FEATURES.md) |
| **Flagship Engine** | Parallel Jury Engine (Git History, Execution, Source Code, Test Coverage, Regression Juries) | [RANKING_ALGORITHM.md](RANKING_ALGORITHM.md) |
| **Advanced Features (20)** | Bug DNA through Offline Investigation Assistant | [FEATURES.md](FEATURES.md) |
| **CLI Contract** | 18 commands (`init`..`gui`), 13 flags (`--help`..`--dry-run`) | [CLI_SPECIFICATION.md](CLI_SPECIFICATION.md) |
| **Case Lifecycle** | 10 explicit statuses (`CREATED`..`REOPENED`) | [CASE_FORMAT.md](CASE_FORMAT.md) |

---

## 5. Quality & Accuracy Benchmarks (Controlled Scenarios)

CODECOURT's investigation engine will be evaluated against **10 Controlled Testing Scenarios** (discount calculation, decimal precision loss, wrong average, date formatting, off-by-one loop, sorting result, unit conversion, string formatting, calculator regression, inventory total) measuring:
- Top-1 ranking accuracy
- Top-3 ranking accuracy
- `INCONCLUSIVE` frequency
- False attribution frequency
- Execution time & memory consumption

See [TEST_STRATEGY.md](TEST_STRATEGY.md) and [ACCEPTANCE_CRITERIA.md](ACCEPTANCE_CRITERIA.md).

---

## 6. Release & Packaging Requirements

- Single-command installation and portable archives across Windows, Linux, and macOS.
- Shell autocompletion (bash, zsh, fish, PowerShell), TUI mode, configuration profiles (`.codecourt.json`), offline Doxygen + MkDocs docs, and documented Plugin SDK.
- 19-week, 9-phase delivery schedule (see [ROADMAP.md](../ROADMAP.md)).
