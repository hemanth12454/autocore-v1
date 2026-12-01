#include <stdio.h>
#include <stdbool.h>
#include "can_message.h"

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
    can_message_t message = {0};

    /* Test 1: Valid standard CAN identifier */
    message.identifier = 0x100U;
    message.dlc = 2U;
    message.extended_id = false;

    check_result(can_message_is_valid(&message),
                 "Valid standard CAN message is accepted");

    /* Test 2: Maximum standard identifier */
    message.identifier = CAN_STANDARD_ID_MAX;

    check_result(can_message_is_valid(&message),
                 "Maximum standard CAN identifier is accepted");

    /* Test 3: Invalid standard identifier */
    message.identifier = CAN_STANDARD_ID_MAX + 1U;

    check_result(!can_message_is_valid(&message),
                 "Standard CAN identifier above 11 bits is rejected");

    /* Test 4: Valid extended identifier */
    message.identifier = 0x1234567U;
    message.extended_id = true;

    check_result(can_message_is_valid(&message),
                 "Valid extended CAN message is accepted");

    /* Test 5: Maximum extended identifier */
    message.identifier = CAN_EXTENDED_ID_MAX;

    check_result(can_message_is_valid(&message),
                 "Maximum extended CAN identifier is accepted");

    /* Test 6: Invalid extended identifier */
    message.identifier = CAN_EXTENDED_ID_MAX + 1U;

    check_result(!can_message_is_valid(&message),
                 "Extended CAN identifier above 29 bits is rejected");

    /* Test 7: Maximum classic CAN payload */
    message.identifier = 0x100U;
    message.dlc = CAN_CLASSIC_MAX_DATA;
    message.extended_id = false;

    check_result(can_message_is_valid(&message),
                 "Maximum DLC of 8 is accepted");

    /* Test 8: Invalid DLC */
    message.dlc = 9U;

    check_result(!can_message_is_valid(&message),
                 "DLC above 8 is rejected");

    /* Test 9: NULL pointer */
    check_result(!can_message_is_valid(NULL),
                 "NULL CAN message pointer is rejected");

    /* Test 10: Zero identifier and zero DLC */
    message.identifier = 0U;
    message.dlc = 0U;
    message.extended_id = false;

    check_result(can_message_is_valid(&message),
                 "Zero identifier and zero DLC are accepted");

    printf("\n-----------------------------\n");
    printf("COMMUNICATION INTERFACE - CAN MESSAGE TEST RESULTS\n");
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
