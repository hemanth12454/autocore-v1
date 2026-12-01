#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "../diagnostic_dtc.h"
#include "../fault_manager.h"

static uint32_t passed = 0U;
static uint32_t failed = 0U;

#define TEST(condition, name)                  \
    do                                          \
    {                                           \
        if (condition)                          \
        {                                       \
            passed++;                           \
            printf("[PASS] %s\n", name);        \
        }                                       \
        else                                    \
        {                                       \
            failed++;                           \
            printf("[FAIL] %s\n", name);        \
        }                                       \
    } while (0)

int main(void)
{
    diagnostic_dtc_record_t record = {0};
    uint32_t active_count = 99U;

    fault_manager_init();

    /* Test 1: No active faults */
    TEST(
        diagnostic_dtc_read_active(&record, &active_count)
            == DIAG_DTC_NO_ACTIVE_FAULT &&
        active_count == 0U,
        "No active faults"
    );

    /* Test 2: One active temperature fault */
    fault_manager_report(DIAG_TEMP_HIGH);

    active_count = 0U;

    TEST(
        diagnostic_dtc_read_active(&record, &active_count)
            == DIAG_DTC_OK &&
        active_count == 1U &&
        record.dtc_code == DTC_TEMP_HIGH &&
        record.active,
        "One active temperature DTC"
    );

    /* Test 3: Multiple active faults */
    fault_manager_report(DIAG_SPEED_HIGH);

    active_count = 0U;

    TEST(
        diagnostic_dtc_read_active(&record, &active_count)
            == DIAG_DTC_OK &&
        active_count == 2U &&
        record.dtc_code == DTC_TEMP_HIGH,
        "Multiple active DTCs and first DTC selection"
    );

    /* Test 4: Occurrence count */
    fault_manager_report(DIAG_TEMP_HIGH);
    active_count = 0U;

    TEST(
        diagnostic_dtc_read_active(&record, &active_count)
            == DIAG_DTC_OK &&
        record.occurrence_count == 2U,
        "Occurrence count retrieval"
    );

    /* Test 5: Severity */
    TEST(
        record.severity == (uint8_t)FAULT_SEVERITY_WARNING,
        "Fault severity retrieval"
    );

    /* Test 6: Clear one fault */
    fault_manager_clear(DIAG_TEMP_HIGH);
    active_count = 0U;

    TEST(
        diagnostic_dtc_read_active(&record, &active_count)
            == DIAG_DTC_OK &&
        active_count == 1U &&
        record.dtc_code == DTC_SPEED_HIGH,
        "Cleared fault excluded from active DTCs"
    );

    /* Test 7: Null record */
    TEST(
        diagnostic_dtc_read_active(NULL, &active_count)
            == DIAG_DTC_INVALID_ARGUMENT,
        "Null record pointer rejected"
    );

    /* Test 8: Null count */
    TEST(
        diagnostic_dtc_read_active(&record, NULL)
            == DIAG_DTC_INVALID_ARGUMENT,
        "Null active count pointer rejected"
    );

    /* Test 9: Watchdog timeout DTC */
    fault_manager_clear(DIAG_SPEED_HIGH);
    fault_manager_report(DIAG_WATCHDOG_TIMEOUT);
    active_count = 0U;

    TEST(
        diagnostic_dtc_read_active(&record, &active_count)
            == DIAG_DTC_OK &&
        active_count == 1U &&
        record.dtc_code == DTC_WATCHDOG_TIMEOUT &&
        record.diagnostic_code == DIAG_WATCHDOG_TIMEOUT &&
        record.active,
        "Active watchdog timeout DTC"
    );

    /* Test 10: Watchdog fault severity */
    TEST(
        record.severity == (uint8_t)FAULT_SEVERITY_CRITICAL,
        "Watchdog timeout has critical severity"
    );

    /* Test 11: Watchdog occurrence count */
    fault_manager_report(DIAG_WATCHDOG_TIMEOUT);
    active_count = 0U;

    TEST(
        diagnostic_dtc_read_active(&record, &active_count)
            == DIAG_DTC_OK &&
        record.occurrence_count == 2U,
        "Watchdog occurrence count increments"
    );

    /* Test 12: Clearing watchdog fault preserves occurrence count */
    fault_manager_clear(DIAG_WATCHDOG_TIMEOUT);

    fault_record_t watchdog_fault = {0};

    TEST(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &watchdog_fault) &&
        !watchdog_fault.active &&
        watchdog_fault.occurrence_count == 2U,
        "Watchdog clear preserves historical occurrence count"
    );

    printf("\n-----------------------------\n");
    printf("Active DTC Test Results\n");
    printf("Passed: %u\n", passed);
    printf("Failed: %u\n", failed);
    printf("-----------------------------\n");

    return (failed == 0U) ? 0 : 1;
}
