# CODECOURT — Automated Software Bug Investigation Engine

> **"Every Bug Leaves Evidence."**

**CODECOURT** is an open-source, local-first, cross-platform (Windows, Linux, macOS) software debugging and failure investigation platform built in **C++20**. It analyses failed tests, stack traces, source code, Git history, execution records, and code coverage to identify and rank possible explanations for ordinary software correctness failures—presenting each investigation as a structured **digital courtroom case**.

CODECOURT operates **100% locally and offline**, without paid AI APIs, mandatory cloud infrastructure, external databases, or user registration. Initial supported language: **C++**.

- **Proposed Repository:** `codecourt-engine`
- **Executable:** `codecourt`
- **Core License:** Apache 2.0
- **Project Status:** Pre-implementation / Specification & Documentation Phase (`Planned` / `Not Started`)

---

## Why CODECOURT?

Modern software projects frequently suffer from failures that consume hours of manual debugging:

- Unexpected crashes and runtime aborts
- Failed unit tests with sparse context
- Incorrect calculation results (precision loss, discount/rounding errors, off-by-one logic)
- Regression bugs introduced by recent or historical commits
- Hard-to-read stack traces without source or history correlation
- Unclear code dependencies across modules
- Bugs introduced in earlier commits that surface only under specific inputs
- Hard-to-reproduce problems across configurations or builds

Instead of forcing developers to stitch together `git log`, stack traces, coverage reports, and test runners by hand, CODECOURT treats each software failure as a formal investigation, collecting deterministic evidence and ranking candidate root causes transparently.

---

## How It Works

```mermaid
flowchart LR
    A[Test Failure or Crash] --> B[Case Creation]
    B --> C[Evidence Collector]
    C --> D1[Source Code Analysis]
    C --> D2[Git History Analysis]
    C --> D3[Execution Analysis]
    D1 --> E[Evidence Correlation]
    D2 --> E
    D3 --> E
    E --> F[Suspect Ranking]
    F --> G[Reproduction Engine]
    G --> H[Investigation Report]
```

Every investigation produces:
1. A persistent **Case** record stored locally in structured JSON/Markdown directories.
2. **Evidence items** grouped into **Prosecutor** (supporting) and **Defence** (contradictory) findings.
3. A **Ranked Suspect List** scored by deterministic heuristic weights (0–100, or `INCONCLUSIVE` when evidence is insufficient).
4. **Counterfactual Reproduction** checks in isolated project copies.
5. **Exportable Investigation Reports** (HTML, Markdown, JSON) and interactive inspection in the **Digital Courtroom** Qt6/QML desktop GUI.

---

## Courtroom Terminology

CODECOURT uses a consistent investigation metaphor across its CLI, desktop UI, and case format:

| Courtroom Term | Software Investigation Meaning |
| :--- | :--- |
| **Case** | Individual software failure under investigation |
| **Crime scene** | Failure location (file, line, function, or failing test assertion) |
| **Suspect** | Potentially responsible function, method, or code block |
| **Evidence** | Logs, stack traces, test results, AST findings, diffs, and coverage records |
| **Witness** | Related function, caller/callee, or associated test case |
| **Investigator** | Analysis engine or specialized jury module inspecting evidence |
| **Timeline** | Chronological execution and commit sequence leading to failure |
| **Prosecutor** | Supporting evidence implicating a suspect |
| **Defence** | Contradictory evidence arguing against a suspect's involvement |
| **Judge** | Deterministic ranking and evaluation engine |
| **Verdict** | Most strongly supported explanation (or `INCONCLUSIVE`) |
| **Appeal** | Re-investigation triggered with additional evidence or inputs |
| **Case closed** | Reproduced failure with a verified fix |

---

## Core & Differentiating Capabilities

### 15 Core Features
1. Automatic Case Creation
2. Git History Analysis
3. Stack Trace Analysis
4. AST Analysis
5. Execution Timeline
6. Suspect Ranking
7. Evidence Graph
8. Regression Investigation
9. Failure Reproduction
10. Contradiction Detection
11. Case History
12. Case Comparison
13. Fix Verification
14. Report Generation (HTML, Markdown, JSON)
15. Offline Operation

