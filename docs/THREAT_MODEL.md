# Threat Model (STRIDE Analysis)

This document analyzes security threats, trust boundaries, and mitigations for **CODECOURT** (`codecourt-engine`), complementing [SECURITY.md](../SECURITY.md) and [PRIVACY.md](../PRIVACY.md).

---

## 1. Trust Boundaries

1. **TB-1 — Untrusted / Malformed Artifacts:** Crash logs, stack traces, `compile_commands.json`, test XML/JSON, and imported case bundles may originate from external contributors or corrupted runs.
2. **TB-2 — Repository & Build Execution Boundary:** CMake/build scripts and test binaries executed during `investigate`, `reproduce`, and `verify-fix` run arbitrary user project code.
3. **TB-3 — Local Case Store:** `.codecourt/` holds JSON metadata, timelines, and checkpoints persisted on disk.
4. **TB-4 — Plugin Boundary:** Dynamically loaded plugins (`.dll`/`.so`/`.dylib`).

---

## 2. STRIDE Threat Matrix

| Category | Threat | Affected Component | Mitigation |
| :--- | :--- | :--- | :--- |
| **Spoofing** | Malicious case bundle impersonating another project or overwriting existing cases | `codecourt import`, Case Export | Validate SHA-256 manifest, disallow overwriting existing Case IDs without explicit flag, canonicalize paths |
| **Tampering** | Partial write or symlink attack corrupting `case.json` or escaping `.codecourt/` | `LocalStorage`, `AtomicFile` | Atomic write-temp + flush + rename; reject symlinks/path traversal (`../`) outside case root |
| **Repudiation** | Silent score manipulation or hidden jury overrides | `EvidenceRanker`, `ParallelJury` | Immutable `history` transitions, full `artifact_id` provenance, conflict preservation log |
| **Information Disclosure** | Proprietary code/traces leaked via network or temp files | Core engine, Reports, Reproduction | **Zero outbound network in core**; sandbox temp dirs created with restrictive OS permissions (`0700` on POSIX) |
| **Denial of Service** | ReDoS in stack trace regexes; infinite loops/fork bombs in reproduced tests; huge AST memory blowup | `StackTraceParser`, `ReproductionEngine`, `ASTProcessor` | Use **RE2** (linear-time regex, zero backtracking); enforce `--timeout`, process-group kill, bounded `std::thread` pool, memory/disk caps |
| **Elevation / RCE** | Command injection via malicious `--test` names, file paths, or crafted `compile_commands.json` | `PlatformAbstraction`, `ProcessRunner` | **Never invoke `system()` or shell interpolation**; pass explicit `argv[]` arrays; isolate reproduction in temporary workspaces |

---

## 3. Safe Execution Checklist for Phase 1–9

- [ ] Replace any raw `std::regex` in untrusted log parsing with **RE2**.
- [ ] Enforce process-tree termination on timeout (Job Objects on Windows, process groups/`SIGKILL` on POSIX).
- [ ] Verify `--dry-run` performs zero subprocess launches and zero disk writes.
- [ ] Fuzz-test `StackTraceParser`, `CaseManager::import()`, and `TestResultAnalyzer` in CI.
