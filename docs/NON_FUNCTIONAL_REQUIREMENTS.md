# Non-Functional Requirements

Quality attributes, reliability, performance, portability, and security requirements (`NFR-*`) for **CODECOURT**.

---

## 1. Portability & Cross-Platform Parity (`NFR-PORT`)

- **`NFR-PORT-01`:** Core C++20 engine, CLI, and Qt6/QML Digital Courtroom must build and run on **Windows (10/11 x64)**, **Linux (major distros x64/arm64)**, and **macOS (Apple Silicon & Intel)**.
- **`NFR-PORT-02`:** All filesystem paths, subprocess invocations, process signals, and symbolizers must go through `PlatformAbstraction`—zero platform-specific assumptions in core ranking or case logic.
- **`NFR-PORT-03`:** Distributions must support single-command install and portable offline archives (MSI/ZIP, DEB/RPM/AppImage, DMG/Homebrew).

## 2. Determinism & Reproducibility (`NFR-DET`)

- **`NFR-DET-01`:** Given identical repository state, test logs, coverage files, and configuration, CODECOURT must produce **bit-for-bit identical** suspect scores, jury consensus, and rankings across OSes and CPU core counts.
- **`NFR-DET-02`:** Parallel Jury execution via `std::thread` must sort and merge evidence deterministically by canonical `artifact_id` before scoring.

## 3. Performance & Resource Limits (`NFR-PERF`)

- **`NFR-PERF-01`:** CLI cold startup (`codecourt --help` / `codecourt cases`) target: `< 100 ms`.
- **`NFR-PERF-02`:** Bounded `std::thread` worker pool must cap concurrent AST/reproduction tasks to prevent CPU/RAM exhaustion.
- **`NFR-PERF-03`:** Configurable `--timeout`, maximum disk workspace size, and per-process memory limits must guard counterfactual reproduction runs.
- **`NFR-PERF-04`:** Benchmarks in `benchmarks/` (Google Benchmark) must track parsing, AST indexing, graph traversal, and ranking latency/memory regressions.

## 4. Reliability & Crash Recovery (`NFR-REL`)

- **`NFR-REL-01`:** All case, evidence, and index persistence must use **atomic file operations** (write temporary file → flush → atomic rename).
- **`NFR-REL-02`:** Interrupting an investigation (`SIGINT`/`SIGTERM` or GUI cancel) must cleanly terminate child reproduction processes, remove/unlock temporary sandboxes, and save a resumable checkpoint.
- **`NFR-REL-03`:** Corrupt single-case JSON files must never crash `codecourt cases` or erase other stored cases.

## 5. Privacy & Security (`NFR-SEC`)

- **`NFR-SEC-01`:** Core engine must perform **zero outbound network connections** (verified in offline test environments).
- **`NFR-SEC-02`:** No shell command string concatenation (`system()`, `sh -c`) when invoking compilers, test runners, or LLDB—use direct `argv` process APIs.
- **`NFR-SEC-03`:** Case import and archive extraction must validate canonical paths to prevent directory traversal (`../`) and symlink escapes.
- **`NFR-SEC-04`:** All structured logs (`spdlog`) must stay local and respect `--quiet` / `--verbose` levels.

## 6. Maintainability & Developer Experience (`NFR-MAINT`)

- **`NFR-MAINT-01`:** C++20 codebase must pass `clang-format` and `clang-tidy` checks cleanly in CI.
- **`NFR-MAINT-02`:** All JSON outputs (`case.json`, `report.json`, CLI `--json`) must conform to versioned JSON Schemas in `schemas/`.
- **`NFR-MAINT-03`:** Public headers in `include/codecourt/` must carry Doxygen documentation comments, paired with offline MkDocs user documentation.
