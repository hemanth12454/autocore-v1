# AutoCore V1 — Reviewer Issue 13 Experimental Evaluation

## 1. Objective

Reviewer Issue 13 identified that four QEMU runtime scenarios were insufficiently broad and requested additional evaluation covering multi-fault, simultaneous-fault, intermittent-fault, and recovery-timing behaviour.

An isolated ARM Cortex-M3 firmware experiment was implemented to evaluate these four scenarios without modifying the original M12 firmware artifacts or production source files.

## 2. Experimental Environment

| Parameter | Configuration |
|---|---|
| Target architecture | ARM Cortex-M3 |
| QEMU machine | mps2-an385 |
| QEMU version | 10.2.1 |
| GDB | gdb-multiarch 17.1 |
| Compiler | arm-none-eabi-gcc 14.2.1 |
| Firmware execution | QEMU system emulation |
| Debug interface | GDB remote TCP port 1234 |
| Compiler optimization | -O0 |
| Test source | issue13_qemu_scenarios/source/main_issue13.c |
| Experimental ELF | issue13_qemu_scenarios/firmware/issue13_scenarios.elf |
| Linker map | issue13_qemu_scenarios/firmware/issue13_scenarios.map |

## 3. Experimental Scenarios and Methods

### 3.1 Multi-fault scenario

The experiment injects three consecutive temperature-warning samples at 100 degrees C and 80 km/h, followed by three consecutive speed-warning samples at 90 degrees C and 121 km/h.

The test verifies:
- Expected diagnostic result for each sample.
- Activation of both temperature and speed warning records.
- Warning severity for both records.
- Occurrence count of each fault.

The scenario evaluates the handling of two distinct warning faults during one ECU application session.

### 3.2 Simultaneous-fault scenario

Both temperature and speed sensors are marked unavailable in the same acquisition cycle.

The test verifies:
- Sensor acquisition failure.
- Reporting of both sensor failure conditions.
- Activation of both critical fault records.
- Rejection of recovery while a critical fault remains active.
- Successful recovery request after both critical fault records are explicitly cleared.

This scenario evaluates simultaneous sensor unavailability and critical-fault recovery gating.

### 3.3 Intermittent-fault scenario

The temperature sensor is made unavailable, restored, made unavailable again, and restored a second time.

The test verifies:
- Detection of both dropout events.
- Successful acquisition after each restoration.
- Persistence of the temperature sensor fault record after sensor restoration.
- Two recorded occurrences.
- Fault event logger count and event ordering.
- Diagnostic history sequence:
  1. DIAG_TEMP_SENSOR_FAILURE
  2. DIAG_OK
  3. DIAG_TEMP_SENSOR_FAILURE
  4. DIAG_OK

This scenario evaluates intermittent sensor availability and the separation between sensor restoration and explicit fault clearing.

### 3.4 Recovery-timing scenario

The software clock is initialized to 100 ms. A temperature sensor failure is injected and detected. The software clock is advanced by 7 ms before the fault is explicitly cleared. It is then advanced by another 3 ms before a recovery request is issued.

The test verifies:
- Detection of the sensor failure.
- Rejection of recovery while the critical fault is active.
- Explicit fault clearing.
- Successful recovery request after clearing.
- Return to NORMAL mode after a valid sensor sample.

The resulting software-clock intervals are:

| Measurement | Value |
|---|---:|
| Detection timestamp | 100 ms |
| Fault-clear timestamp | 107 ms |
| Recovery-request timestamp | 110 ms |
| Detection-to-clear interval | 7 ms |
| Clear-to-recovery interval | 3 ms |
| Detection-to-recovery interval | 10 ms |

These values are software-clock intervals created through explicit clock advancement. They are not physical elapsed-time measurements, hardware response-time measurements, or worst-case execution-time results.

## 4. Experimental Results

### 4.1 Aggregate results

