#ifndef SYSTEM_HEALTH_H
#define SYSTEM_HEALTH_H

#include <stdbool.h>
#include <stdint.h>

#include "watchdog.h"

typedef enum {
    SYSTEM_HEALTH_UNKNOWN = 0,
    SYSTEM_HEALTH_OK,
    SYSTEM_HEALTH_DEGRADED,
    SYSTEM_HEALTH_CRITICAL
} system_health_status_t;

typedef struct {
    uint32_t registered_modules;
    uint32_t healthy_modules;
    uint32_t timed_out_modules;
    system_health_status_t overall_status;
} system_health_report_t;

void system_health_init(void);

bool system_health_register_module(
    watchdog_module_id_t module,
    uint32_t timeout_ms,
    uint32_t current_time_ms
);

bool system_health_heartbeat(
    watchdog_module_id_t module,
    uint32_t current_time_ms
);

system_health_report_t system_health_evaluate(
    uint32_t current_time_ms
);

#endif
