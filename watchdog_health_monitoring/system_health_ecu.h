#ifndef SYSTEM_HEALTH_ECU_H
#define SYSTEM_HEALTH_ECU_H

#include <stdbool.h>
#include <stdint.h>

#include "system_health.h"

void system_health_ecu_init(void);

bool system_health_ecu_register_module(
    watchdog_module_id_t module,
    uint32_t timeout_ms,
    uint32_t current_time_ms
);

bool system_health_ecu_heartbeat(
    watchdog_module_id_t module,
    uint32_t current_time_ms
);

system_health_report_t system_health_ecu_evaluate(
    uint32_t current_time_ms
);

#endif
