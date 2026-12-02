#include <stdbool.h>
#include <stdint.h>

#include "../ecu_application.h"
#include "../ecu_diagnostics.h"
#include "../ecu_mode.h"
#include "../sensor_acquisition.h"
#include "../fault_manager.h"
#include "../fault_management/fault_history.h"
#include "../sensor_acquisition/temperature_sensor.h"
#include "../sensor_acquisition/speed_sensor.h"
#include "../communication_interface/can_message.h"
#include "../diagnostic_service/diagnostic_service.h"
#include "../diagnostic_service/diagnostic_protocol.h"
#include "../diagnostic_service/diagnostic_dtc.h"

#include "../watchdog_health_monitoring/watchdog.h"
#include "../watchdog_health_monitoring/system_health.h"

#include "../startup_lifecycle/ecu_lifecycle.h"
#include "../startup_lifecycle/ecu_startup.h"
#include "../startup_lifecycle/ecu_shutdown.h"

#include "../runtime_supervision/runtime_supervisor.h"

#include "../software_clock_scheduler/runtime_clock.h"
#include "../software_clock_scheduler/runtime_scheduler.h"
#include "../software_clock_scheduler/runtime_scheduler_config.h"

volatile uint32_t integrated_test_passed = 0U;
volatile uint32_t integrated_test_failed = 0U;
volatile uint32_t integrated_test_complete = 0U;

volatile uint32_t integrated_final_health_status = 0U;
volatile uint32_t integrated_final_ecu_mode = 0U;
volatile uint32_t integrated_final_lifecycle_state = 0U;
volatile uint32_t integrated_final_fault_active = 0U;
volatile uint32_t integrated_final_evaluation_count = 0U;
volatile uint32_t integrated_final_clock_ms = 0U;

static void check_result(bool passed)
{
    if (passed) {
        integrated_test_passed++;
    } else {
        integrated_test_failed++;
    }
}

static can_message_t make_diagnostic_request(
    uint8_t sid,
    uint8_t dlc,
    uint8_t byte1,
    uint8_t byte2,
    uint8_t byte3)
{
    can_message_t request = {0};

    request.identifier = DIAG_CAN_REQUEST_ID;
    request.extended_id = false;
    request.dlc = dlc;
    request.data[0] = sid;
    request.data[1] = byte1;
    request.data[2] = byte2;
    request.data[3] = byte3;

    return request;
}

static bool diagnostic_read_did_test(
    uint16_t did,
    uint8_t expected_dlc)
{
    can_message_t request = make_diagnostic_request(
        0x22U,
        3U,
        (uint8_t)(did >> 8U),
        (uint8_t)did,
        0U
    );

    can_message_t response = {0};

    diagnostic_service_result_t result =
        diagnostic_service_process(&request, &response);

    return (
        result == DIAG_SERVICE_RESULT_OK &&
        response.identifier == DIAG_CAN_RESPONSE_ID &&
        !response.extended_id &&
        response.dlc == expected_dlc &&
        response.data[0] == 0x62U &&
        response.data[1] == (uint8_t)(did >> 8U) &&
        response.data[2] == (uint8_t)did
    );
}

