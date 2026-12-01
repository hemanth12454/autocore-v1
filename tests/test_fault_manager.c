#include "fault_event_logger.h"
#include <stdio.h>
#include <stdint.h>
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
    fault_record_t record;

    /* Test 1: Initialize manager */
    fault_manager_init();
    check(fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          record.occurrence_count == 0 &&
          !record.active,
          "Initialization");

    /* Test 2: Warning severity */
    check(fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          record.severity == FAULT_SEVERITY_WARNING,
          "Temperature warning severity");

    /* Test 3: Critical severity */
    check(fault_manager_get(DIAG_TEMP_INVALID, &record) &&
          record.severity == FAULT_SEVERITY_CRITICAL,
          "Invalid temperature critical severity");

    /* Test 4: Report a fault */
    check(fault_manager_report(DIAG_TEMP_HIGH) &&
          fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          record.active && record.occurrence_count == 1,
          "Report activates fault and increments count");

    /* Test 5: Repeated reports */
    fault_manager_report(DIAG_TEMP_HIGH);
    check(fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          record.active && record.occurrence_count == 2,
          "Repeated reports increment occurrence count");

    /* Test 6: Clear active fault */
    check(fault_manager_clear(DIAG_TEMP_HIGH) &&
          fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          !record.active && record.occurrence_count == 2,
          "Clear deactivates fault but preserves count");

    /* Test 7: Report again after clearing */
    check(fault_manager_report(DIAG_TEMP_HIGH) &&
          fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          record.active && record.occurrence_count == 3,
          "Fault can become active again");

    /* Test 8: Reject DIAG_OK as a fault */
    check(!fault_manager_report(DIAG_OK) &&
          !fault_manager_clear(DIAG_OK),
          "Reject DIAG_OK for report and clear");

    /* Test 9: Reject invalid diagnostic code */
    check(!fault_manager_report((diagnostic_code_t)99) &&
          !fault_manager_clear((diagnostic_code_t)99),
          "Reject invalid diagnostic code");

    /* Test 10: Reject null output pointer */
    check(!fault_manager_get(DIAG_TEMP_HIGH, NULL),
          "Reject null output pointer");

    /* Test 11: Invalid retrieval code */
    check(!fault_manager_get((diagnostic_code_t)99, &record),
          "Reject invalid retrieval code");

    /* Test 12: Independent fault records */
    check(fault_manager_report(DIAG_SPEED_INVALID) &&
          fault_manager_get(DIAG_SPEED_INVALID, &record) &&
          record.severity == FAULT_SEVERITY_CRITICAL &&
          record.active && record.occurrence_count == 1,
          "Independent speed fault tracking");

    /* Test 13: Reinitialization */
    fault_manager_init();
    check(fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          !record.active && record.occurrence_count == 0,
          "Reinitialization resets fault records");

    /* Test 14: First report logs activation */
    fault_manager_init();
    fault_event_t event;

    check(fault_manager_report(DIAG_TEMP_HIGH) &&
          fault_event_logger_count() == 1U &&
          fault_event_logger_get(0U, &event) &&
          event.type == FAULT_EVENT_ACTIVATED &&
          event.code == DIAG_TEMP_HIGH &&
          event.sequence == 0U,
          "First report records activation event");

    /* Test 15: Repeated report logs repeated event */
    check(fault_manager_report(DIAG_TEMP_HIGH) &&
          fault_event_logger_count() == 2U &&
          fault_event_logger_get(1U, &event) &&
          event.type == FAULT_EVENT_REPEATED &&
          event.code == DIAG_TEMP_HIGH &&
          event.sequence == 1U,
          "Repeated report records repeated event");

    /* Test 16: Clearing active fault logs clear event */
    check(fault_manager_clear(DIAG_TEMP_HIGH) &&
          fault_event_logger_count() == 3U &&
          fault_event_logger_get(2U, &event) &&
          event.type == FAULT_EVENT_CLEARED &&
          event.code == DIAG_TEMP_HIGH &&
          event.sequence == 2U,
          "Clearing active fault records clear event");

    /* Test 17: Clearing inactive fault adds no event */
    check(fault_manager_clear(DIAG_TEMP_HIGH) &&
          fault_event_logger_count() == 3U,
          "Clearing inactive fault adds no duplicate event");

    /* Test 18: Reporting after clear logs activation again */
    check(fault_manager_report(DIAG_TEMP_HIGH) &&
          fault_event_logger_count() == 4U &&
          fault_event_logger_get(3U, &event) &&
          event.type == FAULT_EVENT_ACTIVATED &&
          event.code == DIAG_TEMP_HIGH &&
          event.sequence == 3U,
          "Reporting after clear records new activation");
    /* Test 19: Temperature sensor failure */
    check(fault_manager_get(DIAG_TEMP_SENSOR_FAILURE, &record) &&
          record.severity == FAULT_SEVERITY_CRITICAL &&
          !record.active &&
          record.occurrence_count == 0U,
          "Temperature sensor failure initializes as critical");

    check(fault_manager_report(DIAG_TEMP_SENSOR_FAILURE) &&
          fault_manager_get(DIAG_TEMP_SENSOR_FAILURE, &record) &&
          record.active &&
          record.occurrence_count == 1U,
          "Temperature sensor failure activates");

    /* Test 20: Speed sensor failure */
    check(fault_manager_get(DIAG_SPEED_SENSOR_FAILURE, &record) &&
          record.severity == FAULT_SEVERITY_CRITICAL &&
          !record.active &&
          record.occurrence_count == 0U,
          "Speed sensor failure initializes as critical");

    check(fault_manager_report(DIAG_SPEED_SENSOR_FAILURE) &&
          fault_manager_get(DIAG_SPEED_SENSOR_FAILURE, &record) &&
          record.active &&
          record.occurrence_count == 1U,
          "Speed sensor failure activates");
      printf("\nFault-manager results: %d passed, %d failed\n",
              passed, failed);

     return failed == 0 ? 0 : 1;
}
