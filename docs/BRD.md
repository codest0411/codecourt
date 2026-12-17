# Business Requirements Document (BRD)

**Project:** CODECOURT — Automated Software Bug Investigation Engine  
**Repository:** `codecourt-engine` | **License:** Apache 2.0

---

## 1. Business Need & Market Gap

Software organizations lose significant engineering capacity diagnosing ordinary correctness failures—regressions, off-by-one defects, calculation bugs, and cryptic crashes. Existing tools fall into three fragmented buckets:
1. **Low-level debuggers (LLDB/GDB):** Powerful for single-session inspection, but lack Git history correlation, automated suspect ranking, counterfactual testing, or historical bug clustering.
2. **Cloud APM / AI coding assistants:** Require uploading proprietary code/logs off-premise, incur per-seat or token fees, and frequently produce unverified, non-deterministic guesses.
3. **CI test reporters:** Report *that* a test failed, not *why* or *which function and commit* most likely caused it.

**CODECOURT** fills this gap with an **open-source, zero-cost, offline investigation engine** that unifies static AST analysis, Git forensics, execution evidence, and counterfactual verification.

---

## 2. Business Objectives

| ID | Objective | Measurement Approach |
| :--- | :--- | :--- |
| `BO-1` | Deliver a free, Apache 2.0 open-source CLI and community Digital Courtroom desktop app for C++ teams | Public release of `codecourt` across Windows, Linux, macOS |
| `BO-2` | Achieve high diagnostic precision without external AI APIs | Accuracy benchmarks across the 10 Controlled Testing Scenarios |
| `BO-3` | Build sustainable open-source adoption (6–12 core team scaling toward 1,000 community contributors) | Modular 20-module architecture + Plugin SDK adoption |
| `BO-4` | Enable ethical open-core commercial sustainability without paywalling core local debugging | Clear separation between Apache 2.0 core and enterprise extensions |

---

## 3. Open-Core Business Model

### Free & Open-Source (Apache 2.0)
- `codecourt` CLI (all 18 commands & 13 flags)
- Shared C++20 core investigation library (20 modules)
- Parallel Jury Engine, Counterfactual Debugging, Evidence-Based Ranking, Bug DNA, Bug Family Tree
- Community Digital Courtroom desktop application (Qt6/QML, 15 pages)
- CTest, Catch2, GoogleTest adapters and HTML/Markdown/JSON reports
- Public Plugin SDK

### Optional Commercial / Enterprise Offerings (Post-1.0)
- **Enterprise Team Dashboard:** Multi-repository case aggregation and shared investigation workspaces
- **Private CI/CD Integrations:** Turnkey self-hosted enterprise pipelines, automated PR verdict bots, and SSO-backed team rooms
- **Advanced Engineering Analytics:** Organization-wide Bug Lifecycle Analytics and regression heatmaps
- **Enterprise Support:** SLA-backed technical support, onboarding, and security compliance packages
- **Custom Language & Toolchain Adapters:** Bespoke adapters for proprietary build systems or non-C++ languages

---

## 4. Constraints & Compliance

- Core CODECOURT must never require user registration, external databases, or internet connectivity.
- All enterprise capabilities must layer cleanly atop the public case format (`schemas/`) and Plugin SDK without degrading the standalone open-source product.
