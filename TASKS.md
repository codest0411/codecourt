# Engineering Task Checklist

Detailed execution checklist mapped to the **19-week, 9-phase** [ROADMAP.md](ROADMAP.md).

---

## Phase 1 — Architecture & CLI (Week 1)
- [x] Initialize `CMakeLists.txt`, `CMakePresets.json`, and `vcpkg.json` (C++20, libgit2, CLI11, nlohmann/json, spdlog, RE2, Catch2; LLVM/Clang & Qt6 optional/later phases)
- [x] Create directory layout (`apps/`, `include/codecourt/`, `src/`, `schemas/`, `examples/`, `tests/`, `.github/`)
- [x] Implement `PlatformAbstraction` (Windows/Linux/macOS process, path, env, temp dir)
- [x] Implement `spdlog` structured logger and `--verbose` / `--quiet` / `--json` output formatters
- [x] Implement CLI11 dispatcher for all 18 commands and 13 flags
- [x] Implement `codecourt doctor` health checks
- [x] Configure `.clang-format`, `.clang-tidy`, and `.github/workflows/ci.yml` CI build & test workflows

## Phase 2 — Case Management (Week 2)
- [x] Define JSON schemas in `schemas/` for `case.schema.json`, `evidence.schema.json`, `suspects.schema.json`, `jury_report.schema.json`
- [x] Implement `LocalStorage` atomic write-temp + flush + rename and path-traversal guards
- [x] Implement `CaseManager` and 10-state transition validator (`CREATED`..`REOPENED`)
- [x] Implement `codecourt init`, `codecourt cases`, `codecourt close`, `codecourt reopen`
- [x] Implement checkpoint save for interrupted investigations

## Phase 3 — Log & Test Parsing (Weeks 3–4)
- [x] Implement CTest, Catch2, and GoogleTest output parsers with deduplication in `TestResultAnalyzer`
- [ ] Implement `StackTraceParser` LLDB symbol resolution enrichment (`RE2` parser implemented & verified)
- [x] Implement `CoverageAnalyzer` for `llvm-cov` JSON export and call-path slice fallback
- [x] Implement `codecourt import` and `codecourt trace`
- [x] Add Catch2 unit tests for malformed/truncated logs and parser profiles

## Phase 4 — Git History (Weeks 5–6)
- [x] Implement `GitHistoryAnalyzer` over `libgit2` (commit log, diffs, tree snapshot export)
- [x] Implement `codecourt history`
- [ ] Implement Automated Regression Bisect engine across historical revisions
- [x] Add fixture Git repository setup in integration tests

## Phase 5 — Clang AST (Weeks 7–9)
- [x] Implement `ProjectScanner` (`compile_commands.json` discovery and target mapping)
- [ ] Implement full Clang LibTooling AST visitors (baseline `SourceAnalyzer` verified)
- [x] Implement `EvidenceGraph` and Graphviz DOT output
- [x] Implement `ExecutionTimeline` correlator
- [x] Implement `BugDNA` structural + failure fingerprinting and `codecourt analyze`

## Phase 6 — Evidence Ranking (Weeks 10–11)
- [x] Implement `SuspectIdentifier` and `EvidenceCollector` (Prosecutor vs. Defence tagging)
- [x] Implement Defence contradiction evidence collection
- [x] Implement 6-factor deterministic `EvidenceRanker` (`25 + 20 + 15 + 15 + 20 + 5 = 100`) + Defence deduction + `INCONCLUSIVE` threshold
- [x] Implement Flagship **Parallel Jury Engine** (5 independent juries + evidence deduplication + conflict preservation)
- [x] Implement `codecourt investigate`, `codecourt suspects`, `codecourt evidence`, `codecourt timeline`, `codecourt compare`

## Phase 7 — Reproduction Engine (Weeks 12–14)
- [ ] Implement bounded `std::thread` worker pool with cancellation and resource limits
- [x] Implement isolated project copy workspace manager (`WorkspaceGuard`)
- [x] Implement baseline isolated reproduction and counterfactual Git revision check (`codecourt reproduce`) — remaining 3 counterfactual modes pending
- [ ] Implement Minimal Reproduction (delta debugging input shrinker)
- [x] Implement `FixVerifier` (`codecourt verify-fix`) — Fix Impact Analysis and Test Recommendation pending

## Phase 8 — Desktop Dashboard & Reports (Weeks 15–17)
- [x] Implement HTML, Markdown, and JSON report exporters (`codecourt report`, plus `--format dot`)
- [ ] Implement Qt6/QML Digital Courtroom shell with dark theme (graphite/amber/green/red) and light theme
- [ ] Implement all 15 QML pages (`Dashboard` through `About`)
- [ ] Implement Bug Family Tree & Bug Relationship Graph visualizations
- [ ] Wire `codecourt gui` and optional local Perfetto/OpenTelemetry trace viewers

## Phase 9 — Testing & Release (Weeks 18–19)
- [ ] Implement all 10 Controlled Testing Scenarios (`examples/calculation-error` verified; 9 scenarios remaining)
- [ ] Implement Google Benchmark suite in `benchmarks/`
- [ ] Generate Doxygen API docs and MkDocs user docs (offline bundle)
- [ ] Implement shell autocompletion scripts and `.codecourt.json` profile validator
- [ ] Build Windows, Linux, and macOS packages + single-command installer scripts
- [ ] Execute [RELEASE.md](docs/RELEASE.md) checklist for `v0.1.0` / `v1.0.0`
