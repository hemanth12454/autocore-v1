#ifndef ECU_RECOVERY_H
#define ECU_RECOVERY_H

#include <stdbool.h>

/*
 * Attempt recovery after the startup problem has been corrected.
 * Recovery is rejected if an active critical fault remains.
 */
bool ecu_recovery_begin(bool startup_issue_resolved);

/* Complete recovery after readiness checks. */
bool ecu_recovery_complete(bool readiness_checks_passed);

#endif
