# Benchmarks & Performance Plan

This document specifies the **Google Benchmark** suite (`benchmarks/`) and performance/accuracy measurement methodology for **CODECOURT**.

> **Status Notice:** No benchmarks have been implemented or executed yet (`Planned` / `Not Started`). No timing or memory numbers are reported here.

---

## 1. Benchmark Targets (`benchmarks/`)

| Benchmark Suite | Target Module | Primary Measurements |
| :--- | :--- | :--- |
| `bm_stack_trace_parser` | Stack Trace Parsing (RE2) | Throughput (MB/s) on 1k–100k frame logs |
| `bm_git_history` | Git History Analysis (`libgit2`) | Commit/diff/blame scan latency on 1k vs. 10k commit repos |
| `bm_ast_indexing` | Clang AST Processing | TU parse time and peak RSS on single-file vs. multi-TU slices |
| `bm_evidence_ranking` | Evidence Ranking & Parallel Jury | Scoring latency across `100`–`10,000` suspects/evidence items (`1` vs `N` threads) |
| `bm_local_storage` | Local Storage (`AtomicFile`) | Case index read/write latency across `100`–`5,000` historical cases |
| `bm_controlled_scenarios` | Full End-to-End Pipeline | Top-1/Top-3 accuracy, Inconclusive rate, False attribution rate, wall time, peak RSS across all 10 scenarios |

---

## 2. Planned Execution Commands

Once built with a Release CMake preset:

```bash
# Run microbenchmarks and emit JSON for regression comparison
./build/release/benchmarks/codecourt_benchmarks --benchmark_format=json --benchmark_out=bench_results.json
```

---

## 3. Performance Regression Guardrails

- Benchmarks run single-threaded where measuring CPU determinism, and with configurable thread counts for `ParallelJuryEngine` scalability checks.
- Results are evaluated alongside **Performance Regression Court** (`AF-10`) dogfooding during Phase 9.
