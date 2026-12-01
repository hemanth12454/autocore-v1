#ifndef ECU_MODE_H
#define ECU_MODE_H

#include <stdbool.h>
#include "ecu_diagnostics.h"

typedef enum {
    ECU_MODE_NORMAL = 0,
    ECU_MODE_DEGRADED,
    ECU_MODE_SAFE,
    ECU_MODE_RECOVERY,
    ECU_MODE_SHUTDOWN
} ecu_mode_t;

void ecu_mode_init(void);
void ecu_mode_update(diagnostic_code_t code);
bool ecu_mode_request_recovery(bool critical_fault_active);
void ecu_mode_request_shutdown(void);
ecu_mode_t ecu_mode_get(void);

#endif
