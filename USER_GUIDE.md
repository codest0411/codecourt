# CODECOURT User Guide — How It Works & How to Use It

> **"Every Bug Leaves Evidence."**  
> A practical guide to understanding **CODECOURT** (`codecourt`) and running bug investigations end-to-end.

---

## 1. How CODECOURT Works

When a unit test fails or a C++ program crashes, root-cause clues are usually scattered across test logs, stack traces, source files, and Git commit history. **CODECOURT** collects those artifacts **100% locally and offline** (no cloud APIs, no external databases) and structures each failure as a **digital courtroom case**.

### End-to-End Investigation Pipeline

```mermaid
flowchart LR
    A["Failing Test or Crash Log"] --> B["1. Case Creation (CREATED)"]
    B --> C["2. Forensic Ingestion (COLLECTING_EVIDENCE)"]
    C --> D1["Source & Pattern Scan"]
    C --> D2["Git History (libgit2)"]
    C --> D3["Test & Stack Parser (RE2)"]
    C --> D4["Coverage Analysis"]
    D1 --> E["3. Suspect Nomination & Evidence Ledger"]
    D2 --> E
    D3 --> E
    D4 --> E
    E --> F["4. Deterministic Judge (25/20/15/15/20/5) & Parallel Jury (5 Juries)"]
    F --> G["5. Isolated Reproduction (Counterfactual Sandbox)"]
    G --> H["6. Report & Fix Verification (HTML / MD / JSON / DOT)"]
```

### What Each Stage Actually Does

1. **Case Creation & Lifecycle (`CREATED` → `CLOSED`):**
   - `codecourt` initializes `.codecourt/` in your project and creates a persistent Case directory (e.g., `.codecourt/cases/CC-2026-00001/`).
   - Every case follows a strict 10-state lifecycle (`CREATED`, `COLLECTING_EVIDENCE`, `ANALYSING`, `AWAITING_REPRODUCTION`, `REPRODUCED`, `INCONCLUSIVE`, `AWAITING_FIX`, `FIX_VERIFIED`, `CLOSED`, `REOPENED`) with atomic temp-file writes and recovery checkpoints.

2. **Forensic Analyzers (Read-Only on Your Source Tree):**
   - **Project Scanner:** Finds CMake files, `compile_commands.json`, build trees, source files, headers, and tests.
   - **Test & Stack Parsers (`RE2`):** Parses CTest, Catch2, GoogleTest outputs, and GDB/LLDB/MSVC stack frames in linear time (safe against malformed logs).
   - **Source Analyzer:** Maps functions, call relationships (`Witnesses`), and common fault patterns (`narrowing_cast`, `boundary_condition`, `arithmetic_division`).
   - **Git History Analyzer (`libgit2`):** Reads commit logs and diff hunks mapped to function line ranges without spawning `git` or touching your working tree.
   - **Coverage Analyzer:** Reads `llvm-cov` JSON (`coverage.json`) if present, or derives call-path slices separating failing tests from passing tests.

3. **Prosecutor vs. Defence Evidence & Deterministic Ranking (`0–100`):**
   - Supporting clues become **`PROSECUTOR`** evidence; contradictory clues (such as functions covered cleanly by passing sibling tests, untouched in Git history, or still failing after a counterfactual revert) become **`DEFENCE`** penalties.
   - The **Judge (`EvidenceRanker`)** computes an exact integer **heuristic evidence score** (never framed as a statistical probability):
     - Stack trace involvement: **`25`**
     - Failed test coverage: **`20`**
     - Relevant Git changes: **`15`**
     - Dependency proximity: **`15`**
     - Reproduction evidence: **`20`**
     - Similar previous failures (`Bug DNA`): **`5`**
     - Minus **`DEFENCE`** penalties, clamped to `[0, 100]`.
   - **Anti-Inflation:** Duplicate `(suspect_id, factor, artifact_id)` citations are counted **once**.
   - **Honesty Guard (`INCONCLUSIVE`):** If top score `< 40`, only 1 factor contributed, two unrelated suspects tie within `<= 3` points without reproduction, or no suspects map, CODECOURT returns `INCONCLUSIVE` instead of guessing.

4. **Parallel Jury Engine (5 Independent Juries):**
   - Five juries (**Git History**, **Execution**, **Source Code**, **Test Coverage**, **Regression**) run concurrently and emit `SUPPORT`, `CONFLICT`, or `ABSTAINED`. Disagreements stay visible alongside the deduplicated score.

