
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "can_message.h"
#include "diagnostic_request.h"
#include "diagnostic_protocol.h"

static unsigned int tests_passed = 0U;
static unsigned int tests_failed = 0U;

#define TEST_ASSERT(condition, test_name)                  \
    do                                                     \
    {                                                      \
        if (condition)                                     \
        {                                                  \
            tests_passed++;                                \
            printf("[PASS] %s\n", test_name);              \
        }                                                  \
        else                                               \
        {                                                  \
            tests_failed++;                                \
            printf("[FAIL] %s\n", test_name);              \
        }                                                  \
    } while (0)

static can_message_t make_request(
    uint32_t identifier,
    const uint8_t *data,
    uint8_t dlc,
    bool extended_id)
{
    can_message_t message = {0};

    message.identifier = identifier;
    message.dlc = dlc;
    message.extended_id = extended_id;

    if (data != NULL && dlc <= CAN_CLASSIC_MAX_DATA)
    {
        memcpy(message.data, data, dlc);
    }

    return message;
}

static diagnostic_request_t sentinel_request(void)
{
    diagnostic_request_t request = {0};

    request.service_id = DIAG_SERVICE_READ_DTC;
    request.data_identifier = 0xABCDU;
    request.sub_function = 0x55U;
    request.request_length = 0x66U;

    return request;
}

static bool request_unchanged(
    const diagnostic_request_t *actual,
    const diagnostic_request_t *expected)
{
    return memcmp(actual, expected, sizeof(*actual)) == 0;
}

static void test_valid_read_temperature(void)
{
    const uint8_t data[] = {0x22U, 0x01U, 0x01U};
    can_message_t message =
        make_request(0x600U, data, 3U, false);

    diagnostic_request_t request = {0};

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_OK &&
        request.service_id == DIAG_SERVICE_READ_DATA_BY_ID &&
        request.data_identifier == DIAG_DID_ENGINE_TEMPERATURE &&
        request.request_length == 3U,
        "Valid temperature DID request");
}

static void test_valid_read_speed(void)
{
    const uint8_t data[] = {0x22U, 0x01U, 0x02U};
    can_message_t message =
        make_request(0x600U, data, 3U, false);

    diagnostic_request_t request = {0};

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_OK &&
        request.data_identifier == DIAG_DID_VEHICLE_SPEED,
        "Valid vehicle speed DID request");
}

static void test_valid_read_ecu_state(void)
{
    const uint8_t data[] = {0x22U, 0x01U, 0x03U};
    can_message_t message =
        make_request(0x600U, data, 3U, false);

    diagnostic_request_t request = {0};

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_OK &&
        request.data_identifier == DIAG_DID_ECU_STATE,
        "Valid ECU state DID request");
}

static void test_valid_read_ecu_identification(void)
{
    const uint8_t data[] = {0x22U, 0xF1U, 0x90U};
    can_message_t message =
        make_request(0x600U, data, 3U, false);

    diagnostic_request_t request = {0};

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_OK &&
        request.data_identifier == DIAG_DID_ECU_IDENTIFICATION,
        "Valid ECU identification DID request");
}

static void test_valid_read_dtc(void)
{
    const uint8_t data[] = {0x19U, 0x02U, 0x01U};
    can_message_t message =
        make_request(0x600U, data, 3U, false);

    diagnostic_request_t request = {0};

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_OK &&
        request.service_id == DIAG_SERVICE_READ_DTC &&
        request.sub_function == 0x02U &&
        request.status_mask == 0x01U &&
        request.request_length == 3U,
        "Valid Read DTC request with active status mask");
}

static void test_valid_zero_dtc_status_mask(void)
{
    const uint8_t data[] = {0x19U, 0x02U, 0x00U};
    can_message_t message =
        make_request(0x600U, data, 3U, false);

    diagnostic_request_t request = {0};

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_OK &&
        request.service_id == DIAG_SERVICE_READ_DTC &&
        request.status_mask == 0x00U,
        "Valid zero DTC status mask");
}

static void test_unsupported_dtc_status_mask(void)
{
    const uint8_t data[] = {0x19U, 0x02U, 0x02U};
    can_message_t message =
        make_request(0x600U, data, 3U, false);

    diagnostic_request_t request = sentinel_request();
    diagnostic_request_t expected = request;

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_INVALID_PARAMETER &&
        request_unchanged(&request, &expected),
        "Unsupported DTC status mask rejected");
}

static void test_valid_clear_dtc(void)
{
    const uint8_t data[] = {0x14U, 0xFFU, 0xFFU, 0xFFU};
    can_message_t message =
        make_request(0x600U, data, 4U, false);

    diagnostic_request_t request = {0};

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_OK &&
        request.service_id == DIAG_SERVICE_CLEAR_DTC &&
        request.request_length == 4U,
        "Valid Clear DTC request");
}

static void test_null_message(void)
{
    diagnostic_request_t request = sentinel_request();

    diagnostic_parse_result_t result =
        diagnostic_request_parse(NULL, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_INVALID_CAN_MESSAGE,
        "Null CAN message");
}

static void test_null_output(void)
{
    const uint8_t data[] = {0x19U, 0x02U};
    can_message_t message =
        make_request(0x600U, data, 2U, false);

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, NULL);

    TEST_ASSERT(
        result == DIAG_PARSE_INVALID_CAN_MESSAGE,
        "Null output pointer");
}

static void test_invalid_can_identifier(void)
{
    const uint8_t data[] = {0x19U, 0x02U};
    can_message_t message =
        make_request(0x601U, data, 2U, false);

    diagnostic_request_t request = sentinel_request();

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_INVALID_CAN_ID,
        "Incorrect diagnostic CAN identifier");
}

