#ifndef ECU_COMMUNICATION_H
#define ECU_COMMUNICATION_H

#include <stdbool.h>

#include "sensor_types.h"
#include "ecu_diagnostics.h"

void ecu_communication_init(void);

diagnostic_code_t ecu_communication_process(
    const vehicle_sensor_data_t *data
);

#endif
