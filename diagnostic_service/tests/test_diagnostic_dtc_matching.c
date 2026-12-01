#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "../diagnostic_dtc.h"
#include "../fault_manager.h"

static uint32_t passed = 0U;
static uint32_t failed = 0U;

#define TEST(condition, name)                  \
    do                                          \
    {                                           \
        if (condition)                          \
        {                                       \
            passed++;                           \
            printf("[PASS] %s\n", name);        \
        }                                       \
        else                                    \
        {                                       \
            failed++;                           \
            printf("[FAIL] %s\n", name);        \
        }                                       \
    } while (0)

int main(void)
{
    diagnostic_dtc_record_t records[7] = {0};
    uint32_t count = 0U;

    fault_manager_init();

    TEST(
        diagnostic_dtc_read_matching(
            0x01U, records, 7U, &count) == DIAG_DTC_OK &&
        count == 0U,
        "No active DTCs returns zero records"
    );

    fault_manager_report(DIAG_TEMP_HIGH);
    fault_manager_report(DIAG_SPEED_HIGH);
    fault_manager_report(DIAG_WATCHDOG_TIMEOUT);

    count = 0U;

    TEST(
        diagnostic_dtc_read_matching(
            0x01U, records, 7U, &count) == DIAG_DTC_OK &&
        count == 3U,
        "Retrieve multiple active DTC records"
    );

    TEST(
        records[0].dtc_code == DTC_TEMP_HIGH &&
        records[1].dtc_code == DTC_SPEED_HIGH &&
        records[2].dtc_code == DTC_WATCHDOG_TIMEOUT &&
        records[0].active &&
        records[1].active &&
        records[2].active,
        "DTC codes and active statuses are correct"
    );

    TEST(
        records[0].occurrence_count == 1U &&
        records[0].severity == (uint8_t)FAULT_SEVERITY_WARNING &&
        records[2].severity == (uint8_t)FAULT_SEVERITY_CRITICAL,
        "Occurrence counts and severity are preserved"
    );

    count = 99U;

    TEST(
        diagnostic_dtc_read_matching(
            0x00U, records, 7U, &count) == DIAG_DTC_OK &&
        count == 0U,
        "Zero status mask returns zero matching records"
    );

    count = 99U;

    TEST(
        diagnostic_dtc_read_matching(
            0x02U, records, 7U, &count) ==
            DIAG_DTC_UNSUPPORTED_STATUS_MASK &&
        count == 0U,
        "Unsupported status mask rejected"
    );

    diagnostic_dtc_record_t small_buffer[2];
    memset(small_buffer, 0xA5, sizeof(small_buffer));

    diagnostic_dtc_record_t original_buffer[2];
    memcpy(original_buffer, small_buffer, sizeof(small_buffer));

    count = 0U;

    TEST(
        diagnostic_dtc_read_matching(
            0x01U, small_buffer, 2U, &count) ==
            DIAG_DTC_BUFFER_TOO_SMALL &&
        count == 3U &&
        memcmp(small_buffer, original_buffer,
               sizeof(small_buffer)) == 0,
        "Insufficient capacity reports required count without partial writes"
    );

    TEST(
        diagnostic_dtc_read_matching(
            0x01U, NULL, 7U, &count) ==
            DIAG_DTC_INVALID_ARGUMENT,
        "Null output buffer rejected"
    );

    TEST(
        diagnostic_dtc_read_matching(
            0x01U, records, 7U, NULL) ==
            DIAG_DTC_INVALID_ARGUMENT,
        "Null count pointer rejected"
    );

    printf("\n-----------------------------\n");
    printf("Multi-DTC Retrieval Test Results\n");
    printf("Passed: %u\n", passed);
    printf("Failed: %u\n", failed);
    printf("-----------------------------\n");

    return (failed == 0U) ? 0 : 1;
}
