# Evidence Ranking Algorithm & Parallel Jury Engine

This document specifies **CODECOURT**'s deterministic **Judge** scoring model and **Parallel Jury Engine**.

> **Fundamental Principle:** Every score produced by CODECOURT (`0–100`) is a **heuristic evidence score**, **NOT a statistical probability**. When evidence is insufficient or heavily contradicted, CODECOURT returns **`INCONCLUSIVE`**.

---

## 1. Deterministic 6-Factor Weight Table

Every candidate **Suspect** function is scored across six orthogonal evidence dimensions summing to **100**:

| # | Evidence Factor | Max Weight | Primary Sources | Scoring Criteria |
| :-: | :--- | :---: | :--- | :--- |
| 1 | **Stack trace involvement** | **25** | Stack Trace Parser, LLDB | Direct crime-scene frame (`25`), immediate caller (`18`), deeper user frame (`8–14`), absent (`0`) |
| 2 | **Failed test coverage** | **20** | `llvm-cov`, Test Result Analysis | Executed exclusively by failing test(s) (`20`), executed by both failing & passing tests (`10–14`), uncovered (`0`) |
| 3 | **Relevant Git changes** | **15** | `libgit2` History & Blame | Function modified in recent/regression window (`12–15`), adjacent file/header edit (`5–10`), unchanged (`0`) |
| 4 | **Dependency proximity** | **15** | Clang AST, Dependency Graph | Crime scene itself or 1-hop direct caller/callee (`12–15`), 2-hop witness (`6–10`), distant (`0–4`) |
| 5 | **Reproduction evidence** | **20** | Counterfactual / Reproduction Engine | Reproduced + counterfactual revert passes (`20`), isolated failure reproduced (`12–15`), unverified (`0`) |
| 6 | **Similar previous failures** | **5** | Bug DNA, Case History | Strong Bug DNA & suspect match (`5`), partial family match (`2–3`), none (`0`) |
| — | **Maximum Raw Score** | **100** | — | Clamped per factor to its exact cap |

---

## 2. Contradiction Penalties (Defence Evidence)

After computing the positive **Prosecutor** score across the 6 factors, **Defence** evidence subtracts deterministic penalty points:

| Defence Condition | Deduction | Rationale |
| :--- | :---: | :--- |
| Covered identically by passing sibling test with equivalent input | `-15` | Reduces likelihood that the function itself is broken |
| Zero execution coverage in failing test run (when coverage is present) | `-25` | Unexecuted code cannot directly trigger the runtime failure |
| Unchanged across verified known-good → bad regression interval | `-15` | Contradicts direct regression introduction |
| Counterfactual revert of suspect change still fails identically | `-20` | Disproves commit-specific causality |

The final suspect score is clamped to `[0, 100]`:
$$\text{FinalScore} = \max\left(0,\ \min\left(100,\ \sum_{i=1}^{6} \text{FactorScore}_i - \sum \text{DefencePenalty}\right)\right)$$

*(Note: Score computation uses exact integer arithmetic to guarantee cross-platform determinism.)*

---

## 3. `INCONCLUSIVE` Threshold Guard

CODECOURT refuses to guess when evidence is weak or contradictory. A case transitions to **`INCONCLUSIVE`** if **any** of the following hold:
1. **Low Evidence Ceiling:** Top suspect's `FinalScore < 40`.
2. **Single-Signal Isolation:** Only 1 of the 6 factors contributed points (e.g., Git churn alone without trace, coverage, or dependency link).
3. **Deadlock / Ambiguity:** Two or more unrelated suspects tie within `<= 3` points with no distinguishing counterfactual reproduction.
4. **Zero Suspects:** No project functions could be mapped from the available artifacts.

---

## 4. Illustrative Suspect Ranking Output (`CC-2026-00142`)

> *Illustrative target output format (`Planned` / not yet executed in code).*

```text
CASE: CC-2026-00142
STATUS: REPRODUCED
CRIME SCENE: BillingEngine::calculateTotal() at src/billing.cpp:184

RANK #1: BillingEngine::calculateTotal() (src/billing.cpp:184)
Heuristic Evidence Score: 89 / 100  [Heuristic Evidence Score — NOT a statistical probability]

  Factor Breakdown:
    [25/25] Stack trace involvement   — Frame #1 directly at src/billing.cpp:184
    [20/20] Failed test coverage      — Covered by failing BillingTest.DiscountRounding
    [15/15] Relevant Git changes      — Modified in HEAD~2 (discount rounding diff)
    [14/15] Dependency proximity      — Direct callee of InvoiceService::finalize()
    [15/20] Reproduction evidence     — Isolated test reproduces failure; HEAD~3 passes
    [ 0/ 5] Similar previous failures — No prior matching Bug DNA in local store
  Defence Deductions:
    [   0] No contradictory evidence observed for calculateTotal()
```

---

## 5. Flagship Addition: Parallel Jury Engine

Rather than relying on one monolithic scorer, the **Parallel Jury Engine** evaluates the case through **five independent analytical engines** concurrently:

```mermaid
flowchart LR
    Case[(Case Artifacts)] --> J1[1. Git History Jury]
    Case --> J2[2. Execution Jury]
    Case --> J3[3. Source Code Jury]
    Case --> J4[4. Test Coverage Jury]
    Case --> J5[5. Regression Jury]

    J1 --> EE[Evidence Evaluation & Deduplication]
    J2 --> EE
    J3 --> EE
    J4 --> EE
    J5 --> EE

    EE --> Report[Final Investigation Report]
```

### Anti-Inflation & Conflict Rules
1. **Strict Artifact Deduplication:** Every jury cites canonical `artifact_id`s. If the Execution Jury and Source Code Jury both reference `src/billing.cpp:184` frame/node overlap, the **Evidence Evaluation** layer deduplicates overlapping factor credits so **multiple engines citing the same evidence NEVER artificially inflate the score**.
2. **Visible Conflict Preservation:** If 4 juries support a suspect and 1 jury conflicts (or abstains), the dissenting verdict and its Defence reasoning remain prominently displayed in the Final Investigation Report and Digital Courtroom UI.

### Illustrative Parallel Jury Report (`calculateTotal()`)

> *Illustrative target output format (`Planned`).*

```text
PARALLEL JURY REPORT — Suspect: BillingEngine::calculateTotal()
Jury Consensus: 4 / 5 Supporting | Deduplicated Jury Score: 87 / 100

  [SUPPORT]  Git History Jury   — Commit diff modified discount rounding at src/billing.cpp:180-192
  [SUPPORT]  Execution Jury     — Active in Frame #1 at crash/assertion site src/billing.cpp:184
  [SUPPORT]  Source Code Jury   — Clang AST flagged implicit floating-to-integer truncation
  [SUPPORT]  Test Coverage Jury — Branch at line 184 executed exclusively by failing discount test
  [CONFLICT] Regression Jury    — Baseline tag v1.0.0 lacks identical fixture schema (conflict kept visible)

  Deduplication Audit: 2 shared artifact citations merged (0 double-counted points).
```
