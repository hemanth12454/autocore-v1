
#include <stdio.h>
#include "fault_history.h"

static int expect_event(uint32_t index, diagnostic_code_t expected)
{
    diagnostic_code_t actual = DIAG_TEMP_INVALID;

    if (!fault_history_get(index, &actual)) {
        return 0;
    }

    return actual == expected;
}

int main(void)
{
    int passed = 0;
    int failed = 0;
    diagnostic_code_t code;

    /* Test 1: Basic history recording */
    fault_history_init();
    fault_history_record(DIAG_TEMP_HIGH);
    fault_history_record(DIAG_SPEED_HIGH);
    fault_history_record(DIAG_TEMP_INVALID);

    if (fault_history_count() == 3 &&
        expect_event(0, DIAG_TEMP_HIGH) &&
        expect_event(1, DIAG_SPEED_HIGH) &&
        expect_event(2, DIAG_TEMP_INVALID)) {
        printf("PASS: Basic history test\n");
        passed++;
    } else {
        printf("FAIL: Basic history test\n");
        failed++;
    }

    /* Test 2: First circular-buffer overwrite */
    fault_history_init();
    fault_history_record(DIAG_TEMP_HIGH);
    fault_history_record(DIAG_SPEED_HIGH);
    fault_history_record(DIAG_TEMP_INVALID);
    fault_history_record(DIAG_SPEED_INVALID);
    fault_history_record(DIAG_TEMP_HIGH);
    fault_history_record(DIAG_SPEED_HIGH);

    if (fault_history_count() == FAULT_HISTORY_CAPACITY &&
        expect_event(0, DIAG_SPEED_HIGH) &&
        expect_event(1, DIAG_TEMP_INVALID) &&
        expect_event(2, DIAG_SPEED_INVALID) &&
        expect_event(3, DIAG_TEMP_HIGH) &&
        expect_event(4, DIAG_SPEED_HIGH)) {
        printf("PASS: First overwrite test\n");
        passed++;
    } else {
        printf("FAIL: First overwrite test\n");
        failed++;
    }

    /* Test 3: Repeated wraparound */
    fault_history_init();

    for (int i = 0; i < 12; i++) {
        fault_history_record((diagnostic_code_t)(i % 5));
    }

    if (fault_history_count() == FAULT_HISTORY_CAPACITY &&
        expect_event(0, DIAG_SPEED_HIGH) &&
        expect_event(1, DIAG_TEMP_INVALID) &&
        expect_event(2, DIAG_SPEED_INVALID) &&
        expect_event(3, DIAG_OK) &&
        expect_event(4, DIAG_TEMP_HIGH)) {
        printf("PASS: Repeated wraparound test\n");
        passed++;
    } else {
        printf("FAIL: Repeated wraparound test\n");
        failed++;
    }

    /* Test 4: Empty history */
    fault_history_init();

    if (fault_history_count() == 0 &&
        !fault_history_get(0, &code)) {
        printf("PASS: Empty history test\n");
        passed++;
    } else {
        printf("FAIL: Empty history test\n");
        failed++;
    }

    /* Test 5: Exactly full buffer */
    fault_history_init();
    fault_history_record(DIAG_OK);
    fault_history_record(DIAG_TEMP_HIGH);
    fault_history_record(DIAG_SPEED_HIGH);
    fault_history_record(DIAG_TEMP_INVALID);
    fault_history_record(DIAG_SPEED_INVALID);

    if (fault_history_count() == FAULT_HISTORY_CAPACITY &&
        expect_event(0, DIAG_OK) &&
        expect_event(4, DIAG_SPEED_INVALID)) {
        printf("PASS: Exactly full buffer test\n");
        passed++;
    } else {
        printf("FAIL: Exactly full buffer test\n");
        failed++;
    }

    /* Test 6: Out-of-range indices */
    if (!fault_history_get(FAULT_HISTORY_CAPACITY, &code) &&
        !fault_history_get(100, &code)) {
        printf("PASS: Out-of-range index test\n");
        passed++;
    } else {
        printf("FAIL: Out-of-range index test\n");
        failed++;
    }

    /* Test 7: Reinitialization */
    fault_history_init();

    if (fault_history_count() == 0 &&
        !fault_history_get(0, &code)) {
        printf("PASS: Reinitialization test\n");
        passed++;
    } else {
        printf("FAIL: Reinitialization test\n");
        failed++;
    }

    /* Test 8: Null output pointer */
    fault_history_init();
    fault_history_record(DIAG_OK);

    if (!fault_history_get(0, NULL)) {
        printf("PASS: Null output pointer test\n");
        passed++;
    } else {
        printf("FAIL: Null output pointer test\n");
        failed++;
    }

    /* Test 9: A valid DIAG_OK event is distinguishable from failure */
    if (fault_history_get(0, &code) && code == DIAG_OK) {
        printf("PASS: Valid DIAG_OK retrieval test\n");
        passed++;
    } else {
        printf("FAIL: Valid DIAG_OK retrieval test\n");
        failed++;
    }

    printf("\nFault-history results: %d passed, %d failed\n",
           passed, failed);

    return failed == 0 ? 0 : 1;
}

