
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "runtime_clock.h"
#include "runtime_scheduler.h"
#include "runtime_supervisor.h"

static uint32_t tests_passed = 0U;
static uint32_t tests_failed = 0U;

static void check(const char *name, bool condition)
{
    if (condition) {
        printf("[PASS] %s\n", name);
        tests_passed++;
    } else {
        printf("[FAIL] %s\n", name);
        tests_failed++;
    }
}

/*
 * Mock supervisor implementation.
 * These functions replace the real M10 supervisor
 * in this isolated scheduler test executable.
 */
static bool mock_initialized = false;
static uint32_t mock_evaluation_count = 0U;
static uint32_t mock_last_evaluation_time = 0U;

bool runtime_supervisor_init(
    const runtime_supervisor_config_t *config,
    uint32_t current_time_ms
)
{
    if (mock_initialized || config == NULL ||
        config->ecu_timeout_ms == 0U ||
        config->sensor_timeout_ms == 0U ||
        config->communication_timeout_ms == 0U) {
        return false;
    }

    mock_initialized = true;
    mock_last_evaluation_time = current_time_ms;

    return true;
}

bool runtime_supervisor_report_heartbeat(
    watchdog_module_id_t module,
    uint32_t current_time_ms
)
{
    (void)module;
    (void)current_time_ms;
    return mock_initialized;
}

system_health_report_t runtime_supervisor_evaluate(
    uint32_t current_time_ms
)
{
    system_health_report_t report = {
        3U,
        3U,
        0U,
        SYSTEM_HEALTH_OK
    };

    if (mock_initialized) {
        mock_evaluation_count++;
        mock_last_evaluation_time = current_time_ms;
    }

    return report;
}

static void test_scheduler(void)
{
    runtime_scheduler_config_t config = {
        10U,
        {50U, 100U, 75U}
    };

    system_health_report_t report;

    printf("\n===== SCHEDULER INITIALIZATION TESTS =====\n");

    /* Test 1: Initial scheduler state. */
    check(
        "Scheduler initially uninitialized",
        !runtime_scheduler_is_initialized()
    );

    check(
        "Reject scheduler run before initialization",
        !runtime_scheduler_run(&report)
    );

    check(
        "Evaluation count initially zero",
        runtime_scheduler_get_evaluation_count() == 0U
    );

    /* Test 2: Reject initialization without clock. */
    check(
        "Reject scheduler initialization without clock",
        !runtime_scheduler_init(&config)
    );

    /* Test 3: Reject NULL configuration. */
    check(
        "Reject NULL scheduler configuration",
        !runtime_scheduler_init(NULL)
    );

    /* Test 4: Initialize clock near rollover. */
    runtime_clock_init(UINT32_MAX - 15U);

    check(
        "Clock initialized successfully",
        runtime_clock_is_initialized()
    );

    /* Test 5: Reject zero evaluation interval. */
    runtime_scheduler_config_t zero_interval_config = {
        0U,
        {50U, 100U, 75U}
    };

    check(
        "Reject zero evaluation interval",
        !runtime_scheduler_init(&zero_interval_config)
    );

    /* Test 6: Reject interval at half the uint32 range. */
    runtime_scheduler_config_t large_interval_config = {
        0x80000000U,
        {50U, 100U, 75U}
    };

    check(
        "Reject evaluation interval at 0x80000000",
        !runtime_scheduler_init(&large_interval_config)
    );

    /* Test 7: Reject invalid supervisor configuration. */
    runtime_scheduler_config_t invalid_supervisor_config = {
        10U,
        {0U, 100U, 75U}
    };

    check(
        "Reject invalid supervisor configuration",
        !runtime_scheduler_init(&invalid_supervisor_config)
    );

    /* Test 8: Successful scheduler initialization. */
    check(
        "Initialize scheduler",
        runtime_scheduler_init(&config)
    );

    check(
        "Scheduler reports initialized",
        runtime_scheduler_is_initialized()
    );

    check(
        "Reject repeated scheduler initialization",
        !runtime_scheduler_init(&config)
    );

    printf("\n===== SCHEDULER EXECUTION TESTS =====\n");

    /* Test 9: Reject NULL report pointer. */
    check(
        "Reject NULL health report pointer",
        !runtime_scheduler_run(NULL)
    );

    /* Test 10: No evaluation before deadline. */
    runtime_clock_advance_ms(9U);

    check(
        "No evaluation before deadline",
        !runtime_scheduler_run(&report)
    );

    check(
        "Evaluation count remains zero",
        runtime_scheduler_get_evaluation_count() == 0U
    );

    /* Test 11: Evaluate at exact deadline. */
    runtime_clock_advance_ms(1U);

    check(
        "Evaluation at exact deadline",
        runtime_scheduler_run(&report)
    );

    check(
        "Health report returned",
        report.overall_status == SYSTEM_HEALTH_OK &&
        report.registered_modules == 3U
    );

    check(
        "Evaluation count becomes one",
        runtime_scheduler_get_evaluation_count() == 1U
    );

    check(
        "Mock supervisor evaluation count becomes one",
        mock_evaluation_count == 1U
    );

    /* Test 12: Prevent duplicate evaluation. */
    check(
        "No duplicate evaluation at same timestamp",
        !runtime_scheduler_run(&report)
    );

    /* Test 13: Next periodic execution. */
    runtime_clock_advance_ms(10U);

    check(
        "Second periodic evaluation",
        runtime_scheduler_run(&report)
    );

    check(
        "Evaluation count becomes two",
        runtime_scheduler_get_evaluation_count() == 2U
    );

    /* Test 14: Delayed call must not cause catch-up burst. */
    runtime_clock_advance_ms(35U);

    check(
        "One evaluation after delayed call",
        runtime_scheduler_run(&report)
    );

    check(
        "Delayed call performs only one evaluation",
        runtime_scheduler_get_evaluation_count() == 3U
    );

    check(
        "No immediate catch-up evaluation",
        !runtime_scheduler_run(&report)
    );

    /* Test 15: Verify rollover during scheduler operation. */
    check(
        "Mock supervisor received rollover timestamp",
        mock_last_evaluation_time == 39U
    );

    check(
        "Scheduler remains initialized after rollover",
        runtime_scheduler_is_initialized()
    );

    check(
        "Mock supervisor evaluation count becomes three",
        mock_evaluation_count == 3U
    );
}

int main(void)
{
    printf("\n=== AUTOCORE M11 SCHEDULER TESTS ===\n");

    test_scheduler();

    printf("\n===== TEST SUMMARY =====\n");
    printf("Tests run: %u\n", tests_passed + tests_failed);
    printf("Passed:    %u\n", tests_passed);
    printf("Failed:    %u\n", tests_failed);

    if (tests_failed == 0U) {
        printf("RESULT: ALL SCHEDULER TESTS PASSED\n");
        return 0;
    }

    printf("RESULT: SCHEDULER TEST FAILURES DETECTED\n");
    return 1;
}

