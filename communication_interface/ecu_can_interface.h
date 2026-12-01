#ifndef ECU_CAN_INTERFACE_H
#define ECU_CAN_INTERFACE_H

#include <stdbool.h>

#include "sensor_types.h"
#include "ecu_diagnostics.h"
#include "ecu_state.h"

bool ecu_can_transmit_sensor_data(
    const vehicle_sensor_data_t *data
);

bool ecu_can_transmit_status(
    ecu_state_t state,
    diagnostic_code_t diagnostic
);

#endif
