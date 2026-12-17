# Product Backlog

This backlog tracks all planned work items for **CODECOURT** (`codecourt-engine`), prioritized from **`P0`** (critical path) to **`P5`** (future extensions). Every item is currently `Not Started`.

---

## Priority `P0` — Foundation, Storage, and Raw Evidence Ingestion

| ID | Item | Module / Area | Phase | Status |
| :--- | :--- | :--- | :--- | :--- |
| `BL-001` | Configure C++20 CMake, `CMakePresets.json`, and `vcpkg` manifest with LLVM/Qt6/libgit2/CLI11/nlohmann-json/spdlog/RE2 | Build & Platform | Phase 1 | Not Started |
| `BL-002` | Scaffold shared `codecourt_core` library + `apps/cli` + `apps/desktop` targets | Core Engine | Phase 1 | Not Started |
| `BL-003` | Implement CLI11 command router for all 18 commands and 13 standard flags (`--json`, `--dry-run`, etc.) | CLI | Phase 1 | Not Started |
| `BL-004` | Implement `codecourt doctor` environment verifier (compiler, Git, LLVM/Clang, LLDB, `llvm-cov`) | Platform Abstraction | Phase 1 | Not Started |
| `BL-005` | Implement `LocalStorage` with atomic write-temp + flush + rename and crash-recovery checkpoints | Local Storage | Phase 2 | Not Started |
| `BL-006` | Implement 10-state Case lifecycle machine (`CREATED` → `CLOSED` / `REOPENED`) and `CaseManager` | Case Management | Phase 2 | Not Started |
| `BL-007` | Implement CTest, Catch2, and GoogleTest result parsers (`integrations/`) | Test Result Analysis | Phase 3 | Not Started |
| `BL-008` | Implement cross-platform stack trace parser (Clang/GCC/MSVC/LLDB symbols + RE2 patterns) | Stack Trace Parsing | Phase 3 | Not Started |
| `BL-009` | Implement `llvm-cov` JSON/profdata coverage ingestor | Code Coverage Analysis | Phase 3 | Not Started |
| `BL-010` | Implement `libgit2` commit history, diff hunk, and blame analyzer | Git History Analysis | Phase 4 | Not Started |

---

## Priority `P1` — Static Analysis, Suspect Ranking, Parallel Jury & Reproduction

| ID | Item | Module / Area | Phase | Status |
| :--- | :--- | :--- | :--- | :--- |
| `BL-011` | Implement `ProjectScanner` using `compile_commands.json` and build directory discovery | Project Scanner | Phase 5 | Not Started |
| `BL-012` | Implement Clang LibTooling / Clang AST extractor (functions, branches, arithmetic, call sites) | AST Processing | Phase 5 | Not Started |
| `BL-013` | Build `FunctionDependencyGraph` and Graphviz DOT exporter | Dependency Graph | Phase 5 | Not Started |
| `BL-014` | Build `ExecutionTimeline` builder correlating trace frames, test events, and commit history | Execution Timeline | Phase 5 | Not Started |
| `BL-015` | Implement `SuspectIdentifier` and `EvidenceCollector` linking Prosecutor and Defence items | Evidence & Suspects | Phase 6 | Not Started |
| `BL-016` | Implement 6-factor deterministic ranking engine (25/20/15/15/20/5), contradiction penalties, and `INCONCLUSIVE` guard | Evidence Ranking | Phase 6 | Not Started |
| `BL-017` | Implement Flagship **Parallel Jury Engine** (5 independent juries + evidence deduplication + conflict preservation) | Hypothesis Evaluation | Phase 6 | Not Started |
| `BL-018` | Implement `ReproductionEngine` with isolated project copy sandbox, timeout, and resource limits | Failure Reproduction | Phase 7 | Not Started |
| `BL-019` | Implement **Counterfactual Debugging** (4 modes: prior impl, input perturbation, config diff, revert change) | Failure Reproduction | Phase 7 | Not Started |
| `BL-020` | Implement `FixVerifier` (`codecourt verify-fix`) and Regression Bisect | Fix Verification | Phase 7 | Not Started |
| `BL-021` | Build 10 Controlled Testing Scenarios harness & accuracy metrics collector | QA / Benchmarks | Phase 9 | Not Started |

---

## Priority `P2` — Digital Courtroom GUI, Reports & Production Packaging

