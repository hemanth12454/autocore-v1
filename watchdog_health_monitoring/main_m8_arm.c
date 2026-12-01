#include <stdint.h>

#include "system_health_ecu.h"
#include "../ecu_application.h"
#include "../fault_manager.h"

volatile uint32_t m8_test_passed = 0U;
volatile uint32_t m8_test_failed = 0U;
volatile uint32_t m8_test_complete = 0U;

volatile uint32_t m8_final_mode = 0U;
volatile uint32_t m8_final_health = 0U;
volatile uint32_t m8_final_fault_count = 0U;

static void check_result(uint32_t condition)
{
    if (condition != 0U) {
        m8_test_passed++;
    } else {
        m8_test_failed++;
    }
}

__attribute__((noinline))
void m8_test_halt(void)
{
    for (;;) {
        __asm volatile ("nop");
    }
}

int main(void)
{
    system_health_report_t report;
    fault_record_t fault;
    uint32_t heartbeat_accepted;

    /* 1. Initialize ECU and health monitoring. */
    system_health_ecu_init();

    check_result(
        ecu_application_get_mode() == ECU_MODE_NORMAL
    );

    /* 2. Register ECU and sensor modules. */
    check_result(
        system_health_ecu_register_module(
            WATCHDOG_MODULE_ECU, 50U, 0U
        )
    );

    check_result(
        system_health_ecu_register_module(
            WATCHDOG_MODULE_SENSOR, 100U, 0U
        )
    );

    /* 3. Verify initial healthy operation. */
    report = system_health_ecu_evaluate(0U);

    check_result(report.registered_modules == 2U);
    check_result(report.healthy_modules == 2U);
    check_result(report.overall_status == SYSTEM_HEALTH_OK);

    /* 4. ECU module times out at exactly 50 ms. */
    report = system_health_ecu_evaluate(50U);

    check_result(report.timed_out_modules == 1U);
    check_result(report.healthy_modules == 1U);
    check_result(report.overall_status == SYSTEM_HEALTH_DEGRADED);

    check_result(
        ecu_application_get_mode() == ECU_MODE_SAFE
    );

    check_result(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
        fault.active &&
        fault.severity == FAULT_SEVERITY_CRITICAL &&
        fault.occurrence_count == 1U
    );

    /* 5. Repeated evaluation must not duplicate the fault. */
    (void)system_health_ecu_evaluate(60U);

    check_result(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
        fault.occurrence_count == 1U
    );

    /* 6. Heartbeat restores monitor health, not ECU safety state. */
    heartbeat_accepted = system_health_ecu_heartbeat(
        WATCHDOG_MODULE_ECU, 61U
    );

    check_result(heartbeat_accepted != 0U);

    report = system_health_ecu_evaluate(61U);

    check_result(report.timed_out_modules == 0U);
    check_result(report.healthy_modules == 2U);
    check_result(report.overall_status == SYSTEM_HEALTH_OK);

    check_result(
        ecu_application_get_mode() == ECU_MODE_SAFE
    );

    check_result(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
        fault.active
    );

    /* 7. Recovery is blocked while the critical fault is active. */
    check_result(!ecu_application_request_recovery());

    /* 8. Explicit fault clear and recovery. */
    check_result(
        ecu_application_clear_fault(DIAG_WATCHDOG_TIMEOUT)
    );

    check_result(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
        !fault.active &&
        fault.occurrence_count == 1U
    );

    check_result(ecu_application_request_recovery());

    check_result(
        ecu_application_get_mode() == ECU_MODE_RECOVERY
    );

    /* Export final results for GDB inspection. */
    m8_final_mode = (uint32_t)ecu_application_get_mode();
    m8_final_health = (uint32_t)report.overall_status;
    m8_final_fault_count = fault.occurrence_count;

    m8_test_complete = 1U;

    m8_test_halt();

    return 0;
}
