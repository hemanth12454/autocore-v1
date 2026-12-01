#include <stddef.h>

#include "runtime_supervisor.h"

#include "runtime_supervisor_config.h"
#include "../watchdog_health_monitoring/system_health_ecu.h"

static bool supervisor_initialized = false;

static bool runtime_supervisor_valid_module(
    watchdog_module_id_t module
)
{
    return (
        module == WATCHDOG_MODULE_ECU ||
        module == WATCHDOG_MODULE_SENSOR ||
        module == WATCHDOG_MODULE_COMMUNICATION
    );
}

bool runtime_supervisor_init(
    const runtime_supervisor_config_t *config,
    uint32_t current_time_ms
)
{
    if (supervisor_initialized || config == NULL) {
        return false;
    }

    if (config->ecu_timeout_ms == 0U ||
        config->sensor_timeout_ms == 0U ||
        config->communication_timeout_ms == 0U) {
        return false;
    }

    /*
     * Initialize only the health-monitor subsystem.
     * Do not reinitialize the ECU application.
     */
    system_health_init();

    if (!system_health_ecu_register_module(
            WATCHDOG_MODULE_ECU,
            config->ecu_timeout_ms,
            current_time_ms)) {
        return false;
    }

    if (!system_health_ecu_register_module(
            WATCHDOG_MODULE_SENSOR,
            config->sensor_timeout_ms,
            current_time_ms)) {
        return false;
    }

    if (!system_health_ecu_register_module(
            WATCHDOG_MODULE_COMMUNICATION,
            config->communication_timeout_ms,
            current_time_ms)) {
        return false;
    }

    supervisor_initialized = true;

    return true;
}

bool runtime_supervisor_report_heartbeat(
    watchdog_module_id_t module,
    uint32_t current_time_ms
)
{
    if (!supervisor_initialized) {
        return false;
    }

    if (!runtime_supervisor_valid_module(module)) {
        return false;
    }

    return system_health_ecu_heartbeat(
        module,
        current_time_ms
    );
}

system_health_report_t runtime_supervisor_evaluate(
    uint32_t current_time_ms
)
{
    system_health_report_t report = {
        0U,
        0U,
        0U,
        SYSTEM_HEALTH_UNKNOWN
    };

    if (!supervisor_initialized) {
        return report;
    }

    return system_health_ecu_evaluate(current_time_ms);
}
