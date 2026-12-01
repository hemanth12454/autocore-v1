#include <stdio.h>
#include "ecu_diagnostics.h"

static unsigned passed = 0U;
static unsigned failed = 0U;

static void check(const char *description, diagnostic_code_t actual,
                  diagnostic_code_t expected)
{
    if (actual == expected) {
        printf("PASS: %s\n", description);
        passed++;
    } else {
        printf("FAIL: %s (expected %d, received %d)\n",
               description, (int)expected, (int)actual);
        failed++;
    }
}

int main(void)
{
    /* Temperature lower validity boundary. */
    check("Temperature below minimum (-41 C)",
          diagnose_vehicle(-41, 50), DIAG_TEMP_INVALID);
    check("Temperature at minimum (-40 C)",
          diagnose_vehicle(-40, 50), DIAG_OK);
    check("Temperature above minimum (-39 C)",
          diagnose_vehicle(-39, 50), DIAG_OK);

    /* Temperature warning boundary. */
    check("Temperature below warning threshold (99 C)",
          diagnose_vehicle(99, 50), DIAG_OK);
    check("Temperature at warning threshold (100 C)",
          diagnose_vehicle(100, 50), DIAG_TEMP_HIGH);
    check("Temperature above warning threshold (101 C)",
          diagnose_vehicle(101, 50), DIAG_TEMP_HIGH);

    /* Temperature upper validity boundary. */
    check("Temperature at maximum (150 C)",
          diagnose_vehicle(150, 50), DIAG_TEMP_HIGH);
    check("Temperature above maximum (151 C)",
          diagnose_vehicle(151, 50), DIAG_TEMP_INVALID);

    /* Speed lower validity boundary. */
    check("Speed below minimum (-1 km/h)",
          diagnose_vehicle(25, -1), DIAG_SPEED_INVALID);
    check("Speed at minimum (0 km/h)",
          diagnose_vehicle(25, 0), DIAG_OK);
    check("Speed above minimum (1 km/h)",
          diagnose_vehicle(25, 1), DIAG_OK);

    /* Speed warning boundary. */
    check("Speed at warning threshold (120 km/h)",
          diagnose_vehicle(25, 120), DIAG_OK);
    check("Speed above warning threshold (121 km/h)",
          diagnose_vehicle(25, 121), DIAG_SPEED_HIGH);

    /* Speed upper validity boundary. */
    check("Speed at maximum (300 km/h)",
          diagnose_vehicle(25, 300), DIAG_SPEED_HIGH);
    check("Speed above maximum (301 km/h)",
          diagnose_vehicle(25, 301), DIAG_SPEED_INVALID);

    /* Diagnostic precedence when both inputs are invalid. */
    check("Temperature invalidity takes precedence over speed invalidity",
          diagnose_vehicle(-41, -1), DIAG_TEMP_INVALID);

    printf("\nDiagnostic boundary tests: %u passed, %u failed\n",
           passed, failed);

    return failed == 0U ? 0 : 1;
}
