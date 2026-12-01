#!/usr/bin/env bash
# Host/target differential test: builds diff_harness.c for host and Cortex-M3 at -O0 and -O2,
# runs the ARM images on QEMU (mps2-an385) and compares the final state hashes.
# Usage: verification/differential/run_differential.sh [seed]   (default 0xC0FFEE)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$ROOT"
SEED="${1:-0xC0FFEE}"; OUT="$(mktemp -d)"
SRC="ecu_core/ecu_application.c fault_management/ecu_diagnostics.c ecu_core/ecu_mode.c ecu_core/ecu_state.c fault_management/fault_history.c fault_management/fault_manager.c fault_management/fault_event_logger.c"
INC="-Iecu_core -Ifault_management -Isensor_acquisition"
H=verification/differential/diff_harness.c
for O in O0 O2; do
  gcc -std=c11 -Wall -Wextra -$O -DDIFF_HOST -DDIFF_SEED=$SEED $INC $H $SRC -o "$OUT/host_$O"
  echo "host -$O: $("$OUT/host_$O" | head -1)"
  arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -std=c11 -Wall -Wextra -$O -g -ffreestanding -fno-builtin \
    -ffunction-sections -fdata-sections -nostartfiles --specs=nano.specs --specs=nosys.specs -DDIFF_SEED=$SEED $INC \
    -T final_system_integration/linker_m12.ld -Wl,--gc-sections -Wl,--build-id=none \
    startup_lifecycle/startup_m9.o $H $SRC -lgcc -o "$OUT/arm_$O.elf"
  printf "arm  -%s: " $O; QSLEEP=12 verification/qemu_gdb_read.sh "$OUT/arm_$O.elf" diff_complete diff_hash | tr '\n' ' '; echo
done
echo "(ARM hash is printed in decimal; compare with the host hex value.)"
