# Release Checklist

Operational sign-off checklist executed for every **CODECOURT** release.

> **Current Status:** Pre-implementation (`v0.1.0` and `v1.0.0` not yet scheduled for tagging).

---

## Pre-Release Verification

- [ ] `VERSION` / CMake project version updated per [VERSIONING.md](VERSIONING.md).
- [ ] [CHANGELOG.md](../CHANGELOG.md) updated with all user-facing changes under `[vX.Y.Z]`.
- [ ] [KNOWN_ISSUES.md](../KNOWN_ISSUES.md) and [LIMITATIONS.md](../LIMITATIONS.md) reviewed for accuracy.
- [ ] All items in [DEFINITION_OF_DONE.md](DEFINITION_OF_DONE.md) verified on the release branch.

## Automated CI & Controlled Scenarios

- [ ] `clang-format` and `clang-tidy` clean across `apps/`, `include/`, `src/`, `tests/`.
- [ ] CTest unit & integration suites pass on Windows, Linux, and macOS.
- [ ] All **10 Controlled Testing Scenarios** pass and accuracy/timing/memory metrics are archived.
- [ ] Offline container test passes with zero outbound network access.
- [ ] Google Benchmark regression check reviewed (`benchmarks/`).

## Packaging & Smoke Tests

- [ ] Windows MSI & portable ZIP built, checksummed, and smoke-tested (`codecourt doctor`, `codecourt investigate`, `codecourt gui`).
- [ ] Linux `.deb`, `.rpm`, `.AppImage` built, checksummed, and smoke-tested.
- [ ] macOS `.dmg` & Homebrew bottle/formula built, checksummed, and smoke-tested.
- [ ] Shell completions (`bash`, `zsh`, `fish`, `PowerShell`) and offline MkDocs/Doxygen docs bundled.
- [ ] Digital Courtroom 15-page UI verified in Dark and Light themes.

## Publication

- [ ] Release tag `vX.Y.Z` signed and pushed.
- [ ] Release artifacts + `SHA256SUMS.txt` published.
- [ ] Post-release verification on a fresh machine completed.
