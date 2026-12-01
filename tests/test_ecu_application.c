
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "ecu_application.h"
#include "ecu_state.h"
#include "fault_history.h"
#include "fault_manager.h"
#include "fault_event_logger.h"

static uint32_t passed = 0U;
static uint32_t failed = 0U;

static void check(bool condition, const char *description)
{
    if (condition) {
        printf("PASS: %s\n", description);
        passed++;
    } else {
        printf("FAIL: %s\n", description);
        failed++;
    }
}

int main(void)
{
    diagnostic_code_t code;
    diagnostic_code_t history_code;
    fault_record_t record;
    fault_event_t event;

    ecu_application_init();

    check(ecu_state_get() == ECU_STATE_INIT,
          "Application initializes ECU state");

    check(fault_history_count() == 0U,
          "Application initializes diagnostic history");

    check(fault_event_logger_count() == 0U,
          "Application initializes event logger");

    /* Test normal operating conditions */
    code = ecu_application_process(85, 60);

    check(code == DIAG_OK &&
          ecu_state_get() == ECU_STATE_NORMAL,
          "Normal input produces NORMAL state");

    /* First consecutive high-temperature sample */
    code = ecu_application_process(105, 60);

    check(code == DIAG_TEMP_HIGH &&
          ecu_state_get() == ECU_STATE_WARNING,
          "First high-temperature sample produces immediate WARNING state");

    check(fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          !record.active &&
          record.occurrence_count == 0U,
          "First warning sample does not activate fault");

    /* Second consecutive warning sample */
    code = ecu_application_process(105, 60);

    check(code == DIAG_TEMP_HIGH &&
          fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          !record.active &&
          record.occurrence_count == 0U,
          "Second warning sample does not activate fault");

    /* Third consecutive warning sample */
    code = ecu_application_process(105, 60);

    check(code == DIAG_TEMP_HIGH &&
          fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          record.active &&
          record.occurrence_count == 1U,
          "Third consecutive warning sample activates fault");

    /* Fourth consecutive warning sample */
    code = ecu_application_process(105, 60);

    check(code == DIAG_TEMP_HIGH &&
          fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          record.active &&
          record.occurrence_count == 2U,
          "Continued warning increments occurrence count");

    check(fault_event_logger_count() == 2U &&
          fault_event_logger_get(0U, &event) &&
          event.type == FAULT_EVENT_ACTIVATED &&
          fault_event_logger_get(1U, &event) &&
          event.type == FAULT_EVENT_REPEATED,
          "Activation and repetition events are recorded");

    /* Recovery changes state, not fault-manager history */
    code = ecu_application_process(85, 60);

    check(code == DIAG_OK &&
          ecu_state_get() == ECU_STATE_NORMAL,
          "Normal recovery restores NORMAL state");

    check(fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          record.active,
          "Previous fault remains active after recovery");

    /* Explicitly clear the previous fault */
    check(ecu_application_clear_fault(DIAG_TEMP_HIGH) &&
          fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          !record.active &&
          record.occurrence_count == 2U,
          "Explicit clearing deactivates fault and preserves count");

    check(fault_event_logger_count() == 3U &&
          fault_event_logger_get(2U, &event) &&
          event.type == FAULT_EVENT_CLEARED,
          "Fault clearing event is recorded");

    /* Test speed warning maturation. */
    code = ecu_application_process(85, 130);

    check(code == DIAG_SPEED_HIGH &&
          ecu_state_get() == ECU_STATE_WARNING,
          "First high-speed sample produces immediate WARNING state");

    check(fault_manager_get(DIAG_SPEED_HIGH, &record) &&
          !record.active &&
          record.occurrence_count == 0U,
          "First speed warning sample does not activate fault");

    code = ecu_application_process(85, 130);

    check(code == DIAG_SPEED_HIGH &&
          fault_manager_get(DIAG_SPEED_HIGH, &record) &&
          !record.active &&
          record.occurrence_count == 0U,
          "Second speed warning sample does not activate fault");

    code = ecu_application_process(85, 130);

    check(code == DIAG_SPEED_HIGH &&
          fault_manager_get(DIAG_SPEED_HIGH, &record) &&
          record.active &&
          record.occurrence_count == 1U,
          "Third consecutive speed warning sample activates fault");

    code = ecu_application_process(85, 130);

    check(code == DIAG_SPEED_HIGH &&
          fault_manager_get(DIAG_SPEED_HIGH, &record) &&
          record.active &&
          record.occurrence_count == 2U,
          "Continued speed warning increments occurrence count");

    /* Test invalid sensor reading */
    code = ecu_application_process(200, 60);

    check(code == DIAG_TEMP_INVALID &&
          ecu_state_get() == ECU_STATE_FAULT,
          "Invalid temperature produces FAULT state");

    check(fault_manager_get(DIAG_TEMP_INVALID, &record) &&
          record.active &&
          record.severity == FAULT_SEVERITY_CRITICAL,
          "Invalid temperature activates critical fault");

    /* Verify the five newest entries in the circular diagnostic history. */
    check(fault_history_count() == 5U,
          "History retains the five newest diagnostic samples");

    check(fault_history_get(0U, &history_code) &&
          history_code == DIAG_SPEED_HIGH,
          "History entry 0 contains speed warning");

    check(fault_history_get(1U, &history_code) &&
          history_code == DIAG_SPEED_HIGH,
          "History entry 1 contains speed warning");

    check(fault_history_get(2U, &history_code) &&
          history_code == DIAG_SPEED_HIGH,
          "History entry 2 contains speed warning");

    check(fault_history_get(3U, &history_code) &&
          history_code == DIAG_SPEED_HIGH,
          "History entry 3 contains repeated speed warning");

    check(fault_history_get(4U, &history_code) &&
          history_code == DIAG_TEMP_INVALID,
          "History entry 4 contains invalid temperature");

    printf("\nApplication integration results: "
           "%u passed, %u failed\n",
           passed, failed);

    return (failed == 0U) ? 0 : 1;
}
