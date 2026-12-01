#include "ecu_mode.h"

static ecu_mode_t current_mode = ECU_MODE_NORMAL;

void ecu_mode_init(void)
{
    current_mode = ECU_MODE_NORMAL;
}

void ecu_mode_update(diagnostic_code_t code)
{
    if (current_mode == ECU_MODE_SHUTDOWN) {
        return;
    }

    switch (code) {
        case DIAG_OK:
            if (current_mode == ECU_MODE_RECOVERY ||
                current_mode == ECU_MODE_DEGRADED) {
                current_mode = ECU_MODE_NORMAL;
            }
            break;

        case DIAG_TEMP_HIGH:
        case DIAG_SPEED_HIGH:
            if (current_mode != ECU_MODE_SAFE) {
                current_mode = ECU_MODE_DEGRADED;
            }
            break;

        case DIAG_TEMP_INVALID:
        case DIAG_SPEED_INVALID:
        case DIAG_TEMP_SENSOR_FAILURE:
        case DIAG_SPEED_SENSOR_FAILURE:
        case DIAG_WATCHDOG_TIMEOUT:
        default:
            current_mode = ECU_MODE_SAFE;
            break;
    }
}

bool ecu_mode_request_recovery(bool critical_fault_active)
{
    if (current_mode == ECU_MODE_SHUTDOWN ||
        current_mode == ECU_MODE_NORMAL ||
        critical_fault_active) {
        return false;
    }

    current_mode = ECU_MODE_RECOVERY;
    return true;
}

void ecu_mode_request_shutdown(void)
{
    current_mode = ECU_MODE_SHUTDOWN;
}

ecu_mode_t ecu_mode_get(void)
{
    return current_mode;
}
