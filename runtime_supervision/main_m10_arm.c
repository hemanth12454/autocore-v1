
#include <stdint.h>

#include "runtime_supervisor.h"
#include "runtime_supervisor_config.h"

#include "../ecu_application.h"
#include "../ecu_mode.h"
#include "../ecu_diagnostics.h"
#include "../fault_manager.h"

volatile uint32_t m10_test_passed = 0U;
volatile uint32_t m10_test_failed = 0U;
volatile uint32_t m10_test_complete = 0U;

volatile uint32_t m10_final_health_status = 0U;
volatile uint32_t m10_final_ecu_mode = 0U;
volatile uint32_t m10_final_fault_active = 0U;

static void check_result(uint32_t condition)
{
    if (condition != 0U) {
        m10_test_passed++;
    } else {
        m10_test_failed++;
    }
}

__attribute__((noinline))
void m10_test_halt(void)
{
    for (;;) {
        __asm volatile ("nop");
    }
}

int main(void)
{
    const runtime_supervisor_config_t config = {
        50U,
        100U,
        75U
    };

    system_health_report_t report;
    fault_record_t fault;

    /* 1. Initialize ECU and runtime supervisor. */
    ecu_application_init();

    check_result(
        runtime_supervisor_init(&config, 0U)
    );

    /* 2. Verify initial health. */
    report = runtime_supervisor_evaluate(0U);

    check_result(report.registered_modules == 3U);
    check_result(report.healthy_modules == 3U);
    check_result(report.overall_status == SYSTEM_HEALTH_OK);

    /* 3. Report successful module execution. */
    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_ECU, 10U
        )
    );

    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_SENSOR, 10U
        )
    );

    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_COMMUNICATION, 10U
        )
    );

    report = runtime_supervisor_evaluate(59U);

    check_result(
        report.timed_out_modules == 0U &&
        report.overall_status == SYSTEM_HEALTH_OK
    );

    /* 4. Withhold ECU heartbeat and trigger timeout. */
    report = runtime_supervisor_evaluate(60U);

    check_result(report.timed_out_modules == 1U);
    check_result(report.healthy_modules == 2U);
    check_result(
        report.overall_status == SYSTEM_HEALTH_DEGRADED
    );

    check_result(
        ecu_application_get_mode() == ECU_MODE_SAFE
    );

    check_result(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
        fault.active &&
        fault.severity == FAULT_SEVERITY_CRITICAL
    );

    check_result(fault.occurrence_count == 1U);

    /* 5. Repeated evaluation must not duplicate the fault. */
    (void)runtime_supervisor_evaluate(70U);

    check_result(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
        fault.occurrence_count == 1U
    );

    /* 6. Restore ECU heartbeat. */
    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_ECU, 72U
        )
    );

    report = runtime_supervisor_evaluate(72U);

    check_result(report.healthy_modules == 3U);
    check_result(report.timed_out_modules == 0U);
    check_result(report.overall_status == SYSTEM_HEALTH_OK);

    check_result(
        ecu_application_get_mode() == ECU_MODE_SAFE
    );

    check_result(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
        fault.active
    );

    /* 7. Explicit fault clear and ECU recovery. */
    check_result(
        ecu_application_clear_fault(DIAG_WATCHDOG_TIMEOUT)
    );

    check_result(ecu_application_request_recovery());

    check_result(
        ecu_application_get_mode() == ECU_MODE_RECOVERY
    );

    check_result(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
        !fault.active &&
        fault.occurrence_count == 1U
    );

    /* 8. Export final state for GDB. */
    m10_final_health_status =
        (uint32_t)report.overall_status;

    m10_final_ecu_mode =
        (uint32_t)ecu_application_get_mode();

    m10_final_fault_active =
        (fault_manager_get(
            DIAG_WATCHDOG_TIMEOUT, &fault
        ) && fault.active) ? 1U : 0U;

    m10_test_complete = 1U;

    m10_test_halt();

    return 0;
}

