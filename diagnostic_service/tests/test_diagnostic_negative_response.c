#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "../diagnostic_service.h"
#include "../diagnostic_request.h"
#include "../../communication_interface/can_message.h"

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name, condition)                    \
    do                                           \
    {                                            \
        if (condition)                           \
        {                                        \
            printf("[PASS] %s\n", name);         \
            tests_passed++;                      \
        }                                        \
        else                                     \
        {                                        \
            printf("[FAIL] %s\n", name);         \
            tests_failed++;                      \
        }                                        \
    } while (0)

static can_message_t create_request(
    uint8_t sid,
    uint8_t dlc,
    uint8_t byte1,
    uint8_t byte2,
    uint8_t byte3
)
{
    can_message_t request = {0};

    request.identifier = DIAG_CAN_REQUEST_ID;
    request.extended_id = false;
    request.dlc = dlc;

    request.data[0] = sid;
    request.data[1] = byte1;
    request.data[2] = byte2;
    request.data[3] = byte3;

    return request;
}

static void verify_negative_response(
    const char *test_name,
    can_message_t *request,
    uint8_t expected_sid,
    uint8_t expected_nrc
)
{
    can_message_t response = {0};

    diagnostic_service_result_t result =
        diagnostic_service_process(request, &response);

    TEST(test_name,
         response.identifier == DIAG_CAN_RESPONSE_ID &&
         response.extended_id == false &&
         response.dlc == 3U &&
         response.data[0] == 0x7FU &&
         response.data[1] == expected_sid &&
         response.data[2] == expected_nrc &&
         can_message_is_valid(&response));

    TEST("Negative response service result",
         result == DIAG_SERVICE_RESULT_PARSE_ERROR);
}

static void test_unsupported_service(void)
{
    can_message_t request =
        create_request(0x99U, 1U, 0U, 0U, 0U);

    verify_negative_response(
        "Unsupported service returns NRC 0x11",
        &request,
        0x99U,
        0x11U
    );
}

static void test_unsupported_subfunction(void)
{
    can_message_t request =
        create_request(0x19U, 3U, 0x01U, 0xFFU, 0U);

    verify_negative_response(
        "Unsupported subfunction returns NRC 0x12",
        &request,
        0x19U,
        0x12U
    );
}

static void test_incorrect_length(void)
{
    can_message_t request =
        create_request(0x19U, 1U, 0U, 0U, 0U);

    verify_negative_response(
        "Incorrect message length returns NRC 0x13",
        &request,
        0x19U,
        0x13U
    );
}

static void test_unsupported_did(void)
{
    can_message_t request =
        create_request(0x22U, 3U, 0xFFU, 0xFFU, 0U);

    verify_negative_response(
        "Unsupported DID returns NRC 0x31",
        &request,
        0x22U,
        0x31U
    );
}

static void test_invalid_clear_dtc_parameter(void)
{
    can_message_t request =
        create_request(0x14U, 4U, 0x00U, 0x00U, 0x00U);

    verify_negative_response(
        "Invalid Clear DTC parameter returns NRC 0x31",
        &request,
        0x14U,
        0x31U
    );
}

int main(void)
{
    printf("\n");
    printf("========================================\n");
    printf(" DIAGNOSTIC NEGATIVE RESPONSE TESTS\n");
    printf("========================================\n\n");

    test_unsupported_service();
    test_unsupported_subfunction();
    test_incorrect_length();
    test_unsupported_did();
    test_invalid_clear_dtc_parameter();

    printf("\n========================================\n");
    printf("Tests passed: %d\n", tests_passed);
    printf("Tests failed: %d\n", tests_failed);
    printf("========================================\n");

    return (tests_failed == 0) ? 0 : 1;
}
