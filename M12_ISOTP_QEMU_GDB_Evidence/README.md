# AutoCore M12 Diagnostic ISO-TP ARM Verification

## Test Environment
- Target: ARM Cortex-M3
- Emulator: QEMU mps2-an385
- Debugger: GDB Multiarch
- Firmware: autocore_m12_isotp_arm.elf

## Verification Results
- Test assertions passed: 15
- Test assertions failed: 0
- Test completion flag: 1
- Single Frame verification: 1
- First Frame verification: 1
- Consecutive Frame 1 verification: 1
- Consecutive Frame 2 verification: 1
- Final TX state: 0 (ISOTP_TX_IDLE)

## Evidence Files
- autocore_m12_isotp_arm.elf: ARM firmware
- autocore_m12_isotp_arm.map: linker map
- main_m12_isotp_arm.c: ARM test firmware source
- autocore_m12_isotp_gdb_evidence.txt: recorded GDB runtime values

## Scope and Limitations
This evidence demonstrates isolated diagnostic ISO-TP firmware execution
and software verification under QEMU. It does not establish physical CAN
bus validation or full ISO 14229 compliance.
