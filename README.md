# AutoCore V1: Modular ARM Cortex-M3 Virtual Automotive ECU

AutoCore V1 is a bare-metal C firmware for the ARM Cortex-M3. It runs on the QEMU `mps2-an385` machine and is verified with open tools only (GCC/GCOV host tests, QEMU, GDB). It accompanies the manuscript *"AutoCore: Design and QEMU-Based Verification of a Modular ARM Cortex-M3 Virtual Automotive ECU with Runtime Fault Monitoring and UDS-Inspired Diagnostic Services"*.

It is an experimental and educational platform, not a production or safety-certified ECU.

## Features

- Sensor validation (temperature −40…150 °C, speed 0…300 km/h) with three-sample warning maturation
- Fault manager with severity, occurrence counts, latching and explicit clearing; 5-entry fault history; 8-entry event logger
- Five operating modes (NORMAL, DEGRADED, SAFE, RECOVERY, SHUTDOWN) with latched SAFE and SHUTDOWN
- Software watchdog / heartbeat supervision and system-health classification
- Software CAN model (11/29-bit IDs, 16-frame FIFO, error manager) and UART model (16-byte RX ring)
- UDS-inspired diagnostics: 0x22, 0x19 (sub-function 0x02), 0x14 and negative responses, over an ISO-TP transport layer
- Cooperative, time-triggered scheduler driven by an explicitly advanced software clock

## Repository layout

| Path | Contents |
|---|---|
| `ecu_core/`, `fault_management/`, `sensor_acquisition/` | Application, diagnostics, fault manager, mode/state, sensors |
| `communication_interface/` | CAN and UART models, ISO-TP transport, communication tests |
| `diagnostic_service/` | Diagnostic services, DTCs, DIDs, and their tests in `tests/` |
| `watchdog_health_monitoring/`, `runtime_supervision/`, `software_clock_scheduler/`, `startup_lifecycle/` | Supervision, scheduling and lifecycle |
| `final_system_integration/` | Integrated M12 firmware: test mains, build scripts, linker script, ELF images |
| `operating_mode_management/`, `issue13_qemu_scenarios/` | Target test firmware (mode manager; multi-fault scenarios) |
| `tests/`, `run_tests.sh` | Host regression suites |
| `coverage/issue11_fresh_20261201/` | GCOV coverage, boundary-value and fault-injection campaigns |
| `measurement/issue10_evidence/` | QEMU TCG instruction-count plugin and its logs |
| `M12_*_Evidence/`, `Current_Diagnostic_*_Evidence/` | Preserved firmware images, GDB results and reports |
| `verification/` | Host–target differential harness and re-execution logs (2 Dec 2026) |

The `.h` files in the repository root are copies of module headers. Some sources include them through relative paths.

`startup_lifecycle/startup_m9.o` is a prebuilt startup object assembled from `startup_application.S` (see `arm_runtime_foundation/`).

## Requirements

`gcc`, `gcov`, `gcc-arm-none-eabi`, `qemu-system-arm` (tested with 8.2.2 and 10.2.1) and `gdb-multiarch`.

## Running

```bash
# Host regression (10 suites + wraparound test)
./run_tests.sh

# Build and run the integrated firmware on QEMU, then read its results with GDB
bash final_system_integration/build_m12_diag.sh
verification/qemu_gdb_read.sh final_system_integration/autocore_final_arm_diag.elf \
    m12_test_complete m12_test_passed m12_test_failed

# Host–target differential test (host and Cortex-M3, -O0 and -O2)
verification/differential/run_differential.sh 0xC0FFEE
```

Note: the build scripts in `final_system_integration/` overwrite the ELF and map files in that folder. The preserved evidence images are kept separately in the `*_Evidence/` folders.

## Key results (see the paper for details)

| Campaign | Result |
|---|---|
| Host regression (10 suites) | 169 passed, 0 failed |
| Communication (CAN 83, UART 21, …) | 148 / 0 |
| Diagnostic + ISO-TP (13 suites) | 256 / 0 |
| Coverage, `ecu_application.c` | lines 100%, branches taken 96.67% |
| Target firmware variants (QEMU/GDB) | 9 variants, 0 failures (QEMU 8.2.2 and 10.2.1) |
| Multi-fault / intermittent / recovery scenarios | 71 / 0 |
| Host–target differential (4 seeds × 20,000 steps, −O0/−O2) | identical state hashes |
| Flash / static RAM, M12 + diagnostics (−O0) | 9,872 B / 452 B |

## Limitations

The firmware has been run only on QEMU, which is not cycle-accurate; no physical board was used. The CAN and UART interfaces are software models. The diagnostics are a UDS-inspired subset with no ISO 14229 or ISO 15765-2 conformance testing. DID 0xF190, used here for a project identifier, is reserved for the VIN in ISO 14229-1. Nothing in this repository is an ISO 26262 safety claim.

## Authors

Kakaraparthi Hemanth Kumar and Srikanth Annamareddy, Department of ECE, KL University.
