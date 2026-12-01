#include <stdint.h>

#include "runtime_clock.h"
#include "runtime_scheduler.h"
#include "runtime_supervisor.h"

#include "../ecu_application.h"
#include "../ecu_mode.h"
#include "../ecu_diagnostics.h"
#include "../fault_manager.h"

volatile uint32_t m11_test_passed = 0U;
volatile uint32_t m11_test_failed = 0U;
volatile uint32_t m11_test_complete = 0U;

volatile uint32_t m11_final_health_status = 0U;
volatile uint32_t m11_final_ecu_mode = 0U;
volatile uint32_t m11_final_fault_active = 0U;
volatile uint32_t m11_final_evaluation_count = 0U;
volatile uint32_t m11_final_clock_ms = 0U;

__attribute__((noinline))
void m11_test_halt(void)
{
    for (;;) {
        __asm volatile ("nop");
    }
}

static void check_result(uint32_t condition)
{
    if (condition != 0U) {
        m11_test_passed++;
    } else {
        m11_test_failed++;
    }
}

int main(void)
{
    const runtime_scheduler_config_t config = {
        10U,
        {50U, 100U, 75U}
    };

    system_health_report_t report;
    fault_record_t fault;
    uint32_t time_ms;

    /* 1. Initialize ECU, clock and scheduler. */
    ecu_application_init();
    runtime_clock_init(0U);

    check_result(runtime_scheduler_init(&config));

    /* 2. Initial health evaluation at 10 ms. */
    (void)runtime_clock_advance_ms(10U);
    time_ms = runtime_clock_get_ms();

    check_result(runtime_scheduler_run(&report));

    check_result(
        report.registered_modules == 3U &&
        report.healthy_modules == 3U &&
        report.timed_out_modules == 0U &&
        report.overall_status == SYSTEM_HEALTH_OK
    );

    /* 3. Report successful sensor and communication work. */
    check_result(runtime_supervisor_report_heartbeat(
        WATCHDOG_MODULE_SENSOR, time_ms));

    check_result(runtime_supervisor_report_heartbeat(
        WATCHDOG_MODULE_COMMUNICATION, time_ms));

    /* 4. Second evaluation at 20 ms. */
    (void)runtime_clock_advance_ms(10U);
    time_ms = runtime_clock_get_ms();

    check_result(runtime_scheduler_run(&report));

    check_result(runtime_supervisor_report_heartbeat(
        WATCHDOG_MODULE_SENSOR, time_ms));

    check_result(runtime_supervisor_report_heartbeat(
        WATCHDOG_MODULE_COMMUNICATION, time_ms));

    /* 5. Third evaluation at 30 ms. */
    (void)runtime_clock_advance_ms(10U);
    time_ms = runtime_clock_get_ms();

    check_result(runtime_scheduler_run(&report));

    check_result(runtime_supervisor_report_heartbeat(
        WATCHDOG_MODULE_SENSOR, time_ms));

    check_result(runtime_supervisor_report_heartbeat(
        WATCHDOG_MODULE_COMMUNICATION, time_ms));

    /* 6. Fourth evaluation at 40 ms. */
    (void)runtime_clock_advance_ms(10U);
    time_ms = runtime_clock_get_ms();

    check_result(runtime_scheduler_run(&report));

    check_result(runtime_supervisor_report_heartbeat(
        WATCHDOG_MODULE_SENSOR, time_ms));

    check_result(runtime_supervisor_report_heartbeat(
        WATCHDOG_MODULE_COMMUNICATION, time_ms));

    /* 7. ECU heartbeat is withheld until its 50 ms timeout. */
    (void)runtime_clock_advance_ms(10U);
    time_ms = runtime_clock_get_ms();

    check_result(runtime_scheduler_run(&report));

    check_result(
        report.timed_out_modules == 1U &&
        report.healthy_modules == 2U &&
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

    /* 8. Restore ECU heartbeat at 51 ms. */
    (void)runtime_clock_advance_ms(1U);
    time_ms = runtime_clock_get_ms();

    check_result(runtime_supervisor_report_heartbeat(
        WATCHDOG_MODULE_ECU, time_ms));

    /* 9. Evaluate at 60 ms. */
    (void)runtime_clock_advance_ms(9U);

    check_result(runtime_scheduler_run(&report));

    check_result(
        report.healthy_modules == 3U &&
        report.timed_out_modules == 0U &&
        report.overall_status == SYSTEM_HEALTH_OK
    );

    check_result(
        ecu_application_get_mode() == ECU_MODE_SAFE
    );

    check_result(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
        fault.active
    );

    /* 10. Explicit fault clearing and ECU recovery. */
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

    /* 11. Export final state for GDB. */
    m11_final_health_status =
        (uint32_t)report.overall_status;

    m11_final_ecu_mode =
        (uint32_t)ecu_application_get_mode();

    m11_final_fault_active =
        (fault_manager_get(
            DIAG_WATCHDOG_TIMEOUT, &fault
        ) && fault.active) ? 1U : 0U;

    m11_final_evaluation_count =
        runtime_scheduler_get_evaluation_count();

    m11_final_clock_ms = runtime_clock_get_ms();

    m11_test_complete = 1U;

    m11_test_halt();

    return 0;
}
