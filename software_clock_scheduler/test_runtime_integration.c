#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "runtime_clock.h"
#include "runtime_scheduler.h"
#include "runtime_supervisor.h"

#include "../ecu_application.h"
#include "../ecu_mode.h"
#include "../ecu_diagnostics.h"
#include "../fault_manager.h"

static uint32_t tests_passed = 0U;
static uint32_t tests_failed = 0U;

static void check(const char *name, bool condition)
{
    if (condition) {
        printf("[PASS] %s\n", name);
        tests_passed++;
    } else {
        printf("[FAIL] %s\n", name);
        tests_failed++;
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

    printf("\n=== AutoCore M11 Real Integration Tests ===\n\n");

    /* 1. Verify clock behaviour before initialization. */

    check(
        "Clock initially uninitialized",
        !runtime_clock_is_initialized()
    );

    check(
        "Clock returns zero before initialization",
        runtime_clock_get_ms() == 0U
    );

    check(
        "Clock rejects setting time before initialization",
        !runtime_clock_set_ms(100U)
    );

    check(
        "Clock rejects advancing before initialization",
        !runtime_clock_advance_ms(10U)
    );

    /* 2. Verify scheduler behaviour before initialization. */

    check(
        "Scheduler initially uninitialized",
        !runtime_scheduler_is_initialized()
    );

    check(
        "Scheduler evaluation count initially zero",
        runtime_scheduler_get_evaluation_count() == 0U
    );

    check(
        "Scheduler rejects execution before initialization",
        !runtime_scheduler_run(&report)
    );

    /* 3. Initialize ECU application and M11 clock. */

    ecu_application_init();
    runtime_clock_init(0U);

    check(
        "M11 clock initialized",
        runtime_clock_is_initialized()
    );

    check(
        "Clock initialized with zero milliseconds",
        runtime_clock_get_ms() == 0U
    );

    check(
        "Clock accepts setting time after initialization",
        runtime_clock_set_ms(0U)
    );

    check(
        "Clock retains explicitly set time",
        runtime_clock_get_ms() == 0U
    );

    /* 4. Initialize real M11 scheduler and M10 supervisor. */

    check(
        "Initialize real M11 scheduler and M10 supervisor",
        runtime_scheduler_init(&config)
    );

    check(
        "Scheduler reports initialized state",
        runtime_scheduler_is_initialized()
    );

    check(
        "Scheduler evaluation count starts at zero",
        runtime_scheduler_get_evaluation_count() == 0U
    );

    check(
        "Scheduler does not evaluate before its interval",
        !runtime_scheduler_run(&report)
    );

    check(
        "Early scheduler call does not increment evaluation count",
        runtime_scheduler_get_evaluation_count() == 0U
    );

    /* 5. Initial evaluation at 10 ms. */

    runtime_clock_advance_ms(10U);
    time_ms = runtime_clock_get_ms();

    check(
        "Initial scheduled health evaluation",
        runtime_scheduler_run(&report)
    );

    check(
        "Evaluation count becomes one",
        runtime_scheduler_get_evaluation_count() == 1U
    );

    check(
        "All three watchdog modules initially healthy",
        report.registered_modules == 3U &&
        report.healthy_modules == 3U &&
        report.timed_out_modules == 0U &&
        report.overall_status == SYSTEM_HEALTH_OK
    );

    /* 6. Simulate successful sensor and communication work. */

    check(
        "Sensor heartbeat accepted",
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_SENSOR, time_ms
        )
    );

    check(
        "Communication heartbeat accepted",
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_COMMUNICATION, time_ms
        )
    );

    /* 7. Continue successful sensor/communication operation. */

    runtime_clock_advance_ms(10U);
    time_ms = runtime_clock_get_ms();

    check(
        "Second scheduled evaluation",
        runtime_scheduler_run(&report)
    );

    check(
        "Sensor heartbeat at 20 ms",
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_SENSOR, time_ms
        )
    );

    check(
        "Communication heartbeat at 20 ms",
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_COMMUNICATION, time_ms
        )
    );

    runtime_clock_advance_ms(10U);
    time_ms = runtime_clock_get_ms();

    check(
        "Third scheduled evaluation",
        runtime_scheduler_run(&report)
    );

    check(
        "Sensor heartbeat at 30 ms",
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_SENSOR, time_ms
        )
    );

    check(
        "Communication heartbeat at 30 ms",
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_COMMUNICATION, time_ms
        )
    );

    runtime_clock_advance_ms(10U);
    time_ms = runtime_clock_get_ms();

    check(
        "Fourth scheduled evaluation",
        runtime_scheduler_run(&report)
    );

    check(
        "Sensor heartbeat at 40 ms",
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_SENSOR, time_ms
        )
    );

    check(
        "Communication heartbeat at 40 ms",
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_COMMUNICATION, time_ms
        )
    );

    /* 8. ECU heartbeat remains absent. Advance to 50 ms. */

    runtime_clock_advance_ms(10U);
    time_ms = runtime_clock_get_ms();

    check(
        "Watchdog evaluation at ECU timeout",
        runtime_scheduler_run(&report)
    );

    check(
        "ECU watchdog timeout detected",
        report.timed_out_modules == 1U &&
        report.healthy_modules == 2U &&
        report.overall_status == SYSTEM_HEALTH_DEGRADED
    );

    check(
        "ECU enters SAFE mode",
        ecu_application_get_mode() == ECU_MODE_SAFE
    );

    check(
        "Critical watchdog fault becomes active",
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
        fault.active &&
        fault.severity == FAULT_SEVERITY_CRITICAL
    );

    check(
        "Watchdog fault occurrence count is one",
        fault.occurrence_count == 1U
    );

    /* 9. Restore ECU heartbeat at 51 ms. */

    runtime_clock_advance_ms(1U);
    time_ms = runtime_clock_get_ms();

    check(
        "ECU heartbeat restored",
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_ECU, time_ms
        )
    );

    /* 10. Evaluate at 60 ms. */

    runtime_clock_advance_ms(9U);

    check(
        "Health evaluation after heartbeat restoration",
        runtime_scheduler_run(&report)
    );

    check(
        "All watchdog monitors healthy again",
        report.healthy_modules == 3U &&
        report.timed_out_modules == 0U &&
        report.overall_status == SYSTEM_HEALTH_OK
    );

    check(
        "ECU remains in SAFE mode before recovery",
        ecu_application_get_mode() == ECU_MODE_SAFE
    );

    check(
        "Watchdog fault remains active before clearing",
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
        fault.active
    );

    /* 11. Explicit fault clearing and recovery. */

    check(
        "Explicit watchdog fault clearing",
        ecu_application_clear_fault(DIAG_WATCHDOG_TIMEOUT)
    );

    check(
        "Explicit ECU recovery request",
        ecu_application_request_recovery()
    );

    check(
        "ECU enters RECOVERY mode",
        ecu_application_get_mode() == ECU_MODE_RECOVERY
    );

    check(
        "Watchdog fault is inactive after clearing",
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &fault) &&
        !fault.active &&
        fault.occurrence_count == 1U
    );

    /* 12. Verify final scheduler state. */

    check(
        "Final scheduler evaluation count is six",
        runtime_scheduler_get_evaluation_count() == 6U
    );

    check(
        "Scheduler remains initialized",
        runtime_scheduler_is_initialized()
    );

    printf("\nTests run: %u\n", tests_passed + tests_failed);
    printf("Passed: %u\n", tests_passed);
    printf("Failed: %u\n", tests_failed);

    if (tests_failed == 0U) {
        printf("RESULT: ALL REAL INTEGRATION TESTS PASSED\n");
        return 0;
    }

    printf("RESULT: REAL INTEGRATION TESTS FAILED\n");
    return 1;
}
