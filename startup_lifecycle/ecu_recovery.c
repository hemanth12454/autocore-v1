#include "ecu_recovery.h"

#include "ecu_lifecycle.h"

#include "../ecu_application.h"
#include "../ecu_mode.h"
#include "../fault_manager.h"
#include "../ecu_diagnostics.h"

static bool critical_fault_active(void)
{
    fault_record_t record;

    for (diagnostic_code_t code = DIAG_TEMP_HIGH;
         code <= DIAG_WATCHDOG_TIMEOUT;
         code = (diagnostic_code_t)(code + 1)) {

        if (fault_manager_get(code, &record) &&
            record.active &&
            record.severity == FAULT_SEVERITY_CRITICAL) {
            return true;
        }
    }

    return false;
}

bool ecu_recovery_begin(bool startup_issue_resolved)
{
    bool critical_active;
    ecu_mode_t current_mode;

    if (!startup_issue_resolved) {
        return false;
    }

    if (ecu_lifecycle_get_state() != ECU_LIFECYCLE_FAILED) {
        return false;
    }

    critical_active = critical_fault_active();

    if (critical_active) {
        return false;
    }

    current_mode = ecu_application_get_mode();

    /* A shutdown operating mode must never be recovered. */
    if (current_mode == ECU_MODE_SHUTDOWN) {
        return false;
    }

    /*
     * If M7 is already NORMAL, no operating-mode recovery
     * is necessary. Otherwise use its existing recovery API.
     */
    if (current_mode != ECU_MODE_NORMAL) {
        if (!ecu_application_request_recovery()) {
            return false;
        }
    }

    return ecu_lifecycle_begin_recovery(
        startup_issue_resolved,
        critical_active
    );
}

bool ecu_recovery_complete(bool readiness_checks_passed)
{
    return ecu_lifecycle_complete_recovery(
        readiness_checks_passed
    );
}
