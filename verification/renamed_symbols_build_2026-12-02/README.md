# Renamed verification symbols — rebuild and GDB re-read (2 Dec 2026)

The global verification variables in the four integrated test programs were renamed from the
course-milestone prefix `m12_` to `integrated_` (for example `m12_test_passed` ->
`integrated_test_passed`, `m12_isotp_test_passed` -> `integrated_isotp_test_passed`).
Only variable names changed; no logic changed. The original ELF/map files in
`final_system_integration/` and all earlier evidence folders are left untouched.

Tools: arm-none-eabi-gcc 13.2.1, QEMU 8.2.2 (mps2-an385), GDB multiarch 15.1.

| Image | Result read through GDB |
|---|---|
| autocore_final_arm.elf (integrated baseline) | health 2, mode 4, lifecycle 6, fault_active 0, evaluations 5, clock 60 ms |
| autocore_state_verify_arm.elf | same values as baseline |
| autocore_final_arm_diag.elf (integrated diagnostic) | complete 1, passed 73, failed 0; response on 0x608 = 7F 99 11, DLC 3; history count 5 before and after clear |
| autocore_m12_isotp_arm.elf | complete 1, passed 15, failed 0; single and first frame verified; final TX state 0 (idle) |

Files: `*.build.log`, `gdb_*_commands.gdb`, `gdb_*.log`, and the two figures rendered from the logs
(`fig_gdb_integrated_diagnostic.png`, `fig_integrated_shots.png`). Panel (b) of
`fig_integrated_shots.png` is the unchanged instruction-count line from the original run
(15,665 instructions); renaming variables does not change the generated code.
