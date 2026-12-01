#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "ecu_application.h"
#include "ecu_state.h"
#include "fault_history.h"
#include "fault_manager.h"
#include "fault_event_logger.h"
#include "sensor_acquisition.h"
#include "temperature_sensor.h"
#include "speed_sensor.h"

static uint32_t passed = 0U;
static uint32_t failed = 0U;

static void check(bool condition, const char *description)
{
    if (condition) {
        printf("PASS: %s\n", description);
        passed++;
    } else {
        printf("FAIL: %s\n", description);
        failed++;
    }
}

int main(void)
{
    vehicle_sensor_data_t data = {0};
    fault_record_t record;
    diagnostic_code_t history_code;

    /* Initialize the complete sensor and ECU application. */
    ecu_application_init();
    sensor_acquisition_init();

    check(ecu_state_get() == ECU_STATE_INIT,
          "ECU initializes correctly");

    /* Test 1: Both sensors available. */
    temperature_sensor_set_sample(85, true);
    speed_sensor_set_sample(60, true);

    check(sensor_acquisition_read(&data) &&
          ecu_application_process_sensor_data(&data) == DIAG_OK &&
          ecu_state_get() == ECU_STATE_NORMAL,
          "Available sensors produce normal ECU operation");

    /* Test 2: Temperature sensor unavailable. */
    temperature_sensor_set_sample(85, false);
    speed_sensor_set_sample(60, true);

    check(!sensor_acquisition_read(&data) &&
          ecu_application_process_sensor_data(&data) ==
              DIAG_TEMP_SENSOR_FAILURE &&
          ecu_state_get() == ECU_STATE_FAULT,
          "Temperature sensor failure produces ECU fault");

    check(fault_manager_get(DIAG_TEMP_SENSOR_FAILURE, &record) &&
          record.active &&
          record.severity == FAULT_SEVERITY_CRITICAL &&
          record.occurrence_count == 1U,
          "Temperature sensor failure is recorded as critical");

    /* Test 3: Speed sensor unavailable. */
    temperature_sensor_set_sample(85, true);
    speed_sensor_set_sample(60, false);

    check(!sensor_acquisition_read(&data) &&
          ecu_application_process_sensor_data(&data) ==
              DIAG_SPEED_SENSOR_FAILURE &&
          ecu_state_get() == ECU_STATE_FAULT,
          "Speed sensor failure produces ECU fault");

    check(fault_manager_get(DIAG_SPEED_SENSOR_FAILURE, &record) &&
          record.active &&
          record.severity == FAULT_SEVERITY_CRITICAL &&
          record.occurrence_count == 1U,
          "Speed sensor failure is recorded as critical");

    /* Test 4: Both sensors unavailable. */
    temperature_sensor_set_sample(85, false);
    speed_sensor_set_sample(60, false);

    check(!sensor_acquisition_read(&data) &&
          ecu_application_process_sensor_data(&data) ==
              DIAG_TEMP_SENSOR_FAILURE,
          "Simultaneous sensor failure returns temperature failure");

    check(fault_manager_get(DIAG_TEMP_SENSOR_FAILURE, &record) &&
          record.occurrence_count == 2U &&
          record.active,
          "Temperature failure count increments");

    check(fault_manager_get(DIAG_SPEED_SENSOR_FAILURE, &record) &&
          record.occurrence_count == 2U &&
          record.active,
          "Speed failure is also recorded");

    /* Test 5: Sensor recovery. */
    temperature_sensor_set_sample(85, true);
    speed_sensor_set_sample(60, true);

    check(sensor_acquisition_read(&data) &&
          ecu_application_process_sensor_data(&data) == DIAG_OK &&
          ecu_state_get() == ECU_STATE_NORMAL,
          "Sensor recovery restores normal ECU state");

    check(fault_manager_get(DIAG_TEMP_SENSOR_FAILURE, &record) &&
          record.active,
          "Previous temperature fault remains active until cleared");

    check(fault_manager_get(DIAG_SPEED_SENSOR_FAILURE, &record) &&
          record.active,
          "Previous speed fault remains active until cleared");

    /* Test 6: Explicit fault clearing. */
    check(ecu_application_clear_fault(DIAG_TEMP_SENSOR_FAILURE) &&
          fault_manager_get(DIAG_TEMP_SENSOR_FAILURE, &record) &&
          !record.active,
          "Temperature sensor fault can be cleared");

    check(ecu_application_clear_fault(DIAG_SPEED_SENSOR_FAILURE) &&
          fault_manager_get(DIAG_SPEED_SENSOR_FAILURE, &record) &&
          !record.active,
          "Speed sensor fault can be cleared");

    /* Verify diagnostic history. */
    check(fault_history_count() == 5U,
          "Five acquisition cycles are recorded");

    check(fault_history_get(0U, &history_code) &&
          history_code == DIAG_OK,
          "History records normal operation");

    check(fault_history_get(1U, &history_code) &&
          history_code == DIAG_TEMP_SENSOR_FAILURE,
          "History records temperature sensor failure");

    check(fault_history_get(2U, &history_code) &&
          history_code == DIAG_SPEED_SENSOR_FAILURE,
          "History records speed sensor failure");

    check(fault_history_get(3U, &history_code) &&
          history_code == DIAG_TEMP_SENSOR_FAILURE,
          "History records simultaneous failure");

    check(fault_history_get(4U, &history_code) &&
          history_code == DIAG_OK,
          "History records sensor recovery");
    /* Test 7: NULL sensor-data pointer. */
    check(ecu_application_process_sensor_data(NULL) ==
              DIAG_TEMP_SENSOR_FAILURE,
          "NULL sensor data produces temperature sensor failure");

    check(ecu_state_get() == ECU_STATE_FAULT,
          "NULL sensor data places ECU in fault state");

    check(fault_manager_get(DIAG_TEMP_SENSOR_FAILURE, &record) &&
          record.active &&
          record.severity == FAULT_SEVERITY_CRITICAL,
          "NULL sensor data records a critical fault");
    printf("\nSensor application results: "
           "%u passed, %u failed\n",
           passed, failed);

    return (failed == 0U) ? 0 : 1;
}
