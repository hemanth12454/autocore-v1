#include <stdio.h>
#include <stdbool.h>

#include "system_health.h"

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
    system_health_report_t report;

    printf("\n===== SYSTEM HEALTH TESTS =====\n");

    system_health_init();

    /* Test 1: No registered modules. */
    report = system_health_evaluate(100U);

    check(report.registered_modules == 0U,
          "No modules registered initially");

    check(report.overall_status == SYSTEM_HEALTH_UNKNOWN,
          "Initial system health is UNKNOWN");

    /* Test 2: Register two modules. */
    check(system_health_register_module(
              WATCHDOG_MODULE_ECU, 100U, 1000U),
          "Register ECU module");

    check(system_health_register_module(
              WATCHDOG_MODULE_SENSOR, 200U, 1000U),
          "Register sensor module");

    report = system_health_evaluate(1050U);

    check(report.registered_modules == 2U,
          "Count two registered modules");

    check(report.healthy_modules == 2U,
          "Both modules are healthy");

    check(report.overall_status == SYSTEM_HEALTH_OK,
          "Overall health is OK");

    /* Test 3: One module times out. */
    report = system_health_evaluate(1100U);

    check(report.timed_out_modules == 1U,
          "Detect one timed-out module");

    check(report.healthy_modules == 1U,
          "One module remains healthy");

    check(report.overall_status == SYSTEM_HEALTH_DEGRADED,
          "Overall health becomes DEGRADED");

    /* Test 4: Both modules time out. */
    report = system_health_evaluate(1200U);

    check(report.timed_out_modules == 2U,
          "Detect both timed-out modules");

    check(report.overall_status == SYSTEM_HEALTH_CRITICAL,
          "Overall health becomes CRITICAL");

    /* Test 5: Heartbeat restores one module. */
    check(system_health_heartbeat(
              WATCHDOG_MODULE_ECU, 1210U),
          "Accept ECU heartbeat");

    report = system_health_evaluate(1210U);

    check(report.healthy_modules == 1U,
          "One module recovers");

    check(report.overall_status == SYSTEM_HEALTH_DEGRADED,
          "Health returns to DEGRADED");
    /* Test 6: Invalid module registration. */
    check(!system_health_register_module(
              WATCHDOG_MODULE_LOGGER, 0U, 1300U),
          "Reject module registration with zero timeout");

    check(!system_health_register_module(
              (watchdog_module_id_t)WATCHDOG_MAX_MODULES,
              100U, 1300U),
          "Reject registration with invalid module ID");

    /* Test 7: Invalid heartbeat requests. */
    check(!system_health_heartbeat(
              WATCHDOG_MODULE_LOGGER, 1300U),
          "Reject heartbeat from unregistered module");

    check(!system_health_heartbeat(
              (watchdog_module_id_t)WATCHDOG_MAX_MODULES,
              1300U),
          "Reject heartbeat with invalid module ID");
    /* Final result. */
    printf("\n===== TEST SUMMARY =====\n");
    printf("Passed: %u\n", passed);
    printf("Failed: %u\n", failed);
    printf("Total : %u\n", passed + failed);

    if (failed == 0U) {
        printf("RESULT: ALL SYSTEM HEALTH TESTS PASSED\n");
        return 0;
    }

    printf("RESULT: SYSTEM HEALTH TEST FAILURES DETECTED\n");
    return 1;
}
