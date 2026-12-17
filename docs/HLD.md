# High-Level Design (HLD)

This document details the subsystem interactions, concurrency model, Digital Courtroom UI architecture, and cross-platform isolation boundaries for **CODECOURT**.

---

## 1. End-to-End Investigation Pipeline

```mermaid
flowchart LR
    Fail[Test Failure or Crash] --> Case[Case Creation]
    Case --> Collect[Evidence Collector]
    Collect --> Src[Source Code Analysis]
    Collect --> Git[Git History Analysis]
    Collect --> Exec[Execution Analysis]
    Src --> Corr[Evidence Correlation]
    Git --> Corr
    Exec --> Corr
    Corr --> Rank[Suspect Ranking & Parallel Jury]
    Rank --> Repro[Reproduction Engine]
    Repro --> Rep[Investigation Report]
```

---

## 2. Parallel Jury Engine Architecture (Flagship)

To avoid single-heuristic bias while preventing evidence double-counting, **Hypothesis Evaluation** runs five independent juries in parallel:

```mermaid
flowchart TB
    Artifacts[(Normalized Evidence Artifacts)]
    Artifacts --> J1[Git History Jury]
    Artifacts --> J2[Execution Jury]
    Artifacts --> J3[Source Code Jury]
    Artifacts --> J4[Test Coverage Jury]
    Artifacts --> J5[Regression Jury]

    J1 --> Arbiter[Evidence Evaluation & Deduplication Arbiter]
    J2 --> Arbiter
    J3 --> Arbiter
    J4 --> Arbiter
    J5 --> Arbiter

    Arbiter --> Conflicts[Conflict Preservation Log]
    Arbiter --> Score[Deduplicated Heuristic Score 0-100 / INCONCLUSIVE]
    Conflicts --> Final[Final Investigation Report]
    Score --> Final
```

### Key HLD Rules for the Parallel Jury
1. **Independence:** Each jury emits its own `JuryVerdict` (`SUPPORT`, `CONFLICT`, or `ABSTAINED`), cited `artifact_id`s, and rationale.
2. **Conflict Preservation:** Dissenting juries are never suppressed (e.g., `4/5` supporting with 1 conflicting jury remains clearly visible).
3. **Zero Score Inflation:** If both the Execution Jury and Test Coverage Jury cite the same underlying artifact or factor slot, the Arbiter counts that evidence once toward the 100-point rubric.

---

## 3. Bug Family Tree Clustering

Historical cases are organized into a multi-level Bug Family Tree using Bug DNA and AST fault signatures:

```mermaid
flowchart TD
    Root[Calculation Error] --> DP[Decimal Precision]
    Root --> ID[Incorrect Discount]
    DP --> INV[Invoice Failure]
    ID --> CHK[Checkout Failure]
    INV --> PAY[Payment Test Failure]
    CHK --> PAY
```

---

## 4. Digital Courtroom GUI Architecture (Qt6/QML)

- **Pattern:** MVVM / C++ `QAbstractListModel` & `Q_PROPERTY` bridges backed by `codecourt_core`.
- **15 Pages:** `Dashboard`, `New Investigation`, `All Cases`, `Digital Courtroom`, `Suspect Ranking`, `Evidence Explorer`, `Source Code Viewer`, `Git History`, `Execution Timeline`, `Dependency Graph`, `Reproduction Lab`, `Fix Verification`, `Reports`, `Settings`, `About`.
- **Theme System:**
  - **Dark Theme (Default):** Graphite backgrounds, amber highlights, green verified indicators, red failure markers.
  - **Light Theme (Optional):** Accessible high-contrast light palette sharing semantic status tokens.
- **Async Execution:** All long-running commands (`investigate`, `reproduce`, `verify-fix`) execute on the `codecourt_core` worker pool and stream progress signals to QML without blocking the 60 FPS UI thread.

---

## 5. Counterfactual Sandboxing & Resource Limits

When executing reproduction or fix verification:
1. `PlatformAbstraction` creates an isolated temporary workspace outside the primary repository's active working tree (respecting `--dry-run` by planning without copying/executing).
2. Subprocesses execute via direct `argv` launch with enforced wall-clock `--timeout`, memory limits, and thread caps.
3. On completion, cancellation, or crash, temporary workspaces are cleaned up (or optionally retained under debug flags) without ever altering the user's uncommitted edits.

---

## 6. Storage & Crash Recovery Design

- **Directory-per-Case:** `.codecourt/cases/<CASE_ID>/` holds `case.json`, `evidence.json`, `suspects.json`, `jury_report.json`, `timeline.json`, and `checkpoints/`.
- **Atomic Writes:** Every state transition writes `<file>.tmp`, flushes buffers to disk, and performs an atomic rename.
- **Checkpointing:** Each completed pipeline stage (`COLLECTING_EVIDENCE` → `ANALYSING` → `AWAITING_REPRODUCTION`) persists a checkpoint so interrupted runs resume cleanly.
