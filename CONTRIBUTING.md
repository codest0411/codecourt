# Contributing to CODECOURT

Thank you for your interest in contributing to **CODECOURT** (`codecourt-engine`). Because CODECOURT is a deterministic, local-first bug investigation engine, every contribution must prioritize correctness, reproducibility, and clear evidence traceability.

---

## Before You Start

1. Read the [Code of Conduct](CODE_OF_CONDUCT.md) and [Governance](GOVERNANCE.md).
2. Review the [Architecture Overview](docs/ARCHITECTURE.md), [Coding Standards](docs/CODING_STANDARDS.md), and [Branching Strategy](docs/BRANCHING_STRATEGY.md).
3. Check [ROADMAP.md](ROADMAP.md), [BACKLOG.md](BACKLOG.md), and [TASKS.md](TASKS.md) to see what is prioritized (`P0`–`P5`).
4. For substantial architectural changes or new ranking/jury heuristics, add an ADR proposal in [DECISIONS.md](docs/DECISIONS.md) before writing code.

---

## Ways to Contribute

- **Core C++20 Modules:** Implement or refine modules in `src/` (AST, Git, trace parsing, ranking, reproduction, reporting).
- **Integrations & Adapters:** Build or improve test runner adapters under `integrations/` (`ctest`, `catch2`, `googletest`).
- **Qt6/QML Digital Courtroom UI:** Contribute views, accessibility improvements, and dark/light theme polish in `apps/desktop/`.
- **Controlled Testing Fixtures:** Add deterministic failure fixtures under `tests/fixtures/` and `examples/`.
- **Documentation & Schemas:** Improve specifications in `docs/` and JSON schemas in `schemas/`.

---

## Development Workflow

1. **Fork & Branch:** Follow [BRANCHING_STRATEGY.md](docs/BRANCHING_STRATEGY.md) (`feat/`, `fix/`, `docs/`, `perf/`, `refactor/`).
2. **Design & Implement:** Follow C++20 conventions in [CODING_STANDARDS.md](docs/CODING_STANDARDS.md).
3. **Format & Lint:** Run `clang-format` and `clang-tidy` on all modified C++ files.
4. **Test Locally:** Run the unit, integration, and controlled scenario tests via CTest (see [TESTING.md](docs/TESTING.md)).
5. **Verify Definition of Done:** Ensure every item in [DEFINITION_OF_DONE.md](docs/DEFINITION_OF_DONE.md) is satisfied.
6. **Submit Pull Request:** Provide a clear summary, linked issue/task, reproduction steps, and observed test output.

---

## Strict Engineering Rules

- **No External Network Calls in Core:** Core analysis and ranking must remain 100% offline.
- **No Unexplained Magic Numbers:** All ranking weights, thresholds, and penalties must match [RANKING_ALGORITHM.md](docs/RANKING_ALGORITHM.md) or be explicitly documented via an ADR.
- **No Evidence Double-Counting:** Parallel Jury engines sharing an evidence source must preserve source attribution and deduplicate scoring contributions.
- **Atomic Persistence:** Case and evidence writes must use atomic file operations (write-temp, flush, rename) to prevent corruption on crash or cancellation.
- **Truthful Reporting:** Never report fabricated benchmark numbers or skip failing assertions to turn CI green.

---

## Related Documents

- [BUILD.md](docs/BUILD.md) — Building CODECOURT from source
- [TEST_STRATEGY.md](docs/TEST_STRATEGY.md) — Verification philosophy and controlled scenarios
- [PLUGIN_SDK.md](docs/PLUGIN_SDK.md) — Extending CODECOURT with custom analyzers and adapters
