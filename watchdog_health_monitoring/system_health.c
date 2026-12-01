#include "system_health.h"

void system_health_init(void)
{
    watchdog_init();
}

bool system_health_register_module(
    watchdog_module_id_t module,
    uint32_t timeout_ms,
    uint32_t current_time_ms)
{
    return watchdog_register(
        module,
        timeout_ms,
        current_time_ms
    );
}

bool system_health_heartbeat(
    watchdog_module_id_t module,
    uint32_t current_time_ms)
{
    return watchdog_heartbeat(module, current_time_ms);
}

system_health_report_t system_health_evaluate(
    uint32_t current_time_ms)
{
    system_health_report_t report = {0U, 0U, 0U,
                                     SYSTEM_HEALTH_UNKNOWN};

    uint32_t i;

    watchdog_check(current_time_ms);

    for (i = 0U; i < WATCHDOG_MAX_MODULES; i++) {
        watchdog_status_t status =
            watchdog_get_status((watchdog_module_id_t)i);

        if (status == WATCHDOG_STATUS_UNREGISTERED) {
            continue;
        }

        report.registered_modules++;

        if (status == WATCHDOG_STATUS_HEALTHY) {
            report.healthy_modules++;
        } else if (status == WATCHDOG_STATUS_TIMEOUT) {
            report.timed_out_modules++;
        }
    }

    if (report.registered_modules == 0U) {
        report.overall_status = SYSTEM_HEALTH_UNKNOWN;
    } else if (report.timed_out_modules == 0U) {
        report.overall_status = SYSTEM_HEALTH_OK;
    } else if (report.healthy_modules > 0U) {
        report.overall_status = SYSTEM_HEALTH_DEGRADED;
    } else {
        report.overall_status = SYSTEM_HEALTH_CRITICAL;
    }

    return report;
}
