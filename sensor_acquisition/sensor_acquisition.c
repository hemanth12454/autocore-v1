#include "sensor_acquisition.h"

#include <stddef.h>

#include "temperature_sensor.h"
#include "speed_sensor.h"

void sensor_acquisition_init(void)
{
    temperature_sensor_init();
    speed_sensor_init();
}

bool sensor_acquisition_read(vehicle_sensor_data_t *data)
{
    if (data == NULL) {
        return false;
    }

    data->temperature.available =
        temperature_sensor_read(&data->temperature.value);

    data->speed.available =
        speed_sensor_read(&data->speed.value);

    return data->temperature.available &&
           data->speed.available;
}
