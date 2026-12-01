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
    ecu_message_frame_t frame;

    printf("\n-----------------------------\n");
    printf("ECU MESSAGE DECODER TESTS\n");
    printf("-----------------------------\n");

    /* Test 1: Normal frame. */
    bool result = ecu_message_frame_decode(
        "<START>|TEMP=85|SPEED=90|STATE=NORMAL|DIAG=0|<END>",
        &frame
    );

    check_result(
        result &&
        frame.temperature_c == 85 &&
        frame.speed_kmh == 90 &&
        frame.diagnostic_code == 0 &&
        strcmp(frame.state, "NORMAL") == 0,
        "Normal ECU frame decoded correctly"
    );

    /* Test 2: Negative temperature. */
    result = ecu_message_frame_decode(
        "<START>|TEMP=-20|SPEED=50|STATE=NORMAL|DIAG=0|<END>",
        &frame
    );

    check_result(
        result && frame.temperature_c == -20,
        "Negative temperature decoded correctly"
    );

    /* Test 3: WARNING state. */
    result = ecu_message_frame_decode(
        "<START>|TEMP=105|SPEED=90|STATE=WARNING|DIAG=1|<END>",
        &frame
    );

    check_result(
        result && strcmp(frame.state, "WARNING") == 0,
        "WARNING state decoded correctly"
    );

    /* Test 4: FAULT state. */
    result = ecu_message_frame_decode(
        "<START>|TEMP=85|SPEED=90|STATE=FAULT|DIAG=5|<END>",
        &frame
    );

    check_result(
        result && strcmp(frame.state, "FAULT") == 0,
        "FAULT state decoded correctly"
    );

    /* Test 5: Missing start delimiter. */
    check_result(
        !ecu_message_frame_decode(
            "TEMP=85|SPEED=90|STATE=NORMAL|DIAG=0|<END>",
            &frame
        ),
        "Missing start delimiter rejected"
    );

    /* Test 6: Missing end delimiter. */
    check_result(
        !ecu_message_frame_decode(
            "<START>|TEMP=85|SPEED=90|STATE=NORMAL|DIAG=0",
            &frame
        ),
        "Missing end delimiter rejected"
    );

    /* Test 7: Invalid ECU state. */
    check_result(
        !ecu_message_frame_decode(
            "<START>|TEMP=85|SPEED=90|STATE=UNKNOWN|DIAG=0|<END>",
            &frame
        ),
        "Invalid ECU state rejected"
    );

    /* Test 8: Missing field. */
    check_result(
        !ecu_message_frame_decode(
            "<START>|TEMP=85|SPEED=90|STATE=NORMAL|<END>",
            &frame
        ),
        "Incomplete frame rejected"
    );

    /* Test 9: NULL input. */
    check_result(
        !ecu_message_frame_decode(NULL, &frame),
        "NULL input rejected"
    );

    /* Test 10: NULL output structure. */
    check_result(
        !ecu_message_frame_decode(
            "<START>|TEMP=85|SPEED=90|STATE=NORMAL|DIAG=0|<END>",
            NULL
        ),
        "NULL output structure rejected"
    );

    /* Test 11: Extra trailing character. */
    check_result(
        !ecu_message_frame_decode(
            "<START>|TEMP=85|SPEED=90|STATE=NORMAL|DIAG=0|<END>X",
            &frame
        ),
        "Unexpected trailing character rejected"
    );

    /* Test 12: Diagnostic code too large. */
    check_result(
        !ecu_message_frame_decode(
            "<START>|TEMP=85|SPEED=90|STATE=NORMAL|DIAG=256|<END>",
            &frame
        ),
        "Out-of-range diagnostic code rejected"
    );    /* Test 13: Negative diagnostic code. */
    check_result(
        !ecu_message_frame_decode(
            "<START>|TEMP=85|SPEED=90|STATE=NORMAL|DIAG=-1|<END>",
            &frame
        ),
        "Negative diagnostic code rejected"
    );

    /* Test 14: Non-numeric temperature. */
    check_result(
        !ecu_message_frame_decode(
            "<START>|TEMP=abc|SPEED=90|STATE=NORMAL|DIAG=0|<END>",
            &frame
        ),
        "Non-numeric temperature rejected"
    );

    /* Test 15: Whitespace in numeric field. */
    check_result(
        !ecu_message_frame_decode(
            "<START>|TEMP= 85|SPEED=90|STATE=NORMAL|DIAG=0|<END>",
            &frame
        ),
        "Unexpected whitespace in numeric field rejected"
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
