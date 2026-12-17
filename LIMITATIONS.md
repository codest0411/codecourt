# Known Limitations & Scope Boundaries

This document states the explicit design boundaries and technical limitations of **CODECOURT** (`codecourt-engine`) so users understand what the tool does and does not claim to do.

---

## 1. Heuristic Scoring, Not Statistical Probability

- CODECOURT's `0–100` Suspect Score is a **deterministic heuristic evidence score** derived from six weighted factors (`25 + 20 + 15 + 15 + 20 + 5 = 100`) minus Defence contradiction penalties.
- **It is NOT a mathematical probability** (e.g., `89/100` does not mean "89% chance of guilt").
- When total evidence falls below minimum confidence thresholds or contradictions cancel support, CODECOURT explicitly outputs **`INCONCLUSIVE`** instead of guessing.

---

## 2. Initial Language & Toolchain Scope

- **Initial Supported Language:** **C++** (C++20 and earlier standard C++ projects analyzed via Clang LibTooling / Clang AST).
- **Other Languages:** JavaScript/TypeScript, Python, Rust, or Go are **out of scope for v1.0** and deferred to post-1.0 Plugin SDK adapters.
- **Test Frameworks (Initial):** CTest, Catch2, and GoogleTest. Custom test harnesses require the `codecourt import` schema or a Plugin SDK adapter.
- **Compiler & Coverage Artifacts:** Full AST analysis requires `compile_commands.json`; coverage correlation initially targets `llvm-cov`.

---

## 3. Ordinary Correctness Failures vs. Specialized Domains

CODECOURT is designed for **ordinary software correctness failures** (crashes, failed unit tests, calculation errors, regressions, off-by-one bugs, boundary conditions, formatting/conversion errors). It is **not** a replacement for:
- Formal verification or theorem provers
- Distributed consensus / network partition chaos testing across multi-node clusters
- Hardware errata or kernel driver timing diagnostics without user-space execution traces
- Security exploit fuzzing (e.g., AFL++/libFuzzer), though crashes discovered by fuzzers can be imported as cases

---

## 4. Counterfactual & Reproduction Constraints

- Counterfactual debugging requires the project to build and execute tests locally inside an isolated copy within configured `--timeout`, disk, and memory limits.
- Failures depending on external live network services, proprietary hardware dongles, or non-deterministic wall-clock/OS race conditions may be marked `AWAITING_REPRODUCTION` or `INCONCLUSIVE` unless recorded execution events are supplied.

---

## 5. No Automatic Code Patching

- CODECOURT investigates, ranks suspects, reproduces failures, and verifies user-supplied fixes (`codecourt verify-fix`).
- **It does not autonomously rewrite and commit production source code**; human developers remain the final authority on code fixes.

---

## 6. Offline-First & Optional Extensions

- Core operation uses zero external AI APIs. Optional local LLM narrative helpers (planned post-1.0) will never alter deterministic evidence scores or override `INCONCLUSIVE` verdicts.
