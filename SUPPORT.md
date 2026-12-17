# Support

This guide explains where to get help with **CODECOURT** (`codecourt-engine`), report bugs, and request features.

---

## Self-Service Diagnostics & Documentation

Before opening an issue, check the local diagnostics and documentation:

1. **Environment Check:** Once implemented, run `codecourt doctor` to verify compiler, Clang/LLVM, LLDB, Git, CMake, and storage health.
2. **Troubleshooting Guide:** See [TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md) for common build, preset, vcpkg, LLVM, and Qt6 issues.
3. **CLI Reference:** See [CLI_SPECIFICATION.md](docs/CLI_SPECIFICATION.md) for all 18 commands and 13 standard flags.
4. **Known Issues & Scope Limits:** Check [KNOWN_ISSUES.md](KNOWN_ISSUES.md) and [LIMITATIONS.md](LIMITATIONS.md).

---

## Community Channels (Planned upon Repository Hosting)

| Channel | Purpose |
| :--- | :--- |
| **GitHub Issues (Bug Report)** | Reproducible crashes, incorrect ranking edge cases, CLI errors, or UI defects |
| **GitHub Issues (Feature Request)** | Proposals for new analyzers, test adapters, or report formats |
| **GitHub Discussions** | Architecture questions, Plugin SDK help, and usage workflows |
| **Security Advisories** | Private vulnerability reporting (see [SECURITY.md](SECURITY.md)) |

---

## What to Include in a Bug Report

To help maintainers investigate efficiently, please include:

1. CODECOURT version (`codecourt --version`) and OS/architecture (Windows, Linux, or macOS).
2. Exact command invoked (or Digital Courtroom page and action).
3. Output of `codecourt doctor --json` (redacting any sensitive local paths if desired).
4. Minimal reproducible project or sanitized case bundle (`codecourt report --format json` / case export).
5. Expected behavior vs. observed behavior.

---

## Enterprise Support

Per the project sustainability model, the open-source CLI and community desktop application are supported through community channels. Dedicated SLA-backed support, private CI/CD integrations, and custom language adapters are planned as optional enterprise offerings.
