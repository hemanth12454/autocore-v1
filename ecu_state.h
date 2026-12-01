#ifndef ECU_STATE_H
#define ECU_STATE_H

#include <stdint.h>
#include "ecu_diagnostics.h"

typedef enum {
    ECU_STATE_INIT = 0,
    ECU_STATE_NORMAL,
    ECU_STATE_WARNING,
    ECU_STATE_FAULT
} ecu_state_t;

void ecu_state_init(void);
void ecu_state_set_fault(void);
diagnostic_code_t ecu_state_update(int32_t temperature_c,
                                   int32_t speed_kmh);

ecu_state_t ecu_state_get(void);

#endif
