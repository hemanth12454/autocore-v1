#include <stdio.h>
#include "ecu_lifecycle.h"

static unsigned int passed = 0U;
static unsigned int failed = 0U;

static void check(const char *name, bool condition)
{
    if (condition) {
        passed++;
        printf("[PASS] %s\n", name);
    } else {
        failed++;
        printf("[FAIL] %s\n", name);
    }
}

int main(void)
{
    ecu_lifecycle_init();
    check("Shutdown rejected from RESET",
          !ecu_lifecycle_request_shutdown());

    check("Shutdown completion rejected from RESET",
          !ecu_lifecycle_complete_shutdown());
    check("Initial state is RESET",
          ecu_lifecycle_get_state() == ECU_LIFECYCLE_RESET);

    check("Cannot start self-test before startup",
          !ecu_lifecycle_begin_self_test());

    check("Startup begins successfully",
          ecu_lifecycle_begin_startup());

    check("State becomes STARTUP",
          ecu_lifecycle_get_state() == ECU_LIFECYCLE_STARTUP);

    check("Repeated startup is rejected",
          !ecu_lifecycle_begin_startup());

    check("Self-test begins successfully",
          ecu_lifecycle_begin_self_test());

    check("State becomes SELF_TEST",
          ecu_lifecycle_get_state() == ECU_LIFECYCLE_SELF_TEST);

    check("Cannot become active before self-test completes",
          ecu_lifecycle_get_state() != ECU_LIFECYCLE_ACTIVE);

    check("Successful self-test completes",
          ecu_lifecycle_complete_self_test(true));
    check("Recovery rejected when lifecycle is ACTIVE",
          !ecu_lifecycle_begin_recovery(true, false));
    check("State becomes ACTIVE",
          ecu_lifecycle_get_state() == ECU_LIFECYCLE_ACTIVE);

    check("Cannot complete self-test twice",
          !ecu_lifecycle_complete_self_test(true));

    check("Shutdown request succeeds",
          ecu_lifecycle_request_shutdown());

    check("State becomes SHUTDOWN",
          ecu_lifecycle_get_state() == ECU_LIFECYCLE_SHUTDOWN);

    check("Repeated shutdown request is rejected",
          !ecu_lifecycle_request_shutdown());

    check("Shutdown completes",
          ecu_lifecycle_complete_shutdown());

    check("State becomes HALTED",
          ecu_lifecycle_get_state() == ECU_LIFECYCLE_HALTED);
    check("Shutdown rejected from HALTED",
          !ecu_lifecycle_request_shutdown());

    check("Shutdown completion rejected from HALTED",
          !ecu_lifecycle_complete_shutdown());
    check("Cannot restart after HALTED without reinitialization",
          !ecu_lifecycle_begin_startup());

    /* Verify failed startup self-test. */
    ecu_lifecycle_init();

    check("Lifecycle can be reinitialized",
          ecu_lifecycle_get_state() == ECU_LIFECYCLE_RESET);

    check("Second startup succeeds",
          ecu_lifecycle_begin_startup());

    check("Second self-test begins",
          ecu_lifecycle_begin_self_test());

    check("Failed self-test is recorded",
          ecu_lifecycle_complete_self_test(false));

    check("Failed self-test enters FAILED",
          ecu_lifecycle_get_state() == ECU_LIFECYCLE_FAILED);

    check("Failed startup cannot enter ACTIVE",
          ecu_lifecycle_get_state() != ECU_LIFECYCLE_ACTIVE);

    /* Recovery validation tests. */

    check("Recovery rejected when startup issue is unresolved",
          !ecu_lifecycle_begin_recovery(false, false));

    check("Recovery rejected when critical fault is active",
          !ecu_lifecycle_begin_recovery(true, true));

    check("Recovery starts when issue is resolved and no critical fault exists",
          ecu_lifecycle_begin_recovery(true, false));

    check("State becomes RECOVERY",
          ecu_lifecycle_get_state() == ECU_LIFECYCLE_RECOVERY);

    check("Successful recovery enters ACTIVE",
          ecu_lifecycle_complete_recovery(true));

    check("State becomes ACTIVE after recovery",
          ecu_lifecycle_get_state() == ECU_LIFECYCLE_ACTIVE);

    check("Recovery completion rejected outside RECOVERY",
          !ecu_lifecycle_complete_recovery(true));
    /* Verify failed recovery. */
    ecu_lifecycle_init();

    check("Reinitialize lifecycle for failed recovery",
          ecu_lifecycle_get_state() == ECU_LIFECYCLE_RESET);

    check("Startup begins for failed recovery test",
          ecu_lifecycle_begin_startup());

    check("Self-test begins for failed recovery test",
          ecu_lifecycle_begin_self_test());

    check("Failed self-test enters FAILED for recovery test",
          ecu_lifecycle_complete_self_test(false));

    check("Recovery begins for failed recovery test",
          ecu_lifecycle_begin_recovery(true, false));

    check("Failed recovery returns false",
          !ecu_lifecycle_complete_recovery(false));

    check("Failed recovery returns lifecycle to FAILED",
          ecu_lifecycle_get_state() == ECU_LIFECYCLE_FAILED);
    check("Failed startup can request shutdown",
          ecu_lifecycle_request_shutdown());

    check("Failed startup shutdown completes",
          ecu_lifecycle_complete_shutdown());

    printf("\n===== M9 LIFECYCLE TEST RESULTS =====\n");
    printf("Passed: %u\n", passed);
    printf("Failed: %u\n", failed);
    printf("Total:  %u\n", passed + failed);

    return failed == 0U ? 0 : 1;
}