5. **Isolated Reproduction & Fix Verification:**
   - Copies your project into a temporary sandbox (`WorkspaceGuard`), builds and runs the failing test (and optionally exports a `--revision` snapshot via `libgit2` to test counterfactual behavior) **without modifying your working tree**.
   - After you fix the bug, `codecourt verify-fix` re-tests your working tree in a clean sandbox before allowing `codecourt close`.

---

## 2. How to Run CODECOURT

### Option A — Run via Docker (Works on Windows, Linux, and macOS)

> Recommended on Windows machines where **Windows Smart App Control** blocks unsigned local `.exe` builds.

1. **Make sure Docker Desktop is running**, then build the image once from the repository root:
   ```bash
   docker build -t codecourt:dev .
   ```
2. **Run commands offline (`--network=none`)** by mounting your target project folder into `/work`:
   ```powershell
   # PowerShell (Windows)
   docker run --rm --network=none -v "${PWD}/examples/calculation-error:/work" -w /work codecourt:dev doctor --project /work
   ```
   ```bash
   # Bash (Linux / macOS / WSL2)
   docker run --rm --network=none -v "$(pwd)/examples/calculation-error:/work" -w /work codecourt:dev doctor --project /work
   ```
3. **Run the automated Catch2/CTest suite inside Docker:**
   ```bash
   docker run --rm --network=none --entrypoint ctest codecourt:dev --test-dir /src/build/linux --output-on-failure
   ```

### Option B — Build & Run Natively (Linux / macOS / Windows)

- **Linux / macOS (with `VCPKG_ROOT` set or system packages installed):**
  ```bash
  cmake --preset dev-debug
  cmake --build --preset dev-debug --parallel
  ctest --preset dev-debug --output-on-failure
  ./build/dev-debug/apps/cli/codecourt --help
  ```
- **Windows (Developer PowerShell for VS, on hosts allowing unsigned local binaries):**
  ```powershell
  cmake --preset win-debug
  cmake --build --preset win-debug --parallel
  ctest --preset win-debug --output-on-failure
  .\build\win-debug\apps\cli\codecourt.exe --help
  ```

---

## 3. Step-by-Step Walkthrough (Using `examples/calculation-error`)

Below is the complete workflow from failure to verified fix.  
*(If using Docker, prefix each command with `docker run --rm --network=none -v "${PWD}/examples/calculation-error:/work" -w /work codecourt:dev` and pass `--project /work`.)*

### Step 1: Check Your Environment
```bash
codecourt doctor --project examples/calculation-error
```
Verifies CMake, Ninja, Git, C++20 compiler, embedded `libgit2` + `RE2`, and project path health.

### Step 2: Initialize `.codecourt/` in Your Repository
```bash
codecourt init --project examples/calculation-error
```
Creates `.codecourt/config.json`, `.codecourt/index.json`, and `.codecourt/cases/`.

### Step 3: Investigate a Failing Test
```bash
codecourt investigate --project examples/calculation-error --test BillingTest.DiscountRounding
```
Or import an existing failure/crash log without running a build:
```bash
codecourt import --project . --input failure.log
```
Example output:
```text
CASE: CC-2026-00001 | STATUS: REPRODUCED
CRIME SCENE: billing::BillingEngine::calculateTotal (src/billing.cpp:12)
RANK #1: billing::BillingEngine::calculateTotal (src/billing.cpp:9)
Heuristic Evidence Score: 75 / 100  [Heuristic Evidence Score — NOT a statistical probability]
  Stack: 25/25 | Coverage: 20/20 | Git: 0/15 | Proximity: 15/15 | Repro: 15/20 | History: 0/5 | Defence: -0
PARALLEL JURY: 4/5 supporting | Deduplicated: 0 merged citation(s)
```

### Step 4: Inspect Suspects, Evidence, Timeline & Case List
```bash
codecourt cases --project examples/calculation-error
codecourt suspects --project examples/calculation-error --input CC-2026-00001
codecourt evidence --project examples/calculation-error --input CC-2026-00001
codecourt timeline --project examples/calculation-error --input CC-2026-00001
```
Add `--json` to any command for machine-readable output.

### Step 5: Generate Reports (HTML, Markdown, JSON, Graphviz DOT)
```bash
# Visual dark-themed HTML report (open in any browser)
codecourt report --project examples/calculation-error --input CC-2026-00001 --format html --output examples/calculation-error/build/report.html

# Markdown summary
codecourt report --project examples/calculation-error --input CC-2026-00001 --format md --output examples/calculation-error/build/report.md

# Structured JSON bundle
codecourt report --project examples/calculation-error --input CC-2026-00001 --format json --output examples/calculation-error/build/report.json

# Graphviz Evidence Graph (.dot)
codecourt report --project examples/calculation-error --input CC-2026-00001 --format dot --output examples/calculation-error/build/graph.dot
```

