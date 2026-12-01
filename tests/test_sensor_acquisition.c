#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "sensor_types.h"
#include "temperature_sensor.h"
#include "speed_sensor.h"
#include "sensor_acquisition.h"

static uint32_t passed = 0U;
static uint32_t failed = 0U;

static void check(bool condition, const char *description)
{
    if (condition) {
        printf("PASS: %s\n", description);
        passed++;
    } else {
        printf("FAIL: %s\n", description);
        failed++;
    }
}

int main(void)
{
    vehicle_sensor_data_t data = {0};
    int32_t temperature = 0;

    sensor_acquisition_init();

    check(temperature_sensor_read(&temperature) &&
          temperature == 25,
          "Temperature sensor initializes to 25 C");

    check(sensor_acquisition_read(&data) &&
          data.temperature.available &&
          data.speed.available &&
          data.temperature.value == 25 &&
          data.speed.value == 0,
          "Both sensors provide initialized readings");

    temperature_sensor_set_sample(85, true);
    speed_sensor_set_sample(60, true);

    check(sensor_acquisition_read(&data) &&
          data.temperature.value == 85 &&
          data.speed.value == 60,
          "Both sensors provide updated readings");

    temperature_sensor_set_sample(85, false);

    check(!sensor_acquisition_read(&data) &&
          !data.temperature.available &&
          data.speed.available,
          "Temperature sensor unavailability is detected");

    temperature_sensor_set_sample(85, true);
    speed_sensor_set_sample(60, false);

    check(!sensor_acquisition_read(&data) &&
          data.temperature.available &&
          !data.speed.available,
          "Speed sensor unavailability is detected");

    check(!sensor_acquisition_read(NULL),
          "Null acquisition output pointer is rejected");
    check(!speed_sensor_read(NULL),
          "Speed sensor rejects NULL output pointer");
    check(!temperature_sensor_read(NULL),
          "Temperature sensor rejects NULL output pointer");
    printf("\nSensor acquisition results: "
           "%u passed, %u failed\n",
           passed, failed);

    return (failed == 0U) ? 0 : 1;
}
