# Installation Guide (Planned)

> **Status Notice:** CODECOURT (`codecourt-engine`) is currently in the **pre-release specification phase** (`Not Started`). Binary installers and package manager formulas listed below define the planned Phase 9 distribution targets and are not yet published.

---

## 1. Planned Single-Command Installations

Once `v1.0.0` packages are published, CODECOURT will support single-command installation on all three desktop platforms:

### Windows (PowerShell)
- **MSI Installer / Portable ZIP:** Downloadable from GitHub Releases (`codecourt-<version>-win64.msi` / `.zip`).
- **Package Manager (Planned):** `winget` / `scoop` manifest.

### Linux
- **Packages:** `.deb` (Ubuntu/Debian), `.rpm` (Fedora/RHEL), and portable `.AppImage` / `.tar.gz`.
- **Single-command install script (Planned):** Verified checksum install script placing `codecourt` on `PATH`.

### macOS
- **Homebrew / DMG:** Universal/arm64/x64 `.dmg` bundle (CLI + Digital Courtroom app) and Homebrew formula.

---

## 2. Offline & Portable Distributions

For air-gapped environments:
- Portable archives bundle `codecourt` CLI, `DigitalCourtroom` Qt6 GUI, JSON schemas, shell completions, and the offline MkDocs + Doxygen documentation HTML directory.
- Zero internet connection or account login is required after extraction.

---

## 3. Post-Install Verification

After installation, run:

```bash
codecourt --version
codecourt doctor
```

`codecourt doctor` verifies:
- C++ toolchain and `compile_commands.json` availability
- Clang/LLVM, `llvm-cov`, and optional `lldb` paths
- Git / `libgit2` availability and local `.codecourt/` write permissions
- Graphviz layout availability (if installed)

If you prefer building from source, see [BUILD.md](BUILD.md).
