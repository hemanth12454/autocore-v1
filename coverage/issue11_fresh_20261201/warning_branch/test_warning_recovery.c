#include <stdio.h>
#include "ecu_application.h"
#include "fault_manager.h"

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
    fault_record_t warning_record;

    ecu_application_init();

    check("Application initializes in NORMAL mode",
          ecu_application_get_mode() == ECU_MODE_NORMAL);

    check("First high-temperature sample is diagnosed",
          ecu_application_process(100, 50) == DIAG_TEMP_HIGH);

    check("Second high-temperature sample is diagnosed",
          ecu_application_process(100, 50) == DIAG_TEMP_HIGH);

    check("Third high-temperature sample is diagnosed",
          ecu_application_process(100, 50) == DIAG_TEMP_HIGH);

    check("Temperature warning record can be retrieved",
          fault_manager_get(DIAG_TEMP_HIGH, &warning_record));

    check("Temperature warning is active",
          warning_record.active);

    check("Active temperature fault has WARNING severity",
          warning_record.severity == FAULT_SEVERITY_WARNING);

    check("Warning occurrence count is one",
          warning_record.occurrence_count == 1U);

    check("Recovery is accepted with active warning only",
          ecu_application_request_recovery());

    check("Application enters RECOVERY mode",
          ecu_application_get_mode() == ECU_MODE_RECOVERY);

    printf("\nWarning recovery branch test: %d passed, %d failed\n",
           passed, failed);

    return failed == 0 ? 0 : 1;
}
