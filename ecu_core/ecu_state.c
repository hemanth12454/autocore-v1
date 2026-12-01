 
#include "ecu_state.h"

static ecu_state_t current_state = ECU_STATE_INIT;

void ecu_state_init(void)
{
    current_state = ECU_STATE_INIT;
}
void ecu_state_set_fault(void)
{
    current_state = ECU_STATE_FAULT;
}
diagnostic_code_t ecu_state_update(int32_t temperature_c,
                                   int32_t speed_kmh)
{
    diagnostic_code_t diagnostic =
        diagnose_vehicle(temperature_c, speed_kmh);

    switch (diagnostic) {
        case DIAG_OK:
            current_state = ECU_STATE_NORMAL;
            break;

        case DIAG_TEMP_HIGH:
        case DIAG_SPEED_HIGH:
            current_state = ECU_STATE_WARNING;
            break;

        case DIAG_TEMP_INVALID:
        case DIAG_SPEED_INVALID:
        default:
            current_state = ECU_STATE_FAULT;
            break;
    }

    return diagnostic;
}

ecu_state_t ecu_state_get(void)
{
    return current_state;
}

