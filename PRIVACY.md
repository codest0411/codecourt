# Privacy Policy & Local-First Guarantee

> **"Every Bug Leaves Evidence—and that evidence stays on your machine."**

**CODECOURT** (`codecourt-engine`) is engineered from the ground up as a **100% local-first, offline-capable** debugging platform.

---

## 1. Zero Telemetry, Zero Cloud Dependency

- **No Paid AI APIs:** CODECOURT does not transmit source code, stack traces, Git diffs, or test logs to external LLM or cloud providers.
- **No Mandatory Cloud Infrastructure:** All analysis (Clang AST, libgit2 history, LLDB/trace parsing, `llvm-cov`, suspect ranking, Parallel Jury evaluation, and counterfactual reproduction) runs locally on the user's workstation or private CI runner.
- **No External Databases:** Investigation cases, evidence graphs, and Bug DNA fingerprints are stored in local case directories on disk.
- **No User Registration or Accounts:** No sign-up, license server check, or authentication token is required to run the open-source CLI or community Digital Courtroom desktop app.
- **No Usage Analytics or Crash Reporting Phoning Home:** Structured logs (`spdlog`) are written solely to local log files or standard error when requested (`--verbose`).

---

## 2. Local Data Stored by CODECOURT

When investigating a repository, CODECOURT creates local files inside the configured case store (for example, `.codecourt/` within the project or a user-specified directory):

- `case.json` and case metadata (status, crime scene, timestamps)
- Extracted evidence items (stack frame snippets, relevant commit metadata, AST summaries, coverage hits, execution timeline events)
- Ranked suspect lists and Jury reports
- Counterfactual reproduction logs and temporary isolated project copies (cleaned up or retained per user configuration)
- Exported reports (HTML, Markdown, JSON)

Users retain full ownership and control over all generated files and may delete or inspect them at any time.

---

## 3. Sharing & Case Export

Nothing leaves the machine unless the user explicitly exports a case bundle (`codecourt report` or Case Export) or attaches a report to a pull request or issue tracker.

- Future optional integrations (such as GitHub Actions PR summaries or optional local LLM adapters) remain strictly **opt-in** and never compromise offline core operation.
- When exporting cases for external bug reports, users should review paths, environment variables, or test input payloads for sensitive data before sharing.

---

## 4. Compliance Benefits

Because source code and execution traces never leave local hardware, CODECOURT is suitable for:
- Air-gapped and classified environments
- Regulated industries (finance, healthcare, automotive, defense)
- Proprietary C++ codebases with strict IP boundaries
