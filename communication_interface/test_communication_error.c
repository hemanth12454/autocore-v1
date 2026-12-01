
#include <stdio.h>
#include "communication_error.h"

static int tests_passed = 0;
static int tests_failed = 0;

static void check_result(int condition, const char *description)
{
    if (condition) {
        printf("[PASS] %s\n", description);
        tests_passed++;
    } else {
        printf("[FAIL] %s\n", description);
        tests_failed++;
    }
}

int main(void)
{
    communication_error_init();

    /* Test 1: All counters initialize to zero. */
    check_result(
        communication_error_get_count(COMM_ERROR_TX_FAILURE) == 0U,
        "TX error counter initializes to zero"
    );

    /* Test 2: No error initially. */
    check_result(
        communication_error_get_last() == COMM_ERROR_NONE,
        "Last error initializes to NONE"
    );

    /* Test 3: Record TX failure. */
    communication_error_record(COMM_ERROR_TX_FAILURE);

    check_result(
        communication_error_get_count(COMM_ERROR_TX_FAILURE) == 1U,
        "TX failure counter increments"
    );

    /* Test 4: Last error tracking. */
    check_result(
        communication_error_get_last() == COMM_ERROR_TX_FAILURE,
        "Last error records TX failure"
    );

    /* Test 5: Record RX overflow. */
    communication_error_record(COMM_ERROR_RX_OVERFLOW);

    check_result(
        communication_error_get_count(COMM_ERROR_RX_OVERFLOW) == 1U,
        "RX overflow counter increments"
    );

    /* Test 6: Multiple occurrences. */
    communication_error_record(COMM_ERROR_TX_FAILURE);

    check_result(
        communication_error_get_count(COMM_ERROR_TX_FAILURE) == 2U,
        "Repeated TX failures are counted"
    );

    /* Test 7: Last error updates. */
    check_result(
        communication_error_get_last() == COMM_ERROR_TX_FAILURE,
        "Last error updates to most recent error"
    );

    /* Test 8: Invalid NONE error is ignored. */
    communication_error_record(COMM_ERROR_NONE);

    check_result(
        communication_error_get_count(COMM_ERROR_TX_FAILURE) == 2U,
        "NONE does not change error counters"
    );

    /* Test 9: Invalid error code is ignored. */
    communication_error_record(COMM_ERROR_COUNT);

    check_result(
        communication_error_get_last() == COMM_ERROR_TX_FAILURE,
        "Invalid error code is ignored"
    );

    /* Test 10: Invalid counter lookup. */
    check_result(
        communication_error_get_count(COMM_ERROR_COUNT) == 0U,
        "Invalid counter lookup returns zero"
    );

    /* Test 11: Clear all counters. */
    communication_error_clear();

    check_result(
        communication_error_get_count(COMM_ERROR_TX_FAILURE) == 0U &&
        communication_error_get_count(COMM_ERROR_RX_OVERFLOW) == 0U,
        "Clear resets all error counters"
    );

    /* Test 12: Last error resets. */
    check_result(
        communication_error_get_last() == COMM_ERROR_NONE,
        "Clear resets last error"
    );
    /* Test 13: Invalid frame error. */
    communication_error_record(COMM_ERROR_INVALID_FRAME);

    check_result(
        communication_error_get_count(COMM_ERROR_INVALID_FRAME) == 1U,
        "Invalid frame error is counted"
    );

    /* Test 14: Timeout error. */
    communication_error_record(COMM_ERROR_TIMEOUT);

    check_result(
        communication_error_get_count(COMM_ERROR_TIMEOUT) == 1U &&
        communication_error_get_last() == COMM_ERROR_TIMEOUT,
        "Communication timeout error is counted and tracked"
    );

    printf("\n-----------------------------\n");
    printf("Tests Passed : %d\n", tests_passed);
    printf("Tests Failed : %d\n", tests_failed);

    if (tests_failed == 0) {
        printf("RESULT: ALL TESTS PASSED\n");
    } else {
        printf("RESULT: TESTS FAILED\n");
    }

    return tests_failed == 0 ? 0 : 1;
}
