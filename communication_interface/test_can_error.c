#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "can_error.h"

static unsigned int tests_passed = 0U;
static unsigned int tests_failed = 0U;

static void check_result(bool condition, const char *description)
{
    if (condition)
    {
        printf("[PASS] %s\n", description);
        tests_passed++;
    }
    else
    {
        printf("[FAIL] %s\n", description);
        tests_failed++;
    }
}

int main(void)
{
    can_error_init();

    /* Test 1: Initialization */
    check_result(can_error_get_last() == CAN_ERROR_NONE,
                 "Error manager initializes correctly");

    /* Test 2: Invalid message */
    can_error_record(CAN_ERROR_INVALID_MESSAGE);
    check_result(can_error_get_count(CAN_ERROR_INVALID_MESSAGE) == 1U,
                 "Invalid message error is counted");

    /* Test 3: Transmission failure */
    can_error_record(CAN_ERROR_TX_FAILURE);
    check_result(can_error_get_count(CAN_ERROR_TX_FAILURE) == 1U,
                 "Transmission failure is counted");

    /* Test 4: Reception failure */
    can_error_record(CAN_ERROR_RX_FAILURE);
    check_result(can_error_get_count(CAN_ERROR_RX_FAILURE) == 1U,
                 "Reception failure is counted");

    /* Test 5: Queue overflow */
    can_error_record(CAN_ERROR_QUEUE_OVERFLOW);
    check_result(can_error_get_count(CAN_ERROR_QUEUE_OVERFLOW) == 1U,
                 "Queue overflow is counted");

    /* Test 6: Latest error */
    check_result(can_error_get_last() == CAN_ERROR_QUEUE_OVERFLOW,
                 "Latest error is tracked");

    /* Test 7: Repeated error */
    can_error_record(CAN_ERROR_TX_FAILURE);
    check_result(can_error_get_count(CAN_ERROR_TX_FAILURE) == 2U,
                 "Repeated errors increment their counter");

    /* Test 8: Invalid error value */
    can_error_record(CAN_ERROR_COUNT);
    check_result(can_error_get_last() == CAN_ERROR_TX_FAILURE,
                 "Invalid error values are rejected");

    /* Test 9: Clear */
    can_error_clear();
    check_result(can_error_get_last() == CAN_ERROR_NONE &&
                 can_error_get_count(CAN_ERROR_TX_FAILURE) == 0U,
                 "Error manager clears all records");

    /* Test 10: Zero error */
    can_error_record(CAN_ERROR_NONE);
    check_result(can_error_get_last() == CAN_ERROR_NONE,
                 "Recording no error does not change the last error");

    printf("\n-----------------------------\n");
    printf("COMMUNICATION INTERFACE - CAN ERROR TEST RESULTS\n");
    printf("-----------------------------\n");
    printf("Tests Passed : %u\n", tests_passed);
    printf("Tests Failed : %u\n", tests_failed);

    if (tests_failed == 0U)
    {
        printf("RESULT: ALL TESTS PASSED\n");
        return 0;
    }

    printf("RESULT: TEST FAILURES DETECTED\n");
    return 1;
}
