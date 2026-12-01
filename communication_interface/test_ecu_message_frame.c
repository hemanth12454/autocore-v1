#include "ecu_message_frame.h"

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

static int tests_passed = 0;
static int tests_failed = 0;

static void check_result(bool condition, const char *description)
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
    char output[ECU_FRAME_MAX_SIZE];

    ecu_message_frame_t frame = {
        .temperature_c = 85,
        .speed_kmh = 90,
        .diagnostic_code = 0,
        .state = "NORMAL"
    };

    const char expected_normal[] =
        "<START>|TEMP=85|SPEED=90|STATE=NORMAL|DIAG=0|<END>";

    printf("\n-----------------------------\n");
    printf("ECU MESSAGE FRAME ENCODER TESTS\n");
    printf("-----------------------------\n");

    /* Test 1: Normal frame encoding. */
    bool result = ecu_message_frame_encode(
        &frame, output, sizeof(output)
    );

    check_result(
        result && strcmp(output, expected_normal) == 0,
        "Normal ECU frame encoded correctly"
    );

    /* Test 2: Negative temperature. */
    frame.temperature_c = -20;

    result = ecu_message_frame_encode(
        &frame, output, sizeof(output)
    );

    check_result(
        result && strstr(output, "TEMP=-20") != NULL,
        "Negative temperature encoded correctly"
    );

    /* Test 3: WARNING state. */
    frame.temperature_c = 105;
    strcpy(frame.state, "WARNING");
    frame.diagnostic_code = 1;

    result = ecu_message_frame_encode(
        &frame, output, sizeof(output)
    );

    check_result(
        result && strstr(output, "STATE=WARNING") != NULL,
        "WARNING state encoded correctly"
    );

    /* Test 4: FAULT state. */
    strcpy(frame.state, "FAULT");
    frame.diagnostic_code = 5;

    result = ecu_message_frame_encode(
        &frame, output, sizeof(output)
    );

    check_result(
        result && strstr(output, "STATE=FAULT") != NULL,
        "FAULT state encoded correctly"
    );

    /* Test 5: NULL frame pointer. */
    check_result(
        !ecu_message_frame_encode(NULL, output, sizeof(output)),
        "NULL frame pointer rejected"
    );

    /* Test 6: NULL output pointer. */
    check_result(
        !ecu_message_frame_encode(&frame, NULL, sizeof(output)),
        "NULL output pointer rejected"
    );

    /* Test 7: Zero-sized output buffer. */
    check_result(
        !ecu_message_frame_encode(&frame, output, 0U),
        "Zero-sized output buffer rejected"
    );

    /* Test 8: Insufficient output buffer. */
    char small_buffer[8];

    check_result(
        !ecu_message_frame_encode(
            &frame, small_buffer, sizeof(small_buffer)
        ),
        "Insufficient output buffer rejected"
    );

    /* Test 9: Empty state string. */
    frame.state[0] = '\0';

    check_result(
        !ecu_message_frame_encode(&frame, output, sizeof(output)),
        "Empty ECU state rejected"
    );

    /* Test 10: Non-terminated state string. */
    memset(frame.state, 'A', sizeof(frame.state));

    check_result(
        !ecu_message_frame_encode(&frame, output, sizeof(output)),
        "Non-terminated ECU state rejected"
    );

    printf("\n-----------------------------\n");
    printf("Tests Passed : %d\n", tests_passed);
    printf("Tests Failed : %d\n", tests_failed);

    if (tests_failed == 0) {
        printf("RESULT: ALL TESTS PASSED\n");
    } else {
        printf("RESULT: TESTS FAILED\n");
    }

    return tests_failed;
}
