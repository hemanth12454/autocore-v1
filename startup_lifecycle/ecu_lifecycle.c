#include "ecu_lifecycle.h"

static ecu_lifecycle_state_t current_lifecycle_state =
    ECU_LIFECYCLE_RESET;

void ecu_lifecycle_init(void)
{
    current_lifecycle_state = ECU_LIFECYCLE_RESET;
}

bool ecu_lifecycle_begin_startup(void)
{
    if (current_lifecycle_state != ECU_LIFECYCLE_RESET) {
        return false;
    }

    current_lifecycle_state = ECU_LIFECYCLE_STARTUP;
    return true;
}

bool ecu_lifecycle_begin_self_test(void)
{
    if (current_lifecycle_state != ECU_LIFECYCLE_STARTUP) {
        return false;
    }

    current_lifecycle_state = ECU_LIFECYCLE_SELF_TEST;
    return true;
}

bool ecu_lifecycle_complete_self_test(bool passed)
{
    if (current_lifecycle_state != ECU_LIFECYCLE_SELF_TEST) {
        return false;
    }

    current_lifecycle_state = passed
        ? ECU_LIFECYCLE_ACTIVE
        : ECU_LIFECYCLE_FAILED;

    return true;
}

bool ecu_lifecycle_begin_recovery(
    bool startup_issue_resolved,
    bool critical_fault_active
)
{
    if (current_lifecycle_state != ECU_LIFECYCLE_FAILED ||
        !startup_issue_resolved ||
        critical_fault_active) {
        return false;
    }

    current_lifecycle_state = ECU_LIFECYCLE_RECOVERY;
    return true;
}

bool ecu_lifecycle_complete_recovery(bool passed)
{
    if (current_lifecycle_state != ECU_LIFECYCLE_RECOVERY) {
        return false;
    }

    if (passed) {
        current_lifecycle_state = ECU_LIFECYCLE_ACTIVE;
        return true;
    }

    current_lifecycle_state = ECU_LIFECYCLE_FAILED;
    return false;
}

bool ecu_lifecycle_request_shutdown(void)
{
    if (current_lifecycle_state == ECU_LIFECYCLE_RESET ||
        current_lifecycle_state == ECU_LIFECYCLE_HALTED ||
        current_lifecycle_state == ECU_LIFECYCLE_SHUTDOWN) {
        return false;
    }

    current_lifecycle_state = ECU_LIFECYCLE_SHUTDOWN;
    return true;
}

bool ecu_lifecycle_complete_shutdown(void)
{
    if (current_lifecycle_state != ECU_LIFECYCLE_SHUTDOWN) {
        return false;
    }

    current_lifecycle_state = ECU_LIFECYCLE_HALTED;
    return true;
}

ecu_lifecycle_state_t ecu_lifecycle_get_state(void)
{
    return current_lifecycle_state;
}
