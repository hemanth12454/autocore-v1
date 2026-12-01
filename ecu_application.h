#ifndef ECU_APPLICATION_H
#define ECU_APPLICATION_H

#include <stdbool.h>
#include <stdint.h>

#include "ecu_diagnostics.h"
#include "ecu_mode.h"
#include "sensor_types.h"

void ecu_application_init(void);

diagnostic_code_t ecu_application_process(
    int32_t temperature_c,
    int32_t speed_kmh
);

diagnostic_code_t ecu_application_process_sensor_data(
    const vehicle_sensor_data_t *data
);

bool ecu_application_clear_fault(diagnostic_code_t code);


ecu_mode_t ecu_application_get_mode(void);
bool ecu_application_request_recovery(void);
void ecu_application_request_shutdown(void);

#endif
