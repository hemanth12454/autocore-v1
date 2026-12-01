# AutoCore V1 — Reviewer Issue 11
## Experimental Evaluation: Test Design, Code Coverage and Fault Injection

**Evidence date:** 1 December 2026  
**Target source:** AutoCore V1 host-side application and sensor modules  
**Environment:** Ubuntu 26.04 LTS on WSL2  
**Compiler:** GCC 15.2.0  
**Coverage tool:** GCOV 15.2.0  

---

## 1. Objective

This evaluation addresses Reviewer Issue 11, which states that pass counts alone do not establish test quality. The evaluation therefore adds test-design rationale, boundary-value testing, host-side code coverage and deterministic sensor fault-injection sequences.

The experiments are separated into functional verification, coverage measurement, boundary-value testing and sensor fault injection. Results from separate campaigns are not combined into a single coverage measurement.

## 2. Test-design rationale

### 2.1 Equivalence classes

The diagnostic input domain was partitioned using the implementation's accepted ranges and warning thresholds.

Temperature:
- Invalid lower class: below -40 °C.
- Valid non-warning lower class: -40 °C to below 100 °C.
- Warning class: 100 °C to 150 °C.
- Invalid upper class: above 150 °C.

Vehicle speed:
- Invalid lower class: below 0 km/h.
- Valid non-warning class: 0 to 120 km/h inclusive.
- Warning class: above 120 km/h through 300 km/h.
- Invalid upper class: above 300 km/h.

Sensor availability:
- Both sensors available.
- Temperature sensor unavailable.
- Speed sensor unavailable.
- Both sensors unavailable.
- NULL sensor-data pointer.

Fault-state classes:
- No active fault.
- Active warning-level fault.
- Active critical fault.
- Fault remains latched after input recovery.
- Explicitly cleared fault.

### 2.2 Boundary-value analysis

Boundary tests were selected immediately below, at and above the diagnostic limits.

Temperature values tested:
- -41, -40 and -39 °C.
- 99, 100 and 101 °C.
- 150 and 151 °C.

Speed values tested:
- -1, 0 and 1 km/h.
- 120 and 121 km/h.
- 300 and 301 km/h.

A combined-invalid-input test checked diagnostic precedence when both temperature and speed were invalid.

**Observed result:** 16 passed, 0 failed.

## 3. Functional verification campaigns

Four application test executables were run against shared freshly instrumented production object files:

| Test suite | Checks passed | Failed |
|---|---:|---:|
| Application integration | 27 | 0 |
| Sensor application | 23 | 0 |
| Application mode coverage | 19 | 0 |
| Warning-only recovery | 10 | 0 |
| **Combined coverage campaign** | **79** | **0** |

The warning-only recovery test supplied three consecutive high-temperature samples, retrieved the resulting fault record, checked its WARNING severity and occurrence count, and verified that recovery was accepted while the warning remained active.

## 4. Host-side code coverage

Coverage was measured with GCC/GCOV instrumentation using `--coverage -O0`. The combined campaign used the same instrumented production object files for all four test executables.

**Measured scope:** `ecu_core/ecu_application.c` only. These percentages must not be interpreted as whole-project or whole-system coverage.

| Metric | Measured result |
|---|---:|
| Executable lines | 82 / 82 |
| Line coverage | 100.00% |
| Branch locations executed | 30 / 30 |
| Branch locations executed percentage | 100.00% |
| Branch outcomes taken at least once | 29 / 30 |
| Branch outcome percentage | 96.67% |
| Function calls executed | 36 / 36 |
| Function call percentage | 100.00% |

### 4.1 Remaining uncovered branch outcome

The remaining untaken outcome is the failed lookup path of `fault_manager_get()` inside `critical_fault_active()`.

The function iterates diagnostic codes from `DIAG_TEMP_HIGH` through `DIAG_WATCHDOG_TIMEOUT`. The fault manager accepts this range, and the application passes a valid local output-record pointer. Under these current interface and loop invariants, the lookup-failure outcome is structurally unreachable through this application path.

The implementation was not modified to force execution of this outcome. The limitation is reported explicitly rather than claiming 100% branch-outcome coverage.

### 4.2 Coverage interpretation

GCOV reports 100% of branch locations executed, while 96.67% of branch outcomes were taken at least once. These are distinct measurements. This evaluation does not claim 100% branch-outcome coverage, MC/DC coverage or whole-project coverage.

