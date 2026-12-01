#include <stdio.h>
#include <stdbool.h>

#include "ecu_lifecycle.h"
#include "ecu_shutdown.h"

static unsigned int passed = 0U;
static unsigned int failed = 0U;

static void check(bool condition, const char *description)
{
    if (condition) {
        printf("[PASS] %s\n", description);
        passed++;
    } else {
        printf("[FAIL] %s\n", description);
        failed++;
    }
}

int main(void)
{
    printf("===== M9 ECU SHUTDOWN TESTS =====\n\n");

    /* Test shutdown from ACTIVE. */
    ecu_lifecycle_init();

    check(ecu_lifecycle_begin_startup(),
          "Startup begins");

    check(ecu_lifecycle_begin_self_test(),
          "Self-test begins");

    check(ecu_lifecycle_complete_self_test(true),
          "Self-test succeeds");

    check(ecu_shutdown_request(),
          "Shutdown request accepted from ACTIVE");

    check(ecu_lifecycle_get_state() == ECU_LIFECYCLE_SHUTDOWN,
          "Lifecycle enters SHUTDOWN");

    check(!ecu_shutdown_request(),
          "Repeated shutdown request rejected");

    check(ecu_shutdown_complete(),
          "Shutdown completes");

    check(ecu_lifecycle_get_state() == ECU_LIFECYCLE_HALTED,
          "Lifecycle enters HALTED");

    check(!ecu_shutdown_complete(),
          "Repeated shutdown completion rejected");

    check(!ecu_lifecycle_begin_startup(),
          "Restart rejected after HALTED");

    /* Test shutdown from FAILED. */
    ecu_lifecycle_init();

    check(ecu_lifecycle_begin_startup(),
          "Second startup begins");

    check(ecu_lifecycle_begin_self_test(),
          "Second self-test begins");

    check(ecu_lifecycle_complete_self_test(false),
          "Failed self-test is recorded");

    check(ecu_lifecycle_get_state() == ECU_LIFECYCLE_FAILED,
          "Lifecycle enters FAILED");

    check(ecu_shutdown_request(),
          "Shutdown accepted from FAILED");

    check(ecu_shutdown_complete(),
          "Shutdown from FAILED completes");

    check(ecu_lifecycle_get_state() == ECU_LIFECYCLE_HALTED,
          "Failed startup reaches HALTED");

    /* Test shutdown rejection from RESET. */
    ecu_lifecycle_init();

    check(!ecu_shutdown_request(),
          "Shutdown rejected from RESET");

    check(ecu_lifecycle_get_state() == ECU_LIFECYCLE_RESET,
          "Rejected request preserves RESET");

    printf("\n===== M9 SHUTDOWN TEST RESULTS =====\n");
    printf("Passed: %u\n", passed);
    printf("Failed: %u\n", failed);
    printf("Total:  %u\n", passed + failed);

    return failed == 0U ? 0 : 1;
}
