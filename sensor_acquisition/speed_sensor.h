#ifndef SPEED_SENSOR_H
#define SPEED_SENSOR_H

#include <stdbool.h>
#include <stdint.h>

void speed_sensor_init(void);

void speed_sensor_set_sample(
    int32_t speed_kmh,
    bool available
);

bool speed_sensor_read(int32_t *speed_kmh);

#endif
