#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "can_bus.h"
#include "can_error.h"
#include "can_ids.h"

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
    can_message_t message = {
        .identifier = CAN_ID_ENGINE_TEMPERATURE,
        .data = {0x64U, 0x00U},
        .dlc = 2U,
        .extended_id = false
    };

    can_message_t received = {0};

    can_bus_init();

    /* Test 1: Invalid transmission */
    check_result(!can_bus_transmit(NULL) &&
                 can_error_get_count(CAN_ERROR_INVALID_MESSAGE) == 1U,
                 "Invalid transmission is recorded");

    /* Test 2: Fill the queue */
    bool fill_success = true;

    for (uint32_t i = 0U; i < CAN_BUS_QUEUE_CAPACITY; i++)
    {
        if (!can_bus_transmit(&message))
        {
            fill_success = false;
        }
    }

    check_result(fill_success,
                 "CAN queue accepts messages up to capacity");

    /* Test 3: Queue overflow */
    check_result(!can_bus_transmit(&message) &&
                 can_error_get_count(CAN_ERROR_QUEUE_OVERFLOW) == 1U,
                 "Queue overflow is recorded");

    /* Test 4: Transmission failure */
    check_result(can_error_get_count(CAN_ERROR_TX_FAILURE) == 1U,
                 "Transmission failure is recorded");

    /* Test 5: Receive all messages */
    bool receive_success = true;

    for (uint32_t i = 0U; i < CAN_BUS_QUEUE_CAPACITY; i++)
    {
        if (!can_bus_receive(&received))
        {
            receive_success = false;
        }
    }

    check_result(receive_success,
                 "All queued messages can be received");

    /* Test 6: Empty queue reception */
    check_result(!can_bus_receive(&received) &&
                 can_error_get_count(CAN_ERROR_RX_FAILURE) == 1U,
                 "Empty queue reception failure is recorded");

    /* Test 7: NULL receive pointer */
    check_result(!can_bus_receive(NULL) &&
                 can_error_get_count(CAN_ERROR_RX_FAILURE) == 2U,
                 "NULL receive pointer failure is recorded");

    /* Test 8: Last error */
    check_result(can_error_get_last() == CAN_ERROR_RX_FAILURE,
                 "Latest CAN error is tracked");

    printf("\n-----------------------------\n");
    printf("COMMUNICATION INTERFACE - CAN BUS ERROR INTEGRATION RESULTS\n");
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
