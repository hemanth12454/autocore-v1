
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "../diagnostic_service.h"
#include "../diagnostic_request.h"
#include "../diagnostic_dtc.h"
#include "../../fault_manager.h"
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

static can_message_t create_dtc_request(void)
{
    can_message_t request = {0};

    request.identifier = DIAG_CAN_REQUEST_ID;
    request.extended_id = false;
    request.dlc = 3U;
    request.data[0] = DIAG_SERVICE_READ_DTC;
    request.data[1] = 0x02U;
    request.data[2] = 0x01U;

    return request;
}

static void test_positive_dtc_response(void)
{
    fault_manager_init();
    fault_manager_report(DIAG_TEMP_HIGH);

    can_message_t request = create_dtc_request();
    can_message_t response = {0};

    diagnostic_service_result_t result =
        diagnostic_service_process(&request, &response);

    TEST("Positive DTC service result",
         result == DIAG_SERVICE_RESULT_OK);

    TEST("Positive response CAN identifier",
         response.identifier == DIAG_CAN_RESPONSE_ID);

    TEST("Positive response service identifier",
         response.data[0] == 0x59U);

    TEST("Positive response subfunction",
         response.data[1] == 0x02U);

    TEST("Positive response DTC bytes",
         response.data[2] == 0xA1U &&
         response.data[3] == 0x01U &&
         response.data[4] == 0x01U);

    TEST("Positive response active status",
         response.data[5] == 0x01U);

    TEST("Positive response is valid CAN message",
         can_message_is_valid(&response));
}

static void test_watchdog_dtc_response(void)
{
    fault_manager_init();
    fault_manager_report(DIAG_WATCHDOG_TIMEOUT);

    can_message_t request = create_dtc_request();
    can_message_t response = {0};

    diagnostic_service_result_t result =
        diagnostic_service_process(&request, &response);

    TEST("Watchdog DTC service result",
         result == DIAG_SERVICE_RESULT_OK);

    TEST("Watchdog DTC positive response SID",
         response.data[0] == 0x59U);

    TEST("Watchdog DTC subfunction",
         response.data[1] == 0x02U);

    TEST("Watchdog DTC encoding",
         response.data[2] == 0xA1U &&
         response.data[3] == 0x07U &&
         response.data[4] == 0x01U);

    TEST("Watchdog DTC active status",
         response.data[5] == 0x01U);

    TEST("Watchdog DTC response is valid CAN",
         can_message_is_valid(&response));
}

static void test_no_active_dtc_response(void)
{
    fault_manager_init();

    can_message_t request = create_dtc_request();
    can_message_t response = {0};

    diagnostic_service_result_t result =
        diagnostic_service_process(&request, &response);

    TEST("No-active-DTC service result",
         result == DIAG_SERVICE_RESULT_NO_ACTIVE_DTC);

    TEST("Negative response identifier",
         response.identifier == DIAG_CAN_RESPONSE_ID);

    TEST("Negative response service identifier",
         response.data[0] == 0x7FU);

    TEST("Negative response references request SID",
         response.data[1] == DIAG_SERVICE_READ_DTC);

    TEST("Negative response NRC",
         response.data[2] == DIAG_NRC_CONDITIONS_NOT_CORRECT);

    TEST("Negative response DLC",
         response.dlc == 3U);

    TEST("Negative response is valid CAN message",
         can_message_is_valid(&response));
}

static void test_invalid_request(void)
{
    can_message_t request = create_dtc_request();
    can_message_t response = {0};

    request.identifier = 0x123U;

    diagnostic_service_result_t result =
        diagnostic_service_process(&request, &response);

    TEST("Invalid CAN ID rejected",
         result == DIAG_SERVICE_RESULT_PARSE_ERROR);
}

static void test_unsupported_service(void)
{
    can_message_t request = {0};
    can_message_t response = {0};

    request.identifier = DIAG_CAN_REQUEST_ID;
    request.extended_id = false;
    request.dlc = 1U;
    request.data[0] = 0x99U;

    diagnostic_service_result_t result =
        diagnostic_service_process(&request, &response);

    TEST("Unsupported service rejected",
         result == DIAG_SERVICE_RESULT_PARSE_ERROR);
}

static void test_invalid_arguments(void)
{
    can_message_t request = create_dtc_request();
    can_message_t response = {0};

    TEST("Null request rejected",
         diagnostic_service_process(NULL, &response) ==
         DIAG_SERVICE_RESULT_INVALID_ARGUMENT);

    TEST("Null response rejected",
         diagnostic_service_process(&request, NULL) ==
         DIAG_SERVICE_RESULT_INVALID_ARGUMENT);
}

int main(void)
{
    printf("\n");
    printf("========================================\n");
    printf(" DIAGNOSTIC SERVICE INTEGRATION TESTS\n");
    printf("========================================\n\n");

    test_positive_dtc_response();
    test_watchdog_dtc_response();
    test_no_active_dtc_response();
    test_invalid_request();
    test_unsupported_service();
    test_invalid_arguments();

    printf("\n========================================\n");
    printf("Tests passed: %d\n", tests_passed);
    printf("Tests failed: %d\n", tests_failed);
    printf("========================================\n");

    return (tests_failed == 0) ? 0 : 1;
}

