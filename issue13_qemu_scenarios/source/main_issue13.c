#include <stdbool.h>
#include <stdint.h>

#include "ecu_application.h"
#include "ecu_mode.h"
#include "fault_manager.h"
#include "fault_history.h"
#include "fault_event_logger.h"
#include "sensor_acquisition.h"
#include "temperature_sensor.h"
#include "speed_sensor.h"
#include "runtime_clock.h"

/* GDB-visible experiment results. */
volatile uint32_t issue13_test_passed = 0U;
volatile uint32_t issue13_test_failed = 0U;
volatile uint32_t issue13_test_complete = 0U;

volatile uint32_t issue13_multi_fault_passed = 0U;
volatile uint32_t issue13_simultaneous_fault_passed = 0U;
volatile uint32_t issue13_intermittent_fault_passed = 0U;
volatile uint32_t issue13_recovery_timing_passed = 0U;

volatile uint32_t issue13_temp_occurrences = 0U;
volatile uint32_t issue13_speed_occurrences = 0U;
volatile uint32_t issue13_intermittent_occurrences = 0U;

volatile uint32_t issue13_detection_time_ms = 0U;
volatile uint32_t issue13_clear_time_ms = 0U;
volatile uint32_t issue13_recovery_time_ms = 0U;
volatile uint32_t issue13_detection_to_clear_ms = 0U;
volatile uint32_t issue13_clear_to_recovery_ms = 0U;
volatile uint32_t issue13_total_recovery_interval_ms = 0U;

static void check_result(bool passed)
{
    if (passed) {
        issue13_test_passed++;
    } else {
        issue13_test_failed++;
    }
}

/* ---------------------------------------------------------
 * Scenario A: Multiple distinct warning faults.
 * Three samples are required for each warning to mature.
 * --------------------------------------------------------- */

static void test_multi_fault(void)
{
    uint32_t failures_before = issue13_test_failed;
    fault_record_t temperature_fault = {0};
    fault_record_t speed_fault = {0};

    ecu_application_init();
    sensor_acquisition_init();

    for (uint32_t i = 0U; i < 3U; i++) {
        check_result(
            ecu_application_process(100, 80) == DIAG_TEMP_HIGH
        );
    }

    for (uint32_t i = 0U; i < 3U; i++) {
        check_result(
            ecu_application_process(90, 121) == DIAG_SPEED_HIGH
        );
    }

    check_result(
        fault_manager_get(DIAG_TEMP_HIGH, &temperature_fault)
    );

    check_result(
        fault_manager_get(DIAG_SPEED_HIGH, &speed_fault)
    );

    check_result(temperature_fault.active);
    check_result(speed_fault.active);

    check_result(
        temperature_fault.severity == FAULT_SEVERITY_WARNING
    );

    check_result(
        speed_fault.severity == FAULT_SEVERITY_WARNING
    );

    check_result(temperature_fault.occurrence_count == 1U);
    check_result(speed_fault.occurrence_count == 1U);

    issue13_temp_occurrences =
        temperature_fault.occurrence_count;

    issue13_speed_occurrences =
        speed_fault.occurrence_count;

    issue13_multi_fault_passed =
        (issue13_test_failed == failures_before) ? 1U : 0U;
}

/* ---------------------------------------------------------
 * Scenario B: Both sensors unavailable in one acquisition.
 * Verify both critical fault records and recovery gating.
 * --------------------------------------------------------- */

static void test_simultaneous_fault(void)
{
    uint32_t failures_before = issue13_test_failed;
    vehicle_sensor_data_t data = {0};
    fault_record_t temperature_fault = {0};
    fault_record_t speed_fault = {0};

    ecu_application_init();
    sensor_acquisition_init();

    temperature_sensor_set_sample(25, false);
    speed_sensor_set_sample(0, false);

    check_result(!sensor_acquisition_read(&data));

    check_result(
        ecu_application_process_sensor_data(&data)
        == DIAG_TEMP_SENSOR_FAILURE
    );

    check_result(
        fault_manager_get(
            DIAG_TEMP_SENSOR_FAILURE,
            &temperature_fault
        )
    );

    check_result(
        fault_manager_get(
            DIAG_SPEED_SENSOR_FAILURE,
            &speed_fault
        )
    );

    check_result(temperature_fault.active);
    check_result(speed_fault.active);

    check_result(
        temperature_fault.severity == FAULT_SEVERITY_CRITICAL
    );

    check_result(
        speed_fault.severity == FAULT_SEVERITY_CRITICAL
    );

    check_result(
        ecu_application_get_mode() == ECU_MODE_SAFE
    );

    check_result(
        ecu_application_clear_fault(DIAG_TEMP_SENSOR_FAILURE)
    );

    check_result(!ecu_application_request_recovery());

    check_result(
        ecu_application_clear_fault(DIAG_SPEED_SENSOR_FAILURE)
    );

    check_result(ecu_application_request_recovery());

    check_result(
        ecu_application_get_mode() == ECU_MODE_RECOVERY
    );

    issue13_simultaneous_fault_passed =
        (issue13_test_failed == failures_before) ? 1U : 0U;
}

/* ---------------------------------------------------------
 * Scenario C: Intermittent temperature-sensor availability.
 * Verify activation, repeated event and retained fault state.
 * --------------------------------------------------------- */