| Metric | Result |
|---|---:|
| Static assertion call sites | 67 |
| Runtime assertion executions | 71 |
| Runtime checks passed | 71 |
| Runtime checks failed | 0 |
| Completion flag | 1 |

The difference between static call sites and runtime executions is due to two assertion call sites inside loops in the multi-fault scenario. Each loop executes three times, adding two additional executions per loop.

Thus:

67 + 2 + 2 = 71 runtime assertion executions.

### 4.2 Scenario-level results

| Scenario | Runtime result flag |
|---|---:|
| Multi-fault | 1 |
| Simultaneous-fault | 1 |
| Intermittent-fault | 1 |
| Recovery-timing | 1 |

A result flag of 1 indicates that the scenario completed without incrementing the cumulative failure counter during that scenario.

### 4.3 GDB evidence

The firmware exposed the following GDB-visible variables:

- issue13_test_complete
- issue13_test_passed
- issue13_test_failed
- issue13_multi_fault_passed
- issue13_simultaneous_fault_passed
- issue13_intermittent_fault_passed
- issue13_recovery_timing_passed
- issue13_detection_time_ms
- issue13_clear_time_ms
- issue13_recovery_time_ms
- issue13_detection_to_clear_ms
- issue13_clear_to_recovery_ms
- issue13_total_recovery_interval_ms

The recorded values were:

| GDB variable | Value |
|---|---:|
| issue13_test_complete | 1 |
| issue13_test_passed | 71 |
| issue13_test_failed | 0 |
| issue13_multi_fault_passed | 1 |
| issue13_simultaneous_fault_passed | 1 |
| issue13_intermittent_fault_passed | 1 |
| issue13_recovery_timing_passed | 1 |
| issue13_detection_time_ms | 100 |
| issue13_clear_time_ms | 107 |
| issue13_recovery_time_ms | 110 |
| issue13_detection_to_clear_ms | 7 |
| issue13_clear_to_recovery_ms | 3 |
| issue13_total_recovery_interval_ms | 10 |

## 5. Firmware Size

The isolated experimental ARM firmware reported:

| Section | Size |
|---|---:|
| Text | 4,912 bytes |
| Data | 8 bytes |
| BSS | 268 bytes |
| Total | 5,188 bytes |

These are linker-reported section sizes for this experimental image.

## 6. Evidence Artifacts and Integrity

The following artifacts were preserved:

- Firmware: firmware/issue13_scenarios.elf
- Linker map: firmware/issue13_scenarios.map
- GDB output: results/issue13_qemu_gdb_results.log
- Test source: source/main_issue13.c

Recorded SHA-256 checksums:

| Artifact | SHA-256 |
|---|---|
| GDB results log | 6952a2e36f1c87681bf0536326efdbe43fa013b889a15b1ac8234289c9ddcf48 |
| Experimental ELF | 28299409ee52e723cfecbe4f64a784dcd56f67af9045da8f4f7e12059e010ba3 |
| Linker map | 98bde4eef8b29465eacaa0261010a77f20a1455ee74bbcd698f0dde924469be4 |

## 7. Limitations

1. The experiment was performed using QEMU system emulation and not a physical automotive ECU or development board.
2. The recovery intervals were measured using an explicitly advanced software clock. They do not represent physical elapsed time.
3. The experiment does not establish hardware watchdog timing, real-time guarantees, WCET, or cycle-accurate processor performance.
4. The four scenarios cover the specified fault-management behaviours; they do not establish exhaustive fault-space coverage.
5. The results apply to the isolated experimental firmware and its defined test conditions.

## 8. Conclusion

Four additional ARM Cortex-M3 runtime scenarios were executed successfully in QEMU and inspected through GDB. The experiment recorded 71 successful runtime assertion executions, zero failures, and a completion flag of 1.

The results provide additional runtime evidence for multi-fault handling, simultaneous sensor failure, intermittent sensor availability, and software-clock-based recovery sequencing. The evidence addresses the specific scenario breadth requested by reviewer Issue 13 without claiming physical ECU validation or hardware timing guarantees.
