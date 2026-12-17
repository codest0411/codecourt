# Engineering Task Checklist

Detailed execution checklist mapped to the **19-week, 9-phase** [ROADMAP.md](ROADMAP.md).
*(Note: `[x]` items are implemented and verified; `[~]` items are implemented & compiled cleanly, awaiting runtime test execution currently blocked by Windows Smart App Control on this host.)*

---

## Phase 1 — Architecture & CLI (Week 1)
- [x] Initialize `CMakeLists.txt`, `CMakePresets.json`, and `vcpkg.json` (C++20, libgit2, CLI11, nlohmann/json, spdlog, RE2, Catch2; LLVM/Clang & Qt6 optional/later phases)
- [x] Create directory layout (`apps/`, `include/codecourt/`, `src/`, `schemas/`, `examples/`, `tests/`, `.github/`)
- [~] Implement `PlatformAbstraction` (Windows/Linux/macOS process, path, env, temp dir) — compiled, pending runtime test execution
- [~] Implement `spdlog` structured logger and `--verbose` / `--quiet` / `--json` output formatters — compiled, pending runtime test execution
- [~] Implement CLI11 dispatcher for all 18 commands and 13 flags — compiled, pending runtime test execution
- [~] Implement `codecourt doctor` health checks — compiled, pending runtime test execution
- [x] Configure `.clang-format`, `.clang-tidy`, and `.github/workflows/ci.yml` CI build workflows

## Phase 2 — Case Management (Week 2)
- [x] Define JSON schemas in `schemas/` for `case.schema.json`, `evidence.schema.json`, `suspects.schema.json`, `jury_report.schema.json`
- [~] Implement `LocalStorage` atomic write-temp + flush + rename and path-traversal guards — compiled, pending runtime test execution
- [~] Implement `CaseManager` and 10-state transition validator (`CREATED`..`REOPENED`) — compiled, pending runtime test execution
- [~] Implement `codecourt init`, `codecourt cases`, `codecourt close`, `codecourt reopen` — compiled, pending runtime test execution
- [~] Implement checkpoint save for interrupted investigations — compiled, pending runtime test execution

## Phase 3 — Log & Test Parsing (Weeks 3–4)
- [~] Implement CTest, Catch2, and GoogleTest output parsers in `TestResultAnalyzer` — compiled, pending runtime test execution
- [~] Implement `StackTraceParser` using RE2 (LLDB symbol resolution pending) — compiled, pending runtime test execution
- [~] Implement `CoverageAnalyzer` for `llvm-cov` JSON export and call-path slice fallback — compiled, pending runtime test execution
- [~] Implement `codecourt import` and `codecourt trace` — compiled, pending runtime test execution
- [~] Add Catch2 unit tests for malformed/truncated logs and parser profiles — compiled, pending runtime test execution

## Phase 4 — Git History (Weeks 5–6)
- [~] Implement `GitHistoryAnalyzer` over `libgit2` (commit log, diffs, tree snapshot export) — compiled, pending runtime test execution
- [~] Implement `codecourt history` — compiled, pending runtime test execution
- [ ] Implement Automated Regression Bisect engine across historical revisions
- [~] Add fixture Git repository setup in integration tests — compiled, pending runtime test execution

## Phase 5 — Clang AST (Weeks 7–9)
- [~] Implement `ProjectScanner` (`compile_commands.json` discovery and target mapping) — compiled, pending runtime test execution
- [~] Implement baseline `SourceAnalyzer` (full Clang LibTooling AST visitors pending LLVM dev libraries)
- [~] Implement `EvidenceGraph` and Graphviz DOT output — compiled, pending runtime test execution
- [~] Implement `ExecutionTimeline` correlator — compiled, pending runtime test execution
- [~] Implement `BugDNA` structural + failure fingerprinting and `codecourt analyze` — compiled, pending runtime test execution

## Phase 6 — Evidence Ranking (Weeks 10–11)
- [~] Implement `SuspectIdentifier` and `EvidenceCollector` (Prosecutor vs. Defence tagging) — compiled, pending runtime test execution
- [~] Implement Defence contradiction evidence collection — compiled, pending runtime test execution
- [~] Implement 6-factor deterministic `EvidenceRanker` (`25 + 20 + 15 + 15 + 20 + 5 = 100`) + Defence deduction + `INCONCLUSIVE` threshold — compiled, pending runtime test execution
- [~] Implement Flagship **Parallel Jury Engine** (5 independent juries + evidence deduplication + conflict preservation) — compiled, pending runtime test execution
- [~] Implement `codecourt investigate`, `codecourt suspects`, `codecourt evidence`, `codecourt timeline`, `codecourt compare` — compiled, pending runtime test execution

## Phase 7 — Reproduction Engine (Weeks 12–14)
- [ ] Implement bounded `std::thread` worker pool with cancellation and resource limits
- [~] Implement isolated project copy workspace manager (`WorkspaceGuard`) — compiled, pending runtime test execution
- [~] Implement baseline isolated reproduction and counterfactual Git revision check (`codecourt reproduce`) — remaining 3 counterfactual modes pending
- [ ] Implement Minimal Reproduction (delta debugging input shrinker)
- [~] Implement `FixVerifier` (`codecourt verify-fix`) — Fix Impact Analysis and Test Recommendation pending

## Phase 8 — Desktop Dashboard & Reports (Weeks 15–17)
- [~] Implement HTML, Markdown, and JSON report exporters (`codecourt report`) — compiled, pending runtime test execution
- [ ] Implement Qt6/QML Digital Courtroom shell with dark theme (graphite/amber/green/red) and light theme
- [ ] Implement all 15 QML pages (`Dashboard` through `About`)
- [ ] Implement Bug Family Tree & Bug Relationship Graph visualizations
- [ ] Wire `codecourt gui` and optional local Perfetto/OpenTelemetry trace viewers

## Phase 9 — Testing & Release (Weeks 18–19)
- [ ] Implement all 10 Controlled Testing Scenarios (`examples/calculation-error` created & compiled; 9 scenarios remaining)
- [ ] Implement Google Benchmark suite in `benchmarks/`
- [ ] Generate Doxygen API docs and MkDocs user docs (offline bundle)
- [ ] Implement shell autocompletion scripts and `.codecourt.json` profile validator
- [ ] Build Windows, Linux, and macOS packages + single-command installer scripts
- [ ] Execute [RELEASE.md](docs/RELEASE.md) checklist for `v0.1.0` / `v1.0.0`
