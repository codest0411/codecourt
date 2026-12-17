# Low-Level Design (LLD)

This document defines the planned C++20 namespaces, core interfaces, data structures, and module contracts under `include/codecourt/` and `src/`.

---

## 1. Namespace & Header Layout

All public APIs live under `namespace codecourt`:

```text
include/codecourt/
├── core/         (Engine.hpp, Config.hpp, ThreadPool.hpp, CancellationToken.hpp)
├── cases/        (Case.hpp, CaseManager.hpp, CaseStatus.hpp)
├── evidence/     (EvidenceItem.hpp, EvidenceCollector.hpp, EvidenceGraph.hpp)
├── scanner/      (ProjectScanner.hpp, BuildConfig.hpp)
├── ast/          (ASTProcessor.hpp, SourceAnalyzer.hpp, FunctionSymbol.hpp)
├── git/          (GitHistoryAnalyzer.hpp, CommitDiff.hpp)
├── traces/       (StackTraceParser.hpp, TestResultAnalyzer.hpp, StackFrame.hpp)
├── coverage/     (CoverageAnalyzer.hpp, CoverageSlice.hpp)
├── timeline/     (ExecutionTimeline.hpp, TimelineEvent.hpp)
├── graph/        (DependencyGraph.hpp, BugFamilyTree.hpp)
├── suspects/     (Suspect.hpp, SuspectIdentifier.hpp)
├── ranking/      (EvidenceRanker.hpp, ScoreBreakdown.hpp)
├── reasoning/    (ParallelJury.hpp, ContradictionDetector.hpp, BugDNA.hpp)
├── reproduction/ (ReproductionEngine.hpp, CounterfactualRunner.hpp)
├── verification/ (FixVerifier.hpp, BisectEngine.hpp, ImpactAnalyzer.hpp)
├── reports/      (ReportGenerator.hpp, CaseExporter.hpp)
├── storage/      (LocalStorage.hpp, AtomicFile.hpp)
├── platform/     (PlatformAbstraction.hpp, ProcessRunner.hpp)
└── plugin/       (PluginAPI.hpp, PluginLoader.hpp)
```

---

## 2. Core Data Types (C++20 Blueprint)

### Case Status & Courtroom Model
```cpp
enum class CaseStatus {
    CREATED,
    COLLECTING_EVIDENCE,
    ANALYSING,
    AWAITING_REPRODUCTION,
    REPRODUCED,
    INCONCLUSIVE,
    AWAITING_FIX,
    FIX_VERIFIED,
    CLOSED,
    REOPENED
};

enum class EvidencePolarity {
    PROSECUTOR, // Supporting evidence against suspect
    DEFENCE,    // Contradictory evidence clearing/reducing suspect
    CONTEXT     // Neutral contextual witness / metadata
};

enum class RankingFactor {
    STACK_TRACE_INVOLVEMENT,   // Max 25
    FAILED_TEST_COVERAGE,      // Max 20
    RELEVANT_GIT_CHANGES,      // Max 15
    DEPENDENCY_PROXIMITY,      // Max 15
    REPRODUCTION_EVIDENCE,     // Max 20
    SIMILAR_PREVIOUS_FAILURES  // Max 5
};
```

### Evidence Deduplication Key
Every `EvidenceItem` carries a deterministic `artifact_id` (e.g., `sha256(source_type + canonical_path + line_range + commit_sha_or_frame)`).
- **Invariant:** `EvidenceRanker` indexes contributions by `(suspect_id, factor, artifact_id)` so multiple juries citing the same `artifact_id` contribute at most once.

---

## 3. Module Interfaces (Key Contracts)

### `InvestigationEngine` (`src/core/`)
- Coordinates pipeline stages using `WorkerPool` (`std::thread` bounded pool) and `CancellationToken`.
- Emits structured progress events (`StageStarted`, `StageCompleted`, `CheckpointSaved`) consumed by both CLI progress/logging and Qt6 signals.

### `CaseManager` (`src/cases/`)
- Enforces the 10-state transition table:
  - Rejects illegal jumps (e.g., `CREATED` → `CLOSED` without explicit force/validation).
  - Supports `open()`, `transition()`, `appendTimeline()`, `compare(caseA, caseB)`, `close()`, and `reopen()`.

### `ASTProcessor` (`src/ast/`)
- Reads `compile_commands.json` via `clang::tooling::CompilationDatabase`.
- Visits `FunctionDecl`, `CXXMethodDecl`, `CallExpr`, `ImplicitCastExpr` (narrowing conversions), `BinaryOperator`, and loop bounds (`ForStmt`/`WhileStmt`).
- Maps `(file_path, line)` → enclosing `FunctionSymbol` in `O(log N)` using sorted line intervals.

### `GitHistoryAnalyzer` (`src/git/`)
- Opens repo via `git_repository_open_ext` (`libgit2`).
- Extracts commit metadata, `git_diff` hunks mapped to AST `FunctionSymbol`s, blame ownership, and revision tree snapshots for isolated checkouts.

### `ParallelJuryEngine` (`src/reasoning/`)
- Dispatches 5 `IJury` implementations concurrently:
  1. `GitHistoryJury`
  2. `ExecutionJury`
  3. `SourceCodeJury`
  4. `TestCoverageJury`
  5. `RegressionJury`
- Collects `std::vector<JuryVerdict>`, sorts deterministically by `jury_id`, passes to `EvidenceArbiter` for deduplication and conflict logging.

### `CounterfactualRunner` (`src/reproduction/`)
- Executes the 4 counterfactual probes in `IsolatedWorkspace`:
  1. `testPreviousImplementation(commit_sha)`
  2. `testInputPerturbation(input_variants)`
  3. `testConfigMatrix(configs)`
  4. `testRevertChange(commit_or_hunk)`
- Cleans up temporary workspaces via RAII (`WorkspaceGuard`), even on exception or cancellation.

### `AtomicFile` (`src/storage/`)
- Writes payload to `<target>.tmp.<pid>.<tid>`, calls OS flush (`FlushFileBuffers` on Windows, `fsync` on POSIX), and atomically renames over `<target>`.

---

## 4. Error Handling Convention

- Core library avoids throwing uncaught exceptions across ABI/UI boundaries; uses `Result<T, DiagnosticError>` (expected-style value/error wrapper in C++20).
- Every `DiagnosticError` carries `ErrorCode`, `Subsystem`, `Message`, and `RemediationHint` (used by `codecourt doctor` and CLI `--json` errors).