static void test_intermittent_fault(void)
{
    uint32_t failures_before = issue13_test_failed;
    vehicle_sensor_data_t data = {0};
    fault_record_t temperature_fault = {0};
    fault_event_t first_event = {0};
    fault_event_t second_event = {0};
    diagnostic_code_t history_code = DIAG_OK;

    ecu_application_init();
    sensor_acquisition_init();

    /* First dropout. */
    temperature_sensor_set_sample(25, false);
    speed_sensor_set_sample(0, true);

    check_result(!sensor_acquisition_read(&data));

    check_result(
        ecu_application_process_sensor_data(&data)
        == DIAG_TEMP_SENSOR_FAILURE
    );

    /* Sensor restoration does not clear the active fault. */
    temperature_sensor_set_sample(25, true);

    check_result(sensor_acquisition_read(&data));

    check_result(
        ecu_application_process_sensor_data(&data) == DIAG_OK
    );

    /* Second dropout. */
    temperature_sensor_set_sample(25, false);

    check_result(!sensor_acquisition_read(&data));

    check_result(
        ecu_application_process_sensor_data(&data)
        == DIAG_TEMP_SENSOR_FAILURE
    );

    /* Restore sensor again without clearing its fault record. */
    temperature_sensor_set_sample(25, true);

    check_result(sensor_acquisition_read(&data));

    check_result(
        ecu_application_process_sensor_data(&data) == DIAG_OK
    );

    check_result(
        fault_manager_get(
            DIAG_TEMP_SENSOR_FAILURE,
            &temperature_fault
        )
    );

    check_result(temperature_fault.active);
    check_result(temperature_fault.occurrence_count == 2U);

    issue13_intermittent_occurrences =
        temperature_fault.occurrence_count;

    check_result(fault_event_logger_count() == 2U);

    check_result(fault_event_logger_get(0U, &first_event));
    check_result(fault_event_logger_get(1U, &second_event));

    check_result(
        first_event.type == FAULT_EVENT_ACTIVATED
    );

    check_result(
        second_event.type == FAULT_EVENT_REPEATED
    );

    check_result(
        first_event.code == DIAG_TEMP_SENSOR_FAILURE
    );

    check_result(
        second_event.code == DIAG_TEMP_SENSOR_FAILURE
    );

    check_result(fault_history_count() == 4U);

    check_result(fault_history_get(0U, &history_code));
    check_result(history_code == DIAG_TEMP_SENSOR_FAILURE);

    check_result(fault_history_get(1U, &history_code));
    check_result(history_code == DIAG_OK);

    check_result(fault_history_get(2U, &history_code));
    check_result(history_code == DIAG_TEMP_SENSOR_FAILURE);

    check_result(fault_history_get(3U, &history_code));
    check_result(history_code == DIAG_OK);

    issue13_intermittent_fault_passed =
        (issue13_test_failed == failures_before) ? 1U : 0U;
}

/* ---------------------------------------------------------
 * Scenario D: Recovery intervals using the software clock.
 * These are simulated clock intervals, not physical timings.
 * --------------------------------------------------------- */

static void test_recovery_timing(void)
{
    uint32_t failures_before = issue13_test_failed;
    vehicle_sensor_data_t data = {0};

    ecu_application_init();
    sensor_acquisition_init();

    runtime_clock_init(100U);

    temperature_sensor_set_sample(25, false);
    speed_sensor_set_sample(0, true);

    check_result(!sensor_acquisition_read(&data));

    check_result(
        ecu_application_process_sensor_data(&data)
        == DIAG_TEMP_SENSOR_FAILURE
    );

    issue13_detection_time_ms = runtime_clock_get_ms();

    check_result(
        issue13_detection_time_ms == 100U
    );

    check_result(!ecu_application_request_recovery());

    check_result(runtime_clock_advance_ms(7U));

    check_result(
        ecu_application_clear_fault(DIAG_TEMP_SENSOR_FAILURE)
    );

    issue13_clear_time_ms = runtime_clock_get_ms();

    check_result(
        issue13_clear_time_ms == 107U
    );

    check_result(runtime_clock_advance_ms(3U));

    check_result(ecu_application_request_recovery());

    issue13_recovery_time_ms = runtime_clock_get_ms();

    check_result(
        issue13_recovery_time_ms == 110U
    );

    issue13_detection_to_clear_ms =
        issue13_clear_time_ms - issue13_detection_time_ms;

    issue13_clear_to_recovery_ms =
        issue13_recovery_time_ms - issue13_clear_time_ms;

    issue13_total_recovery_interval_ms =
        issue13_recovery_time_ms - issue13_detection_time_ms;

    check_result(issue13_detection_to_clear_ms == 7U);
    check_result(issue13_clear_to_recovery_ms == 3U);
    check_result(issue13_total_recovery_interval_ms == 10U);

    /* A normal sample completes the recovery mode transition. */
    temperature_sensor_set_sample(25, true);

    check_result(sensor_acquisition_read(&data));

    check_result(
        ecu_application_process_sensor_data(&data) == DIAG_OK
    );

    check_result(
        ecu_application_get_mode() == ECU_MODE_NORMAL
    );

    issue13_recovery_timing_passed =
        (issue13_test_failed == failures_before) ? 1U : 0U;
}

void main(void)
{
    test_multi_fault();
    test_simultaneous_fault();
    test_intermittent_fault();
    test_recovery_timing();

    issue13_test_complete = 1U;

    for (;;) {
        __asm volatile ("nop");
    }
}
