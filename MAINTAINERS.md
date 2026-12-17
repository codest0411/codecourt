# Maintainers

This document tracks the maintainer structure and active roster for **CODECOURT** (`codecourt-engine`).

> **Project Status Notice:** CODECOURT is currently in its initial specification and architecture documentation phase. Maintainer seats are **not yet assigned**, and no individual identities or handles have been appointed.

---

## Target Core Maintainer Structure (6–12 Seats)

Per [GOVERNANCE.md](GOVERNANCE.md), the core team is structured around six ownership domains (1–2 Core Maintainers per domain):

| Domain | Modules Covered | Assigned Maintainers | Status |
| :--- | :--- | :--- | :--- |
| **Core, CLI & Storage** | Core engine, case management, local storage, platform abstraction, CLI11 | *Unassigned (Open)* | Planned |
| **Static & Git Analysis** | Project scanner, source analysis, Clang AST, dependency graph, libgit2 | *Unassigned (Open)* | Planned |
| **Execution & Coverage** | Stack trace parsing, test result analysis, `llvm-cov`, timelines, LLDB | *Unassigned (Open)* | Planned |
| **Ranking & Parallel Jury** | Evidence collection, suspect ID, ranking engine, hypothesis evaluation, Bug DNA | *Unassigned (Open)* | Planned |
| **Reproduction & Verification** | Counterfactual debugging, failure reproduction, bisect, fix verification | *Unassigned (Open)* | Planned |
| **Desktop UI & Reporting** | Qt6/QML Digital Courtroom (15 pages), Graphviz, HTML/MD/JSON reports | *Unassigned (Open)* | Planned |

---

## Maintainer Responsibilities

1. Uphold [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) and [SECURITY.md](SECURITY.md).
2. Review pull requests within their subsystem against [DEFINITION_OF_DONE.md](docs/DEFINITION_OF_DONE.md).
3. Protect the deterministic, offline-first, and zero-telemetry principles in [PRIVACY.md](PRIVACY.md).
4. Validate changes affecting ranking accuracy against the 10 controlled testing scenarios in [TEST_STRATEGY.md](docs/TEST_STRATEGY.md).
5. Participate in release verification per [RELEASE_PROCESS.md](docs/RELEASE_PROCESS.md).

---

## Adding or Updating Maintainers

Once repository hosting and initial contributors are established, updates to this file follow the nomination and approval rules in [GOVERNANCE.md](GOVERNANCE.md).
