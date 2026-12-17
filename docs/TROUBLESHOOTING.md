# Troubleshooting Guide

Common diagnostic steps and fixes for **CODECOURT** (`codecourt-engine`).

---

## 1. First Diagnostic Step: `codecourt doctor`

When implemented, always start troubleshooting with:

```bash
codecourt doctor --verbose
```

This checks compiler paths, Clang/LLVM libraries, `llvm-cov`, LLDB, Graphviz, and `.codecourt/` storage permissions.

---

## 2. Common Issues & Resolutions

| Symptom | Likely Cause | Resolution |
| :--- | :--- | :--- |
| **`compile_commands.json` not found** | CMake project configured without compilation database export | Reconfigure your target C++ project with `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON` or specify its build dir in `.codecourt.json` |
| **Case finishes as `INCONCLUSIVE`** | Missing debug symbols (`-g`), missing `llvm-cov` coverage, or non-Git directory | Build target tests with `-g -O0` (or `-O1 -fno-omit-frame-pointer`), enable coverage, and re-investigate via `codecourt reopen` |
| **Stack trace shows raw hex addresses** | Binary stripped or missing PDB/DWARF debug info | Recompile with debug symbols and verify `lldb` is discoverable by `codecourt doctor` |
| **Reproduction times out (`Exit Code 5`)** | Full clean rebuild of large project exceeds default `--timeout` | Increase `--timeout`, narrow `--test`, or enable incremental cache in `.codecourt.json` |
| **Qt6 GUI fails to launch on headless Linux** | Missing display server (`DISPLAY`/`WAYLAND_DISPLAY`) | Use CLI mode (`codecourt investigate`, `codecourt suspects`, `codecourt report --format html`) |
| **Graphviz DOT export lacks SVG rendering** | `dot` executable not installed on `PATH` | Install Graphviz or view the built-in interactive graph inside `codecourt gui` |
| **Interrupted investigation left partial lock** | Hard kill (`SIGKILL`) or power loss during run | Re-run the command; `CaseManager` automatically reconciles checkpoints and atomic temp files |

---

## 3. Reporting Unresolved Problems

If `codecourt doctor` passes and the issue persists, collect `codecourt --version`, the failing command, and logs (with sensitive paths redacted) and report via [SUPPORT.md](../SUPPORT.md).
