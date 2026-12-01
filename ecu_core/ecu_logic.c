#include <stdint.h>

#define TEMP_LIMIT_C 100
#define SPEED_LIMIT 120

typedef enum {
    ECU_NORMAL = 0,
    ECU_WARNING = 1,
    ECU_FAULT = 2
} ecu_state_t;

ecu_state_t check_vehicle(int32_t temperature_c,
                          int32_t speed_kmh)
{
    if (temperature_c < -40 || temperature_c > 150 ||
        speed_kmh < 0 || speed_kmh > 300) {
        return ECU_FAULT;
    }

    if (temperature_c >= TEMP_LIMIT_C ||
        speed_kmh > SPEED_LIMIT) {
        return ECU_WARNING;
    }

    return ECU_NORMAL;
}
