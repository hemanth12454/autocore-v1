#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "ecu_application.h"
#include "ecu_state.h"
#include "fault_manager.h"
#include "sensor_acquisition.h"
#include "temperature_sensor.h"
#include "speed_sensor.h"

static unsigned passed = 0U;
static unsigned failed = 0U;

static void check(const char *description, bool condition)
{
    if (condition) {
        printf("PASS: %s\n", description);
        passed++;
    } else {
        printf("FAIL: %s\n", description);
        failed++;
    }
}

static diagnostic_code_t inject_cycle(
    int32_t temperature,
    bool temperature_available,
    int32_t speed,
    bool speed_available)
{
    vehicle_sensor_data_t data = {0};

    temperature_sensor_set_sample(temperature, temperature_available);
    speed_sensor_set_sample(speed, speed_available);

    (void)sensor_acquisition_read(&data);

    return ecu_application_process_sensor_data(&data);
}

int main(void)
{
    fault_record_t temperature_fault;
    fault_record_t speed_fault;

    ecu_application_init();
    sensor_acquisition_init();

    /* Campaign 1: intermittent temperature sensor dropout. */
    check("Temperature dropout campaign starts normally",
          ecu_state_get() == ECU_STATE_INIT);

    check("Temperature dropout is detected",
          inject_cycle(85, false, 60, true) ==
              DIAG_TEMP_SENSOR_FAILURE);

    check("Temperature sensor recovery restores normal operation",
          inject_cycle(85, true, 60, true) == DIAG_OK &&
          ecu_state_get() == ECU_STATE_NORMAL);

    check("Second temperature dropout is detected",
          inject_cycle(85, false, 60, true) ==
              DIAG_TEMP_SENSOR_FAILURE);

    check("Second temperature recovery restores normal operation",
          inject_cycle(85, true, 60, true) == DIAG_OK &&
          ecu_state_get() == ECU_STATE_NORMAL);

    check("Third temperature dropout is detected",
          inject_cycle(85, false, 60, true) ==
              DIAG_TEMP_SENSOR_FAILURE);

    check("Temperature fault occurrence count records three injections",
          fault_manager_get(DIAG_TEMP_SENSOR_FAILURE,
                            &temperature_fault) &&
          temperature_fault.occurrence_count == 3U &&
          temperature_fault.active);

    /* Campaign 2: intermittent speed sensor dropout. */
    check("Speed dropout is detected",
          inject_cycle(85, true, 60, false) ==
              DIAG_SPEED_SENSOR_FAILURE);

    check("Speed sensor recovery restores normal operation",
          inject_cycle(85, true, 60, true) == DIAG_OK &&
          ecu_state_get() == ECU_STATE_NORMAL);

    check("Second speed dropout is detected",
          inject_cycle(85, true, 60, false) ==
              DIAG_SPEED_SENSOR_FAILURE);

    check("Second speed recovery restores normal operation",
          inject_cycle(85, true, 60, true) == DIAG_OK &&
          ecu_state_get() == ECU_STATE_NORMAL);

    check("Speed fault occurrence count records two injections",
          fault_manager_get(DIAG_SPEED_SENSOR_FAILURE, &speed_fault) &&
          speed_fault.occurrence_count == 2U &&
          speed_fault.active);

    /* Campaign 3: simultaneous sensor dropout. */
    check("Simultaneous sensor dropout is detected",
          inject_cycle(85, false, 60, false) ==
              DIAG_TEMP_SENSOR_FAILURE);

    check("Simultaneous dropout increments temperature fault count",
          fault_manager_get(DIAG_TEMP_SENSOR_FAILURE,
                            &temperature_fault) &&
          temperature_fault.occurrence_count == 4U);

    check("Simultaneous dropout increments speed fault count",
          fault_manager_get(DIAG_SPEED_SENSOR_FAILURE, &speed_fault) &&
          speed_fault.occurrence_count == 3U);

    check("Both sensors recover after simultaneous dropout",
          inject_cycle(85, true, 60, true) == DIAG_OK &&
          ecu_state_get() == ECU_STATE_NORMAL);

    check("Temperature fault remains latched after sensor recovery",
          fault_manager_get(DIAG_TEMP_SENSOR_FAILURE,
                            &temperature_fault) &&
          temperature_fault.active);

    check("Speed fault remains latched after sensor recovery",
          fault_manager_get(DIAG_SPEED_SENSOR_FAILURE, &speed_fault) &&
          speed_fault.active);

    check("Temperature fault can be explicitly cleared",
          ecu_application_clear_fault(DIAG_TEMP_SENSOR_FAILURE) &&
          fault_manager_get(DIAG_TEMP_SENSOR_FAILURE,
                            &temperature_fault) &&
          !temperature_fault.active);

    check("Speed fault can be explicitly cleared",
          ecu_application_clear_fault(DIAG_SPEED_SENSOR_FAILURE) &&
          fault_manager_get(DIAG_SPEED_SENSOR_FAILURE, &speed_fault) &&
          !speed_fault.active);

    printf("\nSensor fault-injection campaign: %u passed, %u failed\n",
           passed, failed);

    return failed == 0U ? 0 : 1;
}