## 5. Warning-only recovery branch test

A separate test activated a temperature warning using three consecutive high-temperature samples.

Assertions verified:
- Application initialization.
- Three warning diagnostic results.
- Fault-record retrieval.
- Active warning state.
- WARNING severity.
- Occurrence count of one.
- Recovery acceptance while the warning remained active.
- Transition to RECOVERY mode.

**Observed result:** 10 passed, 0 failed.

This test increased the combined `ecu_application.c` branch-outcome result from 93.33% to 96.67%.

## 6. Deterministic sensor fault-injection campaign

A separate controlled fault-injection test used the sensor driver interfaces to inject availability changes.

The campaign exercised:
- Three temperature sensor dropout events with recovery sequences.
- Two speed sensor dropout events with recovery sequences.
- One simultaneous temperature and speed dropout event.
- Recovery after simultaneous dropout.
- Fault occurrence-count verification.
- Fault persistence after sensor recovery.
- Explicit clearing of both sensor faults.

**Observed result:** 20 passed, 0 failed.

These were deterministic, controlled fault-injection sequences. They were not randomized campaigns, bit-flip campaigns or hardware sensor fault experiments.

## 7. Boundary-value campaign

The diagnostic boundary test exercised the temperature and speed limits, warning thresholds and combined-invalid-input precedence.

**Observed result:** 16 passed, 0 failed.

The exact values and expected diagnostic outcomes are implemented in `boundary_tests/test_diagnostic_boundaries.c`.

## 8. Consolidated functional results

| Campaign | Passed | Failed |
|---|---:|---:|
| Application integration | 27 | 0 |
| Sensor application | 23 | 0 |
| Application mode coverage | 19 | 0 |
| Warning-only recovery | 10 | 0 |
| Sensor fault injection | 20 | 0 |
| Diagnostic boundary values | 16 | 0 |
| **Total assertions across the separate campaigns** | **115** | **0** |

The 79 assertions in the combined coverage campaign are included within this total. The sensor fault-injection and boundary-value assertions are separate campaigns and were not part of the 79-assertion GCOV run.

## 9. Reproducibility and evidence

Evidence directory: `coverage/issue11_fresh_20261201/`

Key files:
- `combined_plus_warning/ecu_application.c.gcov` — combined coverage annotation.
- `combined_plus_warning/*.gcno` — GCOV instrumentation notes.
- `combined_plus_warning/*.gcda` — GCOV execution data.
- `evidence_logs/test_ecu_application.log`
- `evidence_logs/test_ecu_sensor_application.log`
- `evidence_logs/test_ecu_application_mode_coverage.log`
- `evidence_logs/test_warning_recovery.log`
- `evidence_logs/test_sensor_fault_injection.log`
- `evidence_logs/test_diagnostic_boundaries.log`
- `evidence_logs/toolchain_and_sha256_manifest.txt`
- `fault_injection/test_sensor_fault_injection.c`
- `boundary_tests/test_diagnostic_boundaries.c`
- `warning_branch/test_warning_recovery.c`

Compiler and coverage-tool versions were recorded as GCC 15.2.0 and GCOV 15.2.0. A SHA-256 manifest was generated for selected source files, test logs and the combined coverage report.

## 10. Limitations

1. Coverage is reported for `ecu_application.c`, not every production source file.
2. One branch outcome is structurally unreachable under the current application lookup invariants.
3. MC/DC coverage was not measured.
4. Mutation testing was not performed.
5. Fault injection used deterministic sensor-availability sequences; randomized and bit-flip campaigns were not performed.
6. These experiments were host-side software tests. They do not establish physical sensor, ECU hardware or vehicle-level behavior.
7. GCOV coverage percentages are specific to the instrumented build and tested execution paths.

## 11. Conclusion

The additional evaluation provides test-design rationale, boundary-value results, deterministic sensor fault-injection evidence and measured host-side coverage for `ecu_application.c`.

Across the separate functional campaigns, 115 assertions passed and none failed. The combined four-suite coverage campaign achieved 100.00% line coverage, 100.00% branch locations executed, 96.67% branch outcomes taken at least once and 100.00% function calls executed for `ecu_application.c`.

The results address the principal experimental-evaluation concerns in Reviewer Issue 11 while explicitly identifying the remaining coverage and testing limitations.
