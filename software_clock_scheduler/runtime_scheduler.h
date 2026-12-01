#ifndef RUNTIME_SCHEDULER_H
#define RUNTIME_SCHEDULER_H

#include <stdbool.h>
#include <stdint.h>

#include "../watchdog_health_monitoring/system_health.h"
#include "runtime_scheduler_config.h"

bool runtime_scheduler_init(
    const runtime_scheduler_config_t *config
);

bool runtime_scheduler_run(
    system_health_report_t *report
);

uint32_t runtime_scheduler_get_evaluation_count(void);

bool runtime_scheduler_is_initialized(void);

#endif
