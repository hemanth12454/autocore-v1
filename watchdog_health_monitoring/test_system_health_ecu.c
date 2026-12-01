#include <stdio.h>
#include <stdbool.h>

#include "system_health_ecu.h"
#include "../ecu_application.h"
#include "../fault_manager.h"

static int tests_run = 0;
static int tests_failed = 0;

#define TEST(name, condition) do { \
    tests_run++; \
    if (condition) { \
        printf("[PASS] %s\n", name); \
    } else { \
        printf("[FAIL] %s\n", name); \
        tests_failed++; \
    } \
} while (0)

static void test_initial_health(void)
{
    system_health_report_t report;

    system_health_ecu_init();

    report = system_health_ecu_evaluate(0U);

    TEST("No registered modules report UNKNOWN health",
         report.overall_status == SYSTEM_HEALTH_UNKNOWN);

    TEST("Initial ECU mode is NORMAL",
         ecu_application_get_mode() == ECU_MODE_NORMAL);
}

static void test_module_registration(void)
{
    bool ecu_registered;
    bool sensor_registered;

    system_health_ecu_init();

    ecu_registered = system_health_ecu_register_module(
        WATCHDOG_MODULE_ECU, 50U, 0U);

    sensor_registered = system_health_ecu_register_module(
        WATCHDOG_MODULE_SENSOR, 100U, 0U);

    TEST("ECU watchdog registration succeeds", ecu_registered);
    TEST("Sensor watchdog registration succeeds", sensor_registered);
}

static void test_watchdog_timeout_enters_safe_mode(void)
{
    system_health_report_t report;
    fault_record_t fault;

    system_health_ecu_init();

    (void)system_health_ecu_register_module(
        WATCHDOG_MODULE_ECU, 50U, 0U);

    (void)system_health_ecu_register_module(
        WATCHDOG_MODULE_SENSOR, 100U, 0U);

    report = system_health_ecu_evaluate(50U);

    TEST("One timed-out module is detected",
         report.timed_out_modules == 1U);

    TEST("Healthy module remains registered",
         report.healthy_modules == 1U);

    TEST("Overall health is DEGRADED",
         report.overall_status == SYSTEM_HEALTH_DEGRADED);

    TEST("ECU enters SAFE mode",
         ecu_application_get_mode() == ECU_MODE_SAFE);

    TEST("Watchdog fault is active and critical",
         fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
         fault.active &&
         fault.severity == FAULT_SEVERITY_CRITICAL);

    TEST("First watchdog occurrence is recorded",
         fault.occurrence_count == 1U);
}

static void test_repeated_timeout_does_not_duplicate_fault(void)
{
    system_health_report_t report;
    fault_record_t fault;

    system_health_ecu_init();

    (void)system_health_ecu_register_module(
        WATCHDOG_MODULE_ECU, 50U, 0U);

    report = system_health_ecu_evaluate(50U);
    report = system_health_ecu_evaluate(60U);

    TEST("Repeated evaluation still detects timeout",
         report.timed_out_modules == 1U);

    TEST("Repeated evaluation does not duplicate fault occurrence",
         fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
         fault.occurrence_count == 1U);
}

static void test_heartbeat_does_not_clear_ecu_fault(void)
{
    system_health_report_t report;
    fault_record_t fault;
    bool heartbeat_accepted;

    system_health_ecu_init();

    (void)system_health_ecu_register_module(
        WATCHDOG_MODULE_ECU, 50U, 0U);

    (void)system_health_ecu_evaluate(50U);

    heartbeat_accepted = system_health_ecu_heartbeat(
        WATCHDOG_MODULE_ECU, 51U);

    report = system_health_ecu_evaluate(51U);

    TEST("Heartbeat after timeout is accepted", heartbeat_accepted);

    TEST("Recovered module is reported healthy",
         report.healthy_modules == 1U &&
         report.timed_out_modules == 0U);

    TEST("System health returns to OK",
         report.overall_status == SYSTEM_HEALTH_OK);

    TEST("Watchdog fault remains active",
         fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
         fault.active);

    TEST("ECU remains in SAFE mode",
         ecu_application_get_mode() == ECU_MODE_SAFE);
}

static void test_explicit_clear_and_recovery(void)
{
    fault_record_t fault;
    bool cleared;
    bool recovery_accepted;

    system_health_ecu_init();

    (void)system_health_ecu_register_module(
        WATCHDOG_MODULE_ECU, 50U, 0U);

    (void)system_health_ecu_evaluate(50U);

    cleared = ecu_application_clear_fault(DIAG_WATCHDOG_TIMEOUT);

    recovery_accepted = ecu_application_request_recovery();

    TEST("Explicit watchdog fault clear succeeds", cleared);

    TEST("Recovery request succeeds after fault clear",
         recovery_accepted);

    TEST("ECU enters RECOVERY mode",
         ecu_application_get_mode() == ECU_MODE_RECOVERY);

    TEST("Fault is inactive and occurrence history is preserved",
         fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
         !fault.active &&
         fault.occurrence_count == 1U);
}

int main(void)
{
    printf("===== MILESTONE 8 ECU INTEGRATION TESTS =====\n");

    test_initial_health();
    test_module_registration();
    test_watchdog_timeout_enters_safe_mode();
    test_repeated_timeout_does_not_duplicate_fault();
    test_heartbeat_does_not_clear_ecu_fault();
    test_explicit_clear_and_recovery();

    printf("\n===== RESULTS =====\n");
    printf("Tests run: %d\n", tests_run);
    printf("Passed:    %d\n", tests_run - tests_failed);
    printf("Failed:    %d\n", tests_failed);

    return tests_failed == 0 ? 0 : 1;
}
