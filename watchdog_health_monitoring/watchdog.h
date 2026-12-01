#ifndef WATCHDOG_H
#define WATCHDOG_H

#include <stdbool.h>
#include <stdint.h>

#define WATCHDOG_MAX_MODULES 8U

typedef enum {
    WATCHDOG_MODULE_ECU = 0,
    WATCHDOG_MODULE_SENSOR,
    WATCHDOG_MODULE_DIAGNOSTICS,
    WATCHDOG_MODULE_COMMUNICATION,
    WATCHDOG_MODULE_LOGGER
} watchdog_module_id_t;

typedef enum {
    WATCHDOG_STATUS_UNREGISTERED = 0,
    WATCHDOG_STATUS_HEALTHY,
    WATCHDOG_STATUS_TIMEOUT
} watchdog_status_t;

typedef struct {
    uint32_t last_heartbeat_ms;
    uint32_t timeout_ms;
    watchdog_status_t status;
    bool registered;
} watchdog_monitor_t;

void watchdog_init(void);

bool watchdog_register(
    watchdog_module_id_t module,
    uint32_t timeout_ms,
    uint32_t current_time_ms
);

bool watchdog_heartbeat(
    watchdog_module_id_t module,
    uint32_t current_time_ms
);

void watchdog_check(uint32_t current_time_ms);

watchdog_status_t watchdog_get_status(
    watchdog_module_id_t module
);

bool watchdog_is_healthy(
    watchdog_module_id_t module
);

#endif
