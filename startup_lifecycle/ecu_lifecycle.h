#ifndef ECU_LIFECYCLE_H
#define ECU_LIFECYCLE_H

#include <stdbool.h>

typedef enum {
    ECU_LIFECYCLE_RESET = 0,
    ECU_LIFECYCLE_STARTUP,
    ECU_LIFECYCLE_SELF_TEST,
    ECU_LIFECYCLE_ACTIVE,
    ECU_LIFECYCLE_FAILED,
    ECU_LIFECYCLE_SHUTDOWN,
    ECU_LIFECYCLE_HALTED,
    ECU_LIFECYCLE_RECOVERY
} ecu_lifecycle_state_t;

void ecu_lifecycle_init(void);

bool ecu_lifecycle_begin_startup(void);
bool ecu_lifecycle_begin_self_test(void);
bool ecu_lifecycle_complete_self_test(bool passed);

bool ecu_lifecycle_begin_recovery(
    bool startup_issue_resolved,
    bool critical_fault_active
);

bool ecu_lifecycle_complete_recovery(bool passed);

bool ecu_lifecycle_request_shutdown(void);
bool ecu_lifecycle_complete_shutdown(void);

ecu_lifecycle_state_t ecu_lifecycle_get_state(void);

#endif
