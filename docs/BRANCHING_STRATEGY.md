# Branching Strategy

**CODECOURT** uses a clean, trunk-based Git workflow optimized for CI gating and predictable releases.

---

## 1. Long-Lived Branches

- **`main`:** Always buildable and green across all CI gates (Windows, Linux, macOS). Protected branch requiring PR review and passing checks.
- **`release/vX.Y.Z`:** Short-lived stabilization branch created during Phase 9 / release preparation for final QA and packaging.

---

## 2. Short-Lived Working Branches

Branch from `main` using descriptive prefixes:

| Prefix | Usage | Example |
| :--- | :--- | :--- |
| `feat/` | New modules, CLI commands, QML pages, or features | `feat/parallel-jury-dedup` |
| `fix/` | Bug fixes and regression patches | `fix/msvc-pdb-frame-parser` |
| `docs/` | Markdown, Doxygen, or MkDocs updates | `docs/update-ranking-spec` |
| `perf/` | Performance optimizations backed by Google Benchmark | `perf/ast-lazy-tu-cache` |
| `refactor/` | Internal cleanups preserving behavior | `refactor/atomic-file-guard` |
| `test/` | Controlled scenario fixtures or unit/integration tests | `test/scenario-02-decimal-loss` |

---

## 3. Commit & Merge Conventions

- **Conventional Commits:** `<type>(<scope>): <imperative summary>` (e.g., `feat(ranking): enforce artifact_id deduplication across juries`).
- **PR Merging:** Squash-and-merge (or rebase-and-merge for multi-commit logical series) into `main` so `git bisect` stays clean and linear—supporting CODECOURT dogfooding itself via **Automated Regression Bisect**.
