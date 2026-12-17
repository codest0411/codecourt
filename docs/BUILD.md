# Build Guide (Planned C++20 Toolchain)

This document describes the planned build toolchain and preset workflow for compiling **CODECOURT** (`codecourt-engine`) from source on **Windows, Linux, and macOS**.

> **Status Notice:** `CMakeLists.txt`, `CMakePresets.json`, and `vcpkg.json` have not been created yet (`Not Started` — documentation-only phase).

---

## 1. Toolchain & Dependency Requirements

| Component | Planned Version / Package | Role |
| :--- | :--- | :--- |
| **C++ Standard** | **C++20** (Clang 16+, GCC 12+, or MSVC 19.34+) | Core engine, CLI, and Qt6 desktop bridge |
| **CMake** | `>= 3.25` with `CMakePresets.json` | Cross-platform build orchestration |
| **Package Manager** | **vcpkg** (+ LLVM packages) | Dependency resolution across Win/Linux/macOS |
| **LLVM / Clang** | Clang LibTooling, Clang AST, LLVM, `llvm-cov`, LLDB | C++ AST parsing, coverage, symbolization |
| **Core Libraries** | `libgit2`, `CLI11`, `nlohmann/json`, `spdlog`, `RE2`, `Graphviz` | Git, CLI, JSON, logging, regex, graph layout |
| **Desktop GUI** | **Qt6** (Core, Widgets/Quick, QML) | 15-page Digital Courtroom desktop app |
| **Tests & Bench** | `Catch2`, `GoogleTest`, `Google Benchmark`, `CTest` | Unit, integration, scenario, and perf suites |
| **Docs (Optional)** | `Doxygen`, `MkDocs` | Offline API & user documentation |

---

## 2. Planned Build Workflow (Using CMakePresets + vcpkg)

### Step 1: Configure Preset
```bash
# Linux / macOS Debug with tests enabled
cmake --preset dev-debug

# Windows (MSVC / ClangCL) Release
cmake --preset win-release
```

*(Presets will enable `CMAKE_EXPORT_COMPILE_COMMANDS=ON` by default so CODECOURT can dogfood itself.)*

### Step 2: Build
```bash
cmake --build --preset dev-debug --parallel
```

### Step 3: Test & Verify
```bash
ctest --preset dev-debug --output-on-failure
./build/dev-debug/apps/cli/codecourt doctor
```

---

## 3. Headless CLI-Only Build Option

For CI runners or servers without Qt6 display libraries, the CMake configuration will provide an option (e.g., `-DCODECOURT_BUILD_DESKTOP=OFF`) to build `codecourt_core` and `codecourt` CLI without Qt6.

---

## 4. Generating Offline Documentation

```bash
# Planned Phase 9 documentation build targets
doxygen docs/Doxyfile
mkdocs build --strict
```
