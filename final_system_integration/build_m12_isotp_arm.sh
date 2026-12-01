#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

OUT="final_system_integration/autocore_m12_isotp_arm.elf"
MAP="final_system_integration/autocore_m12_isotp_arm.map"

SOURCES=(
    final_system_integration/main_m12_isotp_arm.c

    ecu_core/ecu_application.c
    fault_management/ecu_diagnostics.c
    ecu_core/ecu_mode.c
    ecu_core/ecu_state.c
    fault_management/fault_history.c
    fault_management/fault_manager.c
    fault_management/fault_event_logger.c

    sensor_acquisition/sensor_acquisition.c
    sensor_acquisition/temperature_sensor.c
    sensor_acquisition/speed_sensor.c

    communication_interface/can_bus.c
    communication_interface/can_error.c
    communication_interface/can_message.c
    communication_interface/can_message_codec.c
    communication_interface/communication_error.c
    communication_interface/ecu_can_interface.c
    communication_interface/ecu_communication.c
    communication_interface/ecu_message_frame.c
    communication_interface/ecu_status_message.c
    communication_interface/uart_driver.c
    communication_interface/isotp_transport.c

    diagnostic_service/diagnostic_data.c
    diagnostic_service/diagnostic_dtc.c
    diagnostic_service/diagnostic_request.c
    diagnostic_service/diagnostic_service.c
    diagnostic_service/diagnostic_isotp.c

    watchdog_health_monitoring/watchdog.c
    watchdog_health_monitoring/system_health.c
    watchdog_health_monitoring/system_health_ecu.c

    startup_lifecycle/ecu_lifecycle.c
    startup_lifecycle/ecu_startup.c
    startup_lifecycle/ecu_recovery.c
    startup_lifecycle/ecu_shutdown.c

    runtime_supervision/runtime_supervisor.c

    software_clock_scheduler/runtime_clock.c
    software_clock_scheduler/runtime_scheduler.c
)

echo "Building separate AutoCore M12 ISO-TP ARM firmware..."

arm-none-eabi-gcc \
    -mcpu=cortex-m3 \
    -mthumb \
    -std=c11 \
    -Wall -Wextra -Werror \
    -O0 -g \
    -ffreestanding \
    -fno-builtin \
    -ffunction-sections \
    -fdata-sections \
    -nostartfiles \
    --specs=nano.specs \
    --specs=nosys.specs \
    -I. \
    -Iecu_core \
    -Ifault_management \
    -Isensor_acquisition \
    -Icommunication_interface \
    -Idiagnostic_service \
    -Iwatchdog_health_monitoring \
    -Istartup_lifecycle \
    -Iruntime_supervision \
    -Isoftware_clock_scheduler \
    -Ifinal_system_integration \
    -T final_system_integration/linker_m12.ld \
    -Wl,-Map="$MAP" \
    -Wl,--gc-sections \
    -Wl,--build-id=none \
    startup_lifecycle/startup_m9.o \
    "${SOURCES[@]}" \
    -lgcc \
    -o "$OUT"

echo
echo "Build successful."
echo "Firmware: $OUT"
echo "Map file: $MAP"
echo
arm-none-eabi-size "$OUT"
