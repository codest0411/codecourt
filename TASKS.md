# Engineering Task Checklist

Detailed execution checklist mapped to the **19-week, 9-phase** [ROADMAP.md](ROADMAP.md).

---

## Phase 1 — Architecture & CLI (Week 1)
- [ ] Initialize `CMakeLists.txt`, `CMakePresets.json`, and `vcpkg.json` (C++20, LLVM/Clang, libgit2, CLI11, Qt6, Graphviz, nlohmann/json, spdlog, RE2, Catch2, GoogleTest, Google Benchmark)
- [ ] Create directory layout (`apps/`, `include/codecourt/`, `src/`, `integrations/`, `schemas/`, `examples/`, `tests/`, `benchmarks/`, `scripts/`)
- [ ] Implement `PlatformAbstraction` (Windows/Linux/macOS process, path, env, temp dir)
- [ ] Implement `spdlog` structured logger and `--verbose` / `--quiet` / `--json` output formatters
- [ ] Implement CLI11 dispatcher for all 18 commands and 13 flags
- [ ] Implement `codecourt doctor` health checks
- [ ] Configure `clang-format`, `clang-tidy`, and `.github/` CI build workflows

## Phase 2 — Case Management (Week 2)
- [ ] Define JSON schemas in `schemas/` for `case.json`, `evidence.json`, `suspect.json`, `jury_report.json`
- [ ] Implement `LocalStorage` atomic write-temp + fsync + rename and directory locking
- [ ] Implement `CaseManager` and 10-state transition validator (`CREATED`..`REOPENED`)
- [ ] Implement `codecourt init`, `codecourt cases`, `codecourt close`, `codecourt reopen`
- [ ] Implement checkpoint save/resume for interrupted investigations

## Phase 3 — Log & Test Parsing (Weeks 3–4)
- [ ] Implement `integrations/ctest`, `integrations/catch2`, `integrations/googletest` XML/JSON/stdout parsers
- [ ] Implement `StackTraceParser` using RE2 + LLDB symbol resolution
- [ ] Implement `CoverageAnalyzer` for `llvm-cov` JSON export
- [ ] Implement `codecourt import` and `codecourt trace`
- [ ] Add unit tests and fixtures for malformed/truncated logs

## Phase 4 — Git History (Weeks 5–6)
- [ ] Implement `GitHistoryAnalyzer` over `libgit2` (commit log, diffs, line blame, churn)
- [ ] Implement `codecourt history`
- [ ] Implement Regression Bisect engine across historical revisions
- [ ] Add fixture Git repositories under `tests/fixtures/`

## Phase 5 — Clang AST (Weeks 7–9)
- [ ] Implement `ProjectScanner` (`compile_commands.json` discovery and target mapping)
- [ ] Implement `ASTProcessor` and `SourceCodeAnalyzer` via Clang LibTooling / Clang AST
- [ ] Implement `FunctionDependencyGraph` and Graphviz DOT output
- [ ] Implement `ExecutionTimeline` correlator
- [ ] Implement Bug DNA structural + failure fingerprinting and `codecourt analyze`

## Phase 6 — Evidence Ranking (Weeks 10–11)
- [ ] Implement `SuspectIdentifier` and `EvidenceCollector` (Prosecutor vs. Defence tagging)
- [ ] Implement `ContradictionDetector`
- [ ] Implement 6-factor deterministic `EvidenceRanker` (`25 + 20 + 15 + 15 + 20 + 5 = 100`) + Defence deduction + `INCONCLUSIVE` threshold
- [ ] Implement Flagship **Parallel Jury Engine** (5 independent juries + evidence deduplication + conflict preservation)
- [ ] Implement `codecourt investigate`, `codecourt suspects`, `codecourt evidence`, `codecourt timeline`, `codecourt compare`

## Phase 7 — Reproduction Engine (Weeks 12–14)
- [ ] Implement bounded `std::thread` worker pool with cancellation and resource limits
- [ ] Implement isolated project copy workspace manager
- [ ] Implement Counterfactual Debugging engine (4 modes)
- [ ] Implement Minimal Reproduction (delta debugging input shrinker)
- [ ] Implement `FixVerifier` (`codecourt verify-fix`), Fix Impact Analysis, and Test Recommendation
- [ ] Implement `codecourt reproduce`

## Phase 8 — Desktop Dashboard & Reports (Weeks 15–17)
- [ ] Implement HTML, Markdown, and JSON report exporters (`codecourt report`)
- [ ] Implement Qt6/QML Digital Courtroom shell with dark theme (graphite/amber/green/red) and light theme
- [ ] Implement all 15 QML pages (`Dashboard` through `About`)
- [ ] Implement Bug Family Tree & Bug Relationship Graph visualizations
- [ ] Wire `codecourt gui` and optional local Perfetto/OpenTelemetry trace viewers

## Phase 9 — Testing & Release (Weeks 18–19)
- [ ] Implement all 10 Controlled Testing Scenarios and 3 `examples/` projects
- [ ] Implement Google Benchmark suite in `benchmarks/`
- [ ] Generate Doxygen API docs and MkDocs user docs (offline bundle)
- [ ] Implement shell autocompletion scripts and `.codecourt.json` profile validator
- [ ] Build Windows, Linux, and macOS packages + single-command installer scripts
- [ ] Execute [RELEASE.md](docs/RELEASE.md) checklist for `v0.1.0` / `v1.0.0`
