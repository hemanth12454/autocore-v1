#include <stdbool.h>
#include <stdint.h>

#include "../ecu_application.h"
#include "../ecu_diagnostics.h"
#include "../ecu_mode.h"
#include "../ecu_state.h"
#include "../sensor_acquisition.h"
#include "../fault_manager.h"

#include "../watchdog_health_monitoring/watchdog.h"
#include "../watchdog_health_monitoring/system_health.h"

#include "../startup_lifecycle/ecu_lifecycle.h"
#include "../startup_lifecycle/ecu_startup.h"
#include "../startup_lifecycle/ecu_shutdown.h"

#include "../runtime_supervision/runtime_supervisor.h"

#include "../software_clock_scheduler/runtime_clock.h"
#include "../software_clock_scheduler/runtime_scheduler.h"
#include "../software_clock_scheduler/runtime_scheduler_config.h"

volatile uint32_t integrated_test_passed = 0U;
volatile uint32_t integrated_test_failed = 0U;
volatile uint32_t integrated_test_complete = 0U;

volatile uint32_t integrated_final_health_status = 0U;
volatile uint32_t integrated_final_ecu_mode = 0U;
volatile uint32_t integrated_final_diagnostic_state = 0U;
volatile uint32_t integrated_final_lifecycle_state = 0U;
volatile uint32_t integrated_final_fault_active = 0U;
volatile uint32_t integrated_final_evaluation_count = 0U;
volatile uint32_t integrated_final_clock_ms = 0U;

static void check_result(bool passed)
{
    if (passed) {
        integrated_test_passed++;
    } else {
        integrated_test_failed++;
    }
}

void main(void)
{
    ecu_startup_config_t startup_config = {
        15U, 100U, 75U
    };

    runtime_scheduler_config_t scheduler_config = {
        10U,
        {15U, 100U, 75U}
    };

    system_health_report_t report = {
        0U, 0U, 0U, SYSTEM_HEALTH_UNKNOWN
    };

    vehicle_sensor_data_t sensor_data = {0};
    fault_record_t watchdog_fault = {0};

    /* -------------------------------------------------
     * Scenario A: M9 lifecycle recovery verification.
     * ------------------------------------------------- */

    ecu_lifecycle_init();

    check_result(ecu_lifecycle_begin_startup());
    check_result(ecu_lifecycle_begin_self_test());

    check_result(
        ecu_lifecycle_complete_self_test(false)
    );

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_FAILED
    );

    check_result(
        ecu_lifecycle_begin_recovery(true, false)
    );

    check_result(
        ecu_lifecycle_complete_recovery(true)
    );

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_ACTIVE
    );

    /* -------------------------------------------------
     * Scenario B: Full ECU startup and runtime.
     * Startup initializes the ECU application, sensors,
     * communication and initial watchdog registrations.
     * ------------------------------------------------- */

    check_result(
        ecu_startup_run(&startup_config, 0U)
    );

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_ACTIVE
    );

    /* Initialize M11 software clock and scheduler. */
    runtime_clock_init(0U);

    check_result(
        runtime_scheduler_init(&scheduler_config)
    );

    check_result(runtime_scheduler_is_initialized());

    /* Verify simulated sensor acquisition and processing. */
    check_result(sensor_acquisition_read(&sensor_data));

    check_result(
        ecu_application_process_sensor_data(&sensor_data)
        == DIAG_OK
    );

    /* Initial runtime heartbeats. */
    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_ECU, 0U
        )
    );

    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_SENSOR, 0U
        )
    );

    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_COMMUNICATION, 0U
        )
    );

    /* Run at 10, 20, 30 and 40 ms with all heartbeats. */
    for (uint32_t time_ms = 10U; time_ms <= 40U; time_ms += 10U) {

        check_result(runtime_clock_advance_ms(10U));

        check_result(
            runtime_supervisor_report_heartbeat(
                WATCHDOG_MODULE_ECU, time_ms
            )
        );

        check_result(
            runtime_supervisor_report_heartbeat(
                WATCHDOG_MODULE_SENSOR, time_ms
            )
        );

        check_result(
            runtime_supervisor_report_heartbeat(
                WATCHDOG_MODULE_COMMUNICATION, time_ms
            )
        );

        check_result(runtime_scheduler_run(&report));
    }

    /* At 60 ms, deliberately withhold the ECU heartbeat. */
    check_result(runtime_clock_advance_ms(10U));
    check_result(runtime_clock_advance_ms(10U));

    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_SENSOR, 60U
        )
    );

    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_COMMUNICATION, 60U
        )
    );

    check_result(runtime_scheduler_run(&report));

    check_result(report.timed_out_modules > 0U);
    check_result(report.overall_status != SYSTEM_HEALTH_OK);

    check_result(
        ecu_application_get_mode() == ECU_MODE_SAFE
    );

    check_result(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &watchdog_fault)
    );

    check_result(watchdog_fault.active);

    /* Restore ECU heartbeat after timeout. */
    check_result(
        runtime_supervisor_report_heartbeat(
            WATCHDOG_MODULE_ECU, 61U
        )
    );

    /* Fault clearing is explicit; heartbeat alone is insufficient. */
    check_result(
        ecu_application_clear_fault(DIAG_WATCHDOG_TIMEOUT)
    );

    check_result(
        ecu_application_request_recovery()
    );

    check_result(
        ecu_application_get_mode() == ECU_MODE_RECOVERY
    );

    check_result(
        fault_manager_get(DIAG_WATCHDOG_TIMEOUT, &watchdog_fault)
    );

    check_result(!watchdog_fault.active);

    /* Verify orderly lifecycle and ECU shutdown. */
    check_result(ecu_shutdown_request());

    ecu_application_request_shutdown();

    check_result(
        ecu_application_get_mode() == ECU_MODE_SHUTDOWN
    );

    check_result(
        ecu_state_get() == ECU_STATE_NORMAL
    );

    check_result(ecu_shutdown_complete());

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_HALTED
    );

    /* Export final values for GDB inspection. */
    integrated_final_health_status = report.overall_status;
    integrated_final_ecu_mode = ecu_application_get_mode();
    integrated_final_diagnostic_state = (uint32_t)ecu_state_get();
    integrated_final_lifecycle_state = ecu_lifecycle_get_state();
    integrated_final_fault_active = watchdog_fault.active ? 1U : 0U;
    integrated_final_evaluation_count =
        runtime_scheduler_get_evaluation_count();
    integrated_final_clock_ms = runtime_clock_get_ms();

    integrated_test_complete = 1U;

    for (;;) {
        __asm volatile ("nop");
    }
}
