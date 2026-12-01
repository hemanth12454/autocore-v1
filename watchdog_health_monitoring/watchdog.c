#include "watchdog.h"

static watchdog_monitor_t monitors[WATCHDOG_MAX_MODULES];

static bool valid_module(watchdog_module_id_t module)
{
    return ((uint32_t)module < WATCHDOG_MAX_MODULES);
}

void watchdog_init(void)
{
    uint32_t i;

    for (i = 0U; i < WATCHDOG_MAX_MODULES; i++) {
        monitors[i].last_heartbeat_ms = 0U;
        monitors[i].timeout_ms = 0U;
        monitors[i].status = WATCHDOG_STATUS_UNREGISTERED;
        monitors[i].registered = false;
    }
}

bool watchdog_register(
    watchdog_module_id_t module,
    uint32_t timeout_ms,
    uint32_t current_time_ms)
{
    watchdog_monitor_t *monitor;

    if (!valid_module(module) || timeout_ms == 0U) {
        return false;
    }

    monitor = &monitors[(uint32_t)module];

    monitor->last_heartbeat_ms = current_time_ms;
    monitor->timeout_ms = timeout_ms;
    monitor->status = WATCHDOG_STATUS_HEALTHY;
    monitor->registered = true;

    return true;
}

bool watchdog_heartbeat(
    watchdog_module_id_t module,
    uint32_t current_time_ms)
{
    watchdog_monitor_t *monitor;

    if (!valid_module(module)) {
        return false;
    }

    monitor = &monitors[(uint32_t)module];

    if (!monitor->registered) {
        return false;
    }

    monitor->last_heartbeat_ms = current_time_ms;
    monitor->status = WATCHDOG_STATUS_HEALTHY;

    return true;
}

void watchdog_check(uint32_t current_time_ms)
{
    uint32_t i;

    for (i = 0U; i < WATCHDOG_MAX_MODULES; i++) {
        watchdog_monitor_t *monitor = &monitors[i];
        uint32_t elapsed_ms;

        if (!monitor->registered) {
            continue;
        }

        elapsed_ms =
            current_time_ms - monitor->last_heartbeat_ms;

        if (elapsed_ms >= monitor->timeout_ms) {
            monitor->status = WATCHDOG_STATUS_TIMEOUT;
        } else {
            monitor->status = WATCHDOG_STATUS_HEALTHY;
        }
    }
}

watchdog_status_t watchdog_get_status(
    watchdog_module_id_t module)
{
    if (!valid_module(module)) {
        return WATCHDOG_STATUS_UNREGISTERED;
    }

    return monitors[(uint32_t)module].status;
}

bool watchdog_is_healthy(watchdog_module_id_t module)
{
    return watchdog_get_status(module) ==
           WATCHDOG_STATUS_HEALTHY;
}
