# Problem Statement

## 1. Overview

Software teams spend a disproportionate share of engineering time not writing new features, but **investigating why something broke**. Even ordinary correctness bugs—where a single calculation, condition, or commit introduces wrong behavior—require hours of context-switching across disparate tools.

---

## 2. Eight Core Failure Pain Points Targeted by CODECOURT

CODECOURT specifically addresses eight recurring software failure challenges:

| # | Pain Point | Why Manual Debugging Is Slow & Error-Prone | How CODECOURT Addresses It |
| :-: | :--- | :--- | :--- |
| 1 | **Unexpected crashes** | Core dumps and aborts surface deep inside utility or library frames far from the originating state corruption. | Stack Trace Analysis + Execution Timeline + AST data-flow context trace back from crash frames to caller suspects. |
| 2 | **Failed unit tests** | Test runners report `Expected 90, got 89` without linking which recent edits or functions touch that path. | Automatic Case Creation ingests CTest/Catch2/GoogleTest output + `llvm-cov` execution slices to isolate covered suspects. |
| 3 | **Incorrect calculation results** | Precision loss, rounding truncation, discount ordering, and wrong averages pass compilation and crash-free checks silently. | Source Code & AST juries flag suspicious arithmetic/casts, while Bug Family Tree links recurring calculation patterns. |
| 4 | **Regression bugs** | A change in one module breaks an apparently unrelated test weeks or dozens of commits later. | Git History Analysis (`libgit2`) + Automated Regression Bisect + Counterfactual revert checks pinpoint the breaking change. |
| 5 | **Hard-to-read stack traces** | Mangled C++ template signatures, inlined frames, and long call stacks obscure the relevant user-code frame. | Stack Trace Parser demangles symbols, filters noise, maps frames to `compile_commands.json` sources, and highlights crime scenes. |
| 6 | **Unclear code dependencies** | Developers cannot quickly see which upstream callers or downstream helpers influence a failing output. | Function Dependency Graph (Graphviz) + Code Witness expose caller/callee proximity (weighted `15/100`). |
| 7 | **Bugs from previous commits** | Latent defects introduced earlier only trigger when new inputs or configurations exercise a dormant branch. | Git churn/blame correlation + Counterfactual input/config experiments reveal when and why the bug activates. |
| 8 | **Hard-to-reproduce problems** | "Works on my machine" failures depend on specific inputs, flags, build configs, or execution order. | Counterfactual Debugging + Configuration Investigation + Minimal Reproduction test isolated copies deterministically. |

---

## 3. Why Existing Approaches Fall Short

- **Print-statement & interactive stepping:** Slow, manual, and resets knowledge after every session—leaving no structured case artifact or historical memory (Bug DNA).
- **Cloud AI debugging tools:** Require external accounts, paid API keys, and sending private source code off-machine; produce plausible-sounding prose without deterministic scoring, counterfactual reproduction, or `INCONCLUSIVE` honesty.
- **Standalone tools (`git bisect`, `llvm-cov`, `lldb`):** Each sees only one slice of the crime scene. None correlates all five viewpoints (**Git History**, **Execution**, **Source Code**, **Test Coverage**, **Regression**) into one deduplicated verdict.

---

## 4. Problem Resolution Goal

Provide a **single, local-first forensic engine** (`codecourt`) that automatically gathers evidence across source, history, tests, coverage, and execution; evaluates Prosecutor and Defence signals fairly; reproduces the failure in isolation; and outputs an auditable Verdict—or candidly reports `INCONCLUSIVE`.
