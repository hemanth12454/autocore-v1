#include <stdio.h>
#include "ecu_application.h"

static int passed = 0;
static int failed = 0;

static void check(const char *name, int condition)
{
    if (condition) {
        printf("PASS: %s\n", name);
        passed++;
    } else {
        printf("FAIL: %s\n", name);
        failed++;
    }
}

int main(void)
{
    /* Test application-level mode interface. */
    ecu_application_init();

    check("Initial application mode is NORMAL",
          ecu_application_get_mode() == ECU_MODE_NORMAL);

    /* A critical diagnostic must block recovery. */
    check("Invalid temperature generates critical diagnostic",
          ecu_application_process(-41, 50) == DIAG_TEMP_INVALID);

    check("Critical fault enters SAFE mode",
          ecu_application_get_mode() == ECU_MODE_SAFE);

    check("Recovery rejected while critical fault is active",
          !ecu_application_request_recovery());

    /* Clear the critical fault and retry recovery. */
    check("Critical temperature fault can be cleared",
          ecu_application_clear_fault(DIAG_TEMP_INVALID));

    check("Recovery accepted after critical fault is cleared",
          ecu_application_request_recovery());

    check("Application reports RECOVERY mode",
          ecu_application_get_mode() == ECU_MODE_RECOVERY);

    check("Healthy diagnostic restores NORMAL mode",
          ecu_application_process(25, 50) == DIAG_OK &&
          ecu_application_get_mode() == ECU_MODE_NORMAL);

    /* A warning is not a critical fault. */
    check("High temperature produces warning",
          ecu_application_process(100, 50) == DIAG_TEMP_HIGH);

    check("Warning enters DEGRADED mode",
          ecu_application_get_mode() == ECU_MODE_DEGRADED);

    check("Recovery accepted when only warning fault is active",
          ecu_application_request_recovery());

    check("Recovery mode reported after warning-only recovery",
          ecu_application_get_mode() == ECU_MODE_RECOVERY);

    /* Test the NULL sensor-data path. */
    ecu_application_init();

    check("NULL sensor data returns temperature sensor failure",
          ecu_application_process_sensor_data(NULL) ==
          DIAG_TEMP_SENSOR_FAILURE);

    check("NULL sensor data enters SAFE mode",
          ecu_application_get_mode() == ECU_MODE_SAFE);

    check("Recovery rejected while NULL-data critical fault is active",
          !ecu_application_request_recovery());

    check("NULL-data sensor fault can be cleared",
          ecu_application_clear_fault(DIAG_TEMP_SENSOR_FAILURE));

    check("Recovery accepted after NULL-data fault is cleared",
          ecu_application_request_recovery());

    /* Test application-level shutdown interface. */
    ecu_application_request_shutdown();

    check("Application shutdown enters SHUTDOWN mode",
          ecu_application_get_mode() == ECU_MODE_SHUTDOWN);

    check("Recovery rejected after application shutdown",
          !ecu_application_request_recovery());

    printf("\nApplication mode coverage results: %d passed, %d failed\n",
           passed, failed);

    return failed == 0 ? 0 : 1;
}
