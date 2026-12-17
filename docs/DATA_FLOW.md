# Data Flow Specification

This document traces how raw failure inputs transform through **CODECOURT** into ranked verdicts, counterfactual proofs, and reports.

---

## 1. Investigation Data Flow Diagram

```mermaid
flowchart TD
    subgraph Inputs["1. Raw Inputs"]
        T[Test Output: CTest / Catch2 / GTest]
        L[Crash / Stack Trace Log]
        S[C++ Source + compile_commands.json]
        G[Local Git History via libgit2]
        C[Coverage Data via llvm-cov]
    end

    subgraph Ingestion["2. Normalization & Indexing"]
        TP[TestResultAnalyzer]
        SP[StackTraceParser]
        AP[ASTProcessor]
        GA[GitHistoryAnalyzer]
        CA[CoverageAnalyzer]
    end

    T --> TP
    L --> SP
    S --> AP
    G --> GA
    C --> CA

    subgraph Correlation["3. Case & Graph Construction"]
        CS[Case Record - CREATED/COLLECTING]
        TL[ExecutionTimeline]
        DG[FunctionDependencyGraph]
        SUS[SuspectIdentifier & Code Witness]
        EVID[EvidenceCollector: Prosecutor & Defence]
    end

    TP --> CS
    SP --> TL
    SP --> SUS
    AP --> DG
    AP --> SUS
    GA --> EVID
    CA --> EVID
    TL --> EVID
    DG --> EVID

    subgraph Evaluation["4. Parallel Jury & Judge"]
        PJ[5 Independent Juries]
        CD[ContradictionDetector]
        DEDUP[Artifact Deduplication]
        RANK[EvidenceRanker: 25/20/15/15/20/5]
        VERD{Sufficient Evidence?}
    end

    EVID --> PJ
    EVID --> CD
    PJ --> DEDUP
    CD --> DEDUP
    DEDUP --> RANK
    RANK --> VERD
    VERD -- Yes --> REP[ReproductionEngine & Counterfactuals]
    VERD -- No --> INC[Status: INCONCLUSIVE]

    subgraph Outputs["5. Outputs"]
        REP --> OUT1[Case JSON + Checkpoints]
        INC --> OUT1
        OUT1 --> OUT2[HTML / Markdown / JSON Reports]
        OUT1 --> OUT3[Digital Courtroom 15-Page GUI]
    end
```

---

## 2. Stage-by-Stage Data Transformations

1. **Trigger & Intake:** A failing test or crash trace enters via `codecourt investigate` or `codecourt import`. `CaseManager` assigns a Case ID (e.g., `CC-2026-00142`), records the initial **Crime Scene**, and persists `case.json` (`CREATED`).
2. **Parallel Collection (`COLLECTING_EVIDENCE`):** Worker threads normalize:
   - `StackFrame[]` (file, line, symbol, user vs. runtime flag)
   - `FunctionSymbol[]` and call edges around the crime scene
   - `CommitDiff[]` within the configured history window
   - `CoverageSlice[]` separating failing test lines from passing test lines
3. **Timeline & Suspect Formation (`ANALYSING`):**
   - `ExecutionTimeline` merges test steps, trace frames, and commit events chronologically.
   - `SuspectIdentifier` nominates functions touching the crime scene, stack frames, recent diffs, or k-hop dependencies, tagging neighboring callers/tests as **Witnesses**.
4. **Evidence Classification & Parallel Jury:**
   - Positive signals become **Prosecutor** evidence; exculpatory signals become **Defence** evidence.
   - Five Juries (`Git History`, `Execution`, `Source Code`, `Test Coverage`, `Regression`) evaluate independently and submit `JuryVerdict`s with exact `artifact_id` references.
   - The Arbiter deduplicates shared `artifact_id`s, logs any jury conflicts, and runs `EvidenceRanker`.
5. **Counterfactual Reproduction (`AWAITING_REPRODUCTION` → `REPRODUCED`):**
   - If not `INCONCLUSIVE`, `ReproductionEngine` stages an isolated workspace copy, verifies baseline failure, and executes counterfactual probes (previous implementation, input change, config diff, targeted revert).
   - Confirmed reproduction updates the `Reproduction evidence` factor (`max 20`) and finalizes the score.
6. **Fix Verification & Closure (`AWAITING_FIX` → `FIX_VERIFIED` → `CLOSED`):**
   - After the developer modifies the working tree, `codecourt verify-fix` tests the original failure + Fix Impact Analysis regression tests in isolation before closing.
