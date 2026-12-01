#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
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
    uint8_t encoded[CAN_ENCODED_MESSAGE_MAX_SIZE] = {0};
    uint32_t encoded_size = 0U;

    can_message_t original = {
        .identifier = 0x100U,
        .data = {0x64U, 0x00U},
        .dlc = 2U,
        .extended_id = false
    };

    can_message_t decoded = {0};

    /* Test 1: Standard message round trip */
    bool result = can_message_encode(
        &original, encoded, sizeof(encoded), &encoded_size);

    result = result &&
             can_message_decode(encoded, encoded_size, &decoded);

    check_result(result, "Standard CAN message decodes successfully");

    /* Test 2: Standard identifier */
    check_result(decoded.identifier == original.identifier,
                 "Standard CAN identifier is preserved");

    /* Test 3: Standard payload */
    check_result(decoded.dlc == original.dlc &&
                 memcmp(decoded.data, original.data, original.dlc) == 0,
                 "Standard CAN payload is preserved");

    /* Test 4: Extended message round trip */
    original.identifier = 0x1234567U;
    original.extended_id = true;

    result = can_message_encode(
        &original, encoded, sizeof(encoded), &encoded_size);

    result = result &&
             can_message_decode(encoded, encoded_size, &decoded);

    check_result(result, "Extended CAN message decodes successfully");

    /* Test 5: Extended identifier */
    check_result(decoded.identifier == original.identifier &&
                 decoded.extended_id,
                 "Extended CAN identifier is preserved");

    /* Test 6: NULL input */
    check_result(!can_message_decode(NULL, encoded_size, &decoded),
                 "NULL input is rejected");

    /* Test 7: NULL destination */
    check_result(!can_message_decode(encoded, encoded_size, NULL),
                 "NULL destination is rejected");

    /* Test 8: Short input */
    check_result(!can_message_decode(encoded, 2U, &decoded),
                 "Input shorter than header is rejected");

    /* Test 9: Invalid format flag */
    encoded[0] = 2U;

    check_result(!can_message_decode(encoded, encoded_size, &decoded),
                 "Invalid format flag is rejected");

    /* Restore valid extended message */
    original.identifier = 0x1234567U;
    original.extended_id = true;
    original.dlc = 2U;

    (void)can_message_encode(
        &original, encoded, sizeof(encoded), &encoded_size);

    /* Test 10: Incorrect DLC */
    encoded[5] = 9U;

    check_result(!can_message_decode(encoded, encoded_size, &decoded),
                 "DLC above 8 is rejected");

    /* Restore valid message */
    (void)can_message_encode(
        &original, encoded, sizeof(encoded), &encoded_size);

    /* Test 11: Truncated payload */
    check_result(!can_message_decode(
                     encoded, encoded_size - 1U, &decoded),
                 "Truncated payload is rejected");

    /* Test 12: Extra trailing byte */
    encoded[encoded_size] = 0xAAU;

    check_result(!can_message_decode(
                     encoded, encoded_size + 1U, &decoded),
                 "Unexpected trailing byte is rejected");

    /* Test 13: Maximum extended identifier and payload */
    original.identifier = CAN_EXTENDED_ID_MAX;
    original.extended_id = true;
    original.dlc = CAN_CLASSIC_MAX_DATA;

    for (uint32_t i = 0U; i < CAN_CLASSIC_MAX_DATA; i++)
    {
        original.data[i] = (uint8_t)i;
    }

    result = can_message_encode(
        &original, encoded, sizeof(encoded), &encoded_size);

    result = result &&
             can_message_decode(encoded, encoded_size, &decoded);

    check_result(result &&
                 decoded.identifier == original.identifier &&
                 decoded.dlc == original.dlc &&
                 memcmp(decoded.data, original.data, original.dlc) == 0,
                 "Maximum extended CAN message round trip succeeds");

    printf("\n-----------------------------\n");
    printf("COMMUNICATION INTERFACE - CAN DECODER TEST RESULTS\n");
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
