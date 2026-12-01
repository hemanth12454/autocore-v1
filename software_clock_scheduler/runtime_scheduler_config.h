#ifndef RUNTIME_SCHEDULER_CONFIG_H
#define RUNTIME_SCHEDULER_CONFIG_H

#include <stdint.h>

#include "runtime_supervisor_config.h"

typedef struct {
    uint32_t evaluation_interval_ms;
    runtime_supervisor_config_t supervisor;
} runtime_scheduler_config_t;

#endif
