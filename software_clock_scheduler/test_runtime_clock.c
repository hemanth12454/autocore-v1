#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <limits.h>

#include "runtime_clock.h"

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

int main(void)
{
    printf("\n=== AutoCore M11 Runtime Clock Tests ===\n\n");

    /* Test 1: Clock must initially be uninitialized. */
    check(
        "Clock initially uninitialized",
        !runtime_clock_is_initialized()
    );

    /* Test 2: Reading uninitialized clock returns zero. */
    check(
        "Uninitialized clock returns zero",
        runtime_clock_get_ms() == 0U
    );

    /* Test 3: Cannot set time before initialization. */
    check(
        "Reject setting time before initialization",
        !runtime_clock_set_ms(100U)
    );

    /* Test 4: Cannot advance time before initialization. */
    check(
        "Reject advancing time before initialization",
        !runtime_clock_advance_ms(10U)
    );

    /* Test 5: Initialize clock at zero. */
    runtime_clock_init(0U);

    check(
        "Clock initialization",
        runtime_clock_is_initialized() &&
        runtime_clock_get_ms() == 0U
    );

    /* Test 6: Advance clock by 10 ms. */
    check(
        "Advance clock by 10 ms",
        runtime_clock_advance_ms(10U) &&
        runtime_clock_get_ms() == 10U
    );

    /* Test 7: Advance clock again. */
    check(
        "Advance clock by another 25 ms",
        runtime_clock_advance_ms(25U) &&
        runtime_clock_get_ms() == 35U
    );

    /* Test 8: Set a specific timestamp. */
    check(
        "Set timestamp to 500 ms",
        runtime_clock_set_ms(500U) &&
        runtime_clock_get_ms() == 500U
    );

    /* Test 9: Zero-duration advancement. */
    check(
        "Zero-duration advancement",
        runtime_clock_advance_ms(0U) &&
        runtime_clock_get_ms() == 500U
    );

    /* Test 10: Initialize close to UINT32_MAX. */
    runtime_clock_init(UINT32_MAX - 5U);

    check(
        "Initialize near 32-bit rollover",
        runtime_clock_get_ms() == UINT32_MAX - 5U
    );

    /* Test 11: Cross the 32-bit rollover boundary. */
    check(
        "32-bit timestamp rollover",
        runtime_clock_advance_ms(10U) &&
        runtime_clock_get_ms() == 4U
    );

    /* Test 12: Continue after rollover. */
    check(
        "Clock continues after rollover",
        runtime_clock_advance_ms(6U) &&
        runtime_clock_get_ms() == 10U
    );

    /* Test 13: Set timestamp to UINT32_MAX. */
    check(
        "Set timestamp to UINT32_MAX",
        runtime_clock_set_ms(UINT32_MAX) &&
        runtime_clock_get_ms() == UINT32_MAX
    );

    /* Test 14: Advance across rollover by one millisecond. */
    check(
        "Single-step rollover",
        runtime_clock_advance_ms(1U) &&
        runtime_clock_get_ms() == 0U
    );

    printf("\nTests run: %u\n", tests_passed + tests_failed);
    printf("Passed: %u\n", tests_passed);
    printf("Failed: %u\n", tests_failed);

    if (tests_failed == 0U) {
        printf("RESULT: ALL RUNTIME CLOCK TESTS PASSED\n");
        return 0;
    }

    printf("RESULT: RUNTIME CLOCK TESTS FAILED\n");
    return 1;
}
