# Architecture Decision Records (ADRs)

Key architectural decisions for **CODECOURT** (`codecourt-engine`). Every major structural, scoring, or toolchain change requires a new ADR here per [GOVERNANCE.md](../GOVERNANCE.md).

---

## ADR-001: C++20 Shared Core Library for CLI and Qt6/QML Desktop GUI
- **Status:** Accepted (Specification Baseline)
- **Context:** CODECOURT delivers both a scriptable CLI (`codecourt`) and a 15-page Digital Courtroom desktop app.
- **Decision:** Build `codecourt_core` in C++20 with zero UI dependencies, consumed directly by `apps/cli` (CLI11) and `apps/desktop` (Qt6/QML).
- **Consequences:** Guarantees identical ranking, jury evaluation, and counterfactual results across CLI and GUI; eliminates IPC/daemon overhead.

## ADR-002: 100% Offline-First, Zero Paid AI APIs, Zero External Databases
- **Status:** Accepted
- **Context:** Enterprise and air-gapped C++ teams cannot upload proprietary code or pay per-token fees for routine debugging.
- **Decision:** Prohibit network dependencies and external DB servers in `codecourt_core`. Store cases in local atomic JSON/directory trees. Any future local LLM summarization is strictly optional (`P5`) and read-only over deterministic evidence.
- **Consequences:** Complete privacy compliance, predictable latency, trivial local setup (`codecourt init`).

## ADR-003: Deterministic 6-Factor Heuristic Scoring (25/20/15/15/20/5) + `INCONCLUSIVE` Guard
- **Status:** Accepted
- **Context:** Probabilistic black-box scores mislead developers when evidence is thin.
- **Decision:** Use fixed integer heuristic weights (`Stack trace 25`, `Failed test coverage 20`, `Relevant Git changes 15`, `Dependency proximity 15`, `Reproduction evidence 20`, `Similar previous failures 5` = `100`), subtract explicit Defence penalties, label scores as heuristic (never probability), and return `INCONCLUSIVE` below threshold.
- **Consequences:** Auditable, reproducible explanations across OSes.

## ADR-004: Parallel Jury Engine with Artifact Deduplication & Conflict Visibility
- **Status:** Accepted
- **Context:** Running multiple heuristics risks either hiding disagreements or double-counting shared evidence.
- **Decision:** Run 5 independent juries (Git History, Execution, Source Code, Test Coverage, Regression) and route outputs through an Evidence Evaluation Arbiter that deduplicates by canonical `artifact_id` while preserving all dissenting verdicts.
- **Consequences:** Higher diagnostic rigor without artificial score inflation.

## ADR-005: Clang LibTooling + `libgit2` + `llvm-cov` + RE2 Core Stack
- **Status:** Accepted
- **Context:** Parsing C++ templates, Git diffs, and untrusted logs via fragile regex/shell scripts breaks across platforms.
- **Decision:** Standardize on Clang LibTooling/AST for C++ parsing, `libgit2` for embedded Git queries, `llvm-cov` for coverage, and Google **RE2** for linear-time trace parsing.
- **Consequences:** High C++ semantic accuracy and ReDoS immunity, balanced against requiring LLVM/vcpkg packages during build.

## ADR-006: Isolated Project Copies for Counterfactual Debugging
- **Status:** Accepted
- **Context:** Testing commit reverts or input/config variations in the developer's live working tree risks losing uncommitted work.
- **Decision:** Execute all Counterfactual Debugging and Fix Verification runs inside isolated temporary workspace copies governed by `--timeout` and resource caps.
- **Consequences:** Safe experimentation at the cost of workspace copy/build time (mitigated by incremental caching options).
