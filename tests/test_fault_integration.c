
#include <stdio.h>
#include "ecu_diagnostics.h"
#include "ecu_state.h"
#include "fault_history.h"
#include "fault_manager.h"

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
    diagnostic_code_t code;
    fault_record_t record;

    fault_history_init();
    ecu_state_init();
    fault_manager_init();

    /* Normal operation */
    code = ecu_state_update(85, 60);
    fault_history_record(code);
    check(code == DIAG_OK, "Initial normal operation");

    /* High temperature */
    code = ecu_state_update(105, 60);
    fault_history_record(code);
    check(fault_manager_report(code), "Report temperature warning");

    /* High speed */
    code = ecu_state_update(85, 130);
    fault_history_record(code);
    check(fault_manager_report(code), "Report speed warning");

    /* Invalid temperature */
    code = ecu_state_update(200, 60);
    fault_history_record(code);
    check(fault_manager_report(code), "Report invalid temperature");

    /* Verify recorded fault data */
    check(fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          record.severity == FAULT_SEVERITY_WARNING &&
          record.occurrence_count == 1U &&
          record.active,
          "Temperature warning recorded correctly");

    check(fault_manager_get(DIAG_SPEED_HIGH, &record) &&
          record.severity == FAULT_SEVERITY_WARNING &&
          record.occurrence_count == 1U &&
          record.active,
          "Speed warning recorded correctly");

    check(fault_manager_get(DIAG_TEMP_INVALID, &record) &&
          record.severity == FAULT_SEVERITY_CRITICAL &&
          record.occurrence_count == 1U &&
          record.active,
          "Critical temperature fault recorded correctly");

    /* Return to normal and clear previous faults */
    code = ecu_state_update(85, 60);
    fault_history_record(code);
    check(code == DIAG_OK, "Recovery to normal operation");

    if (code == DIAG_OK) {
        (void)fault_manager_clear(DIAG_TEMP_HIGH);
        (void)fault_manager_clear(DIAG_SPEED_HIGH);
        (void)fault_manager_clear(DIAG_TEMP_INVALID);
        (void)fault_manager_clear(DIAG_SPEED_INVALID);
    }

    check(fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          !record.active && record.occurrence_count == 1U,
          "Temperature warning cleared; count preserved");

    check(fault_manager_get(DIAG_SPEED_HIGH, &record) &&
          !record.active && record.occurrence_count == 1U,
          "Speed warning cleared; count preserved");

    check(fault_manager_get(DIAG_TEMP_INVALID, &record) &&
          !record.active && record.occurrence_count == 1U,
          "Critical fault cleared; count preserved");

    check(fault_history_count() == 5U,
          "All five diagnostic events retained");

    printf("\nFault integration results: %d passed, %d failed\n",
           passed, failed);

    return failed == 0 ? 0 : 1;
}
