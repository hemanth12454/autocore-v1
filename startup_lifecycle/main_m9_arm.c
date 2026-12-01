#include <stdint.h>

#include "ecu_lifecycle.h"
#include "ecu_startup.h"
#include "ecu_recovery.h"
#include "ecu_shutdown.h"

#include "../ecu_application.h"
#include "../ecu_mode.h"
#include "../ecu_diagnostics.h"
#include "../fault_manager.h"

#include "../watchdog_health_monitoring/system_health.h"

volatile uint32_t m9_test_passed = 0U;
volatile uint32_t m9_test_failed = 0U;
volatile uint32_t m9_test_complete = 0U;

volatile uint32_t m9_final_lifecycle_state = 0U;
volatile uint32_t m9_final_ecu_mode = 0U;
volatile uint32_t m9_final_health_status = 0U;

static void check_result(uint32_t condition)
{
    if (condition != 0U) {
        m9_test_passed++;
    } else {
        m9_test_failed++;
    }
}

static void prepare_failed_lifecycle(void)
{
    ecu_lifecycle_init();

    (void)ecu_lifecycle_begin_startup();
    (void)ecu_lifecycle_begin_self_test();
    (void)ecu_lifecycle_complete_self_test(false);
}

__attribute__((noinline))
void m9_test_halt(void)
{
    for (;;) {
        __asm volatile ("nop");
    }
}

int main(void)
{
    const ecu_startup_config_t config = {
        .ecu_timeout_ms = 50U,
        .sensor_timeout_ms = 100U,
        .communication_timeout_ms = 75U
    };

    const ecu_startup_config_t invalid_config = {
        .ecu_timeout_ms = 50U,
        .sensor_timeout_ms = 0U,
        .communication_timeout_ms = 75U
    };

    system_health_report_t report;

    /* 1. Verify complete ECU startup. */
    check_result(ecu_startup_run(&config, 0U));

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_ACTIVE
    );

    check_result(
        ecu_application_get_mode() == ECU_MODE_NORMAL
    );

    report = system_health_evaluate(0U);

    check_result(report.registered_modules == 3U);
    check_result(report.healthy_modules == 3U);
    check_result(report.overall_status == SYSTEM_HEALTH_OK);

    m9_final_health_status = (uint32_t)report.overall_status;

    /* 2. Verify invalid configuration produces FAILED. */
    check_result(!ecu_startup_run(&invalid_config, 100U));

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_FAILED
    );

    /* 3. Verify successful lifecycle recovery. */
    check_result(ecu_recovery_begin(true));

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_RECOVERY
    );

    check_result(ecu_recovery_complete(true));

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_ACTIVE
    );

    /* 4. Verify failed recovery. */
    prepare_failed_lifecycle();

    check_result(ecu_recovery_begin(true));
    check_result(!ecu_recovery_complete(false));

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_FAILED
    );

    /* 5. Verify active critical fault blocks recovery. */
    check_result(
        ecu_application_process(200, 60) == DIAG_TEMP_INVALID
    );

    check_result(
        ecu_application_get_mode() == ECU_MODE_SAFE
    );

    prepare_failed_lifecycle();

    check_result(!ecu_recovery_begin(true));

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_FAILED
    );

    /* 6. Verify M7 shutdown latch blocks recovery. */
    ecu_application_init();
    ecu_application_request_shutdown();

    prepare_failed_lifecycle();

    check_result(
        ecu_application_get_mode() == ECU_MODE_SHUTDOWN
    );

    check_result(!ecu_recovery_begin(true));

    /* 7. Verify M9 controlled shutdown. */
    check_result(ecu_shutdown_request());

    check_result(ecu_shutdown_complete());

    check_result(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_HALTED
    );

    check_result(!ecu_shutdown_complete());

    /* Export final results for GDB. */
    m9_final_lifecycle_state =
        (uint32_t)ecu_lifecycle_get_state();

    m9_final_ecu_mode =
        (uint32_t)ecu_application_get_mode();

    m9_test_complete = 1U;

    m9_test_halt();

    return 0;
}
