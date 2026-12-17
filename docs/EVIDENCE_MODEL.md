# Evidence Model

In **CODECOURT**, every investigative claim must be backed by a concrete, inspectable **`EvidenceItem`**. This document defines the data model, Prosecutor vs. Defence polarity, Evidence Graph semantics, and deduplication invariants.

---

## 1. Evidence Polarity (Courtroom Roles)

| Polarity | Courtroom Role | Effect on Score | Examples |
| :--- | :--- | :--- | :--- |
| **`PROSECUTOR`** | Supporting evidence implicating a Suspect | Adds up to the factor's maximum weight (`25`, `20`, `15`, `15`, `20`, or `5`) | Function appears in crash stack frame #1; modified in recent commit; covered exclusively by failing test; counterfactual revert fixes test |
| **`DEFENCE`** | Contradictory evidence arguing against involvement | Deducts penalty points from the Suspect's raw score | Function never executed during failing test (`0%` failing coverage); identical execution path passes in sibling test with same inputs; untouched across known-good to bad commit window |
| **`CONTEXT`** | Witness & structural context | `0` direct points (informs Witnesses & Timeline) | Upstream caller signature, build preset metadata, environment info |

---

## 2. Canonical `EvidenceItem` Fields

| Field | Type | Description |
| :--- | :--- | :--- |
| `evidence_id` | string | Unique item ID within the case (`EV-0001`) |
| `artifact_id` | string | Deterministic SHA-256 content/location key used for **deduplication** across Juries |
| `suspect_id` | string | Target function/method symbol (`BillingEngine::calculateTotal()`) |
| `polarity` | enum | `PROSECUTOR` \| `DEFENCE` \| `CONTEXT` |
| `factor` | enum | One of the 6 ranking factors or `CONTRADICTION_PENALTY` |
| `source_analyzer` | string | Originating module/jury (e.g., `StackTraceParser`, `GitHistoryJury`) |
| `location` | object | `{ file, start_line, end_line, commit_sha }` |
| `summary` | string | Human-readable deterministic explanation |
| `raw_weight` | integer | Points contributed before capping at factor maximum |

---

## 3. Evidence Graph Structure

The **Evidence Graph** connects Cases, Crime Scenes, Suspects, Witnesses, and Evidence Items into a single auditable graph:

```mermaid
flowchart LR
    Case["Case: CC-2026-00142"] --> CS["Crime Scene: src/billing.cpp:184"]
    CS --> S1["Suspect #1: calculateTotal() (89/100)"]
    CS --> S2["Suspect #2: applyTax() (18/100)"]

    E1["Prosecutor: Stack Frame #1 (25/25)"] --> S1
    E2["Prosecutor: Failing Coverage (20/20)"] --> S1
    E3["Prosecutor: Commit HEAD~2 Diff (15/15)"] --> S1
    E4["Prosecutor: Counterfactual Revert Pass (15/20)"] --> S1

    W1["Witness: InvoiceBuilder::build()"] -. calls .-> S1
    D1["Defence: Unchanged & Covered by Passing TaxTest (-20)"] --> S2
```

---

## 4. Artifact Deduplication Invariant

Multiple Juries or Analyzers frequently examine the same underlying evidence from different perspectives:
- *Example:* `Execution Jury` flags `src/billing.cpp:184` from stack frame #1, while `Source Code Jury` inspects `src/billing.cpp:184` in the AST.
- Each `EvidenceItem` records its `artifact_id`. When aggregating points per factor and across juries, the **Evidence Evaluation Arbiter** enforces:
  1. **Single-Credit Rule:** Identical `(suspect_id, factor, artifact_id)` tuples never double-count points.
  2. **Factor Cap Rule:** Sum of Prosecutor items for any factor is strictly capped at that factor's weight (`25`, `20`, `15`, `15`, `20`, or `5`).
  3. **Full Attribution:** Both Juries remain listed as citing that `artifact_id` in `jury_report.json` so traceability is preserved without score inflation.