### Unique Differentiating Features
- **Digital Courtroom GUI:** 15-page Qt6/QML desktop application featuring a modern dark theme (graphite backgrounds, amber highlights, green verified, red failure, plus optional light theme) displaying accused functions, supporting/contradictory evidence, execution timeline, historical changes, related tests, and findings.
- **Counterfactual Debugging:** Tests hypotheses in isolated project copies (passing with a previous implementation, reproducing via input changes, comparing supported configuration differences, reverting specific commits/changes).
- **Bug Family Tree:** Groups related historical failures hierarchically (e.g., `Calculation Error` → `Decimal Precision` / `Incorrect Discount` → `Invoice Failure` / `Checkout Failure` → `Payment Test Failure`).
- **Evidence-Based Ranking (Heuristic, Not Statistical Probability):** Transparent deterministic scoring across 6 weighted dimensions summing to 100 (Stack trace involvement `25`, Failed test coverage `20`, Relevant Git changes `15`, Dependency proximity `15`, Reproduction evidence `20`, Similar previous failures `5`), reduced by contradictory Defence evidence, and returning `INCONCLUSIVE` when evidence is insufficient.
- **Parallel Jury Engine (Flagship):** Five independent analytical juries (**Git History Jury**, **Execution Jury**, **Source Code Jury**, **Test Coverage Jury**, **Regression Jury**) evaluate evidence independently into an Evidence Evaluation stage and Final Investigation Report—keeping conflicts visible and deduplicating shared evidence so scores are never artificially inflated.
- **20 Advanced Investigation Features:** Bug DNA, Automated Regression Bisect, Execution Replay, Code Witness, Evidence Heatmap, Bug Relationship Graph, Flaky Test Detector, Memory Timeline, Thread Timeline, Performance Regression Court, Duplicate Case Detection, Minimal Reproduction, Fix Impact Analysis, Case Export, Interactive Debugging, Bug Lifecycle Analytics, Configuration Investigation, Test Recommendation, Evidence Confidence Breakdown, and Offline Investigation Assistant.

---

## Illustrative Investigation Output

> *Note: The outputs below are illustrative examples showing the target format and scoring model; implementation has not yet started.*

### Suspect Ranking Example (`CC-2026-00142`)

```text
CASE: CC-2026-00142 | STATUS: REPRODUCED
CRIME SCENE: BillingEngine::calculateTotal() (src/billing.cpp:184)
SUSPECT #1: BillingEngine::calculateTotal() — Heuristic Evidence Score: 89/100
  [PROSECUTOR]
   + Stack trace involvement (25/25): Frame #1 at src/billing.cpp:184
   + Failed test coverage    (20/20): Executed by failing test BillingTest.DiscountRounding
   + Relevant Git changes    (15/15): Modified 2 commits ago in discount rounding logic
   + Dependency proximity    (14/15): Direct callee of failing invoice pipeline
   + Reproduction evidence   (15/20): Reproduced in isolated build; reverted commit passes
   + Similar previous cases  ( 0/ 5): No prior matching Bug DNA
  [DEFENCE]
   - None observed for primary branch; unrelated tax helper cleared by coverage diff.
VERDICT: Strongly supported primary suspect (heuristic evidence score, not probability).
```

### Parallel Jury Report Example (`calculateTotal()`)

```text
PARALLEL JURY REPORT — Suspect: BillingEngine::calculateTotal()
Consensus: 4/5 Juries Supporting | Combined Jury Score: 87/100
  [SUPPORT] Git History Jury    — Recent precision/rounding edit on discount path
  [SUPPORT] Execution Jury      — Present in active crash/failure stack frame
  [SUPPORT] Source Code Jury    — Unchecked integer-to-float truncation in AST
  [SUPPORT] Test Coverage Jury  — Covered exclusively by failing discount assertions
  [CONFLICT] Regression Jury    — Earlier baseline build missing identical fixture input (kept visible)
```

---

## Planned Architecture & Tech Stack

- **Language & Build:** C++20, CMake, CMakePresets, vcpkg + LLVM packages
- **Analysis & Instrumentation:** Clang LibTooling, Clang AST, LLVM, LLDB, libgit2, `llvm-cov`, RE2
- **CLI & UI:** CLI11, Qt6, QML, Graphviz
- **Data, Logging & Testing:** `nlohmann/json`, `spdlog`, `std::thread`, Catch2, CTest, GoogleTest, Google Benchmark
- **Optional Local Extensions:** LLVM ORC, Perfetto, OpenTelemetry (local)
- **Docs & CI:** GitHub Actions, Doxygen, MkDocs

See [ARCHITECTURE.md](docs/ARCHITECTURE.md) and [HLD.md](docs/HLD.md) for the 20-module shared core library design.

---

## Planned CLI Interface

```bash
codecourt init --project .
codecourt investigate --test BillingTest.DiscountRounding --format json
codecourt suspects --case CC-2026-00142
codecourt reproduce --case CC-2026-00142 --revision HEAD~2
codecourt verify-fix --case CC-2026-00142
codecourt report --case CC-2026-00142 --format html --output report.html
codecourt gui
```