void main(void)
{
    ecu_startup_config_t startup_config = {
        15U, 100U, 75U
    };

    runtime_scheduler_config_t scheduler_config = {
        10U,
        {15U, 100U, 75U}
    };

    system_health_report_t report = {
        0U, 0U, 0U, SYSTEM_HEALTH_UNKNOWN
    };

    vehicle_sensor_data_t sensor_data = {0};
    fault_record_t watchdog_fault = {0};

    /* -------------------------------------------------
     * Scenario A: M9 lifecycle recovery verification.
     * ------------------------------------------------- */

    ecu_lifecycle_init();

    check_result(ecu_lifecycle_begin_startup());
    check_result(ecu_lifecycle_begin_self_test());

    check_result(
        ecu_lifecycle_complete_self_test(false)
    );

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_FAILED
    );

    check_result(
        ecu_lifecycle_begin_recovery(true, false)
    );

    check_result(
        ecu_lifecycle_complete_recovery(true)
    );

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_ACTIVE
    );

    /* -------------------------------------------------
     * Scenario B: Full ECU startup and runtime.
     * Startup initializes the ECU application, sensors,
     * communication and initial watchdog registrations.
     * ------------------------------------------------- */

    check_result(
        ecu_startup_run(&startup_config, 0U)
    );

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_ACTIVE
    );

    /* Initialize M11 software clock and scheduler. */
    runtime_clock_init(0U);

    check_result(
        runtime_scheduler_init(&scheduler_config)
    );

    check_result(runtime_scheduler_is_initialized());

    /* Verify simulated sensor acquisition and processing. */
    check_result(sensor_acquisition_read(&sensor_data));

    check_result(
        ecu_application_process_sensor_data(&sensor_data)
        == DIAG_OK
    );

    /* -------------------------------------------------
     * Diagnostic-service integration verification.
     * Run before the watchdog timeout scenario.
     * ------------------------------------------------- */

    fault_record_t diagnostic_fault_before = {0};
    fault_record_t diagnostic_fault_after = {0};
    diagnostic_code_t latest_history_code = DIAG_OK;
    uint32_t history_count_before_clear = 0U;
    uint32_t history_count_after_clear = 0U;
    uint32_t occurrence_count_before_clear = 0U;
    uint32_t occurrence_count_after_clear = 0U;
    can_message_t diagnostic_request = {0};
    can_message_t diagnostic_response = {0};
    diagnostic_service_result_t diagnostic_result;

    temperature_sensor_set_sample(90, true);
    speed_sensor_set_sample(100, true);

    check_result(ecu_application_process(90, 100) == DIAG_OK);

    check_result(diagnostic_read_did_test(0x0101U, 7U));
    check_result(diagnostic_read_did_test(0x0102U, 7U));
    check_result(diagnostic_read_did_test(0x0103U, 4U));
    check_result(diagnostic_read_did_test(0xF190U, 7U));

    /* Three consecutive warning samples are required for warning maturation. */
    (void)ecu_application_process(110, 100);
    (void)ecu_application_process(110, 100);
    check_result(
        ecu_application_process(110, 100) == DIAG_TEMP_HIGH
    );

    check_result(
        fault_manager_get(DIAG_TEMP_HIGH, &diagnostic_fault_before)
    );

    occurrence_count_before_clear =
        diagnostic_fault_before.occurrence_count;
    history_count_before_clear = fault_history_count();

    diagnostic_request = make_diagnostic_request(
        0x19U, 3U, 0x02U, 0x01U, 0U
    );
    diagnostic_result = diagnostic_service_process(
        &diagnostic_request, &diagnostic_response
    );

    check_result(
        diagnostic_result == DIAG_SERVICE_RESULT_OK &&
        diagnostic_response.identifier == DIAG_CAN_RESPONSE_ID &&
        diagnostic_response.dlc == 6U &&
        diagnostic_response.data[0] == 0x59U &&
        diagnostic_response.data[1] == 0x02U
    );

    diagnostic_request = make_diagnostic_request(
        0x14U, 4U, 0xFFU, 0xFFU, 0xFFU
    );
    diagnostic_response = (can_message_t){0};
    diagnostic_result = diagnostic_service_process(
        &diagnostic_request, &diagnostic_response
    );

    check_result(
        diagnostic_result == DIAG_SERVICE_RESULT_OK &&
        diagnostic_response.identifier == DIAG_CAN_RESPONSE_ID &&
        diagnostic_response.dlc == 1U &&
        diagnostic_response.data[0] == 0x54U
    );

    check_result(
        fault_manager_get(DIAG_TEMP_HIGH, &diagnostic_fault_after)
    );
    check_result(!diagnostic_fault_after.active);

    occurrence_count_after_clear =
        diagnostic_fault_after.occurrence_count;
    history_count_after_clear = fault_history_count();

    check_result(
        occurrence_count_after_clear == occurrence_count_before_clear
    );
    check_result(
        history_count_after_clear == history_count_before_clear
    );
    check_result(
        history_count_after_clear > 0U &&
        fault_history_get(history_count_after_clear - 1U,
                          &latest_history_code)
    );
    check_result(latest_history_code == DIAG_TEMP_HIGH);

    check_result(ecu_application_process(90, 100) == DIAG_OK);

    diagnostic_request = make_diagnostic_request(
        0x99U, 1U, 0U, 0U, 0U
    );
    diagnostic_response = (can_message_t){0};
    diagnostic_result = diagnostic_service_process(
        &diagnostic_request, &diagnostic_response
    );

    check_result(
        diagnostic_result == DIAG_SERVICE_RESULT_PARSE_ERROR &&
        diagnostic_response.identifier == DIAG_CAN_RESPONSE_ID &&
        diagnostic_response.dlc == 3U &&
        diagnostic_response.data[0] == 0x7FU &&
        diagnostic_response.data[1] == 0x99U &&
        diagnostic_response.data[2] == DIAG_NRC_SERVICE_NOT_SUPPORTED
    );

    /* Initial runtime heartbeats. */
    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_ECU, 0U
        )
    );

    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_SENSOR, 0U
        )
    );

    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_COMMUNICATION, 0U
        )
    );

    /* Run at 10, 20, 30 and 40 ms with all heartbeats. */
    for (uint32_t time_ms = 10U; time_ms <= 40U; time_ms += 10U) {

        check_result(runtime_clock_advance_ms(10U));

        check_result(
            runtime_supervisor_report_heartbeat(
                WATCHDOG_MODULE_ECU, time_ms
            )
        );

        check_result(
            runtime_supervisor_report_heartbeat(
                WATCHDOG_MODULE_SENSOR, time_ms
            )
        );

        check_result(
            runtime_supervisor_report_heartbeat(
                WATCHDOG_MODULE_COMMUNICATION, time_ms
            )
        );

        check_result(runtime_scheduler_run(&report));
    }

    /* At 60 ms, deliberately withhold the ECU heartbeat. */
    check_result(runtime_clock_advance_ms(10U));
    check_result(runtime_clock_advance_ms(10U));

    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_SENSOR, 60U
        )
    );

    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_COMMUNICATION, 60U
        )
    );

    check_result(runtime_scheduler_run(&report));

    check_result(report.timed_out_modules > 0U);
    check_result(report.overall_status != SYSTEM_HEALTH_OK);

    check_result(
        ecu_application_get_mode() == ECU_MODE_SAFE
    );

    check_result(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &watchdog_fault)
    );

    check_result(watchdog_fault.active);

    /* Restore ECU heartbeat after timeout. */
    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_ECU, 61U
        )
    );

    /* Fault clearing is explicit; heartbeat alone is insufficient. */
    check_result(
        ecu_application_clear_fault(DIAG_WATCHDOG_TIMEOUT)
    );

    check_result(
        ecu_application_request_recovery()
    );

    check_result(
        ecu_application_get_mode() == ECU_MODE_RECOVERY
    );

    check_result(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &watchdog_fault)
    );

    check_result(!watchdog_fault.active);

    /* Verify orderly lifecycle and ECU shutdown. */
    check_result(ecu_shutdown_request());

    ecu_application_request_shutdown();

    check_result(
        ecu_application_get_mode() == ECU_MODE_SHUTDOWN
    );

    check_result(ecu_shutdown_complete());

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_HALTED
    );

    /* Export final values for GDB inspection. */
    integrated_final_health_status = report.overall_status;
    integrated_final_ecu_mode = ecu_application_get_mode();
    integrated_final_lifecycle_state = ecu_lifecycle_get_state();
    integrated_final_fault_active = watchdog_fault.active ? 1U : 0U;
    integrated_final_evaluation_count =
        runtime_scheduler_get_evaluation_count();
    integrated_final_clock_ms = runtime_clock_get_ms();

    integrated_test_complete = 1U;

    for (;;) {
        __asm volatile ("nop");
    }
}
