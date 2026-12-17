# CODECOURT Roadmap

This roadmap outlines the **19-week, 9-phase core delivery plan** for **CODECOURT** (`codecourt-engine`), along with team scaling guidance and post-1.0 ecosystem extensions.

> **Current Status:** Phase 0 (Documentation & Specification) complete; Phase 1 (`Not Started`).

---

## 1. Core 19-Week Delivery Plan (9 Phases)

```mermaid
gantt
    title CODECOURT 19-Week Core Delivery Plan (9 Phases)
    dateFormat  X
    axisFormat  W%s
    section Foundation
    Phase 1 Arch & CLI (1w)             :p1, 0, 1
    Phase 2 Case Management (1w)        :p2, 1, 2
    section Evidence Analyzers
    Phase 3 Log & Test Parsing (2w)     :p3, 2, 4
    Phase 4 Git History (2w)            :p4, 4, 6
    Phase 5 Clang AST (3w)              :p5, 6, 9
    section Courtroom Intelligence
    Phase 6 Evidence Ranking (2w)       :p6, 9, 11
    Phase 7 Reproduction Engine (3w)    :p7, 11, 14
    section Interface & Release
    Phase 8 Desktop Dashboard (3w)      :p8, 14, 17
    Phase 9 Testing & Release (2w)      :p9, 17, 19
```

*(Note: Diagram uses `gantt` syntax only as a conceptual schedule; the authoritative milestone breakdown is detailed in the tables below.)*

```mermaid
flowchart LR
    P1[Phase 1: Arch & CLI - 1w] --> P2[Phase 2: Case Mgmt - 1w]
    P2 --> P3[Phase 3: Log & Test Parsing - 2w]
    P3 --> P4[Phase 4: Git History - 2w]
    P4 --> P5[Phase 5: Clang AST - 3w]
    P5 --> P6[Phase 6: Evidence Ranking - 2w]
    P6 --> P7[Phase 7: Reproduction Engine - 3w]
    P7 --> P8[Phase 8: Desktop Dashboard - 3w]
    P8 --> P9[Phase 9: Testing & Release - 2w]
```

| Phase | Focus Area | Duration | Key Deliverables | Priority |
| :--- | :--- | :--- | :--- | :--- |
| **Phase 1** | **Architecture & CLI** | 1 week | CMake + CMakePresets + vcpkg setup, shared core library skeleton, CLI11 with 18 commands & 13 flags, `spdlog`, `doctor`, `--json`, shell autocompletion | `P0` |
| **Phase 2** | **Case Management** | 1 week | Local case directory storage, atomic file ops, 10-state case lifecycle machine, `init`, `cases`, `close`, `reopen`, crash recovery checkpoints | `P0` |
| **Phase 3** | **Log & Test Parsing** | 2 weeks | CTest, Catch2, GoogleTest integrations; stack trace parser (RE2/LLDB); `llvm-cov` reader; `import` & `trace` commands | `P0` |
| **Phase 4** | **Git History** | 2 weeks | `libgit2` commit/diff/blame analyzer, churn & recency metrics, `history` command, automated regression bisect foundation | `P0` |
| **Phase 5** | **Clang AST** | 3 weeks | Clang LibTooling & AST visitor, project scanner, function dependency graph (Graphviz), execution timeline, Bug DNA signatures | `P1` |
| **Phase 6** | **Evidence Ranking** | 2 weeks | 6-factor deterministic ranking (25/20/15/15/20/5), contradiction/defence scoring, `INCONCLUSIVE` guard, Parallel Jury Engine (5 juries), evidence deduplication, `suspects` & `evidence` | `P1` |
| **Phase 7** | **Reproduction Engine** | 3 weeks | Isolated project copies, counterfactual debugging (4 modes), minimal reproduction, `reproduce` & `verify-fix`, worker thread pool & resource limits | `P1` |
| **Phase 8** | **Desktop Dashboard** | 3 weeks | Qt6/QML Digital Courtroom (all 15 pages), dark graphite/amber/green/red theme + light theme, Graphviz/timeline views, HTML/MD/JSON report exporters | `P2` |
| **Phase 9** | **Testing & Release** | 2 weeks | 10 controlled testing scenarios evaluation, Google Benchmark suite, cross-platform packaging (Win/Linux/macOS), offline docs (Doxygen + MkDocs), v1.0 release prep | `P0`–`P2` |
| **Total** | **Core Platform** | **19 weeks** | Complete local-first C++20 CLI + Digital Courtroom GUI | — |

---

## 2. Priority Tiers (`P0`–`P5`)

| Priority | Meaning | Scope Examples |
| :--- | :--- | :--- |
| **`P0`** | **Critical Foundation** | Build system, CLI contract, case storage, test/trace parsing, libgit2, controlled test harness |
| **`P1`** | **Core Investigation Intelligence** | Clang AST, dependency graph, 6-factor ranking, Parallel Jury Engine, counterfactual reproduction, fix verification |
| **`P2`** | **Digital Courtroom & Packaging** | 15-page Qt6/QML GUI, HTML/MD/JSON reports, cross-platform installers, portable packages, TUI |
| **`P3`** | **Advanced Investigation Features** | Bug DNA, Bug Family Tree, Flaky Test Detector, Memory/Thread Timelines, Performance Regression Court, Minimal Reproduction |
| **`P4`** | **DX & Ecosystem Integrations** | Plugin SDK, VS Code & JetBrains extensions, GitHub Actions, PR reports, shell completions, config profiles |
| **`P5`** | **Future & Enterprise Scale** | Multi-language adapters (JS/Python), interactive replay, optional local LLM adapter, team rooms, enterprise analytics |

---

## 3. Team & Community Scaling

- **Recommended Core Team:** **6–12 engineers** organized across the 6 subsystem domains in [GOVERNANCE.md](GOVERNANCE.md) to deliver the 19-week plan in parallel streams.
- **Large Community Scale:** Architected to scale to **1,000 community contributors** via modular 20-module boundaries, strict [CODING_STANDARDS.md](docs/CODING_STANDARDS.md), automated CI gates, and the [PLUGIN_SDK.md](docs/PLUGIN_SDK.md).

---

## 4. Post-1.0 Future Extensions

- **IDE Extensions:** VS Code and JetBrains plugins surfacing Digital Courtroom suspects inline
- **CI/CD & PR Reports:** Native GitHub Actions workflow posting concise suspect verdicts and fix-impact notes on pull requests
- **Team Rooms & Collaborative Annotations:** Shared case bundle review for engineering teams
- **Optional Local LLM Adapter:** Strictly opt-in local model summarization on top of deterministic evidence (never altering deterministic base scores)
- **Additional Language Adapters:** JavaScript/TypeScript and Python adapters via Plugin SDK
- **Interactive Execution Replay & Historical Analytics:** Step-by-step recorded event replay and long-term Bug Lifecycle Analytics

---

## 5. Sustainability & Business Model

- **Free Open-Source Core (Apache 2.0):** Full CLI, shared core library, local case storage, Parallel Jury Engine, counterfactual reproduction, and community Digital Courtroom desktop app.
- **Commercial / Enterprise Offerings (Optional):** Enterprise team dashboard, private CI/CD integrations, advanced cross-repo engineering analytics, SLA-backed enterprise support, and custom language adapters.
