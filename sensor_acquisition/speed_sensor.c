#include "speed_sensor.h"

#include <stddef.h>

static int32_t simulated_speed_kmh = 0;
static bool sensor_available = true;

void speed_sensor_init(void)
{
    simulated_speed_kmh = 0;
    sensor_available = true;
}

void speed_sensor_set_sample(
    int32_t speed_kmh,
    bool available)
{
    simulated_speed_kmh = speed_kmh;
    sensor_available = available;
}

bool speed_sensor_read(int32_t *speed_kmh)
{
    if (speed_kmh == NULL || !sensor_available) {
        return false;
    }

    *speed_kmh = simulated_speed_kmh;

    return true;
}
