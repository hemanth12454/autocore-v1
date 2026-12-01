#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "../diagnostic_service.h"
#include "../diagnostic_dtc.h"
#include "../../fault_manager.h"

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
    uint8_t request[] = {0x19U, 0x02U, 0x01U};
    uint8_t response[64] = {0};
    uint16_t response_length = 0U;

    fault_manager_init();

    fault_manager_report(DIAG_TEMP_HIGH);
    fault_manager_report(DIAG_SPEED_HIGH);
    fault_manager_report(DIAG_WATCHDOG_TIMEOUT);

    diagnostic_service_result_t result =
        diagnostic_service_process_payload(
            request, 3U, response, sizeof(response),
            &response_length);

    TEST(
        result == DIAG_SERVICE_RESULT_OK &&
        response_length == 15U,
        "Multi-DTC payload response generated"
    );

    TEST(
        response[0] == 0x59U &&
        response[1] == 0x02U &&
        response[2] == 0x01U,
        "Positive response header and availability mask"
    );

    TEST(
        response[3] == 0xA1U &&
        response[4] == 0x01U &&
        response[5] == 0x01U &&
        response[6] == 0x01U &&
        response[7] == 0xA1U &&
        response[8] == 0x02U &&
        response[9] == 0x01U &&
        response[10] == 0x01U &&
        response[11] == 0xA1U &&
        response[12] == 0x07U &&
        response[13] == 0x01U &&
        response[14] == 0x01U,
        "Three DTC records encoded in correct order"
    );

    fault_manager_init();
    memset(response, 0, sizeof(response));
    response_length = 0U;

    result = diagnostic_service_process_payload(
        request, 3U, response, sizeof(response),
        &response_length);

    TEST(
        result == DIAG_SERVICE_RESULT_OK &&
        response_length == 3U &&
        response[0] == 0x59U &&
        response[1] == 0x02U &&
        response[2] == 0x01U,
        "No active DTCs returns positive empty-record response"
    );

    request[2] = 0x02U;
    response_length = 0U;

    result = diagnostic_service_process_payload(
        request, 3U, response, sizeof(response),
        &response_length);

    TEST(
        result == DIAG_SERVICE_RESULT_PARSE_ERROR &&
        response_length == 3U &&
        response[0] == 0x7FU &&
        response[1] == 0x19U &&
        response[2] == 0x31U,
        "Unsupported status mask returns NRC 0x31"
    );

    request[2] = 0x01U;
    response_length = 0U;

    result = diagnostic_service_process_payload(
        request, 2U, response, sizeof(response),
        &response_length);

    TEST(
        result == DIAG_SERVICE_RESULT_PARSE_ERROR &&
        response_length == 3U &&
        response[0] == 0x7FU &&
        response[1] == 0x19U &&
        response[2] == 0x13U,
        "Incorrect request length returns NRC 0x13"
    );

    fault_manager_report(DIAG_TEMP_HIGH);
    fault_manager_report(DIAG_SPEED_HIGH);
    fault_manager_report(DIAG_WATCHDOG_TIMEOUT);

    memset(response, 0xA5, sizeof(response));
    uint8_t original_response[64];
    memcpy(original_response, response, sizeof(response));
    response_length = 0U;

    result = diagnostic_service_process_payload(
        request, 3U, response, 10U, &response_length);

    TEST(
        result == DIAG_SERVICE_RESULT_BUFFER_TOO_SMALL &&
        response_length == 15U &&
        memcmp(response, original_response, sizeof(response)) == 0,
        "Insufficient capacity reports required length without partial writes"
    );

    TEST(
        diagnostic_service_process_payload(
            NULL, 3U, response, sizeof(response),
            &response_length) ==
            DIAG_SERVICE_RESULT_INVALID_ARGUMENT,
        "Null request pointer rejected"
    );

    TEST(
        diagnostic_service_process_payload(
            request, 3U, NULL, sizeof(response),
            &response_length) ==
            DIAG_SERVICE_RESULT_INVALID_ARGUMENT,
        "Null response pointer rejected"
    );

    TEST(
        diagnostic_service_process_payload(
            request, 3U, response, sizeof(response),
            NULL) ==
            DIAG_SERVICE_RESULT_INVALID_ARGUMENT,
        "Null response-length pointer rejected"
    );

    printf("\n-----------------------------\n");
    printf("Diagnostic Payload Test Results\n");
    printf("Passed: %u\n", passed);
    printf("Failed: %u\n", failed);
    printf("-----------------------------\n");

    return (failed == 0U) ? 0 : 1;
}
