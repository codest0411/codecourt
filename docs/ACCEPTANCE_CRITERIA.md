# Acceptance Criteria

Release-gate acceptance criteria for **CODECOURT** v1.0 (`codecourt-engine`). Every item below must be demonstrated in automated tests or CI verification before v1.0 sign-off.

---

## 1. Core Pipeline & Case Lifecycle Criteria

- [ ] `codecourt init` initializes `.codecourt/` and validates `.codecourt.json` cleanly across Windows, Linux, and macOS.
- [ ] All 10 case statuses (`CREATED` through `REOPENED`) execute valid transitions and reject invalid transitions with explicit error codes.
- [ ] Interrupted investigations (`SIGINT` during analysis or reproduction) recover from checkpoint without corrupting `case.json` or `index.json`.

## 2. Evidence & Ranking Integrity Criteria

- [ ] **Exact Weight Compliance:** Ranking unit tests verify the 6 factors sum to 100 (`25 + 20 + 15 + 15 + 20 + 5`) and Defence penalties subtract accurately.
- [ ] **No Probability Misrepresentation:** CLI, GUI, and HTML/MD/JSON reports explicitly label scores as heuristic evidence scores, never statistical probabilities.
- [ ] **`INCONCLUSIVE` Honesty:** Cases lacking sufficient corroborating evidence or canceled out by Defence contradictions return `INCONCLUSIVE`.
- [ ] **Parallel Jury Deduplication:** When 2+ juries cite the exact same evidence artifact (e.g., same stack frame or commit hunk), the artifact's score contribution is counted **once**, while each jury's stance (`SUPPORT` / `CONFLICT` / `ABSTAINED`) remains visible.
- [ ] **Determinism:** Running `codecourt investigate` 10 consecutive times on the same fixture produces identical suspect ordering and scores.

## 3. Controlled Testing Scenarios Criteria (10 Scenarios)

All 10 Controlled Testing Scenarios ([TEST_STRATEGY.md](TEST_STRATEGY.md)) must run end-to-end offline and produce measured metrics:
1. Incorrect discount calculation
2. Decimal precision loss
3. Wrong average calculation
4. Incorrect date formatting
5. Off-by-one loop output
6. Incorrect sorting result
7. Incorrect unit conversion
8. Incorrect string formatting
9. Regression in a calculator function
10. Incorrect inventory total

Target release criteria (to be verified against the implemented engine in Phase 9):
- **Top-1 ranking accuracy:** Target `>= 80%` across the 10 controlled fixtures
- **Top-3 ranking accuracy:** Target `>= 95%` across the 10 controlled fixtures
- **False attribution on insufficient-evidence negative fixtures:** Target `<= 5%` (preferring `INCONCLUSIVE`)
- **Zero primary working-tree mutations** during any counterfactual or reproduction test

## 4. CLI, GUI & Packaging Criteria

- [ ] All 18 CLI commands and 13 flags respond accurately with valid `--json` schema output and documented exit codes.
- [ ] `--dry-run` performs zero filesystem mutations to project or case directories.
- [ ] Digital Courtroom GUI renders all 15 pages in both Dark (graphite/amber/green/red) and Light themes without layout truncation or UI-thread freezes.
- [ ] HTML, Markdown, and JSON reports render offline with zero external network requests.
- [ ] Single-command installer / portable packages pass clean-VM smoke tests (`codecourt doctor` + example investigation) on Windows, Linux, and macOS.
