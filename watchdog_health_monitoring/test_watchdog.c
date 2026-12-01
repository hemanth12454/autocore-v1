#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "watchdog.h"

static uint32_t passed = 0U;
static uint32_t failed = 0U;

static void check(bool condition, const char *description)
{
    if (condition) {
        passed++;
        printf("[PASS] %s\n", description);
    } else {
        failed++;
        printf("[FAIL] %s\n", description);
    }
}

int main(void)
{
    watchdog_init();

    printf("\n===== AUTOCORE MILESTONE 8 WATCHDOG TESTS =====\n");

    /* Test 1: Registration */
    check(
        watchdog_register(WATCHDOG_MODULE_ECU, 100U, 1000U),
        "Register ECU watchdog"
    );

    check(
        watchdog_is_healthy(WATCHDOG_MODULE_ECU),
        "Registered ECU starts healthy"
    );

    /* Test 2: Heartbeat before timeout */
    watchdog_check(1050U);

    check(
        watchdog_is_healthy(WATCHDOG_MODULE_ECU),
        "ECU remains healthy before timeout"
    );

    check(
        watchdog_heartbeat(WATCHDOG_MODULE_ECU, 1080U),
        "Accept valid ECU heartbeat"
    );

    /* Test 3: Timeout detection */
    watchdog_check(1180U);

    check(
        watchdog_get_status(WATCHDOG_MODULE_ECU) ==
        WATCHDOG_STATUS_TIMEOUT,
        "Detect ECU heartbeat timeout"
    );

    /* Test 4: Recovery after heartbeat */
    check(
        watchdog_heartbeat(WATCHDOG_MODULE_ECU, 1190U),
        "Accept heartbeat after timeout"
    );

    check(
        watchdog_is_healthy(WATCHDOG_MODULE_ECU),
        "Restore ECU health after heartbeat"
    );

    watchdog_check(1289U);

    check(
        watchdog_is_healthy(WATCHDOG_MODULE_ECU),
        "Remain healthy immediately before next timeout"
    );

    watchdog_check(1290U);

    check(
        watchdog_get_status(WATCHDOG_MODULE_ECU) ==
        WATCHDOG_STATUS_TIMEOUT,
        "Detect timeout at exact threshold"
    );

    /* Test 5: Invalid and unregistered modules */
    check(
        !watchdog_register(WATCHDOG_MODULE_SENSOR, 0U, 100U),
        "Reject zero timeout"
    );

    check(
        !watchdog_heartbeat(WATCHDOG_MODULE_SENSOR, 100U),
        "Reject heartbeat from unregistered module"
    );
check(
    !watchdog_heartbeat((watchdog_module_id_t)99, 100U),
    "Reject heartbeat with invalid module ID"
);

    check(
        !watchdog_register((watchdog_module_id_t)99, 100U, 100U),
        "Reject invalid module ID"
    );

    check(
        watchdog_get_status((watchdog_module_id_t)99) ==
        WATCHDOG_STATUS_UNREGISTERED,
        "Return unregistered status for invalid module"
    );

    /* Test 6: 32-bit timer rollover */
    check(
        watchdog_register(
            WATCHDOG_MODULE_SENSOR,
            20U,
            UINT32_MAX - 9U
        ),
        "Register sensor watchdog near timer rollover"
    );

    watchdog_check(5U);

    check(
        watchdog_is_healthy(WATCHDOG_MODULE_SENSOR),
        "Remain healthy across timer rollover"
    );

    watchdog_check(10U);

    check(
        watchdog_get_status(WATCHDOG_MODULE_SENSOR) ==
        WATCHDOG_STATUS_TIMEOUT,
        "Detect timeout across timer rollover"
    );

    /* Final result */
    printf("\n===== TEST SUMMARY =====\n");
    printf("Passed: %u\n", passed);
    printf("Failed: %u\n", failed);
    printf("Total : %u\n", passed + failed);

    if (failed == 0U) {
        printf("RESULT: ALL WATCHDOG TESTS PASSED\n");
        return 0;
    }

    printf("RESULT: WATCHDOG TEST FAILURES DETECTED\n");
    return 1;
}