### Step 6: Counterfactual Reproduction (Optional Git Revision Check)
Test whether a previous commit passes in an isolated temporary copy (never touches your working tree):
```bash
codecourt reproduce --project . --input CC-2026-00001 --revision HEAD~1
```
Preview what `reproduce` would do without copying files or running tests:
```bash
codecourt reproduce --project . --input CC-2026-00001 --revision HEAD~1 --dry-run
```

### Step 7: Fix the Bug, Verify in Isolation & Close the Case
1. Edit the buggy source code (e.g., fix integer division `discount_percent / 100` → `static_cast<double>(discount_percent) / 100.0` in `examples/calculation-error/src/billing.cpp`).
2. Verify the fix in an isolated build & regression suite:
   ```bash
   codecourt verify-fix --project examples/calculation-error --input CC-2026-00001
   ```
3. Close the verified case (or reopen later as an appeal with `reopen`):
   ```bash
   codecourt close --project examples/calculation-error --input CC-2026-00001
   ```

---

## 4. All 18 CLI Commands & Standard Flags

### Commands
| Command | What It Does |
| :--- | :--- |
| `init` | Initialize `.codecourt/` local store in a project |
| `doctor` | Check compiler, CMake, Ninja, Git, and project directory health |
| `investigate` | Run end-to-end investigation (test capture, AST/Git/coverage, Parallel Jury, ranking, reproduction) |
| `analyze` | Run static source, Git, and dependency analysis without isolated reproduction |
| `import` | Create/analyze a case from an existing failure or crash log (`--input <file>`) |
| `trace` | Parse and inspect a raw stack trace (`--input <file>`) |
| `cases` | List all local cases in `.codecourt/index.json` |
| `history` | Show recent Git commits and touched files via embedded `libgit2` |
| `suspects` | Show ranked suspect breakdown and Parallel Jury verdicts for `--input <CASE_ID>` |
| `evidence` | List all `PROSECUTOR`, `DEFENCE`, and `CONTEXT` items for `--input <CASE_ID>` |
| `timeline` | Show ordered Git, test, and stack-frame timeline events for `--input <CASE_ID>` |
| `reproduce` | Run isolated reproduction and optional counterfactual `--revision` check |
| `compare` | Compare two cases (`codecourt compare <CASE_A> <CASE_B>`) for shared suspects and Bug DNA |
| `verify-fix` | Build and test working-tree fix in an isolated sandbox |
| `report` | Export `html`, `md`, `json`, or `dot` report (`--format`, `--output`) |
| `close` | Transition a `FIX_VERIFIED` or `INCONCLUSIVE` case to `CLOSED` |
| `reopen` | Transition a `CLOSED` or `INCONCLUSIVE` case to `REOPENED` |
| `gui` | Desktop GUI entrypoint (currently returns a diagnostic in headless CLI builds; planned for Phase 8) |

### Standard Flags
`--help` (`-h`), `--version` (`-v`), `--json`, `--verbose`, `--quiet` (`-q`), `--project <dir>`, `--test <pattern>`, `--input <path|case_id>`, `--output <path>`, `--format <text|md|html|json|dot>`, `--revision <rev>`, `--timeout <seconds>`, `--dry-run`.

---

## 5. Where Outputs Are Stored

Inside your target project:
```text
.codecourt/
├── config.json                     # Default timeout, Git commit depth, runner preference
├── index.json                      # Fast summary index of all local cases
└── cases/
    └── CC-2026-00001/
        ├── case.json               # Case metadata, crime scene, verdict, status history
        ├── suspects.json           # 6-factor score breakdown & INCONCLUSIVE status
        ├── jury_report.json        # 5-jury verdicts & duplicate citation audit
        ├── evidence.json           # Prosecutor / Defence / Context ledger
        ├── timeline.json           # Chronological sequence of events
        ├── graph.dot               # Graphviz Evidence Graph
        ├── checkpoints/            # Recovery checkpoints
        └── artifacts/              # Captured raw test/stack output
```

You can also place a `.codecourt.json` file in your project root to customize defaults:
```json
{
  "default_timeout_sec": 120,
  "max_git_commits": 200,
  "preferred_test_runner": "auto"
}
```