| ID | Item | Module / Area | Phase | Status |
| :--- | :--- | :--- | :--- | :--- |
| `BL-022` | Implement HTML, Markdown, and JSON report generators (`codecourt report`) | Report Generation | Phase 8 | Not Started |
| `BL-023` | Build Qt6/QML Digital Courtroom shell with dark theme (graphite/amber/green/red) + optional light theme | Desktop GUI | Phase 8 | Not Started |
| `BL-024` | Implement all 15 Qt6/QML pages (`Dashboard` through `About`) bound to `codecourt_core` | Desktop GUI | Phase 8 | Not Started |
| `BL-025` | Implement bounded `std::thread` worker pool with graceful cancellation and resume | Core Engine | Phase 7 | Not Started |
| `BL-026` | Build cross-platform installers & portable archives (Win MSI/ZIP, Linux DEB/RPM/AppImage, macOS DMG/Homebrew) | Packaging | Phase 9 | Not Started |
| `BL-027` | Set up GitHub Actions CI (`clang-format`, `clang-tidy`, CTest, coverage, Doxygen, MkDocs) | CI/CD & Docs | Phase 9 | Not Started |

---

## Priority `P3` — Advanced Investigation Features (20 Features + Family Tree)

| ID | Item | Feature Reference | Status |
| :--- | :--- | :--- | :--- |
| `BL-028` | Bug DNA fingerprinting & Duplicate Case Detection | Adv #1, #11 | Not Started |
| `BL-029` | Bug Family Tree hierarchical clustering | Differentiator C | Not Started |
| `BL-030` | Automated Regression Bisect | Adv #2 | Not Started |
| `BL-031` | Execution Replay & Interactive Debugging | Adv #3, #15 | Not Started |
| `BL-032` | Code Witness & Evidence Heatmap | Adv #4, #5 | Not Started |
| `BL-033` | Bug Relationship Graph & Case Comparison (`codecourt compare`) | Adv #6, Core #12 | Not Started |
| `BL-034` | Flaky Test Detector | Adv #7 | Not Started |
| `BL-035` | Memory Timeline & Thread Timeline (with optional Perfetto/local OTel bridge) | Adv #8, #9 | Not Started |
| `BL-036` | Performance Regression Court | Adv #10 | Not Started |
| `BL-037` | Minimal Reproduction (delta debugging on inputs) | Adv #12 | Not Started |
| `BL-038` | Fix Impact Analysis & Test Recommendation | Adv #13, #18 | Not Started |
| `BL-039` | Case Export bundles, Bug Lifecycle Analytics & Configuration Investigation | Adv #14, #16, #17 | Not Started |
| `BL-040` | Evidence Confidence Breakdown & Offline Investigation Assistant | Adv #19, #20 | Not Started |

---

## Priority `P4` — Developer Experience & Ecosystem Integrations

| ID | Item | Description | Status |
| :--- | :--- | :--- | :--- |
| `BL-041` | Shell autocompletion scripts | Bash, Zsh, Fish, PowerShell completions for all 18 commands and 13 flags | Not Started |
| `BL-042` | Interactive terminal UI (TUI) | Terminal case browser and suspect inspector for headless workflows | Not Started |
| `BL-043` | Configuration profiles (`.codecourt.json`) | Project-level presets for timeouts, weights, jury toggles, and exclusions | Not Started |
| `BL-044` | Plugin SDK C++ ABI & loader | Custom analyzer, jury, test adapter, and report exporter plugins | Not Started |
| `BL-045` | VS Code Extension & GitHub Actions Action | Inline crime-scene highlights and automated PR verdict summaries | Not Started |

---

## Priority `P5` — Post-1.0 Multi-Language & Enterprise Extensions

| ID | Item | Description | Status |
| :--- | :--- | :--- | :--- |
| `BL-046` | JetBrains CLion integration | Native IDE courtroom panel | Not Started |
| `BL-047` | JavaScript / TypeScript & Python language adapters | Plugin SDK adapters beyond C++ | Not Started |
| `BL-048` | Optional local LLM narrative adapter | Strictly opt-in local summarization without modifying deterministic scores | Not Started |
| `BL-049` | Team Rooms & Collaborative Annotations | Multi-developer case review & enterprise team dashboard | Not Started |
| `BL-050` | Historical Engineering Analytics | Cross-repository Bug Family Tree & regression trends | Not Started |
