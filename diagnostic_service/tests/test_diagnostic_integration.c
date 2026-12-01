#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "../diagnostic_service.h"
#include "../diagnostic_protocol.h"
#include "../diagnostic_data.h"

#include "../temperature_sensor.h"
#include "../speed_sensor.h"
#include "../sensor_acquisition.h"

#include "../ecu_state.h"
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

static can_message_t create_did_request(uint16_t did)
{
    can_message_t request = {0};

    request.identifier = DIAG_CAN_REQUEST_ID;
    request.extended_id = false;
    request.dlc = 3U;

    request.data[0] = DIAG_SERVICE_READ_DATA_BY_ID;
    request.data[1] = (uint8_t)(did >> 8U);
    request.data[2] = (uint8_t)did;

    return request;
}

static void test_temperature_did(void)
{
    can_message_t request =
        create_did_request(DIAG_DID_ENGINE_TEMPERATURE);

    can_message_t response = {0};

    diagnostic_service_result_t result =
        diagnostic_service_process(&request, &response);

    TEST("Temperature DID service result",
         result == DIAG_SERVICE_RESULT_OK);

    TEST("Temperature DID positive SID",
         response.data[0] == 0x62U);

    TEST("Temperature DID identifier",
         response.data[1] == 0x01U &&
         response.data[2] == 0x01U);

    TEST("Temperature value encoding",
         response.data[3] == 0x00U &&
         response.data[4] == 0x00U &&
         response.data[5] == 0x00U &&
         response.data[6] == 0x5AU);

    TEST("Temperature response DLC",
         response.dlc == 7U);
}

static void test_speed_did(void)
{
    can_message_t request =
        create_did_request(DIAG_DID_VEHICLE_SPEED);

    can_message_t response = {0};

    diagnostic_service_result_t result =
        diagnostic_service_process(&request, &response);

    TEST("Speed DID service result",
         result == DIAG_SERVICE_RESULT_OK);

    TEST("Speed DID positive SID",
         response.data[0] == 0x62U);

    TEST("Speed DID identifier",
         response.data[1] == 0x01U &&
         response.data[2] == 0x02U);

    TEST("Speed value encoding",
         response.data[3] == 0x00U &&
         response.data[4] == 0x00U &&
         response.data[5] == 0x00U &&
         response.data[6] == 0x64U);

    TEST("Speed response DLC",
         response.dlc == 7U);
}

static void test_ecu_state_did(void)
{
    can_message_t request =
        create_did_request(DIAG_DID_ECU_STATE);

    can_message_t response = {0};

    diagnostic_service_result_t result =
        diagnostic_service_process(&request, &response);

    TEST("ECU state DID service result",
         result == DIAG_SERVICE_RESULT_OK);

    TEST("ECU state positive SID",
         response.data[0] == 0x62U);

    TEST("ECU state DID identifier",
         response.data[1] == 0x01U &&
         response.data[2] == 0x03U);

    TEST("ECU state response DLC",
         response.dlc == 4U);
}

static void test_ecu_identification_did(void)
{
    can_message_t request =
        create_did_request(DIAG_DID_ECU_IDENTIFICATION);

    can_message_t response = {0};

    diagnostic_service_result_t result =
        diagnostic_service_process(&request, &response);

    TEST("ECU identification service result",
         result == DIAG_SERVICE_RESULT_OK);

    TEST("ECU identification positive SID",
         response.data[0] == 0x62U);

    TEST("ECU identification DID",
         response.data[1] == 0xF1U &&
         response.data[2] == 0x90U);

    TEST("ECU identification ASCII AC01",
         response.data[3] == 0x41U &&
         response.data[4] == 0x43U &&
         response.data[5] == 0x30U &&
         response.data[6] == 0x31U);

    TEST("ECU identification response DLC",
         response.dlc == 7U);
}
static void test_unavailable_temperature_sensor(void)
{
    can_message_t request =
        create_did_request(DIAG_DID_ENGINE_TEMPERATURE);

    can_message_t response = {0};

    temperature_sensor_set_sample(90, false);
    speed_sensor_set_sample(100, true);

    diagnostic_service_result_t result =
        diagnostic_service_process(&request, &response);

    TEST("Unavailable sensor returns service error",
         result == DIAG_SERVICE_RESULT_PARSE_ERROR);

    TEST("Unavailable sensor negative response SID",
         response.data[0] == 0x7FU);

    TEST("Unavailable sensor original service ID",
         response.data[1] == 0x22U);

    TEST("Unavailable sensor NRC",
         response.data[2] == 0x22U);

    TEST("Unavailable sensor response DLC",
         response.dlc == 3U);

    TEST("Unavailable sensor response CAN ID",
         response.identifier == DIAG_CAN_RESPONSE_ID);
}
int main(void)
{
    printf("\n");
    printf("========================================\n");
    printf(" DIAGNOSTIC COMMUNICATION INTEGRATION\n");
    printf("========================================\n\n");

    sensor_acquisition_init();

    temperature_sensor_set_sample(90, true);
    speed_sensor_set_sample(100, true);

    test_temperature_did();
    test_speed_did();
    test_ecu_state_did();
    test_ecu_identification_did();
    test_unavailable_temperature_sensor();
    printf("\n========================================\n");
    printf("Tests passed: %d\n", tests_passed);
    printf("Tests failed: %d\n", tests_failed);
    printf("========================================\n");

    return (tests_failed == 0) ? 0 : 1;
}
