# Release Process

This document defines the end-to-end release engineering workflow for **CODECOURT** (`codecourt-engine`) across **Windows, Linux, and macOS**.

---

## 1. Release Stages

1. **Feature Freeze & Release Branch:** Cut `release/vX.Y.Z` from `main` per [BRANCHING_STRATEGY.md](BRANCHING_STRATEGY.md).
2. **Quality & Accuracy Gates:**
   - All `clang-format` and `clang-tidy` checks pass.
   - All unit and integration tests pass in CTest across Windows, Linux, and macOS.
   - All **10 Controlled Testing Scenarios** pass with recorded accuracy, execution time, and memory metrics.
   - Offline isolation test passes with networking disabled.
3. **Documentation & Changelog Sync:**
   - Update [CHANGELOG.md](../CHANGELOG.md) and [PROGRESS.md](../PROGRESS.md).
   - Build offline Doxygen + MkDocs bundle and verify zero broken relative links.
4. **Packaging & Signing:**
   - Windows: MSI installer + portable ZIP
   - Linux: `.deb`, `.rpm`, `.AppImage`, and portable `.tar.gz`
   - macOS: `.dmg` bundle + Homebrew formula update
   - Generate `SHA256SUMS.txt` checksums for every artifact.
5. **Release Candidate Verification:**
   - Complete every checkbox in [RELEASE.md](RELEASE.md) on clean VMs.
6. **Tag & Publish:**
   - Merge `release/vX.Y.Z` to `main`, create annotated tag `vX.Y.Z`, and publish GitHub Release with checksums and release notes.

---

## 2. Hotfix Process

Critical security or data-integrity defects follow the same validation gates on a `hotfix/vX.Y.Z+1` branch off the affected release tag, incrementing the `PATCH` version per [VERSIONING.md](VERSIONING.md).
