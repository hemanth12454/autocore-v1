
#include <stdbool.h>
#include <stdint.h>

#include "ecu_application.h"
#include "ecu_state.h"
#include "fault_manager.h"
#include "fault_history.h"
#include "fault_event_logger.h"

#include "sensor_types.h"
#include "sensor_acquisition.h"
#include "temperature_sensor.h"
#include "speed_sensor.h"

/* GDB-visible test results */
volatile uint32_t arm_sensor_test_complete = 0U;
volatile uint32_t arm_sensor_test_passed = 0U;
volatile uint32_t arm_sensor_test_failed = 0U;

volatile uint32_t arm_sensor_final_state = 0U;
volatile uint32_t arm_sensor_history_count = 0U;
volatile uint32_t arm_sensor_event_count = 0U;
volatile uint32_t arm_sensor_last_diagnostic = 0U;

static void check_result(bool condition)
{
    if (condition) {
        arm_sensor_test_passed++;
    } else {
        arm_sensor_test_failed++;
    }
}

int main(void)
{
    vehicle_sensor_data_t data;
    diagnostic_code_t code;
    fault_record_t record;
    diagnostic_code_t history_code;

    /* Test 1: Initialize the ECU and sensor drivers. */
    ecu_application_init();
    sensor_acquisition_init();

    check_result(ecu_state_get() == ECU_STATE_INIT);
    check_result(fault_history_count() == 0U);
    check_result(fault_event_logger_count() == 0U);

    /* Test 2: Read the default simulated sensor samples. */
    check_result(sensor_acquisition_read(&data));
    check_result(data.temperature.value == 25);
    check_result(data.speed.value == 0);

    /* Test 3: Process normal sensor readings. */
    code = ecu_application_process_sensor_data(&data);
    arm_sensor_last_diagnostic = (uint32_t)code;

    check_result(code == DIAG_OK);
    check_result(ecu_state_get() == ECU_STATE_NORMAL);

    /* Test 4: Two high-temperature samples remain pending. */
    temperature_sensor_set_sample(105, true);
    speed_sensor_set_sample(60, true);

    check_result(sensor_acquisition_read(&data));

    code = ecu_application_process_sensor_data(&data);
    check_result(code == DIAG_TEMP_HIGH);
    check_result(ecu_state_get() == ECU_STATE_WARNING);
    check_result(fault_manager_get(DIAG_TEMP_HIGH, &record));
    check_result(!record.active);
    check_result(record.occurrence_count == 0U);

    check_result(sensor_acquisition_read(&data));

    code = ecu_application_process_sensor_data(&data);
    check_result(code == DIAG_TEMP_HIGH);
    check_result(fault_manager_get(DIAG_TEMP_HIGH, &record));
    check_result(!record.active);
    check_result(record.occurrence_count == 0U);

    /* Test 5: Temperature sensor failure resets pending maturation. */
    temperature_sensor_set_sample(85, false);
    speed_sensor_set_sample(60, true);

    check_result(!sensor_acquisition_read(&data));
    check_result(!data.temperature.available);
    check_result(data.speed.available);

    code = ecu_application_process_sensor_data(&data);
    arm_sensor_last_diagnostic = (uint32_t)code;

    check_result(code == DIAG_TEMP_SENSOR_FAILURE);
    check_result(ecu_state_get() == ECU_STATE_FAULT);
    check_result(fault_manager_get(
        DIAG_TEMP_SENSOR_FAILURE, &record));
    check_result(record.active);
    check_result(record.severity == FAULT_SEVERITY_CRITICAL);

    /* One high sample after sensor recovery must remain pending. */
    temperature_sensor_set_sample(105, true);
    speed_sensor_set_sample(60, true);

    check_result(sensor_acquisition_read(&data));
    code = ecu_application_process_sensor_data(&data);

    check_result(code == DIAG_TEMP_HIGH);
    check_result(fault_manager_get(DIAG_TEMP_HIGH, &record));
    check_result(!record.active);
    check_result(record.occurrence_count == 0U);

    /* Test 6: Simulate speed sensor failure. */
    temperature_sensor_set_sample(85, true);
    speed_sensor_set_sample(60, false);

    check_result(!sensor_acquisition_read(&data));
    check_result(data.temperature.available);
    check_result(!data.speed.available);

    code = ecu_application_process_sensor_data(&data);

    check_result(code == DIAG_SPEED_SENSOR_FAILURE);
    check_result(ecu_state_get() == ECU_STATE_FAULT);
    check_result(fault_manager_get(
        DIAG_SPEED_SENSOR_FAILURE, &record));
    check_result(record.active);
    check_result(record.severity == FAULT_SEVERITY_CRITICAL);

    /* Test 7: Both sensors fail simultaneously. */
    temperature_sensor_set_sample(85, false);
    speed_sensor_set_sample(60, false);

    check_result(!sensor_acquisition_read(&data));

    code = ecu_application_process_sensor_data(&data);

    /* Temperature failure is the primary returned diagnostic. */
    check_result(code == DIAG_TEMP_SENSOR_FAILURE);

    check_result(fault_manager_get(
        DIAG_TEMP_SENSOR_FAILURE, &record));
    check_result(record.occurrence_count == 2U);

    check_result(fault_manager_get(
        DIAG_SPEED_SENSOR_FAILURE, &record));
    check_result(record.occurrence_count == 2U);

    /* Test 8: Restore both sensors and recover. */
    temperature_sensor_set_sample(85, true);
    speed_sensor_set_sample(60, true);

    check_result(sensor_acquisition_read(&data));

    code = ecu_application_process_sensor_data(&data);
    arm_sensor_last_diagnostic = (uint32_t)code;

    check_result(code == DIAG_OK);
    check_result(ecu_state_get() == ECU_STATE_NORMAL);

    /* Recovery does not automatically clear stored faults. */
    check_result(fault_manager_get(
        DIAG_TEMP_SENSOR_FAILURE, &record));
    check_result(record.active);

    check_result(fault_manager_get(
        DIAG_SPEED_SENSOR_FAILURE, &record));
    check_result(record.active);

    /* Test 9: Explicitly clear both sensor faults. */
    check_result(ecu_application_clear_fault(
        DIAG_TEMP_SENSOR_FAILURE));

    check_result(ecu_application_clear_fault(
        DIAG_SPEED_SENSOR_FAILURE));

    check_result(fault_manager_get(
        DIAG_TEMP_SENSOR_FAILURE, &record));
    check_result(!record.active);

    check_result(fault_manager_get(
        DIAG_SPEED_SENSOR_FAILURE, &record));
    check_result(!record.active);

    /* Test 10: Verify diagnostic history. */
    check_result(fault_history_count() == 5U);

    check_result(fault_history_get(0U, &history_code));
    check_result(history_code == DIAG_TEMP_SENSOR_FAILURE);

    check_result(fault_history_get(1U, &history_code));
    check_result(history_code == DIAG_TEMP_HIGH);

    check_result(fault_history_get(2U, &history_code));
    check_result(history_code == DIAG_SPEED_SENSOR_FAILURE);

    check_result(fault_history_get(3U, &history_code));
    check_result(history_code == DIAG_TEMP_SENSOR_FAILURE);

    check_result(fault_history_get(4U, &history_code));
    check_result(history_code == DIAG_OK);
    /* Publish final results for GDB. */
    arm_sensor_final_state = (uint32_t)ecu_state_get();
    arm_sensor_history_count = fault_history_count();
    arm_sensor_event_count = fault_event_logger_count();

    arm_sensor_test_complete = 1U;

    for (;;) {
        __asm volatile ("nop");
    }
}
