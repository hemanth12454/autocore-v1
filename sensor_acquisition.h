#ifndef SENSOR_ACQUISITION_H
#define SENSOR_ACQUISITION_H

#include <stdbool.h>

#include "sensor_types.h"

void sensor_acquisition_init(void);

bool sensor_acquisition_read(vehicle_sensor_data_t *data);

#endif
