# Whole-project host coverage (GCC 13.3.0 / gcov, -O0 --coverage), 2 Dec 2026

All 59 host test executables (module suites, Issue 11 campaigns and the two diagnostic error-path suites; test_arm_runtime is target-only and excluded) were linked against one set of instrumented objects and run; all passed.

| File | Lines | Branches taken |
|---|---|---|
| communication_interface/can_bus.c | 100.0% of 36 | 90.0% of 10 |
| communication_interface/can_error.c | 95.45% of 22 | 78.57% of 14 |
| communication_interface/can_message.c | 100.0% of 11 | 100.0% of 10 |
| communication_interface/can_message_codec.c | 96.36% of 55 | 95.45% of 44 |
| communication_interface/communication_error.c | 100.0% of 22 | 85.71% of 14 |
| communication_interface/ecu_can_interface.c | 100.0% of 29 | 85.71% of 14 |
| communication_interface/ecu_communication.c | 89.13% of 46 | 80.0% of 15 |
| communication_interface/ecu_communication_process.c | no executable lines | - |
| communication_interface/ecu_message_frame.c | 89.26% of 121 | 71.67% of 120 |
| communication_interface/ecu_status_message.c | 95.65% of 23 | 88.89% of 18 |
| communication_interface/isotp_transport.c | 90.41% of 271 | 69.08% of 152 |
| communication_interface/uart_driver.c | 97.3% of 37 | 77.78% of 18 |
| diagnostic_service/diagnostic_data.c | 94.55% of 55 | 86.67% of 15 |
| diagnostic_service/diagnostic_dtc.c | 93.1% of 87 | 89.66% of 58 |
| diagnostic_service/diagnostic_isotp.c | 91.86% of 86 | 75.68% of 74 |
| diagnostic_service/diagnostic_request.c | 100.0% of 50 | 95.0% of 40 |
| diagnostic_service/diagnostic_service.c | 87.69% of 195 | 76.15% of 109 |
| ecu_core/ecu_application.c | 100.0% of 82 | 96.67% of 30 |
| ecu_core/ecu_logic.c | 100.0% of 7 | 100.0% of 12 |
| ecu_core/ecu_mode.c | 100.0% of 30 | 100.0% of 17 |
| ecu_core/ecu_state.c | 100.0% of 21 | 100.0% of 3 |
| fault_management/ecu_diagnostics.c | 100.0% of 30 | 100.0% of 21 |
| fault_management/fault_event_logger.c | 100.0% of 28 | 100.0% of 14 |
| fault_management/fault_history.c | 100.0% of 21 | 100.0% of 6 |
| fault_management/fault_manager.c | 100.0% of 44 | 88.0% of 25 |
| runtime_supervision/runtime_supervisor.c | 90.91% of 33 | 89.29% of 28 |
| sensor_acquisition/sensor_acquisition.c | 100.0% of 13 | 100.0% of 6 |
| sensor_acquisition/speed_sensor.c | 100.0% of 13 | 100.0% of 4 |
| sensor_acquisition/temperature_sensor.c | 100.0% of 13 | 100.0% of 4 |
| software_clock_scheduler/runtime_clock.c | 100.0% of 20 | 100.0% of 6 |
| software_clock_scheduler/runtime_scheduler.c | 100.0% of 29 | 100.0% of 18 |
| startup_lifecycle/ecu_lifecycle.c | 100.0% of 47 | 100.0% of 26 |
| startup_lifecycle/ecu_recovery.c | 96.15% of 26 | 85.0% of 20 |
| startup_lifecycle/ecu_shutdown.c | 100.0% of 4 | - |
| startup_lifecycle/ecu_startup.c | 86.27% of 51 | 59.52% of 42 |
| watchdog_health_monitoring/system_health.c | 100.0% of 27 | 92.86% of 14 |
| watchdog_health_monitoring/system_health_ecu.c | 100.0% of 16 | 83.33% of 6 |
| watchdog_health_monitoring/watchdog.c | 100.0% of 44 | 100.0% of 18 |

## By module group

| Group | Files | Lines | Branches taken |
|---|---|---|---|
| ECU core (application, logic, mode, state) | 4 | 140/140 (100.0%) | 61/62 (98.4%) |
| Fault management (diagnostics, manager, history, logger) | 4 | 123/123 (100.0%) | 63/66 (95.5%) |
| Sensor acquisition | 3 | 39/39 (100.0%) | 14/14 (100.0%) |
| Watchdog and health | 3 | 87/87 (100.0%) | 36/38 (94.7%) |
| Runtime supervisor | 1 | 30/33 (90.9%) | 25/28 (89.3%) |
| Software clock and scheduler | 2 | 49/49 (100.0%) | 24/24 (100.0%) |
| Lifecycle (startup, shutdown, recovery) | 4 | 120/128 (93.8%) | 68/88 (77.3%) |
| Communication (CAN, UART, ISO-TP, framing) | 11 | 624/673 (92.7%) | 329/429 (76.7%) |
| Diagnostic services | 5 | 433/473 (91.5%) | 242/296 (81.8%) |

**Total (37 files with executable code): lines 1645/1745 = 94.27%; branches taken 862/1045 = 82.49%.**

Earlier run on the same day without the two error-path suites (57 executables): lines 1613/1745 = 92.44%, branches 836/1045 = 80.00%.
