#ifndef ECU_DIAGNOSTICS_H
#define ECU_DIAGNOSTICS_H

#include <stdint.h>

typedef enum {
    DIAG_OK = 0,
    DIAG_TEMP_HIGH,
    DIAG_SPEED_HIGH,
    DIAG_TEMP_INVALID,
    DIAG_SPEED_INVALID,
    DIAG_TEMP_SENSOR_FAILURE,
    DIAG_SPEED_SENSOR_FAILURE,
    DIAG_WATCHDOG_TIMEOUT
} diagnostic_code_t;
diagnostic_code_t diagnose_vehicle(int32_t temperature_c,
                                   int32_t speed_kmh);

const char *diagnostic_message(diagnostic_code_t code);

#endif
