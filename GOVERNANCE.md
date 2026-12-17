# Governance

This document defines the governance model for **CODECOURT** (`codecourt-engine`), designed to support a core engineering team of **6–12 maintainers** while scaling cleanly to a broader open-source community (up to **1,000+ contributors**).

---

## 1. Guiding Principles

1. **Local-First & Open Core:** Core debugging, evidence collection, ranking, and reporting features remain free, offline-capable, and licensed under **Apache 2.0**.
2. **Transparency & Meritocracy:** Architectural decisions, ranking weight changes, and roadmap priorities are documented publicly in [DECISIONS.md](docs/DECISIONS.md) and [ROADMAP.md](ROADMAP.md).
3. **Reproducibility Over Opinion:** Technical disputes about ranking heuristics or analyzer rules are settled using controlled failure scenarios ([TEST_STRATEGY.md](docs/TEST_STRATEGY.md)) and measurable accuracy metrics.
4. **Single-Source Core Library:** The CLI (`apps/cli`) and Digital Courtroom GUI (`apps/desktop`) share the same core investigation library (`include/codecourt/`, `src/`).

---

## 2. Project Roles

| Role | Scope & Responsibilities | Target Scale |
| :--- | :--- | :--- |
| **User / Reporter** | Uses `codecourt`, files bug reports, shares reproduction fixtures | Unlimited |
| **Contributor** | Submits PRs, docs, tests, or plugins following [CONTRIBUTING.md](CONTRIBUTING.md) | Up to 1,000+ |
| **Module Reviewer** | Reviews PRs in a specific subsystem (e.g., AST, Git, Qt6 UI, Reproduction) | 10–30 |
| **Core Maintainer** | Merge authority, release sign-off, roadmap & ADR governance | 6–12 |
| **Security Lead(s)** | Handles coordinated vulnerability disclosure per [SECURITY.md](SECURITY.md) | Subset of Core |

---

## 3. Subsystem Ownership Model (Core Team: 6–12)

To avoid bottlenecks as the codebase grows across its 20 modules, ownership is divided into six functional areas:

1. **Core Engine, CLI & Storage:** Case lifecycle, atomic persistence, CLI11, plugin loader, worker pool.
2. **Static & History Analyzers:** Project scanner, Clang LibTooling/AST, dependency graph, libgit2 history.
3. **Dynamic & Execution Analyzers:** Stack traces, LLDB integration, `llvm-cov`, execution/memory/thread timelines.
4. **Judge, Ranking & Parallel Jury:** Evidence correlation, defence/contradiction detection, deterministic scoring, Bug DNA.
5. **Counterfactual Reproduction & Verification:** Isolated project copies, minimal reproduction, bisect, fix verification.
6. **Digital Courtroom GUI & Reports:** Qt6/QML 15-page desktop app, Graphviz rendering, HTML/Markdown/JSON exporters.

---

## 4. Decision-Making Process

### Routine Changes
- Bug fixes, unit tests, and documentation updates require **1 approval** from a Module Reviewer or Core Maintainer plus green CI checks.

### Significant Architectural or Heuristic Changes
- Changes to the 6-factor ranking weights, case schema (`schemas/`), public C++ ABI, or CLI contract require an **Architecture Decision Record (ADR)** in [DECISIONS.md](docs/DECISIONS.md) and **lazy consensus** (72-hour comment period, minimum 2 Core Maintainer approvals, zero unresolved blocking objections).

### Disagreements & Escalation
- When consensus cannot be reached in PR discussion, a Core Maintainer calls a simple-majority vote among active Core Maintainers (minimum quorum: 50% of active Core Maintainers).

---

## 5. Becoming a Reviewer or Maintainer

- **Module Reviewer:** Nominated by a Core Maintainer after sustained, high-quality contributions (code, reviews, or tests) in a subsystem.
- **Core Maintainer:** Nominated by an existing Core Maintainer and approved by two-thirds majority of active Core Maintainers. See [MAINTAINERS.md](MAINTAINERS.md).
- **Emeritus Status:** Maintainers inactive for 6+ months may step down or move to emeritus status to keep quorum healthy.

---

## 6. Community Scaling Guidelines

When scaling toward a large community:
- Automated CI enforces formatting, static analysis, and unit/controlled-scenario tests before maintainer review.
- `good-first-issue` and `help-wanted` labels organize entry tasks from [BACKLOG.md](BACKLOG.md).
- External extensions use the documented [Plugin SDK](docs/PLUGIN_SDK.md) rather than bloating core dependencies.
