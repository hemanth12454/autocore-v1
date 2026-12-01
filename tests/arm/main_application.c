#include <stdbool.h>
#include <stdint.h>

#include "ecu_application.h"
#include "ecu_state.h"
#include "fault_history.h"
#include "fault_manager.h"
#include "fault_event_logger.h"

/* GDB-visible test results */
volatile uint32_t arm_app_test_complete = 0U;
volatile uint32_t arm_app_test_passed = 0U;
volatile uint32_t arm_app_test_failed = 0U;

volatile uint32_t arm_app_last_diagnostic = 0U;
volatile uint32_t arm_app_final_state = 0U;
volatile uint32_t arm_app_history_count = 0U;
volatile uint32_t arm_app_event_count = 0U;

static void check_result(bool condition)
{
    if (condition) {
        arm_app_test_passed++;
    } else {
        arm_app_test_failed++;
    }
}

int main(void)
{
    diagnostic_code_t code;
    fault_record_t record;
    fault_event_t event;
    diagnostic_code_t history_code;

    /* Test 1: Initialize the application. */
    ecu_application_init();

    check_result(ecu_state_get() == ECU_STATE_INIT);
    check_result(fault_history_count() == 0U);
    check_result(fault_event_logger_count() == 0U);

    /* Test 2: Normal operating conditions. */
    code = ecu_application_process(85, 60);
    arm_app_last_diagnostic = (uint32_t)code;

    check_result(code == DIAG_OK);
    check_result(ecu_state_get() == ECU_STATE_NORMAL);
    check_result(fault_history_count() == 1U);

    /* Test 3: High engine temperature. */
    code = ecu_application_process(105, 60);
    arm_app_last_diagnostic = (uint32_t)code;

    check_result(code == DIAG_TEMP_HIGH);
    check_result(ecu_state_get() == ECU_STATE_WARNING);

    /* First sample: warning is pending, not yet active. */
    check_result(fault_manager_get(DIAG_TEMP_HIGH, &record));
    check_result(!record.active);
    check_result(record.occurrence_count == 0U);

    /* Second consecutive sample: warning remains pending. */
    code = ecu_application_process(105, 60);
    check_result(code == DIAG_TEMP_HIGH);
    check_result(fault_manager_get(DIAG_TEMP_HIGH, &record));
    check_result(!record.active);
    check_result(record.occurrence_count == 0U);

    /* Third consecutive sample: warning fault activates. */
    code = ecu_application_process(105, 60);
    check_result(code == DIAG_TEMP_HIGH);
    check_result(fault_manager_get(DIAG_TEMP_HIGH, &record));
    check_result(record.active);
    check_result(record.occurrence_count == 1U);
    check_result(record.severity == FAULT_SEVERITY_WARNING);

    check_result(fault_event_logger_count() == 1U);
    check_result(fault_event_logger_get(0U, &event));
    check_result(event.type == FAULT_EVENT_ACTIVATED);
    check_result(event.code == DIAG_TEMP_HIGH);
    check_result(event.sequence == 0U);

    /* Test 4: Repeat the high-temperature fault. */
    code = ecu_application_process(105, 60);

    check_result(code == DIAG_TEMP_HIGH);
    check_result(fault_manager_get(DIAG_TEMP_HIGH, &record));
    check_result(record.occurrence_count == 2U);
    check_result(record.active);

    check_result(fault_event_logger_count() == 2U);
    check_result(fault_event_logger_get(1U, &event));
    check_result(event.type == FAULT_EVENT_REPEATED);
    check_result(event.sequence == 1U);

    /* Test 5: Recover to normal without automatically clearing fault. */
    code = ecu_application_process(85, 60);

    check_result(code == DIAG_OK);
    check_result(ecu_state_get() == ECU_STATE_NORMAL);
    check_result(fault_manager_get(DIAG_TEMP_HIGH, &record));
    check_result(record.active);
    check_result(record.occurrence_count == 2U);

    /* Test 6: Explicitly clear the temperature fault. */
    check_result(ecu_application_clear_fault(DIAG_TEMP_HIGH));
    check_result(fault_manager_get(DIAG_TEMP_HIGH, &record));
    check_result(!record.active);
    check_result(record.occurrence_count == 2U);

    check_result(fault_event_logger_count() == 3U);
    check_result(fault_event_logger_get(2U, &event));
    check_result(event.type == FAULT_EVENT_CLEARED);
    check_result(event.code == DIAG_TEMP_HIGH);
    check_result(event.sequence == 2U);

    /* Test 7: Invalid temperature creates a critical fault. */
    code = ecu_application_process(200, 60);
    arm_app_last_diagnostic = (uint32_t)code;

    check_result(code == DIAG_TEMP_INVALID);
    check_result(ecu_state_get() == ECU_STATE_FAULT);

    check_result(fault_manager_get(DIAG_TEMP_INVALID, &record));
    check_result(record.active);
    check_result(record.occurrence_count == 1U);
    check_result(record.severity == FAULT_SEVERITY_CRITICAL);

    /* Test 8: Verify chronological diagnostic history. */
    check_result(fault_history_count() == 5U);

    check_result(fault_history_get(0U, &history_code));
    check_result(history_code == DIAG_TEMP_HIGH);

    check_result(fault_history_get(1U, &history_code));
    check_result(history_code == DIAG_TEMP_HIGH);

    check_result(fault_history_get(2U, &history_code));
    check_result(history_code == DIAG_TEMP_HIGH);

    check_result(fault_history_get(3U, &history_code));
    check_result(history_code == DIAG_OK);

    check_result(fault_history_get(4U, &history_code));
    check_result(history_code == DIAG_TEMP_INVALID);

    /* Test 9: Verify the final activation event. */
    check_result(fault_event_logger_count() == 4U);
    check_result(fault_event_logger_get(3U, &event));
    check_result(event.type == FAULT_EVENT_ACTIVATED);
    check_result(event.code == DIAG_TEMP_INVALID);
    check_result(event.sequence == 3U);

    /* Publish final results for GDB. */
    arm_app_final_state = (uint32_t)ecu_state_get();
    arm_app_history_count = fault_history_count();
    arm_app_event_count = fault_event_logger_count();

    arm_app_test_complete = 1U;

    for (;;) {
        __asm volatile ("nop");
    }
}
