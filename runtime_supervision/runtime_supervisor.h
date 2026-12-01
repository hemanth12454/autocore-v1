#ifndef RUNTIME_SUPERVISOR_H
#define RUNTIME_SUPERVISOR_H

#include <stdbool.h>
#include <stdint.h>

#include "../watchdog_health_monitoring/system_health.h"
#include "runtime_supervisor_config.h"

bool runtime_supervisor_init(
    const runtime_supervisor_config_t *config,
    uint32_t current_time_ms
);

bool runtime_supervisor_report_heartbeat(
    watchdog_module_id_t module,
    uint32_t current_time_ms
);

system_health_report_t runtime_supervisor_evaluate(
    uint32_t current_time_ms
);

#endif
