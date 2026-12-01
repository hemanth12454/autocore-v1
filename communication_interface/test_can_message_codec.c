#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include "can_message_codec.h"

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
    uint8_t output[CAN_ENCODED_MESSAGE_MAX_SIZE] = {0};
    uint32_t bytes_written = 0U;

    can_message_t message = {
        .identifier = 0x100U,
        .data = {0x64U, 0x00U},
        .dlc = 2U,
        .extended_id = false
    };

    /* Test 1: Standard CAN encoding */
    bool result = can_message_encode(
        &message, output, sizeof(output), &bytes_written);

    check_result(result,
                 "Standard CAN message encodes successfully");

    /* Test 2: Standard CAN encoded length */
    check_result(bytes_written == 6U,
                 "Standard CAN encoded length is correct");

    /* Test 3: Standard CAN identifier bytes */
    check_result(output[0] == 0U &&
                 output[1] == 0x00U &&
                 output[2] == 0x01U,
                 "Standard CAN identifier is encoded correctly");

    /* Test 4: Standard CAN DLC */
    check_result(output[3] == 2U,
                 "Standard CAN DLC is encoded correctly");

    /* Test 5: Standard CAN payload */
    check_result(output[4] == 0x64U &&
                 output[5] == 0x00U,
                 "Standard CAN payload is encoded correctly");

    /* Test 6: Extended CAN encoding */
    message.identifier = 0x1234567U;
    message.extended_id = true;

    result = can_message_encode(
        &message, output, sizeof(output), &bytes_written);

    check_result(result,
                 "Extended CAN message encodes successfully");

    /* Test 7: Extended CAN identifier bytes */
    check_result(output[0] == 1U &&
                 output[1] == 0x67U &&
                 output[2] == 0x45U &&
                 output[3] == 0x23U &&
                 output[4] == 0x01U,
                 "Extended CAN identifier is encoded correctly");

    /* Test 8: Extended CAN DLC */
    check_result(output[5] == 2U,
                 "Extended CAN DLC is encoded correctly");

    /* Test 9: Extended CAN payload */
    check_result(output[6] == 0x64U &&
                 output[7] == 0x00U,
                 "Extended CAN payload is encoded correctly");

    /* Test 10: Insufficient output buffer */
    bytes_written = 99U;

    result = can_message_encode(
        &message, output, 3U, &bytes_written);

    check_result(!result,
                 "Insufficient output buffer is rejected");

    check_result(bytes_written == 0U,
                 "Failed encoding resets bytes_written");

    /* Test 11: NULL message */
    check_result(!can_message_encode(
                     NULL, output, sizeof(output), &bytes_written),
                 "NULL message is rejected");

    /* Test 12: NULL output buffer */
    check_result(!can_message_encode(
                     &message, NULL, sizeof(output), &bytes_written),
                 "NULL output buffer is rejected");

    /* Test 13: NULL bytes_written pointer */
    check_result(!can_message_encode(
                     &message, output, sizeof(output), NULL),
                 "NULL bytes_written pointer is rejected");

    /* Test 14: Invalid DLC */
    message.dlc = 9U;

    check_result(!can_message_encode(
                     &message, output, sizeof(output), &bytes_written),
                 "Invalid DLC is rejected");
    /* Test 15: Maximum extended CAN payload */
    message.identifier = CAN_EXTENDED_ID_MAX;
    message.extended_id = true;
    message.dlc = CAN_CLASSIC_MAX_DATA;

    result = can_message_encode(
        &message, output, sizeof(output), &bytes_written);

    check_result(
        result && bytes_written == CAN_ENCODED_MESSAGE_MAX_SIZE,
        "Maximum extended CAN payload fits in the encoded buffer"
    );

    printf("\n-----------------------------\n");
    printf("COMMUNICATION INTERFACE - CAN ENCODER TEST RESULTS\n");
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
