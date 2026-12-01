# AutoCore V1 — Issue 10: Real-Time and Embedded Resource Analysis

## 1. Experiment identification

- Project: AutoCore V1
- Target architecture: ARM Cortex-M3
- Emulator: QEMU `mps2-an385`
- Firmware: preserved baseline `autocore_final_arm.elf`
- Debugger: `gdb-multiarch`
- Instruction instrumentation: QEMU plugin API, version 5
- Measurement directory: `measurement/issue10_evidence/`

## 2. Firmware memory footprint

Previously verified using `arm-none-eabi-size -A` and the baseline linker map:

| Section | Size |
|---|---:|
| `.isr_vector` | 64 bytes |
| `.text` | 6,240 bytes |
| `.data` | 8 bytes |
| `.bss` | 444 bytes |
| Flash load footprint (`.isr_vector + .text + .data`) | 6,312 bytes |
| Static RAM (`.data + .bss`) | 452 bytes |

The 6,144-byte source-attributed function-symbol subtotal is a separate symbol-analysis result, not the complete `.text` section size. Stack and heap consumption were not measured.

## 3. Instruction-count methodology

The preserved plugin `autocore_icount.c` uses the QEMU plugin scoreboard to increment a per-vCPU 64-bit guest-instruction counter.

The plugin instruments translated guest instructions and registers a completion callback when it encounters guest virtual address `0x43C`. The callback reports the accumulated count using `qemu_plugin_u64_sum()`.

The completion instruction at `0x43C` is not added to the counter. The reported value is therefore the number of guest instructions counted before the completion callback executes.

The baseline firmware stores its completion flag at address `0x20000010`. Its disassembly shows the store completing at `0x43A`, followed by the instruction at `0x43C` and an infinite loop.

## 4. Controlled QEMU/GDB execution

The controlled run used:

- Machine: `mps2-an385`
- CPU: `cortex-m3`
- Firmware: preserved baseline ELF
- Plugin: preserved `autocore_icount.so`
- GDB remote endpoint: TCP port `1234`
- QEMU initial execution state: halted using `-S`

GDB connected successfully, reached `main`, and continued firmware execution. Execution was interrupted after reaching the firmware's completion loop so exported variables could be inspected.

Fresh GDB observations:

| Variable | Observed value |
|---|---:|
| `m12_test_complete` | 1 |
| `m12_test_passed` | 56 |
| `m12_test_failed` | 0 |
| `m12_final_health_status` | 2 |
| `m12_final_ecu_mode` | 4 |
| `m12_final_lifecycle_state` | 6 |
| `m12_final_fault_active` | 0 |
| `m12_final_evaluation_count` | 5 |
| `m12_final_clock_ms` | 60 |

The preserved baseline ELF did not expose `m12_final_diagnostic_state`; that variable is not claimed as a measured result for this run.

## 5. Instruction-count result

The fresh QEMU plugin log reported:

`AUTOCORE_INSTRUCTION_COUNT=15665`

This is a QEMU TCG guest-instruction count up to the configured completion instrumentation point. It is not a processor-cycle count, physical execution-time measurement, or worst-case execution-time (WCET) result.

## 6. Scheduling observations

The firmware uses a cooperative, time-triggered software scheduler driven by an explicitly advanced software clock.

The M12 scenario advances the software clock through 10, 20, 30, 40, and 60 ms evaluation points. Five scheduler evaluations were observed.

The software clock represents simulated firmware time. It does not establish a physical 10 ms scheduling guarantee, hardware timer interrupt, or RTOS scheduling behavior.

## 7. Consolidated measurements

| Metric | Result |
|---|---:|
| Flash load footprint | 6,312 bytes |
| Static RAM footprint | 452 bytes |
| QEMU guest instructions | 15,665 |
| M12 checks passed | 56 |
| M12 checks failed | 0 |
| Completion flag | 1 |
| Scheduler evaluations | 5 |
| Final software clock | 60 ms |

## 8. Limitations

1. QEMU `mps2-an385` provides functional emulation; this experiment does not establish cycle-accurate Cortex-M3 timing.
2. The instruction count is not a CPU-cycle count, execution-time measurement, or WCET result.
3. Stack and heap consumption were not measured.
4. Physical-board memory and timing validation were not performed as part of this experiment.
5. The software clock is explicitly advanced by firmware calls; it is not evidence of a hardware timer.
6. The scheduler is cooperative; no RTOS task-scheduling behavior is demonstrated.
7. The instruction count is tied to the preserved ELF, plugin implementation, and instrumentation boundary documented above.

## 9. Preserved evidence

- `autocore_icount.c`
- `autocore_icount.c.backup`
- `autocore_icount.so`
- `autocore_final_arm.elf`
- `autocore_final_arm.map`
- `autocore_m12_final.log`
- `SHA256SUMS.txt`

The checksum manifest is updated separately after the evidence set is finalized.
