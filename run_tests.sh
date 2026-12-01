#!/usr/bin/env bash
set -e

cd "$(dirname "$0")"

echo "=== AutoCore ECU Logic Tests ==="
gcc -Wall -Wextra -Werror -g \
    -Iecu_core -Ifault_management -Isensor_acquisition \
    ecu_core/ecu_logic.c tests/test_ecu.c -o test_ecu
./test_ecu

echo
echo "=== AutoCore Diagnostic Tests ==="
gcc -Wall -Wextra -Werror -g \
    -Iecu_core -Ifault_management -Isensor_acquisition \
    fault_management/ecu_diagnostics.c tests/test_diagnostics.c -o test_diagnostics
./test_diagnostics

echo
echo "=== AutoCore Fault History Tests ==="
gcc -Wall -Wextra -Werror -g \
    -Iecu_core -Ifault_management -Isensor_acquisition \
    fault_management/fault_history.c fault_management/ecu_diagnostics.c tests/test_fault_history.c \
    -o test_fault_history
./test_fault_history

echo
echo "=== AutoCore State Machine Tests ==="
gcc -Wall -Wextra -Werror -g \
    -Iecu_core -Ifault_management -Isensor_acquisition \
    ecu_core/ecu_state.c fault_management/ecu_diagnostics.c tests/test_ecu_state.c \
    -o test_ecu_state
./test_ecu_state

echo
echo "=== AutoCore Fault Manager Tests ==="
gcc -Wall -Wextra -Werror -g \
    -Iecu_core -Ifault_management -Isensor_acquisition \
    fault_management/fault_manager.c fault_management/fault_event_logger.c fault_management/ecu_diagnostics.c \
    tests/test_fault_manager.c -o test_fault_manager
./test_fault_manager

echo
echo "=== AutoCore Fault Integration Tests ==="
gcc -Wall -Wextra -Werror -g \
    -Iecu_core -Ifault_management -Isensor_acquisition \
    ecu_core/ecu_state.c fault_management/ecu_diagnostics.c \
    fault_management/fault_history.c fault_management/fault_manager.c fault_management/fault_event_logger.c \
    tests/test_fault_integration.c -o test_fault_integration
./test_fault_integration

echo
echo "=== AutoCore Fault Event Logger Tests ==="
gcc -Wall -Wextra -Werror -g \
    -Iecu_core -Ifault_management -Isensor_acquisition \
    fault_management/fault_event_logger.c fault_management/ecu_diagnostics.c \
    tests/test_fault_event_logger.c -o test_fault_event_logger
./test_fault_event_logger

echo
echo "=== AutoCore Fault Event Wraparound Tests ==="
gcc -Wall -Wextra -Werror -g \
    -Iecu_core -Ifault_management -Isensor_acquisition \
    fault_management/fault_event_logger.c fault_management/ecu_diagnostics.c \
    tests/test_fault_event_wraparound.c -o test_fault_event_wraparound
./test_fault_event_wraparound

echo
echo "=== AutoCore Application Integration Tests ==="
gcc -Wall -Wextra -Werror -g \
    -Iecu_core -Ifault_management -Isensor_acquisition \
    ecu_core/ecu_application.c ecu_core/ecu_mode.c ecu_core/ecu_state.c fault_management/ecu_diagnostics.c \
    fault_management/fault_history.c fault_management/fault_manager.c fault_management/fault_event_logger.c \
    tests/test_ecu_application.c -o test_ecu_application
./test_ecu_application
echo
echo "=== AutoCore Sensor Acquisition Tests ==="
gcc -Wall -Wextra -Werror -g \
    -Iecu_core -Ifault_management -Isensor_acquisition \
    sensor_acquisition/sensor_acquisition.c sensor_acquisition/temperature_sensor.c sensor_acquisition/speed_sensor.c \
    tests/test_sensor_acquisition.c -o test_sensor_acquisition
./test_sensor_acquisition
echo
echo "=== AutoCore Sensor Application Integration Tests ==="
gcc -Wall -Wextra -Werror -g \
    -Iecu_core -Ifault_management -Isensor_acquisition \
    ecu_core/ecu_application.c ecu_core/ecu_mode.c ecu_core/ecu_state.c fault_management/ecu_diagnostics.c \
    fault_management/fault_history.c fault_management/fault_manager.c fault_management/fault_event_logger.c \
    sensor_acquisition/sensor_acquisition.c sensor_acquisition/temperature_sensor.c sensor_acquisition/speed_sensor.c \
    tests/test_ecu_sensor_application.c \
    -o test_ecu_sensor_application

./test_ecu_sensor_application
echo
echo "All AutoCore host-side test suites passed."
