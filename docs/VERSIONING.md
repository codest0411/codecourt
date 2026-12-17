# Versioning Policy

**CODECOURT** (`codecourt-engine`) follows **Semantic Versioning 2.0.0** (`MAJOR.MINOR.PATCH`).

---

## 1. Version Number Components

- **`MAJOR` (`X.0.0`):** Breaking changes to the CLI contract (`codecourt` commands/flags), public C++20 headers (`include/codecourt/`), Plugin SDK ABI, or incompatible `case.json` schema removals.
- **`MINOR` (`0.Y.0`):** Backward-compatible new features (e.g., new analyzers, UI pages, report fields, or additive schema fields).
- **`PATCH` (`0.0.Z`):** Backward-compatible bug fixes, parser edge-case fixes, performance optimizations, and security patches.

---

## 2. Pre-1.0 Development (`0.Y.Z`)

During pre-1.0 phases (`v0.1.0` through `v0.9.x`):
- `MINOR` bumps may refine internal ranking heuristics or `schemas/` before the `v1.0.0` stability freeze.
- Every heuristic or schema change still requires a documented ADR in [DECISIONS.md](DECISIONS.md) and migration notes in [CHANGELOG.md](../CHANGELOG.md).

---

## 3. Separate Schema & Plugin ABI Versions

- **`schema_version`:** Stored inside every `case.json`, `report.json`, and `.codecourt.json`. Minor increments preserve backward readability.
- **`plugin_abi_version`:** Integer ABI version (`v1`) checked by `PluginLoader` so incompatible plugins fail safely with clear diagnostics rather than crashing.