Full CLI reference: [CLI_SPECIFICATION.md](docs/CLI_SPECIFICATION.md).

---

## Repository Layout (Planned)

```text
codecourt-engine/
├── .github/
├── apps/
│   ├── cli/
│   └── desktop/
├── include/codecourt/
├── src/
│   ├── core/          ├── cases/         ├── evidence/      ├── scanner/
│   ├── ast/           ├── git/           ├── traces/        ├── coverage/
│   ├── timeline/      ├── suspects/      ├── ranking/       ├── reasoning/
│   ├── reproduction/  ├── verification/  ├── reports/       ├── graph/
│   └── utilities/
├── integrations/
│   ├── ctest/
│   ├── catch2/
│   └── googletest/
├── schemas/
├── examples/
│   ├── calculation-error/
│   ├── boundary-error/
│   └── regression-error/
├── tests/
│   ├── unit/
│   ├── integration/
│   └── fixtures/
├── benchmarks/
├── scripts/
└── docs/
```

---

## Documentation Index

### Project & Governance
- [PROMPT.md](PROMPT.md) — Complete standalone CODECOURT engineering & specification prompt
- [ROADMAP.md](ROADMAP.md) — 19-week, 9-phase delivery plan and team scaling
- [BACKLOG.md](BACKLOG.md) — Prioritized backlog (`P0`–`P5`)
- [TASKS.md](TASKS.md) — Phase-by-phase engineering task checklist
- [PROGRESS.md](PROGRESS.md) — Current implementation status tracker
- [CONTRIBUTING.md](CONTRIBUTING.md) — Contribution workflow and expectations
- [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) — Community standards
- [GOVERNANCE.md](GOVERNANCE.md) — Decision-making and maintainer model
- [MAINTAINERS.md](MAINTAINERS.md) — Maintainer roles and onboarding policy
- [CONTRIBUTORS.md](CONTRIBUTORS.md) — Contributor recognition guidelines
- [SUPPORT.md](SUPPORT.md) — How to get help and report issues
- [SECURITY.md](SECURITY.md) — Vulnerability disclosure and local security posture
- [PRIVACY.md](PRIVACY.md) — Zero-telemetry, offline-first privacy guarantees
- [CHANGELOG.md](CHANGELOG.md) — Release history template
- [KNOWN_ISSUES.md](KNOWN_ISSUES.md) — Tracked known issues (pre-release)
- [LIMITATIONS.md](LIMITATIONS.md) — Explicit scope, language, and heuristic limits

### Product & Requirements (`docs/`)
- [Product Vision](docs/PRODUCT_VISION.md) | [PRD](docs/PRD.md) | [BRD](docs/BRD.md) | [SRS](docs/SRS.md)
- [Problem Statement](docs/PROBLEM_STATEMENT.md) | [Features & Completion Matrix](docs/FEATURES.md)
- [User Stories](docs/USER_STORIES.md) | [Use Cases](docs/USE_CASES.md)
- [Functional Requirements](docs/FUNCTIONAL_REQUIREMENTS.md) | [Non-Functional Requirements](docs/NON_FUNCTIONAL_REQUIREMENTS.md) | [Acceptance Criteria](docs/ACCEPTANCE_CRITERIA.md)

### Architecture & Specifications (`docs/`)
- [Architecture](docs/ARCHITECTURE.md) | [HLD](docs/HLD.md) | [LLD](docs/LLD.md) | [Data Flow](docs/DATA_FLOW.md)
- [Case Format](docs/CASE_FORMAT.md) | [Evidence Model](docs/EVIDENCE_MODEL.md) | [Ranking Algorithm](docs/RANKING_ALGORITHM.md)
- [CLI Specification](docs/CLI_SPECIFICATION.md) | [Plugin SDK](docs/PLUGIN_SDK.md) | [API Reference](docs/API_REFERENCE.md)
- [Threat Model](docs/THREAT_MODEL.md) | [Architectural Decisions](docs/DECISIONS.md)

### Engineering, Quality & Operations (`docs/`)
- [Installation](docs/INSTALLATION.md) | [Build Guide](docs/BUILD.md) | [Troubleshooting](docs/TROUBLESHOOTING.md)
- [Test Strategy](docs/TEST_STRATEGY.md) | [Testing Guide](docs/TESTING.md) | [Benchmarks](docs/BENCHMARKS.md)
- [Coding Standards](docs/CODING_STANDARDS.md) | [Branching Strategy](docs/BRANCHING_STRATEGY.md) | [Definition of Done](docs/DEFINITION_OF_DONE.md)
- [Release Process](docs/RELEASE_PROCESS.md) | [Release Checklist](docs/RELEASE.md) | [Versioning](docs/VERSIONING.md)
