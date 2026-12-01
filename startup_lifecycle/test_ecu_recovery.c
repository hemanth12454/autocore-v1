#include <stdio.h>
#include <stdbool.h>
#include "../fault_manager.h"
#include "../ecu_diagnostics.h"
#include "ecu_lifecycle.h"
#include "ecu_recovery.h"

#include "../ecu_application.h"
#include "../ecu_mode.h"

static unsigned int passed = 0U;
static unsigned int failed = 0U;

static void check(bool condition, const char *description)
{
    if (condition) {
        printf("[PASS] %s\n", description);
        passed++;
    } else {
        printf("[FAIL] %s\n", description);
        failed++;
    }
}

static void prepare_failed_lifecycle(void)
{
    ecu_lifecycle_init();

    (void)ecu_lifecycle_begin_startup();
    (void)ecu_lifecycle_begin_self_test();
    (void)ecu_lifecycle_complete_self_test(false);
}

int main(void)
{
    printf("===== M9 ECU RECOVERY TESTS =====\n\n");

    /* Test 1: Successful recovery without an active critical fault. */
    ecu_application_init();
    prepare_failed_lifecycle();

    check(
        ecu_recovery_begin(true),
        "Recovery begins after startup issue is resolved"
    );

    check(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_RECOVERY,
        "Lifecycle enters RECOVERY"
    );

    check(
        ecu_recovery_complete(true),
        "Successful recovery completes"
    );

    check(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_ACTIVE,
        "Successful recovery returns lifecycle to ACTIVE"
    );

    /* Test 2: Recovery is rejected if the problem remains. */
    prepare_failed_lifecycle();

    check(
        !ecu_recovery_begin(false),
        "Recovery rejected when startup issue remains"
    );

    check(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_FAILED,
        "Rejected recovery preserves FAILED state"
    );

    /* Test 3: Failed readiness checks return lifecycle to FAILED. */
    check(
        ecu_recovery_begin(true),
        "Recovery can be retried after correction"
    );

    check(
        !ecu_recovery_complete(false),
        "Failed readiness checks report unsuccessful recovery"
    );

    check(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_FAILED,
        "Failed recovery returns lifecycle to FAILED"
    );

    /* Test 4: Recovery is rejected outside FAILED. */
    ecu_lifecycle_init();

    check(
        !ecu_recovery_begin(true),
        "Recovery rejected from RESET"
    );

    /* Test 5: Existing M7 shutdown latch remains protected. */
    ecu_application_init();
    ecu_application_request_shutdown();
    prepare_failed_lifecycle();

    /*
     * The lifecycle has failed, but M7 remains in SHUTDOWN.
     * Recovery must not override the M7 shutdown latch.
     */
    check(
        !ecu_recovery_begin(true),
        "Recovery rejected when M7 operating mode is SHUTDOWN"
    );

    check(
        ecu_application_get_mode() == ECU_MODE_SHUTDOWN,
        "M7 shutdown latch remains preserved"
    );
    /* Test 6: Active critical fault blocks recovery. */
    ecu_application_init();

    diagnostic_code_t diagnostic =
        ecu_application_process(200, 60);

    fault_record_t critical_fault;

    check(
        diagnostic == DIAG_TEMP_INVALID,
        "Invalid temperature generates critical diagnostic"
    );

    check(
        fault_manager_get(
            DIAG_TEMP_INVALID,
            &critical_fault
        ) &&
        critical_fault.active &&
        critical_fault.severity == FAULT_SEVERITY_CRITICAL,
        "Critical fault is active in fault manager"
    );

    prepare_failed_lifecycle();

    check(
        !ecu_recovery_begin(true),
        "Recovery rejected while critical fault is active"
    );

    check(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_FAILED,
        "Critical fault preserves FAILED lifecycle state"
    );

    check(
        ecu_application_get_mode() == ECU_MODE_SAFE,
        "M7 operating mode remains SAFE"
    );
    /* Test 7: Recover from SAFE after clearing the critical fault. */
    ecu_application_init();

    diagnostic = ecu_application_process(200, 60);

    check(
        diagnostic == DIAG_TEMP_INVALID,
        "Critical diagnostic places ECU into SAFE before recovery"
    );

    check(
        fault_manager_clear(DIAG_TEMP_INVALID),
        "Critical fault can be cleared"
    );

    check(
        ecu_application_get_mode() == ECU_MODE_SAFE,
        "Clearing critical fault preserves SAFE operating mode"
    );

    prepare_failed_lifecycle();

    check(
        ecu_recovery_begin(true),
        "Recovery succeeds from SAFE after critical fault is cleared"
    );

    check(
        ecu_application_get_mode() == ECU_MODE_RECOVERY,
        "ECU operating mode transitions from SAFE to RECOVERY"
    );

    check(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_RECOVERY,
        "Lifecycle enters RECOVERY after SAFE mode recovery"
    );
    printf("\n===== M9 RECOVERY TEST RESULTS =====\n");
    printf("Passed: %u\n", passed);
    printf("Failed: %u\n", failed);
    printf("Total:  %u\n", passed + failed);

    return failed == 0U ? 0 : 1;
}
