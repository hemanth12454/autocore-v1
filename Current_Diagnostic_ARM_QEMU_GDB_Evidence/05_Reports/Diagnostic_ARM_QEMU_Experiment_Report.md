# AutoCore V1 — Diagnostic Services ARM/QEMU Experiment Report

**Experiment date:** 2026-11-30  
**Target:** ARM Cortex-M3  
**Emulator:** QEMU 10.2.1  
**Machine:** mps2-an385  
**Debugger:** GDB Multiarch 17.1  
**Compiler:** arm-none-eabi-gcc 14.2.1

## 1. Objective

Verify the current Diagnostic Services application using host-side tests
and an independently compiled ARM Cortex-M3 firmware image executed
under QEMU and inspected through GDB.

## 2. Host-Side Verification

Nine current-source test suites were rebuilt and executed.

| Test suite | Passed | Failed |
|---|---:|---:|
| Diagnostic Data | 12 | 0 |
| Diagnostic Service | 24 | 0 |
| DTC Mapping | 10 | 0 |
| Active DTC | 12 | 0 |
| DTC Encoder | 11 | 0 |
| Negative Responses | 10 | 0 |
| Clear DTC | 19 | 0 |
| Diagnostic Integration | 25 | 0 |
| Diagnostic Request Parser | 22 | 0 |
| **Total** | **145** | **0** |

## 3. ARM/QEMU Execution

The current diagnostic application was compiled for ARM Cortex-M3
and executed on QEMU machine mps2-an385.

GDB verification:

- Completion flag: 1
- Application assertions passed: 17
- Application assertions failed: 0

## 4. DTC Clear Verification

The ARM application exercised a fault creation, DTC read and clear sequence.

| Measurement | Before clear | After clear |
|---|---:|---:|
| Active fault | Present | 0 |
| Occurrence count | 1 | 1 |
| Fault history count | 2 | 2 |

The final ECU state was 1 (ECU_STATE_NORMAL).

The observed results show that the active fault was cleared while
the occurrence count and fault history were preserved.

## 5. Negative Response Verification

An unsupported service identifier (0x99) produced:

- Response SID: 0x7F
- Original service ID: 0x99
- Negative response code: 0x11
- Response DLC: 3
- Response bytes: 7F 99 11

## 6. Evidence Artifacts

- `01_Firmware/autocore_current_diag.elf`
- `01_Firmware/autocore_current_diag.map`
- `02_GDB_Results/GDB_Verification_Results.txt`
- `03_Host_Test_Results/Host_Test_Summary.txt`
- `04_Environment/Tool_Versions.txt`
- `04_Environment/Source_SHA256SUMS.txt`

## 7. Scope and Limitations

The host-side results represent software assertions from the listed
test suites. The ARM/QEMU result represents the separate diagnostic
application test executed on the emulated Cortex-M3 target.

This experiment does not establish physical CAN-bus communication,
hardware ECU validation, or complete ISO 14229 UDS conformance.

The current implementation has protocol simplifications that require
a separate standards gap analysis before any standards-compliance claim.

## 8. Historical Evidence Separation

This experiment is independent of the historical M12 integration
experiment dated 2026-11-23, which reported 73 passed and 0 failed.

The historical M12 evidence has not been modified or combined with
the current diagnostic application results.

## 9. Conclusion

The current Diagnostic Services source passed 145/145 host-side
assertions. Its ARM Cortex-M3 application executed under QEMU
and GDB verified 17 passed assertions, 0 failed assertions,
and a completion flag of 1.

The experiment provides reproducible software-level evidence for
the current diagnostic application, subject to the scope and
limitations described above.
