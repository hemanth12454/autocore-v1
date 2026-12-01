#ifndef SENSOR_TYPES_H
#define SENSOR_TYPES_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t value;
    bool available;
} sensor_sample_t;

typedef struct {
    sensor_sample_t temperature;
    sensor_sample_t speed;
} vehicle_sensor_data_t;

#endif
