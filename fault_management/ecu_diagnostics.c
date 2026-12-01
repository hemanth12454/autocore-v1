#include "ecu_diagnostics.h"

#define TEMP_LIMIT_C 100
#define SPEED_LIMIT 120

diagnostic_code_t diagnose_vehicle(int32_t temperature_c,
                                   int32_t speed_kmh)
{
    if (temperature_c < -40 || temperature_c > 150) {
        return DIAG_TEMP_INVALID;
    }

    if (speed_kmh < 0 || speed_kmh > 300) {
        return DIAG_SPEED_INVALID;
    }

    if (temperature_c >= TEMP_LIMIT_C) {
        return DIAG_TEMP_HIGH;
    }

    if (speed_kmh > SPEED_LIMIT) {
        return DIAG_SPEED_HIGH;
    }

    return DIAG_OK;
}

const char *diagnostic_message(diagnostic_code_t code)
{
    switch (code) {
        case DIAG_OK:
            return "Normal operation";
        case DIAG_TEMP_HIGH:
            return "Engine temperature warning";
        case DIAG_SPEED_HIGH:
            return "Vehicle speed warning";
        case DIAG_TEMP_INVALID:
            return "Invalid temperature reading";
        case DIAG_SPEED_INVALID:
            return "Invalid speed reading";
        case DIAG_TEMP_SENSOR_FAILURE:
            return "Temperature sensor unavailable";
        case DIAG_SPEED_SENSOR_FAILURE:
            return "Speed sensor unavailable";
        case DIAG_WATCHDOG_TIMEOUT:
            return "Watchdog timeout detected";
        default:
            return "Unknown diagnostic code";
    }
}
