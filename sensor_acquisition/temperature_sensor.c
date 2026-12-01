#include <stddef.h>
#include "temperature_sensor.h"

static int32_t simulated_temperature_c = 25;
static bool sensor_available = true;

void temperature_sensor_init(void)
{
    simulated_temperature_c = 25;
    sensor_available = true;
}

void temperature_sensor_set_sample(
    int32_t temperature_c,
    bool available)
{
    simulated_temperature_c = temperature_c;
    sensor_available = available;
}

bool temperature_sensor_read(int32_t *temperature_c)
{
    if (temperature_c == NULL || !sensor_available) {
        return false;
    }

    *temperature_c = simulated_temperature_c;

    return true;
}
