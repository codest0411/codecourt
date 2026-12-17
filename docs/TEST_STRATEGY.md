# Test Strategy & Controlled Validation Scenarios

This document defines the verification philosophy, test pyramid, and **10 Controlled Testing Scenarios** used to validate **CODECOURT**'s accuracy, determinism, and safety.

---

## 1. Verification Pyramid

1. **Unit Tests (Catch2 & GoogleTest):** Fast, isolated tests covering every module (`EvidenceRanker` exact weight math, `AtomicFile`, `CaseManager` 10-state machine, `StackTraceParser` RE2 rules, `ParallelJury` deduplication).
2. **Integration Tests (CTest):** End-to-end tests running `codecourt` against fixture C++ repositories (`tests/fixtures/`) with real Git histories, `compile_commands.json`, `llvm-cov` reports, and isolated counterfactual sandboxes.
3. **Controlled Failure Scenarios (10 Scenarios):** Deterministic benchmark suite measuring root-cause attribution accuracy across ordinary software correctness failures.
4. **UI & Packaging Smoke Tests:** Qt6/QML Digital Courtroom 15-page rendering tests and clean-OS installer smoke tests (Windows, Linux, macOS).
5. **Security & Offline Gate:** Containerized tests running with networking disabled to enforce [PRIVACY.md](../PRIVACY.md) and [THREAT_MODEL.md](THREAT_MODEL.md).

---

## 2. Ten Controlled Testing Scenarios

Every release candidate must be evaluated against these **10 deterministic C++ failure fixtures**:

| # | Scenario Name | Failure Mechanism | Primary Expected Evidence Signals |
| :-: | :--- | :--- | :--- |
| 1 | **Incorrect discount calculation** | Wrong percentage / order of discount application | Failing unit test, `calculateDiscount` coverage slice, recent commit diff, counterfactual revert |
| 2 | **Decimal precision loss** | Implicit `double` → `int` truncation or early rounding | Clang AST narrowing cast, failing assertion delta, `calculateTotal()` stack/coverage |
| 3 | **Wrong average calculation** | Integer division or denominator off-by-one | AST integer `BinaryOperator` `/`, failing test trace, dependency link |
| 4 | **Incorrect date formatting** | Wrong format token or zero-padding omission | String/date helper coverage exclusivity, recent Git edit |
| 5 | **Off-by-one loop output** | `<` vs `<=` boundary error in loop condition | AST `ForStmt` bound mutation, ASan/test mismatch, counterfactual prior commit |
| 6 | **Incorrect sorting result** | Inverted comparator or unstable tie predicate | Comparator AST & call witness, failing test vector, minimal reproduction |
| 7 | **Incorrect unit conversion** | Wrong conversion constant or inverted factor | `convertUnits()` exclusive failing coverage + Git blame |
| 8 | **Incorrect string formatting** | Truncated buffer, wrong delimiter, or escape bug | Test assertion diff, stack/coverage slice, AST formatting call |
| 9 | **Regression in a calculator function** | Commit `HEAD~k` breaks previously passing math behavior | `libgit2` regression bisect + counterfactual revert passes test |
| 10 | **Incorrect inventory total** | Stale accumulator or missing quantity multiplier | Loop/accumulator AST pattern, dependency caller proximity, test failure |

*(Plus negative control fixtures with stripped/insufficient artifacts to verify `INCONCLUSIVE` behavior.)*

---

## 3. Quality & Accuracy Metrics

For every controlled test suite run, CODECOURT measures and records:

| Metric | Definition |
| :--- | :--- |
| **Top-1 ranking accuracy** | Percentage of controlled scenarios where the true root-cause function ranks `#1` |
| **Top-3 ranking accuracy** | Percentage of controlled scenarios where the true root-cause function ranks within top `3` |
| **Inconclusive frequency** | Rate of `INCONCLUSIVE` verdicts (measured separately on valid scenarios vs. insufficient-evidence negative controls) |
| **False attribution frequency** | Rate at which an innocent function is ranked `#1` above threshold |
| **Execution time** | Wall-clock duration per investigation stage (ingestion, AST, Jury, counterfactual reproduction) |
| **Memory consumption** | Peak RSS memory during Clang AST + Parallel Jury + reproduction execution |

> **Current Status:** Controlled scenario fixtures and harness are `Planned` / `Not Started`. No accuracy percentages have been measured yet.
