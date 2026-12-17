# Case Format & Lifecycle Specification

Every investigation in **CODECOURT** is persisted locally as a self-contained **Case Directory** validated against JSON Schemas in `schemas/`.

---

## 1. Local Case Store Layout

By default, CODECOURT stores cases under `.codecourt/` in the project root (or a custom path configured in `.codecourt.json`):

```text
.codecourt/
├── config.json                 # Local project configuration profile
├── index.json                  # Fast summary index of all cases & Bug DNA hashes
└── cases/
    └── CC-2026-00142/
        ├── case.json           # Case metadata, status, crime scene, verdict summary
        ├── evidence.json       # Normalized Prosecutor, Defence, and Context evidence items
        ├── suspects.json       # Ranked suspects with 6-factor score breakdowns
        ├── jury_report.json    # Parallel Jury Engine (5 juries) verdicts & conflicts
        ├── timeline.json       # Chronological execution, memory, and thread events
        ├── graph.dot           # Evidence & dependency graph (Graphviz DOT)
        ├── checkpoints/        # Crash-recovery stage checkpoints
        └── artifacts/          # Sanitized raw logs, minimal inputs, counterfactual diffs
```

---

## 2. Case Lifecycle (10 Mandatory Statuses)

| Status | Meaning | Allowed Next Statuses |
| :--- | :--- | :--- |
| `CREATED` | Case initialized with raw trigger metadata | `COLLECTING_EVIDENCE`, `CLOSED` |
| `COLLECTING_EVIDENCE` | Gathering traces, AST, Git history, and coverage | `ANALYSING`, `INCONCLUSIVE` |
| `ANALYSING` | Running Suspect ID, Parallel Jury, and Ranking | `AWAITING_REPRODUCTION`, `INCONCLUSIVE` |
| `AWAITING_REPRODUCTION` | Suspects ranked; awaiting counterfactual confirmation | `REPRODUCED`, `INCONCLUSIVE` |
| `REPRODUCED` | Failure deterministically reproduced in isolated copy | `AWAITING_FIX`, `INCONCLUSIVE` |
| `INCONCLUSIVE` | Evidence insufficient or contradictory to name Verdict | `REOPENED`, `CLOSED` |
| `AWAITING_FIX` | Investigation complete; awaiting developer code fix | `FIX_VERIFIED`, `REOPENED` |
| `FIX_VERIFIED` | Fix passed original failure & impacted regression tests | `CLOSED`, `REOPENED` |
| `CLOSED` | Case closed with verified fix or explicit user closure | `REOPENED` |
| `REOPENED` | Appeal triggered with additional evidence or regression | `COLLECTING_EVIDENCE` |

---

## 3. Illustrative `case.json` Structure

> *Illustrative schema example matching case `CC-2026-00142` (`Planned` format).*

```json
{
  "schema_version": "1.0.0",
  "case_id": "CC-2026-00142",
  "title": "BillingTest.DiscountRounding failure in calculateTotal()",
  "status": "REPRODUCED",
  "created_at": "2026-04-12T10:15:00Z",
  "updated_at": "2026-04-12T10:15:18Z",
  "crime_scene": {
    "test_name": "BillingTest.DiscountRounding",
    "file": "src/billing.cpp",
    "line": 184,
    "function": "BillingEngine::calculateTotal()",
    "failure_summary": "Expected 89.90, observed 89.00"
  },
  "bug_dna": {
    "fingerprint": "dna:calc:narrowing_cast:v1:7a91c3",
    "family_path": ["Calculation Error", "Incorrect Discount", "Invoice Failure"]
  },
  "verdict": {
    "outcome": "SUSPECT_RANKED",
    "top_suspect": "BillingEngine::calculateTotal()",
    "heuristic_score": 89,
    "max_score": 100,
    "is_statistical_probability": false,
    "jury_support": "4/5",
    "jury_combined_score": 87
  },
  "history": [
    { "from": "CREATED", "to": "COLLECTING_EVIDENCE", "at": "2026-04-12T10:15:01Z" },
    { "from": "COLLECTING_EVIDENCE", "to": "ANALYSING", "at": "2026-04-12T10:15:04Z" },
    { "from": "ANALYSING", "to": "AWAITING_REPRODUCTION", "at": "2026-04-12T10:15:07Z" },
    { "from": "AWAITING_REPRODUCTION", "to": "REPRODUCED", "at": "2026-04-12T10:15:18Z" }
  ]
}
```

---

## 4. Schema Validation & Migrations

- All JSON files validate against `schemas/case.schema.json`, `schemas/evidence.schema.json`, `schemas/suspects.schema.json`, and `schemas/jury_report.schema.json`.
- `schema_version` follows semantic versioning; forward-compatible minor additions preserve unknown fields cleanly, while major schema bumps include a deterministic local migrator in `CaseManager`.