static void test_invalid_standard_can_range(void)
{
    const uint8_t data[] = {0x19U, 0x02U};
    can_message_t message =
        make_request(0x800U, data, 2U, false);

    diagnostic_request_t request = sentinel_request();

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_INVALID_CAN_MESSAGE,
        "Standard CAN identifier out of range");
}

static void test_extended_can_rejected(void)
{
    const uint8_t data[] = {0x19U, 0x02U};
    can_message_t message =
        make_request(0x600U, data, 2U, true);

    diagnostic_request_t request = sentinel_request();

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_INVALID_CAN_ID,
        "Extended CAN frame rejected");
}

static void test_invalid_dlc(void)
{
    const uint8_t data[] = {0x19U, 0x02U};
    can_message_t message =
        make_request(0x600U, data, 9U, false);

    diagnostic_request_t request = sentinel_request();

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_INVALID_CAN_MESSAGE,
        "DLC greater than Classic CAN capacity");
}

static void test_empty_request(void)
{
    can_message_t message =
        make_request(0x600U, NULL, 0U, false);

    diagnostic_request_t request = sentinel_request();

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_EMPTY_REQUEST,
        "Empty diagnostic request");
}

static void test_unsupported_service(void)
{
    const uint8_t data[] = {0x99U};
    can_message_t message =
        make_request(0x600U, data, 1U, false);

    diagnostic_request_t request = sentinel_request();

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_UNSUPPORTED_SERVICE,
        "Unsupported diagnostic service");
}

static void test_invalid_read_did_length(void)
{
    const uint8_t data[] = {0x22U, 0x01U};
    can_message_t message =
        make_request(0x600U, data, 2U, false);

    diagnostic_request_t request = sentinel_request();

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_INVALID_LENGTH,
        "Read DID incorrect length");
}

static void test_invalid_did(void)
{
    const uint8_t data[] = {0x22U, 0x12U, 0x34U};
    can_message_t message =
        make_request(0x600U, data, 3U, false);

    diagnostic_request_t request = sentinel_request();

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_REQUEST_OUT_OF_RANGE,
        "Unsupported DID");
}

static void test_invalid_dtc_length(void)
{
    const uint8_t data[] = {0x19U, 0x02U};
    can_message_t message =
        make_request(0x600U, data, 2U, false);

    diagnostic_request_t request = sentinel_request();

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_INVALID_LENGTH,
        "Read DTC incorrect length");
}

static void test_invalid_dtc_subfunction(void)
{
    const uint8_t data[] = {0x19U, 0x01U, 0x01U};
    can_message_t message =
        make_request(0x600U, data, 3U, false);

    diagnostic_request_t request = sentinel_request();

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_UNSUPPORTED_SUBFUNCTION,
        "Unsupported DTC sub-function");
}

static void test_invalid_clear_dtc_length(void)
{
    const uint8_t data[] = {0x14U, 0xFFU, 0xFFU};
    can_message_t message =
        make_request(0x600U, data, 3U, false);

    diagnostic_request_t request = sentinel_request();

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_INVALID_LENGTH,
        "Clear DTC incorrect length");
}

static void test_invalid_clear_dtc_parameter(void)
{
    const uint8_t data[] = {0x14U, 0x00U, 0xFFU, 0xFFU};
    can_message_t message =
        make_request(0x600U, data, 4U, false);

    diagnostic_request_t request = sentinel_request();

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_INVALID_PARAMETER,
        "Invalid Clear DTC parameter");
}

static void test_output_preserved_after_failure(void)
{
    const uint8_t data[] = {0x22U, 0x12U, 0x34U};
    can_message_t message =
        make_request(0x600U, data, 3U, false);

    diagnostic_request_t request = sentinel_request();
    diagnostic_request_t expected = request;

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_REQUEST_OUT_OF_RANGE &&
        request_unchanged(&request, &expected),
        "Output unchanged after parsing failure");
}

static void test_output_preserved_after_invalid_can_id(void)
{
    const uint8_t data[] = {0x19U, 0x02U};
    can_message_t message =
        make_request(0x601U, data, 2U, false);

    diagnostic_request_t request = sentinel_request();
    diagnostic_request_t expected = request;

    diagnostic_parse_result_t result =
        diagnostic_request_parse(&message, &request);

    TEST_ASSERT(
        result == DIAG_PARSE_INVALID_CAN_ID &&
        request_unchanged(&request, &expected),
        "Output unchanged after CAN ID failure");
}

int main(void)
{
    printf("\n");
    printf("========================================\n");
    printf(" AUTOCore - Diagnostic Parser Unit Tests\n");
    printf("========================================\n\n");

    test_valid_read_temperature();
    test_valid_read_speed();
    test_valid_read_ecu_state();
    test_valid_read_ecu_identification();
    test_valid_read_dtc();
    test_valid_zero_dtc_status_mask();
    test_unsupported_dtc_status_mask();
    test_valid_clear_dtc();

    test_null_message();
    test_null_output();
    test_invalid_can_identifier();
    test_invalid_standard_can_range();
    test_extended_can_rejected();
    test_invalid_dlc();
    test_empty_request();

    test_unsupported_service();
    test_invalid_read_did_length();
    test_invalid_did();
    test_invalid_dtc_length();
    test_invalid_dtc_subfunction();
    test_invalid_clear_dtc_length();
    test_invalid_clear_dtc_parameter();

    test_output_preserved_after_failure();
    test_output_preserved_after_invalid_can_id();

    printf("\n========================================\n");
    printf(" Tests passed : %u\n", tests_passed);
    printf(" Tests failed : %u\n", tests_failed);
    printf(" Total tests  : %u\n", tests_passed + tests_failed);
    printf("========================================\n");

    return (tests_failed == 0U) ? 0 : 1;
}
