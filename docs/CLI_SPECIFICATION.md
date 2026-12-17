# CLI Specification (`codecourt`)

The **`codecourt`** CLI (`apps/cli`) is built with **CLI11** on top of the shared `codecourt_core` C++20 library. It provides **18 commands** and **13 standard flags**, deterministic `--json` output, optional interactive TUI navigation, and shell autocompletion.

---

## 1. Command Summary (18 Commands)

| Command | Purpose | Primary Case Status Effect |
| :--- | :--- | :--- |
| `codecourt init` | Initialize `.codecourt/` local store and `.codecourt.json` profile in a project | — |
| `codecourt analyze` | Run static AST, Git history, and dependency analysis on a project or case | `COLLECTING_EVIDENCE` → `ANALYSING` |
| `codecourt investigate` | End-to-end investigation: create case, collect evidence, run Parallel Jury, rank suspects, optionally reproduce | `CREATED` → `REPRODUCED` / `INCONCLUSIVE` |
| `codecourt import` | Import external test XML/JSON, stack traces, coverage, or exported case bundles | `CREATED` or `REOPENED` |
| `codecourt trace` | Parse, demangle, and inspect a stack trace or recorded execution log | Updates `Evidence` / `Timeline` |
| `codecourt cases` | List, filter, and search local cases (supports `--json` and TUI mode) | Read-only |
| `codecourt history` | Inspect Git commit/churn/blame forensic history relevant to a file or case | Read-only |
| `codecourt suspects` | Display ranked suspects with 6-factor score breakdowns and Jury consensus | Read-only |
| `codecourt evidence` | Inspect Prosecutor, Defence, and Context evidence items and Graph details | Read-only |
| `codecourt timeline` | Display chronological Execution, Memory, and Thread timelines | Read-only |
| `codecourt reproduce` | Run isolated Failure Reproduction and Counterfactual Debugging experiments | `AWAITING_REPRODUCTION` → `REPRODUCED` / `INCONCLUSIVE` |
| `codecourt compare` | Compare two historical cases (shared suspects, Bug DNA, diffs) | Read-only |
| `codecourt verify-fix` | Verify working-tree fix against original failure and Fix Impact Analysis tests | `AWAITING_FIX` → `FIX_VERIFIED` |
| `codecourt report` | Export HTML, Markdown, or JSON investigation report (or Case Export bundle) | Read-only |
| `codecourt close` | Close a verified or resolved case | `FIX_VERIFIED` / `INCONCLUSIVE` → `CLOSED` |
| `codecourt reopen` | Reopen a closed or `INCONCLUSIVE` case for appeal with new evidence | `CLOSED` / `INCONCLUSIVE` → `REOPENED` |
| `codecourt doctor` | Verify local environment (C++ compiler, CMake, Clang/LLVM, LLDB, `llvm-cov`, Git, storage) | Read-only |
| `codecourt gui` | Launch the Qt6/QML Digital Courtroom desktop application | — |

---

## 2. Standard Flags (13 Flags)

| Flag | Short / Type | Description |
| :--- | :--- | :--- |
| `--help` | `-h` (flag) | Show command usage, options, and examples |
| `--version` | `-v` (flag) | Print `codecourt` version, build configuration, and schema version |
| `--json` | bool | Emit deterministic, schema-validated JSON to stdout for scripting and CI |
| `--verbose` | bool | Increase `spdlog` diagnostic verbosity (debug/trace details to stderr) |
| `--quiet` | `-q` (bool) | Suppress non-essential stdout prose (ideal with `--json` or scripts) |
| `--project` | path | Path to target C++ repository root (defaults to current working directory) |
| `--test` | string | Target test name or filter pattern (e.g., `BillingTest.DiscountRounding`) |
| `--input` | path | Input file path (stack trace, test report XML/JSON, reproduction payload, or case bundle) |
| `--output` | path | Output file or directory path for reports, graphs, or exports |
| `--format` | enum | Output format: `text`, `json`, `md`, `html`, `dot` (command-dependent) |
| `--revision` | string | Git revision, commit SHA, or range (e.g., `HEAD~2`, `v1.0..HEAD`) |
| `--timeout` | duration/sec | Maximum execution timeout for isolated builds, tests, or counterfactuals |
| `--dry-run` | bool | Preview planned actions, commands, and sandbox copies without mutating files or running tests |

---

## 3. Illustrative Usage Examples

```bash
# 1. Check local toolchain health
codecourt doctor

# 2. Initialize CODECOURT in a C++ repository
codecourt init --project .

# 3. Investigate a failing unit test end-to-end
codecourt investigate --project . --test BillingTest.DiscountRounding --timeout 120

# 4. Inspect ranked suspects in JSON for automation
codecourt suspects --input CC-2026-00142 --json

# 5. Preview counterfactual reproduction without modifying disk
codecourt reproduce --input CC-2026-00142 --revision HEAD~2 --dry-run

# 6. Verify developer fix and close the case
codecourt verify-fix --input CC-2026-00142
codecourt close --input CC-2026-00142

# 7. Export standalone offline HTML report
codecourt report --input CC-2026-00142 --format html --output billing-verdict.html

# 8. Open Digital Courtroom desktop GUI
codecourt gui --project .
```

---

## 4. Exit Codes

| Exit Code | Meaning |
| :---: | :--- |
| `0` | Success (including valid `INCONCLUSIVE` report when `--json` or read commands succeed) |
| `1` | General runtime or investigation execution failure |
| `2` | Invalid CLI arguments, flags, or configuration syntax |
| `3` | Case ID not found or invalid case state transition |
| `4` | Missing required local toolchain dependency (`codecourt doctor` failure) |
| `5` | Resource limit or `--timeout` exceeded during reproduction/verification |
| `6` | Fix verification failed (target or regression test still failing) |
| `130` | Interrupted gracefully via `SIGINT` (checkpoint saved) |

---

## 5. Developer Experience Extras

- **Shell Autocompletion:** Completion scripts for `bash`, `zsh`, `fish`, and `PowerShell` under `scripts/completions/`.
- **Interactive TUI:** Running `codecourt cases` or `codecourt suspects` in an interactive TTY offers keyboard navigation when `--json` and `--quiet` are unset.
- **Configuration Profiles (`.codecourt.json`):** Project-level defaults for `--project`, `--timeout`, thread count, excluded directories, and test runner presets.
