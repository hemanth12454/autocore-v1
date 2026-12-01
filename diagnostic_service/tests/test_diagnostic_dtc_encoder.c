#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "../diagnostic_dtc.h"
#include "../diagnostic_protocol.h"
#include "../communication_interface/can_message.h"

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
    diagnostic_dtc_record_t record = {0};
    can_message_t response = {0};

    record.dtc_code = DTC_TEMP_HIGH;
    record.diagnostic_code = DIAG_TEMP_HIGH;
    record.active = true;

    TEST(
        diagnostic_dtc_encode_response(&record, &response),
        "Valid DTC response encoding"
    );

    TEST(
        response.identifier == DIAG_CAN_RESPONSE_ID &&
        response.extended_id == false,
        "Correct standard CAN response ID"
    );

    TEST(
        response.dlc == 6U &&
        response.dlc <= CAN_CLASSIC_MAX_DATA,
        "Valid Classic CAN payload length"
    );

    TEST(
        response.data[0] == 0x59U &&
        response.data[1] == 0x02U,
        "Correct positive response SID and subfunction"
    );

    TEST(
        response.data[2] == 0xA1U &&
        response.data[3] == 0x01U &&
        response.data[4] == 0x01U,
        "Correct 24-bit DTC encoding"
    );

    TEST(
        response.data[5] == 0x01U,
        "Active status byte"
    );

    TEST(
        can_message_is_valid(&response),
        "CAN message validation"
    );

    record.active = false;

    TEST(
        !diagnostic_dtc_encode_response(&record, &response),
        "Inactive DTC rejected"
    );

    record.active = true;
    record.dtc_code = 0x1000000UL;

    TEST(
        !diagnostic_dtc_encode_response(&record, &response),
        "DTC larger than 24 bits rejected"
    );

    TEST(
        !diagnostic_dtc_encode_response(NULL, &response),
        "Null DTC record rejected"
    );

    TEST(
        !diagnostic_dtc_encode_response(&record, NULL),
        "Null CAN response rejected"
    );

    printf("\n-----------------------------\n");
    printf("DTC Encoder Test Results\n");
    printf("Passed: %u\n", passed);
    printf("Failed: %u\n", failed);
    printf("-----------------------------\n");

    return (failed == 0U) ? 0 : 1;
}
