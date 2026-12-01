#ifndef RUNTIME_SUPERVISOR_CONFIG_H
#define RUNTIME_SUPERVISOR_CONFIG_H

#include <stdint.h>

typedef struct {
    uint32_t ecu_timeout_ms;
    uint32_t sensor_timeout_ms;
    uint32_t communication_timeout_ms;
} runtime_supervisor_config_t;

#endif
