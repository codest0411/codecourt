# Core C++20 API Reference (Planned)

> **Status:** Specification baseline (`Not Started`). Exact headers will live in `include/codecourt/` and generate full Doxygen HTML reference docs during Phase 9.

---

## 1. Public Header Modules

| Header Group | Key Types | Purpose |
| :--- | :--- | :--- |
| `<codecourt/core/Engine.hpp>` | `InvestigationEngine`, `InvestigationOptions`, `EngineProgress` | Top-level pipeline runner with worker pool and cancellation |
| `<codecourt/cases/CaseManager.hpp>` | `Case`, `CaseManager`, `CaseStatus`, `CrimeScene` | Create, transition, query, compare, close, and reopen cases |
| `<codecourt/evidence/EvidenceCollector.hpp>` | `EvidenceItem`, `EvidencePolarity`, `EvidenceGraph` | Normalize Prosecutor/Defence/Context evidence and graph edges |
| `<codecourt/ranking/EvidenceRanker.hpp>` | `EvidenceRanker`, `RankedSuspect`, `ScoreBreakdown` | Compute 6-factor (`25/20/15/15/20/5`) heuristic scores & `INCONCLUSIVE` |
| `<codecourt/reasoning/ParallelJury.hpp>` | `ParallelJuryEngine`, `JuryVerdict`, `JuryReport`, `BugDNA` | Run 5 independent juries, deduplicate artifacts, preserve conflicts |
| `<codecourt/reproduction/ReproductionEngine.hpp>` | `ReproductionEngine`, `CounterfactualProbe`, `ReproductionResult` | Isolated project copy execution & 4 counterfactual modes |
| `<codecourt/verification/FixVerifier.hpp>` | `FixVerifier`, `BisectEngine`, `ImpactAnalyzer` | Fix verification, regression bisect, and test recommendations |
| `<codecourt/reports/ReportGenerator.hpp>` | `ReportGenerator`, `ReportFormat` (`HTML`, `MARKDOWN`, `JSON`) | Export investigation reports and Case Export bundles |
| `<codecourt/plugin/PluginAPI.hpp>` | `PluginManifest`, `ITestAdapter`, `IEvidenceAnalyzer`, `IJuryPlugin` | ABI v1 extension interfaces |

---

## 2. Planned Entrypoint Flow (Conceptual C++20 Usage)

```cpp
#include <codecourt/core/Engine.hpp>
#include <codecourt/reports/ReportGenerator.hpp>

// Conceptual API contract — implementation not yet started.
codecourt::InvestigationOptions opts{
    .project_root = ".",
    .test_filter = "BillingTest.DiscountRounding",
    .timeout = std::chrono::seconds{120},
    .dry_run = false
};

auto engine = codecourt::InvestigationEngine::createDefault();
auto case_result = engine->investigate(opts);
if (case_result.has_value()) {
    codecourt::ReportGenerator::write(
        case_result.value(),
        codecourt::ReportFormat::MARKDOWN,
        "report.md"
    );
}
```

---

## 3. JSON Output Contracts (`--json` & Schemas)

All CLI `--json` responses wrap results in a stable envelope validated by `schemas/`:
- `schema_version`: Semantic version string (`"1.0.0"`)
- `command`: Executed subcommand (`"suspects"`, `"investigate"`, etc.)
- `status`: `"ok"` | `"error"` | `"inconclusive"`
- `data`: Command-specific payload (`case`, `suspects`, `jury_report`, `diagnostics`)
- `errors`: Array of structured `{ code, subsystem, message, remediation }` entries
