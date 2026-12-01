#ifndef ECU_STARTUP_H
#define ECU_STARTUP_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t ecu_timeout_ms;
    uint32_t sensor_timeout_ms;
    uint32_t communication_timeout_ms;
} ecu_startup_config_t;

/* Initialize all required ECU subsystems and execute startup checks. */
bool ecu_startup_run(
    const ecu_startup_config_t *config,
    uint32_t current_time_ms
);

#endif
