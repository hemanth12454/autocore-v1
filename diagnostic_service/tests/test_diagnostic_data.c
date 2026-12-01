#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "diagnostic_data.h"
#include "sensor_acquisition.h"
#include "temperature_sensor.h"
#include "speed_sensor.h"
#include "../ecu_state.h"

static unsigned int tests_passed = 0U;

#define TEST(name) \
    do { \
        name(); \
        tests_passed++; \
        printf("[PASS] %s\n", #name); \
    } while (0)

static void test_temperature_response(void)
{
    can_message_t response = {0};

    temperature_sensor_set_sample(25, true);

    assert(diagnostic_data_read(
        DIAG_DID_ENGINE_TEMPERATURE,
        &response) == DIAG_DATA_OK);

    assert(response.identifier == DIAG_CAN_RESPONSE_ID);
    assert(response.dlc == 7U);
    assert(response.data[0] == 0x62U);
    assert(response.data[1] == 0x01U);
    assert(response.data[2] == 0x01U);
    assert(response.data[3] == 0x00U);
    assert(response.data[4] == 0x00U);
    assert(response.data[5] == 0x00U);
    assert(response.data[6] == 0x19U);
}

static void test_speed_response(void)
{
    can_message_t response = {0};

    speed_sensor_set_sample(100, true);

    assert(diagnostic_data_read(
        DIAG_DID_VEHICLE_SPEED,
        &response) == DIAG_DATA_OK);

    assert(response.dlc == 7U);
    assert(response.data[0] == 0x62U);
    assert(response.data[1] == 0x01U);
    assert(response.data[2] == 0x02U);
    assert(response.data[6] == 0x64U);
}

static void test_negative_temperature_encoding(void)
{
    can_message_t response = {0};

    temperature_sensor_set_sample(-10, true);

    assert(diagnostic_data_read(
        DIAG_DID_ENGINE_TEMPERATURE,
        &response) == DIAG_DATA_OK);

    assert(response.data[3] == 0xFFU);
    assert(response.data[4] == 0xFFU);
    assert(response.data[5] == 0xFFU);
    assert(response.data[6] == 0xF6U);
}

static void test_negative_speed_encoding(void)
{
    can_message_t response = {0};

    speed_sensor_set_sample(-5, true);

    assert(diagnostic_data_read(
        DIAG_DID_VEHICLE_SPEED,
        &response) == DIAG_DATA_OK);

    assert(response.data[3] == 0xFFU);
    assert(response.data[4] == 0xFFU);
    assert(response.data[5] == 0xFFU);
    assert(response.data[6] == 0xFBU);
}

static void test_ecu_state_response(void)
{
    can_message_t response = {0};

    ecu_state_init();

    assert(diagnostic_data_read(
        DIAG_DID_ECU_STATE,
        &response) == DIAG_DATA_OK);

    assert(response.dlc == 4U);
    assert(response.data[0] == 0x62U);
    assert(response.data[1] == 0x01U);
    assert(response.data[2] == 0x03U);
    assert(response.data[3] == ECU_STATE_INIT);
}

static void test_ecu_identification_response(void)
{
    can_message_t response = {0};

    assert(diagnostic_data_read(
        DIAG_DID_ECU_IDENTIFICATION,
        &response) == DIAG_DATA_OK);

    assert(response.dlc == 7U);
    assert(response.data[0] == 0x62U);
    assert(response.data[1] == 0xF1U);
    assert(response.data[2] == 0x90U);
    assert(response.data[3] == 0x41U);
    assert(response.data[4] == 0x43U);
    assert(response.data[5] == 0x30U);
    assert(response.data[6] == 0x31U);
}

static void test_temperature_sensor_unavailable(void)
{
    can_message_t response = {0};

    temperature_sensor_set_sample(25, false);

    assert(diagnostic_data_read(
        DIAG_DID_ENGINE_TEMPERATURE,
        &response) == DIAG_DATA_SENSOR_UNAVAILABLE);
}

static void test_speed_sensor_unavailable(void)
{
    can_message_t response = {0};

    speed_sensor_set_sample(100, false);

    assert(diagnostic_data_read(
        DIAG_DID_VEHICLE_SPEED,
        &response) == DIAG_DATA_SENSOR_UNAVAILABLE);
}

static void test_unsupported_did(void)
{
    can_message_t response = {0};

    assert(diagnostic_data_read(
        0x9999U,
        &response) == DIAG_DATA_UNSUPPORTED_DID);
}

static void test_null_response(void)
{
    assert(diagnostic_data_read(
        DIAG_DID_ECU_STATE,
        NULL) == DIAG_DATA_INVALID_ARGUMENT);
}

static void test_response_unchanged_on_error(void)
{
    can_message_t response;
    can_message_t original;

    memset(&response, 0xA5, sizeof(response));
    original = response;

    temperature_sensor_set_sample(25, false);

    assert(diagnostic_data_read(
        DIAG_DID_ENGINE_TEMPERATURE,
        &response) == DIAG_DATA_SENSOR_UNAVAILABLE);

    assert(memcmp(&response, &original, sizeof(response)) == 0);
}

static void test_can_payload_limit(void)
{
    can_message_t response = {0};

    temperature_sensor_set_sample(25, true);
    speed_sensor_set_sample(100, true);

    assert(diagnostic_data_read(
        DIAG_DID_ENGINE_TEMPERATURE,
        &response) == DIAG_DATA_OK);
    assert(response.dlc <= CAN_CLASSIC_MAX_DATA);

    assert(diagnostic_data_read(
        DIAG_DID_VEHICLE_SPEED,
        &response) == DIAG_DATA_OK);
    assert(response.dlc <= CAN_CLASSIC_MAX_DATA);

    assert(diagnostic_data_read(
        DIAG_DID_ECU_IDENTIFICATION,
        &response) == DIAG_DATA_OK);
    assert(response.dlc <= CAN_CLASSIC_MAX_DATA);
}

int main(void)
{
    sensor_acquisition_init();

    TEST(test_temperature_response);
    TEST(test_speed_response);
    TEST(test_negative_temperature_encoding);
    TEST(test_negative_speed_encoding);
    TEST(test_ecu_state_response);
    TEST(test_ecu_identification_response);
    TEST(test_temperature_sensor_unavailable);
    TEST(test_speed_sensor_unavailable);
    TEST(test_unsupported_did);
    TEST(test_null_response);
    TEST(test_response_unchanged_on_error);
    TEST(test_can_payload_limit);

    printf("\nResults: %u/%u tests passed\n",
           tests_passed, tests_passed);

    return 0;
}
