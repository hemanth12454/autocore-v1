#ifndef TEMPERATURE_SENSOR_H
#define TEMPERATURE_SENSOR_H

#include <stdbool.h>
#include <stdint.h>

void temperature_sensor_init(void);

void temperature_sensor_set_sample(
    int32_t temperature_c,
    bool available
);

bool temperature_sensor_read(int32_t *temperature_c);

#endif
