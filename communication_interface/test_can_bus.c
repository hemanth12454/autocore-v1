#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include "can_bus.h"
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
    can_message_t tx = {
        .identifier = CAN_ID_ENGINE_TEMPERATURE,
        .data = {0x64U, 0x00U},
        .dlc = 2U,
        .extended_id = false
    };

    can_message_t rx = {0};

    can_bus_init();

    /* Test 1: Empty queue */
    check_result(can_bus_get_message_count() == 0U,
                 "CAN bus initializes with an empty queue");

    /* Test 2: Transmit */
    check_result(can_bus_transmit(&tx),
                 "CAN message is transmitted successfully");

    /* Test 3: Queue count */
    check_result(can_bus_get_message_count() == 1U,
                 "Queue count increases after transmission");

    /* Test 4: Receive */
    check_result(can_bus_receive(&rx),
                 "CAN message is received successfully");

    /* Test 5: Identifier */
    check_result(rx.identifier == CAN_ID_ENGINE_TEMPERATURE,
                 "Received CAN identifier is correct");

    /* Test 6: Payload */
    check_result(rx.dlc == 2U &&
                 rx.data[0] == 0x64U &&
                 rx.data[1] == 0x00U,
                 "Received CAN payload is correct");

    /* Test 7: Queue becomes empty */
    check_result(can_bus_get_message_count() == 0U,
                 "Queue count decreases after reception");

    /* Test 8: Empty receive */
    check_result(!can_bus_receive(&rx),
                 "Receiving from an empty queue is rejected");

    /* Test 9: NULL message */
    check_result(!can_bus_transmit(NULL),
                 "NULL transmission is rejected");

    /* Test 10: Fill the queue */
    can_bus_init();

    bool fill_success = true;

    for (uint32_t i = 0U; i < CAN_BUS_QUEUE_CAPACITY; i++)
    {
        tx.data[0] = (uint8_t)i;

        if (!can_bus_transmit(&tx))
        {
            fill_success = false;
        }
    }

    check_result(fill_success,
                 "All queue slots accept valid messages");

    /* Test 11: Queue capacity */
    check_result(can_bus_get_message_count() ==
                 CAN_BUS_QUEUE_CAPACITY,
                 "Queue reaches its maximum capacity");

    /* Test 12: Overflow */
    check_result(!can_bus_transmit(&tx),
                 "Transmission to a full queue is rejected");

    /* Test 13: Drop counter */
    check_result(can_bus_get_drop_count() == 1U,
                 "Dropped message counter increments");

    /* Test 14: FIFO order */
    bool fifo_correct = true;

    for (uint32_t i = 0U; i < CAN_BUS_QUEUE_CAPACITY; i++)
    {
        if (!can_bus_receive(&rx) || rx.data[0] != (uint8_t)i)
        {
            fifo_correct = false;
        }
    }

    check_result(fifo_correct,
                 "CAN messages are received in FIFO order");

    /* Test 15: NULL receive pointer */
    check_result(!can_bus_receive(NULL),
                 "NULL receive pointer is rejected");

    printf("\n-----------------------------\n");
    printf("COMMUNICATION INTERFACE - CAN BUS TEST RESULTS\n");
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
