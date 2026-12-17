# Security Policy

## Security Posture

**CODECOURT** (`codecourt-engine`) is a local-first debugging and bug investigation engine. Because it parses untrusted or corrupted logs, executes project builds/tests in isolated reproduction workspaces, and reads source repositories, security and sandboxing are first-class concerns.

Key principles:
- **Offline by Design:** Core `codecourt` does not open network sockets, send telemetry, or contact external AI/cloud services.
- **No Unsanitized Shell Execution:** Subprocess execution (compilers, test runners, `lldb`, `llvm-cov`) uses explicit argument vectors rather than shell interpolation.
- **Isolated Counterfactual Workspaces:** Reproduction and counterfactual experiments run in isolated temporary copies with configurable timeout, CPU, and memory resource limits—never mutating the user's primary working tree without explicit verification actions.
- **Atomic File Operations:** Case storage uses write-temp + flush + atomic rename to protect against partial writes and symlink/path-traversal attacks.

See [THREAT_MODEL.md](docs/THREAT_MODEL.md) for the complete STRIDE threat analysis and trust boundaries.

---

## Supported Versions

CODECOURT has not yet published a `v0.1.0` or `v1.0.0` release. Once releases begin, security patches will apply to the latest minor release line per [VERSIONING.md](docs/VERSIONING.md).

---

## Reporting a Vulnerability

**Do not open a public GitHub issue for security vulnerabilities.**

When repository hosting is live, report vulnerabilities privately through:
1. GitHub Private Vulnerability Reporting (Security Advisories) on the `codecourt-engine` repository, **or**
2. The private security contact designated by the Security Leads in [MAINTAINERS.md](MAINTAINERS.md) once appointed.

Please include:
- A clear description of the vulnerability and affected module(s) (e.g., trace parser, archive importer, reproduction sandbox, plugin loader).
- Step-by-step reproduction instructions or a minimal proof-of-concept input.
- Potential impact (e.g., arbitrary command execution via crafted test log, path traversal during case import, denial of service via malformed AST/JSON).

---

## Coordinated Disclosure Timeline

1. **Acknowledgment:** Within 72 hours of receipt.
2. **Triage & Severity Assessment:** Within 7 days.
3. **Fix & Regression Test:** Prepared privately with a regression fixture.
4. **Advisory Publication:** Coordinated release and CVE/advisory notice once patched binaries are available.
