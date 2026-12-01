#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "ecu_startup.h"
#include "ecu_lifecycle.h"

#include "../ecu_application.h"
#include "../ecu_mode.h"

#include "../watchdog_health_monitoring/system_health.h"

static uint32_t passed = 0U;
static uint32_t failed = 0U;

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

int main(void)
{
    const ecu_startup_config_t valid_config = {
        .ecu_timeout_ms = 50U,
        .sensor_timeout_ms = 100U,
        .communication_timeout_ms = 75U
    };
    const ecu_startup_config_t invalid_ecu_config = {
        .ecu_timeout_ms = 0U,
        .sensor_timeout_ms = 100U,
        .communication_timeout_ms = 75U
    };

    const ecu_startup_config_t invalid_communication_config = {
        .ecu_timeout_ms = 50U,
        .sensor_timeout_ms = 100U,
        .communication_timeout_ms = 0U
    };
    const ecu_startup_config_t invalid_config = {
        .ecu_timeout_ms = 50U,
        .sensor_timeout_ms = 0U,
        .communication_timeout_ms = 75U
    };

    system_health_report_t report;

    printf("===== M9 ECU STARTUP TESTS =====\n\n");

    /* Test 1: Successful startup. */
    check(
        ecu_startup_run(&valid_config, 100U),
        "Startup succeeds with valid configuration"
    );

    check(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_ACTIVE,
        "Successful startup enters ACTIVE"
    );

    check(
        ecu_application_get_mode() == ECU_MODE_NORMAL,
        "ECU operating mode initializes to NORMAL"
    );

    report = system_health_evaluate(100U);

    check(
        report.registered_modules == 3U,
        "Three watchdog modules are registered"
    );

    check(
        report.healthy_modules == 3U &&
        report.overall_status == SYSTEM_HEALTH_OK,
        "All watchdog modules initially report healthy"
    );

    /* Test 2: Invalid configuration. */
    check(
        !ecu_startup_run(&invalid_config, 200U),
        "Startup rejects zero watchdog timeout"
    );
    check(
        !ecu_startup_run(&invalid_ecu_config, 250U),
        "Startup rejects zero ECU timeout"
    );

    check(
        !ecu_startup_run(&invalid_communication_config, 275U),
        "Startup rejects zero communication timeout"
    );

    check(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_FAILED,
        "Invalid configuration enters FAILED"
    );

    /* Test 3: Missing configuration. */
    check(
        !ecu_startup_run(NULL, 300U),
        "Startup rejects NULL configuration"
    );

    check(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_FAILED,
        "NULL configuration enters FAILED"
    );

    /* Test 4: Successful restart after reinitialization. */
    check(
        ecu_startup_run(&valid_config, 400U),
        "Startup succeeds after lifecycle reinitialization"
    );

    check(
        ecu_lifecycle_get_state() == ECU_LIFECYCLE_ACTIVE,
        "Restarted lifecycle enters ACTIVE"
    );

    printf("\n===== M9 STARTUP TEST RESULTS =====\n");
    printf("Passed: %u\n", passed);
    printf("Failed: %u\n", failed);
    printf("Total:  %u\n", passed + failed);

    return failed == 0U ? 0 : 1;
}
