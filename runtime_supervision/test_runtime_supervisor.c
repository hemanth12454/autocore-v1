
#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>

#include "runtime_supervisor.h"
#include "runtime_supervisor_config.h"

#include "../ecu_application.h"
#include "../fault_manager.h"

static uint32_t tests_run = 0U;
static uint32_t tests_passed = 0U;
static uint32_t tests_failed = 0U;

#define TEST(name, condition) do {                 \
    tests_run++;                                   \
    if (condition) {                               \
        tests_passed++;                            \
        printf("[PASS] %s\n", name);               \
    } else {                                       \
        tests_failed++;                            \
        printf("[FAIL] %s\n", name);               \
    }                                              \
} while (0)

int main(void)
{
    runtime_supervisor_config_t config = {
        50U,
        100U,
        100U
    };

    runtime_supervisor_config_t invalid_config = {
        50U,
        0U,
        100U
    };

    system_health_report_t report;
    fault_record_t fault;

    printf("\n===== AUTOCORE M10 RUNTIME SUPERVISOR TESTS =====\n");

    /* Initialize the ECU application separately. */
    ecu_application_init();
    /* Test: Evaluation before initialization. */
    report = runtime_supervisor_evaluate(0U);

    TEST("Uninitialized evaluation returns zero registered modules",
         report.registered_modules == 0U);

    TEST("Uninitialized evaluation returns UNKNOWN health",
         report.overall_status == SYSTEM_HEALTH_UNKNOWN);

    /* Test 1: Initialization validation. */
    TEST("Reject heartbeat before initialization",
         !runtime_supervisor_report_heartbeat(
             WATCHDOG_MODULE_ECU, 0U));

    TEST("Reject NULL configuration",
         !runtime_supervisor_init(NULL, 0U));
    TEST("Reject zero ECU timeout",
         !runtime_supervisor_init(
             &(runtime_supervisor_config_t){0U, 100U, 100U}, 0U));

    TEST("Reject zero communication timeout",
         !runtime_supervisor_init(
             &(runtime_supervisor_config_t){50U, 100U, 0U}, 0U));

    TEST("Reject zero timeout configuration",
         !runtime_supervisor_init(&invalid_config, 0U));

    /* Test 2: Valid initialization. */
    TEST("Accept valid supervisor initialization",
         runtime_supervisor_init(&config, 0U));

    TEST("Reject second initialization",
         !runtime_supervisor_init(&config, 10U));

    /* Test 3: Initial health. */
    report = runtime_supervisor_evaluate(0U);

    TEST("Register three monitored modules",
         report.registered_modules == 3U);

    TEST("All modules initially healthy",
         report.healthy_modules == 3U &&
         report.timed_out_modules == 0U);

    TEST("Initial system health is OK",
         report.overall_status == SYSTEM_HEALTH_OK);

    /* Test 4: Module validation and heartbeats. */
    TEST("Accept ECU heartbeat",
         runtime_supervisor_report_heartbeat(
             WATCHDOG_MODULE_ECU, 10U));

    TEST("Accept sensor heartbeat",
         runtime_supervisor_report_heartbeat(
             WATCHDOG_MODULE_SENSOR, 10U));

    TEST("Accept communication heartbeat",
         runtime_supervisor_report_heartbeat(
             WATCHDOG_MODULE_COMMUNICATION, 10U));

    TEST("Reject unsupported module ID",
         !runtime_supervisor_report_heartbeat(
             (watchdog_module_id_t)5, 10U));

    /* Test 5: Normal operation before timeout. */
    report = runtime_supervisor_evaluate(59U);

    TEST("All modules healthy before timeout",
         report.healthy_modules == 3U &&
         report.timed_out_modules == 0U);

    /* Test 6: ECU watchdog timeout. */
    report = runtime_supervisor_evaluate(60U);

    TEST("Detect ECU watchdog timeout",
         report.timed_out_modules == 1U);

    TEST("Other two modules remain healthy",
         report.healthy_modules == 2U);

    TEST("System health becomes DEGRADED",
         report.overall_status == SYSTEM_HEALTH_DEGRADED);

    TEST("ECU transitions to SAFE mode",
         ecu_application_get_mode() == ECU_MODE_SAFE);

    TEST("Watchdog fault is active and critical",
         fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
         fault.active &&
         fault.severity == FAULT_SEVERITY_CRITICAL);

    TEST("First watchdog occurrence is recorded",
         fault.occurrence_count == 1U);

    /* Test 7: Repeated evaluation and duplicate prevention. */
    (void)runtime_supervisor_evaluate(70U);

    TEST("Repeated timeout does not duplicate fault",
         fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
         fault.occurrence_count == 1U);

    /* Test 8: Rejected initialization must not reset monitoring. */
    TEST("Second initialization does not reset ECU mode",
         ecu_application_get_mode() == ECU_MODE_SAFE);

    report = runtime_supervisor_evaluate(71U);

    TEST("Watchdog timeout remains detectable",
         report.timed_out_modules == 1U);

    /* Test 9: Heartbeat restores health, not ECU fault state. */
    TEST("Accept ECU heartbeat after timeout",
         runtime_supervisor_report_heartbeat(
             WATCHDOG_MODULE_ECU, 72U));

    report = runtime_supervisor_evaluate(72U);

    TEST("All modules return to healthy status",
         report.healthy_modules == 3U &&
         report.timed_out_modules == 0U);

    TEST("System health returns to OK",
         report.overall_status == SYSTEM_HEALTH_OK);

    TEST("Watchdog fault remains active",
         fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
         fault.active);

    TEST("ECU remains in SAFE mode",
         ecu_application_get_mode() == ECU_MODE_SAFE);

    /* Test 10: Explicit fault clear and recovery. */
    TEST("Explicit watchdog fault clear succeeds",
         ecu_application_clear_fault(DIAG_WATCHDOG_TIMEOUT));

    TEST("Recovery succeeds after fault clear",
         ecu_application_request_recovery());

    TEST("ECU enters RECOVERY mode",
         ecu_application_get_mode() == ECU_MODE_RECOVERY);

    TEST("Fault history is preserved",
         fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
         !fault.active &&
         fault.occurrence_count == 1U);

    /* Final result. */
    printf("\n===== M10 TEST SUMMARY =====\n");
    printf("Tests run: %u\n", tests_run);
    printf("Passed:    %u\n", tests_passed);
    printf("Failed:    %u\n", tests_failed);

    if (tests_failed == 0U) {
        printf("RESULT: ALL M10 TESTS PASSED\n");
        return 0;
    }

    printf("RESULT: M10 TEST FAILURES DETECTED\n");
    return 1;
}
