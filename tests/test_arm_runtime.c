#include "fault_event_logger.h"
#include <stdint.h>
#include "ecu_diagnostics.h"
#include "fault_history.h"
#include "ecu_state.h"
#include "fault_manager.h"

volatile uint32_t runtime_test_passed = 0;
volatile uint32_t runtime_test_failed = 0;
volatile uint32_t runtime_test_complete = 0;

static void check(int condition)
{
    if (condition) {
        runtime_test_passed++;
    } else {
        runtime_test_failed++;
    }
}

int main(void)
{
    fault_history_init();
    ecu_state_init();
    fault_manager_init();

    diagnostic_code_t code;
    diagnostic_code_t history_code;
    fault_record_t record;

    /* Existing checks: ECU state machine */
    code = ecu_state_update(85, 60);
    fault_history_record(code);
    check(code == DIAG_OK);
    check(ecu_state_get() == ECU_STATE_NORMAL);

    code = ecu_state_update(105, 60);
    fault_history_record(code);
    check(code == DIAG_TEMP_HIGH);
    check(ecu_state_get() == ECU_STATE_WARNING);

    code = ecu_state_update(85, 130);
    fault_history_record(code);
    check(code == DIAG_SPEED_HIGH);
    check(ecu_state_get() == ECU_STATE_WARNING);

    code = ecu_state_update(200, 60);
    fault_history_record(code);
    check(code == DIAG_TEMP_INVALID);
    check(ecu_state_get() == ECU_STATE_FAULT);

    /* Existing checks: fault-history retrieval */
    check(fault_history_count() == 4U);

    check(fault_history_get(0U, &history_code) &&
          history_code == DIAG_OK);

    check(fault_history_get(1U, &history_code) &&
          history_code == DIAG_TEMP_HIGH);

    check(fault_history_get(2U, &history_code) &&
          history_code == DIAG_SPEED_HIGH);

    check(fault_history_get(3U, &history_code) &&
          history_code == DIAG_TEMP_INVALID);

    /* New check 14: Temperature warning severity */
    check(fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          record.severity == FAULT_SEVERITY_WARNING);

    /* New check 15: Report fault and verify occurrence count */
    check(fault_manager_report(DIAG_TEMP_HIGH) &&
          fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          record.active &&
          record.occurrence_count == 1U);

    /* New check 16: Repeated report increments count */
    check(fault_manager_report(DIAG_TEMP_HIGH) &&
          fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          record.active &&
          record.occurrence_count == 2U);

    /* New check 17: Clear preserves occurrence count */
    check(fault_manager_clear(DIAG_TEMP_HIGH) &&
          fault_manager_get(DIAG_TEMP_HIGH, &record) &&
          !record.active &&
          record.occurrence_count == 2U);

    /* New check 18: Invalid report is rejected */
    check(!fault_manager_report((diagnostic_code_t)99));
    /* Start a clean event-logger test sequence. */
    fault_event_logger_init();

    fault_event_t event;

    check(fault_event_logger_count() == 0U);
    /* Check 20: First report logs activation */
    check(fault_manager_report(DIAG_TEMP_HIGH) &&
          fault_event_logger_count() == 1U &&
          fault_event_logger_get(0U, &event) &&
          event.type == FAULT_EVENT_ACTIVATED &&
          event.code == DIAG_TEMP_HIGH &&
          event.sequence == 0U);

    /* Check 21: Repeated report logs repeated event */
    check(fault_manager_report(DIAG_TEMP_HIGH) &&
          fault_event_logger_count() == 2U &&
          fault_event_logger_get(1U, &event) &&
          event.type == FAULT_EVENT_REPEATED &&
          event.sequence == 1U);

    /* Check 22: Clearing active fault logs clear event */
    check(fault_manager_clear(DIAG_TEMP_HIGH) &&
          fault_event_logger_count() == 3U &&
          fault_event_logger_get(2U, &event) &&
          event.type == FAULT_EVENT_CLEARED &&
          event.sequence == 2U);

    /* Check 23: Clearing inactive fault adds no event */
    check(fault_manager_clear(DIAG_TEMP_HIGH) &&
          fault_event_logger_count() == 3U);

    /* Check 24: Reporting after clear logs activation */
    check(fault_manager_report(DIAG_TEMP_HIGH) &&
          fault_event_logger_count() == 4U &&
          fault_event_logger_get(3U, &event) &&
          event.type == FAULT_EVENT_ACTIVATED &&
          event.sequence == 3U);

    /* Signal completion only after all checks finish. */
    runtime_test_complete = 1U;

    for (;;) {
         /* Keep results available for GDB inspection. */
    }
}

