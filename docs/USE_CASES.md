# Use Cases

Detailed operational use cases for **CODECOURT** (`codecourt-engine`).

---

## UC-01: Investigate a Failed Unit Test (`CC-2026-00142` Pattern)

- **Actor:** C++ Developer
- **Trigger:** `ctest` or `BillingTest.DiscountRounding` fails unexpectedly after recent commits.
- **Preconditions:** Project initialized (`codecourt init`), `compile_commands.json` available, local Git repository present.
- **Main Flow:**
  1. Developer runs `codecourt investigate --project . --test BillingTest.DiscountRounding`.
  2. `CaseManager` creates case `CC-2026-00142` (`CREATED` → `COLLECTING_EVIDENCE`).
  3. `EvidenceCollector` runs/parses test failure, stack trace, `llvm-cov` slice, `libgit2` recent diffs, and Clang AST nodes (`ANALYSING`).
  4. **Parallel Jury Engine** runs all 5 juries concurrently, deduplicates shared evidence, and computes deterministic 6-factor score (`89/100` for `BillingEngine::calculateTotal()` at `src/billing.cpp:184`).
  5. `ReproductionEngine` moves case to `AWAITING_REPRODUCTION`, verifies failure in an isolated copy, and runs counterfactual revert on `HEAD~2` (`REPRODUCED`).
  6. CLI prints ranked suspect, Prosecutor/Defence breakdown, Jury consensus (`4/5`), and `AWAITING_FIX` readiness.
- **Alternative Flow (Insufficient Evidence):** If coverage, traces, and diffs are absent or contradictory, Judge transitions case to `INCONCLUSIVE` and the Offline Investigation Assistant lists missing artifacts.

---

## UC-02: Counterfactual Investigation in Digital Courtroom GUI

- **Actor:** C++ Developer
- **Trigger:** Developer opens `codecourt gui` to inspect a complex regression.
- **Main Flow:**
  1. Developer selects the case from `All Cases` and opens `Digital Courtroom`.
  2. Developer inspects `Prosecutor` vs. `Defence` panels, `Execution Timeline`, and `Source Code Viewer` (with Evidence Heatmap highlighting `src/billing.cpp:184`).
  3. Developer switches to `Reproduction Lab` and triggers counterfactual checks: previous implementation pass check, input change, and supported config diff (Debug vs. Release).
  4. Results update the `Suspect Ranking` breakdown and `Reports` preview for export to HTML/Markdown/JSON.

---

## UC-03: Appeal an `INCONCLUSIVE` Case with Additional Evidence

- **Actor:** QA Engineer
- **Trigger:** Initial crash investigation ended in `INCONCLUSIVE` due to stripped symbols or missing coverage.
- **Main Flow:**
  1. Engineer builds with debug symbols / `llvm-cov` coverage and generates a fresh trace.
  2. Engineer runs `codecourt reopen --case CC-2026-00199` (`INCONCLUSIVE` → `REOPENED` → `COLLECTING_EVIDENCE`).
  3. Engineer imports new trace via `codecourt import --case CC-2026-00199 --input crash.trace` and re-runs `codecourt analyze`.
  4. Judge re-evaluates suspects with the newly attached evidence and updates the Verdict.

---

## UC-04: Verify Fix and Close Case

- **Actor:** C++ Developer
- **Trigger:** Developer patches `calculateTotal()` in working tree.
- **Main Flow:**
  1. Developer runs `codecourt verify-fix --case CC-2026-00142`.
  2. `FixVerifier` executes the original failing test, minimal reproduction input, and `Fix Impact Analysis` recommended tests in an isolated copy of the patched working tree.
  3. All targeted and regression checks pass (`FIX_VERIFIED`).
  4. Developer runs `codecourt close --case CC-2026-00142` (`CLOSED`) and archives an HTML report (`codecourt report --format html`).

---

## UC-05: Compare Two Historical Cases & Explore Bug Family Tree

- **Actor:** Tech Lead
- **Trigger:** Another calculation bug appears in checkout invoicing.
- **Main Flow:**
  1. Lead runs `codecourt compare CC-2026-00142 CC-2026-00210`.
  2. CODECOURT highlights shared Bug DNA, common AST narrowing pattern, and overlapping `BillingEngine` callers.
  3. Digital Courtroom's Bug Family Tree clusters both under `Calculation Error` → `Decimal Precision` / `Incorrect Discount`.
