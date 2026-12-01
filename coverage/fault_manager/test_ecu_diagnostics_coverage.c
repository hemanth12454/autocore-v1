#include <stdio.h>
#include "ecu_diagnostics.h"

static int passed = 0;
static int failed = 0;

static void check(int condition, const char *name)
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
    /* Normal operation */
    check(diagnose_vehicle(25, 60) == DIAG_OK,
          "Normal operating conditions");

    /* Temperature boundaries */
    check(diagnose_vehicle(-40, 60) == DIAG_OK,
          "Minimum valid temperature");

    check(diagnose_vehicle(-41, 60) == DIAG_TEMP_INVALID,
          "Temperature below valid range");

    check(diagnose_vehicle(150, 60) == DIAG_TEMP_HIGH,
      "Maximum valid temperature");

    check(diagnose_vehicle(151, 60) == DIAG_TEMP_INVALID,
          "Temperature above valid range");

    /* Speed boundaries */
    check(diagnose_vehicle(25, 0) == DIAG_OK,
          "Minimum valid speed");

    check(diagnose_vehicle(25, -1) == DIAG_SPEED_INVALID,
          "Negative speed");

    
check(diagnose_vehicle(25, 300) == DIAG_SPEED_HIGH,
      "Maximum valid speed");

    check(diagnose_vehicle(25, 301) == DIAG_SPEED_INVALID,
          "Speed above valid range");

    /* Warning thresholds */
    check(diagnose_vehicle(99, 60) == DIAG_OK,
          "Temperature below warning threshold");

    check(diagnose_vehicle(100, 60) == DIAG_TEMP_HIGH,
          "Temperature at warning threshold");

    check(diagnose_vehicle(25, 120) == DIAG_OK,
          "Speed at warning threshold");

    check(diagnose_vehicle(25, 121) == DIAG_SPEED_HIGH,
          "Speed above warning threshold");

    /* Diagnostic messages */
    for (int code = DIAG_OK;
         code <= DIAG_WATCHDOG_TIMEOUT;
         code++) {
        check(diagnostic_message((diagnostic_code_t)code) != NULL,
              "Diagnostic message exists");
    }

    check(diagnostic_message((diagnostic_code_t)99) != NULL,
          "Unknown diagnostic code message");

    printf("\nDiagnostic results: %d passed, %d failed\n",
           passed, failed);

    return failed == 0 ? 0 : 1;
}
