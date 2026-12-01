#include "system_health_ecu.h"

#include "../ecu_application.h"
#include "../ecu_mode.h"
#include "../fault_manager.h"

void system_health_ecu_init(void)
{
    /*
     * Initialize the ECU application first because it initializes
     * the operating mode and fault manager.
     */
    ecu_application_init();

    /* Initialize the software watchdog and health monitor. */
    system_health_init();
}

bool system_health_ecu_register_module(
    watchdog_module_id_t module,
    uint32_t timeout_ms,
    uint32_t current_time_ms
)
{
    return system_health_register_module(
        module,
        timeout_ms,
        current_time_ms
    );
}

bool system_health_ecu_heartbeat(
    watchdog_module_id_t module,
    uint32_t current_time_ms
)
{
    return system_health_heartbeat(module, current_time_ms);
}

system_health_report_t system_health_ecu_evaluate(
    uint32_t current_time_ms
)
{
    system_health_report_t report;
    fault_record_t watchdog_fault;

    report = system_health_evaluate(current_time_ms);

    /*
     * Any module timeout is treated as a critical ECU condition.
     * Check the active fault before reporting to avoid increasing
     * its occurrence count on every health evaluation.
     */
    if (report.timed_out_modules > 0U) {

        if (!fault_manager_get(
                DIAG_WATCHDOG_TIMEOUT,
                &watchdog_fault
            ) || !watchdog_fault.active) {

            (void)fault_manager_report(DIAG_WATCHDOG_TIMEOUT);
        }

        /* A watchdog timeout must place the ECU into SAFE mode. */
        ecu_mode_update(DIAG_WATCHDOG_TIMEOUT);
    }

    return report;
}
