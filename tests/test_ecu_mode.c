#include <stdio.h>
#include "ecu_mode.h"

static int passed = 0;
static int failed = 0;

static void check(const char *name, int condition)
{
    if (condition) {
        printf("[PASS] %s\n", name);
        passed++;
    } else {
        printf("[FAIL] %s\n", name);
        failed++;
    }
}

int main(void)
{
    ecu_mode_init();
    check("Initial mode is NORMAL",
          ecu_mode_get() == ECU_MODE_NORMAL);

    check("Recovery rejected from NORMAL mode",
          !ecu_mode_request_recovery(false));

    ecu_mode_update(DIAG_TEMP_HIGH);
    check("Temperature warning enters DEGRADED",
          ecu_mode_get() == ECU_MODE_DEGRADED);

    ecu_mode_update(DIAG_OK);
    check("Healthy diagnostic restores NORMAL from DEGRADED",
          ecu_mode_get() == ECU_MODE_NORMAL);

    ecu_mode_update(DIAG_TEMP_INVALID);
    check("Critical diagnostic enters SAFE",
          ecu_mode_get() == ECU_MODE_SAFE);

    ecu_mode_update(DIAG_OK);
    check("SAFE cannot exit through normal diagnostic alone",
          ecu_mode_get() == ECU_MODE_SAFE);

    ecu_mode_update(DIAG_TEMP_HIGH);
    check("SAFE remains SAFE when warning diagnostic occurs",
          ecu_mode_get() == ECU_MODE_SAFE);

    check("Recovery rejected while critical fault is active",
          !ecu_mode_request_recovery(true));

    check("Recovery accepted when critical faults are cleared",
          ecu_mode_request_recovery(false));

    check("Recovery request enters RECOVERY",
          ecu_mode_get() == ECU_MODE_RECOVERY);

    ecu_mode_update(DIAG_OK);
    check("Successful recovery returns to NORMAL",
          ecu_mode_get() == ECU_MODE_NORMAL);

    ecu_mode_request_shutdown();
    check("Shutdown request enters SHUTDOWN",
          ecu_mode_get() == ECU_MODE_SHUTDOWN);

    ecu_mode_update(DIAG_OK);
    check("SHUTDOWN remains latched",
          ecu_mode_get() == ECU_MODE_SHUTDOWN);

    check("Recovery rejected after shutdown",
          !ecu_mode_request_recovery(false));

    printf("\n============================\n");
    printf("Tests passed: %d\n", passed);
    printf("Tests failed: %d\n", failed);
    printf("============================\n");

    return failed == 0 ? 0 : 1;
}
