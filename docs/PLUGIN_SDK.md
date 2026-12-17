# Plugin SDK Specification

The **CODECOURT Plugin SDK** (`include/codecourt/plugin/`) allows teams and open-source contributors to extend CODECOURT without modifying `codecourt_core`—supporting custom test adapters, analyzers, Parallel Juries, report exporters, and future language adapters.

> **Status:** `Planned` (`P4` priority in [BACKLOG.md](../BACKLOG.md)).

---

## 1. Extension Points

| Plugin Interface | Purpose | Examples |
| :--- | :--- | :--- |
| **`ITestAdapter`** | Parse test runner outputs & invoke targeted tests | Custom C++ test harnesses, Boost.Test, future JS/Python runners |
| **`IEvidenceAnalyzer`** | Emit normalized `EvidenceItem`s (`PROSECUTOR` / `DEFENCE` / `CONTEXT`) | Custom static rules, hardware simulator log parser |
| **`IJuryPlugin`** | Add an auxiliary advisory Jury to Parallel Jury Engine | Domain-specific numeric stability jury |
| **`IReportExporter`** | Export `Case` + `JuryReport` to custom formats | SARIF, JUnit-annotated summary, internal archival JSON |
| **`ILanguageAdapter`** | Provide symbol/AST extraction for non-C++ languages (Post-1.0) | Python AST, JavaScript/TypeScript tree-sitter adapter |

---

## 2. Plugin ABI & Safety Rules

1. **Versioned C/C++20 ABI Handshake:** Every shared library plugin (`.dll` / `.so` / `.dylib`) exports `codecourt_plugin_manifest_v1()` declaring API version, plugin ID, capabilities, and license.
2. **Offline & Capability Declaration:** Plugins must declare whether they are pure-local (`offline_only: true`). Core refuses to auto-load plugins marked incompatible with the active offline policy.
3. **Anti-Inflation Compliance:** `IJuryPlugin` outputs are processed through the exact same **Evidence Evaluation Arbiter** (`artifact_id` deduplication) and cannot bypass the `100`-point cap or `INCONCLUSIVE` guard.
4. **Crash Isolation:** Plugin errors return structured `DiagnosticError`s rather than crashing the host CLI or Qt6 GUI.

---

## 3. Discovery Paths

CODECOURT discovers plugins in deterministic order:
1. Paths explicitly listed in `.codecourt.json` (`plugins.paths`)
2. Project-local `.codecourt/plugins/`
3. User-level `~/.codecourt/plugins/` (or `%LOCALAPPDATA%\codecourt\plugins\`)

Users can inspect loaded plugins and ABI compatibility via `codecourt doctor --verbose` and the Digital Courtroom `Settings` page.
