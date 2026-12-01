#include <stdint.h>
#include "ecu_application.h"
#include "ecu_mode.h"
#include "ecu_state.h"
#include "fault_manager.h"

volatile uint32_t m7_test_passed = 0U;
volatile uint32_t m7_test_failed = 0U;
volatile uint32_t m7_test_complete = 0U;
volatile uint32_t m7_final_mode = 0U;
volatile uint32_t m7_final_ecu_state = 0U;

static void check_result(uint32_t condition)
{
    if (condition) {
        m7_test_passed++;
    } else {
        m7_test_failed++;
    }
}

__attribute__((noinline))
void m7_test_halt(void)
{
    for (;;) {
        __asm volatile ("nop");
    }
}

int main(void)
{
    fault_record_t record;
    diagnostic_code_t code;

    ecu_application_init();

    /* 1: Initial operating mode. */
    check_result(ecu_application_get_mode() == ECU_MODE_NORMAL);

    /* 2-3: Normal operation. */
    code = ecu_application_process(85, 60);
    check_result(code == DIAG_OK);
    check_result(ecu_application_get_mode() == ECU_MODE_NORMAL);

    /* 4-5: Warning enters degraded mode. */
    code = ecu_application_process(105, 60);
    check_result(code == DIAG_TEMP_HIGH);
    check_result(ecu_application_get_mode() == ECU_MODE_DEGRADED);

    /* 6-7: Healthy reading restores normal from degraded. */
    code = ecu_application_process(85, 60);
    check_result(code == DIAG_OK);
    check_result(ecu_application_get_mode() == ECU_MODE_NORMAL);

    /* 8-10: Critical fault enters SAFE mode. */
    code = ecu_application_process(200, 60);
    check_result(code == DIAG_TEMP_INVALID);
    check_result(ecu_application_get_mode() == ECU_MODE_SAFE);
    check_result(fault_manager_get(DIAG_TEMP_INVALID, &record) &&
                 record.active &&
                 record.severity == FAULT_SEVERITY_CRITICAL);

    /* 11-12: Healthy input alone cannot leave SAFE. */
    code = ecu_application_process(85, 60);
    check_result(code == DIAG_OK);
    check_result(ecu_application_get_mode() == ECU_MODE_SAFE);

    /* 13: Recovery must be blocked while critical fault is active. */
    check_result(!ecu_application_request_recovery());

    /* 14-16: Clear fault and request explicit recovery. */
    check_result(ecu_application_clear_fault(DIAG_TEMP_INVALID));
    check_result(fault_manager_get(DIAG_TEMP_INVALID, &record) &&
                 !record.active &&
                 record.occurrence_count == 1U);
    check_result(ecu_application_request_recovery());

    /* 17: Verify RECOVERY mode. */
    check_result(ecu_application_get_mode() == ECU_MODE_RECOVERY);

    /* 18-19: Successful diagnostic completes recovery. */
    code = ecu_application_process(85, 60);
    check_result(code == DIAG_OK);
    check_result(ecu_application_get_mode() == ECU_MODE_NORMAL);

    /* 20-21: Shutdown is entered and remains latched. */
    ecu_application_request_shutdown();
    check_result(ecu_application_get_mode() == ECU_MODE_SHUTDOWN);

    ecu_application_process(85, 60);
    check_result(ecu_application_get_mode() == ECU_MODE_SHUTDOWN);

    /* 22: Recovery is rejected after shutdown. */
    check_result(!ecu_application_request_recovery());

    m7_final_mode = (uint32_t)ecu_application_get_mode();
    m7_final_ecu_state = (uint32_t)ecu_state_get();

    m7_test_complete = 1U;
    m7_test_halt();

    return 0;
}
