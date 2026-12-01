#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "../diagnostic_dtc.h"

static uint32_t tests_passed = 0U;
static uint32_t tests_failed = 0U;

#define TEST(condition, name)                 \
    do                                        \
    {                                         \
        if (condition)                        \
        {                                     \
            tests_passed++;                   \
            printf("[PASS] %s\n", name);      \
        }                                     \
        else                                  \
        {                                     \
            tests_failed++;                   \
            printf("[FAIL] %s\n", name);      \
        }                                     \
    } while (0)

int main(void)
{
    uint32_t dtc = 0U;

    TEST(
        diagnostic_dtc_get_code(DIAG_TEMP_HIGH, &dtc) &&
        dtc == DTC_TEMP_HIGH,
        "Temperature high DTC mapping"
    );

    TEST(
        diagnostic_dtc_get_code(DIAG_SPEED_HIGH, &dtc) &&
        dtc == DTC_SPEED_HIGH,
        "Speed high DTC mapping"
    );

    TEST(
        diagnostic_dtc_get_code(DIAG_TEMP_INVALID, &dtc) &&
        dtc == DTC_TEMP_INVALID,
        "Temperature invalid DTC mapping"
    );

    TEST(
        diagnostic_dtc_get_code(DIAG_SPEED_INVALID, &dtc) &&
        dtc == DTC_SPEED_INVALID,
        "Speed invalid DTC mapping"
    );

    TEST(
        diagnostic_dtc_get_code(DIAG_TEMP_SENSOR_FAILURE, &dtc) &&
        dtc == DTC_TEMP_SENSOR_FAILURE,
        "Temperature sensor failure DTC mapping"
    );

    TEST(
        diagnostic_dtc_get_code(DIAG_SPEED_SENSOR_FAILURE, &dtc) &&
        dtc == DTC_SPEED_SENSOR_FAILURE,
        "Speed sensor failure DTC mapping"
    );

    TEST(
        diagnostic_dtc_get_code(DIAG_WATCHDOG_TIMEOUT, &dtc) &&
        dtc == DTC_WATCHDOG_TIMEOUT,
        "Watchdog timeout DTC mapping"
    );

    TEST(
        !diagnostic_dtc_get_code(DIAG_OK, &dtc),
        "DIAG_OK rejected"
    );

    TEST(
        !diagnostic_dtc_get_code((diagnostic_code_t)99, &dtc),
        "Invalid diagnostic code rejected"
    );

    TEST(
        !diagnostic_dtc_get_code(DIAG_TEMP_HIGH, NULL),
        "Null output pointer rejected"
    );

    printf("\n-----------------------------\n");
    printf("DTC Mapping Test Results\n");
    printf("Passed: %u\n", tests_passed);
    printf("Failed: %u\n", tests_failed);
    printf("-----------------------------\n");

    return (tests_failed == 0U) ? 0 : 1;
}
